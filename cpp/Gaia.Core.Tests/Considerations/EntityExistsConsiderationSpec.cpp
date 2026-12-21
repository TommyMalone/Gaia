#include <doctest.h>

#include <Blackboards/BrainBlackboard.h>
#include <Considerations/EntityExistsConsideration.h>
#include <Entities/EntityBase.h>
#include <Factories/AiCreationData.h>
#include <Factories/FactorySet.h>
#include <Helpers/LoadingSpecHelpers.h>
#include <Helpers/RecordingLogSink.h>
#include <Helpers/RecordingWeightFunction.h>
#include <Helpers/SpecSupport.h>
#include <Helpers/StubEntity.h>
#include <WeightFunctions/BooleanWeightFunction.h>

#include <memory>
#include <string_view>
#include <vector>

namespace Gaia::Core::Tests::Considerations
{
    using namespace Gaia::Core::Considerations;
    using Gaia::Core::Blackboards::BrainBlackboard;
    using Gaia::Core::Entities::EntityBase;
    using Gaia::Core::Factories::AiCreationData;
    using Gaia::Core::WeightFunctions::BooleanWeightFunction;
    using Gaia::Core::WeightFunctions::WeightValues;
    using Helpers::LoadingSpecHelpers;
    using Helpers::RecordingLogSink;
    using Helpers::RecordingWeightFunction;
    using Helpers::StubEntity;

    /// <summary>Covers <see cref="EntityExistsConsideration" />.</summary>
    /// <remarks>
    ///     The weight function is stubbed, so what is asserted is the bool that reached it. The list lives on a brain
    ///     blackboard, which is where the chapter keeps contacts and threats.
    /// </remarks>
    /// <seealso>"Modular AI", Section 8.5.1</seealso>
    class EntityExistsConsiderationSpec
    {
    public:
        EntityExistsConsiderationSpec()
        {
            BuildConsideration();
        }

        void BuildConsideration()
        {
            _logSink = std::make_unique<RecordingLogSink>();
            _blackboard = std::make_unique<BrainBlackboard>();

            _reportedWeights = WeightValues(3.0f, 0.5f, 2.0f);
            _missingWeights = WeightValues::Vetoed;

            auto weightFunction = std::make_unique<RecordingWeightFunction>();
            weightFunction->SetResult(_reportedWeights);
            _weightFunction = weightFunction.get();

            _contacts = std::make_unique<std::vector<EntityBase*>>();
            _blackboard->SetEntityList("Contacts", *_contacts);

            // Neither is in the list until a test puts it there.
            _lookout = std::make_unique<StubEntity>("Lookout");
            _gone = std::make_unique<StubEntity>("Gone");
            _gone->SetIsValid(false);

            _consideration = std::make_unique<EntityExistsConsideration>();
            _consideration->SetDataStore(_blackboard.get());
            _consideration->SetVariableName("Contacts");
            _consideration->SetWeightFunction(std::move(weightFunction));
            _consideration->SetMissingVariableWeights(_missingWeights);
        }

    protected:
        std::unique_ptr<RecordingLogSink> _logSink;

        std::unique_ptr<BrainBlackboard> _blackboard;

        WeightValues _reportedWeights;
        WeightValues _missingWeights;

        // Port: the consideration owns its weight function, and the fixture keeps a pointer to read it.
        RecordingWeightFunction* _weightFunction = nullptr;

        std::unique_ptr<std::vector<EntityBase*>> _contacts;
        std::unique_ptr<StubEntity> _lookout;
        std::unique_ptr<StubEntity> _gone;

        std::unique_ptr<EntityExistsConsideration> _consideration;
    };

    TEST_SUITE("EntityExistsConsiderationSpec")
    {
        TEST_CASE_FIXTURE(EntityExistsConsiderationSpec, "ReportsTrueWhenTheListHoldsAValidEntity")
        {
            _contacts->push_back(_lookout.get());

            _consideration->Calculate();

            CHECK(_weightFunction->GetLastBool() == true);
            CHECK(_consideration->GetWeights() == _reportedWeights);
        }

        TEST_CASE_FIXTURE(EntityExistsConsiderationSpec, "ReportsFalseWhenTheListIsEmpty")
        {
            _consideration->Calculate();

            CHECK(_weightFunction->GetLastBool() == false);
            CHECK(_weightFunction->GetCalculationCount() == 1);
        }

        TEST_CASE_FIXTURE(EntityExistsConsiderationSpec, "ReportsFalseWhenEverythingInTheListHasGone")
        {
            // A list that was never cleaned up must not keep an option alive.
            _contacts->push_back(_gone.get());

            _consideration->Calculate();

            CHECK(_weightFunction->GetLastBool() == false);
        }

        TEST_CASE_FIXTURE(EntityExistsConsiderationSpec, "ReportsTrueWhenAnyEntryIsStillValid")
        {
            StubEntity present("Present");
            _contacts->push_back(_gone.get());
            _contacts->push_back(&present);

            _consideration->Calculate();

            CHECK(_weightFunction->GetLastBool() == true);
        }

        TEST_CASE_FIXTURE(EntityExistsConsiderationSpec, "ReportsItsMissingValuesWhenThereIsNoListUnderThatName")
        {
            _consideration->SetVariableName("Threats");

            _consideration->Calculate();

            CHECK(_consideration->GetWeights() == _missingWeights);
            CHECK(_weightFunction->GetCalculationCount() == 0);
        }

        TEST_CASE_FIXTURE(EntityExistsConsiderationSpec, "SeesTheListChangeBetweenCycles")
        {
            // The store holds the list itself rather than a copy, so whoever fills it need not write it again.
            _consideration->Calculate();

            CHECK(_weightFunction->GetLastBool() == false);

            _contacts->push_back(_lookout.get());

            _consideration->Calculate();

            CHECK(_weightFunction->GetLastBool() == true);
        }

        TEST_CASE_FIXTURE(EntityExistsConsiderationSpec, "CanBeConfiguredToVetoEitherWay")
        {
            // The sniper's configuration in sniper.xml uses the consideration both ways. Veto when nothing is in the kill
            // zone, and veto when something blocks the retreat.
            auto vetoWhenEmpty = std::make_unique<BooleanWeightFunction>(WeightValues::Neutral, WeightValues::Vetoed);
            auto vetoWhenFound = std::make_unique<BooleanWeightFunction>(WeightValues::Vetoed, WeightValues::Neutral);

            EntityExistsConsideration killZone;
            killZone.SetDataStore(_blackboard.get());
            killZone.SetVariableName("Contacts");
            killZone.SetWeightFunction(std::move(vetoWhenEmpty));

            EntityExistsConsideration lineOfRetreat;
            lineOfRetreat.SetDataStore(_blackboard.get());
            lineOfRetreat.SetVariableName("Contacts");
            lineOfRetreat.SetWeightFunction(std::move(vetoWhenFound));

            killZone.Calculate();
            lineOfRetreat.Calculate();

            CHECK(killZone.GetWeights() == WeightValues::Vetoed);
            CHECK(lineOfRetreat.GetWeights() == WeightValues::Neutral);
        }

        TEST_CASE_FIXTURE(EntityExistsConsiderationSpec, "LoadsItsListNameAndWeightFunction")
        {
            constexpr std::string_view snippet = "<Consideration Type=\"EntityExists\" Variable=\"Contacts\">\n"
                                                 "    <WeightFunction Type=\"Boolean\">\n"
                                                 "        <False Multiplier=\"0\"/>\n"
                                                 "    </WeightFunction>\n"
                                                 "</Consideration>";
            // Port: parsed holds the root and the factory set the creation data points at.
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;

            BrainBlackboard blackboard;
            creationData.SetBrainBlackboard(&blackboard);

            StubEntity contact("Contact");
            std::vector<EntityBase*> contacts{&contact};
            blackboard.SetEntityList("Contacts", contacts);

            EntityExistsConsideration loaded;

            CHECK(loaded.Init(creationData) == true);

            loaded.Calculate();

            CHECK_MESSAGE(loaded.GetWeights() == WeightValues::Neutral, "a valid entity takes the true side");

            contact.SetIsValid(false);
            loaded.Calculate();

            CHECK_MESSAGE(loaded.GetWeights() == WeightValues::Vetoed, "a list of invalid entities takes the false side");
        }
    }
}

#include <doctest.h>

#include <Considerations/DistanceConsideration.h>
#include <Entities/Actor.h>
#include <Entities/EntityBase.h>
#include <Factories/AiCreationData.h>
#include <Factories/FactorySet.h>
#include <Helpers/LoadingSpecHelpers.h>
#include <Helpers/RecordingLogSink.h>
#include <Helpers/RecordingWeightFunction.h>
#include <Helpers/SpecSupport.h>
#include <Helpers/StubDataStore.h>
#include <Helpers/StubEntity.h>
#include <Spatial/Vector3.h>
#include <Targets/ByNameTarget.h>
#include <Targets/PositionTarget.h>
#include <Targets/SelfTarget.h>
#include <WeightFunctions/FloatSequenceEntry.h>
#include <WeightFunctions/FloatSequenceWeightFunction.h>
#include <WeightFunctions/WeightValues.h>

#include <memory>
#include <string_view>
#include <vector>

namespace Gaia::Core::Tests::Considerations
{
    using namespace Gaia::Core::Considerations;
    using Gaia::Core::Entities::Actor;
    using Gaia::Core::Entities::EntityBase;
    using Gaia::Core::Factories::AiCreationData;
    using Gaia::Core::Spatial::Vector3;
    using Gaia::Core::Targets::ByNameTarget;
    using Gaia::Core::Targets::PositionTarget;
    using Gaia::Core::Targets::SelfTarget;
    using Gaia::Core::WeightFunctions::FloatSequenceEntry;
    using Gaia::Core::WeightFunctions::FloatSequenceWeightFunction;
    using Gaia::Core::WeightFunctions::WeightValues;
    using Helpers::LoadingSpecHelpers;
    using Helpers::RecordingLogSink;
    using Helpers::RecordingWeightFunction;
    using Helpers::StringList;
    using Helpers::StubDataStore;
    using Helpers::StubEntity;

    /// <summary>Covers <see cref="DistanceConsideration" />.</summary>
    /// <remarks>
    ///     The weight function is stubbed, so what is asserted is the distance that reached it. One end is a
    ///     <see cref="Targets.SelfTarget" /> on an actor and the other a <see cref="Targets.PositionTarget" />, since those
    ///     are the two ends the sniper's configuration in sniper.xml uses.
    /// </remarks>
    class DistanceConsiderationSpec
    {
    public:
        DistanceConsiderationSpec()
        {
            BuildConsideration();
        }

        void BuildConsideration()
        {
            _logSink = std::make_unique<RecordingLogSink>();
            _reportedWeights = WeightValues(3.0f, 0.5f, 2.0f);
            _missingWeights = WeightValues::Vetoed;

            auto weightFunction = std::make_unique<RecordingWeightFunction>();
            weightFunction->SetResult(_reportedWeights);
            _weightFunction = weightFunction.get();

            _self = std::make_unique<Actor>();
            _self->SetName("Sniper");
            _self->SetPosition(Vector3(0.0f, 0.0f, 0.0f));
            auto selfTarget = std::make_unique<SelfTarget>();
            selfTarget->SetSelf(_self.get());
            _selfTarget = selfTarget.get();
            auto positionTarget = std::make_unique<PositionTarget>();
            positionTarget->SetPosition(Vector3(3.0f, 0.0f, 4.0f));
            _positionTarget = positionTarget.get();

            _consideration = std::make_unique<DistanceConsideration>();
            _consideration->SetFromTarget(std::move(selfTarget));
            _consideration->SetToTarget(std::move(positionTarget));
            _consideration->SetWeightFunction(std::move(weightFunction));
            _consideration->SetMissingTargetWeights(_missingWeights);
        }

    protected:
        std::unique_ptr<RecordingLogSink> _logSink;

        WeightValues _reportedWeights;
        WeightValues _missingWeights;

        // Port: the consideration owns its weight function, and the fixture keeps a pointer to read it.
        RecordingWeightFunction* _weightFunction = nullptr;

        std::unique_ptr<Actor> _self;
        // Port: the consideration owns its two targets, and the fixture keeps a pointer to each to set it.
        SelfTarget* _selfTarget = nullptr;
        PositionTarget* _positionTarget = nullptr;

        // Port only: the entity, list and store WorksWithAByNameTargetAtEitherEnd makes, owned here and declared before
        // the consideration, whose target refers to them.
        std::unique_ptr<StubEntity> _lookout;
        std::vector<EntityBase*> _contacts;
        std::unique_ptr<StubDataStore> _store;

        std::unique_ptr<DistanceConsideration> _consideration;
    };

    TEST_SUITE("DistanceConsiderationSpec")
    {
        TEST_CASE_FIXTURE(DistanceConsiderationSpec, "HandsTheDistanceBetweenItsTargetsToTheWeightFunction")
        {
            _consideration->Calculate();

            CHECK(_weightFunction->GetLastFloat() == 5.0f);
            CHECK(_consideration->GetWeights() == _reportedWeights);
        }

        TEST_CASE_FIXTURE(DistanceConsiderationSpec, "MeasuresThroughTheAirByDefault")
        {
            _positionTarget->SetPosition(Vector3(0.0f, 12.0f, 5.0f));

            _consideration->Calculate();

            CHECK(_weightFunction->GetLastFloat() == 13.0f);
        }

        TEST_CASE_FIXTURE(DistanceConsiderationSpec, "MeasuresAlongTheGroundWhenToldToIgnoreHeight")
        {
            // Measured along the ground, a sniper on a roof is no farther from the kill zone than one at street level.
            _positionTarget->SetPosition(Vector3(0.0f, 12.0f, 5.0f));
            _consideration->SetIgnoreHeight(true);

            _consideration->Calculate();

            CHECK(_weightFunction->GetLastFloat() == 5.0f);
        }

        TEST_CASE_FIXTURE(DistanceConsiderationSpec, "MeasuresAgainEveryCycle")
        {
            _consideration->Calculate();

            CHECK(_weightFunction->GetLastFloat() == 5.0f);

            _self->SetPosition(Vector3(3.0f, 0.0f, 0.0f));

            _consideration->Calculate();

            CHECK(_weightFunction->GetLastFloat() == 4.0f);
        }

        TEST_CASE_FIXTURE(DistanceConsiderationSpec, "ReportsItsMissingValuesWhenATargetCannotGiveAPosition")
        {
            _selfTarget->SetSelf(nullptr);

            _consideration->Calculate();

            CHECK(_consideration->GetWeights() == _missingWeights);
            CHECK(_weightFunction->GetCalculationCount() == 0);
        }

        TEST_CASE_FIXTURE(DistanceConsiderationSpec, "ReportsItsMissingValuesWithNoTargetConfigured")
        {
            _consideration->SetToTarget(nullptr);

            _consideration->Calculate();

            CHECK(_consideration->GetWeights() == _missingWeights);
        }

        TEST_CASE_FIXTURE(DistanceConsiderationSpec, "ReportsNeutralValuesForAMissingTargetByDefault")
        {
            // Port: the C# hands this consideration the fixture's own self target and weight function, which the
            // fixture's consideration already owns, so it gets a self target on the same actor and a weight function
            // of its own that reports the same values.
            auto selfTarget = std::make_unique<SelfTarget>();
            selfTarget->SetSelf(_self.get());
            auto weightFunction = std::make_unique<RecordingWeightFunction>();
            weightFunction->SetResult(_reportedWeights);

            DistanceConsideration consideration;
            consideration.SetFromTarget(std::move(selfTarget));
            consideration.SetWeightFunction(std::move(weightFunction));

            consideration.Calculate();

            CHECK(consideration.GetWeights() == WeightValues::Neutral);
        }

        TEST_CASE_FIXTURE(DistanceConsiderationSpec, "WorksWithAByNameTargetAtEitherEnd")
        {
            // The end that tracks a contact is a ByNameTarget on the contact list, since a ByNameTarget is the one target
            // that finds an entity in a list.
            // Port only: the entity, list and store the C# makes as locals are the fixture's, named here as the C# names
            // them, since the consideration's target only refers to them.
            _lookout = std::make_unique<StubEntity>("Lookout");
            StubEntity& lookout = *_lookout;
            lookout.SetPosition(Vector3(0.0f, 0.0f, 50.0f));
            _contacts = {&lookout};
            std::vector<EntityBase*>& contacts = _contacts;

            _store = std::make_unique<StubDataStore>();
            StubDataStore& store = *_store;
            store.SetEntityList("Contacts", contacts);

            auto lookoutTarget = std::make_unique<ByNameTarget>();
            lookoutTarget->SetDataStore(&store);
            lookoutTarget->SetListName("Contacts");
            lookoutTarget->SetEntityName("Lookout");

            _consideration->SetToTarget(std::move(lookoutTarget));

            _consideration->Calculate();

            CHECK(_weightFunction->GetLastFloat() == 50.0f);
        }

        TEST_CASE_FIXTURE(DistanceConsiderationSpec, "ServesTheSnipersRangeBand")
        {
            // Listing 8.11 of the chapter cited on DistanceConsideration vetoes below 50 m and above 300 m, allows in
            // between. This is the consideration and a shipped weight function together, as a configuration would combine
            // them.
            auto rangeBand = std::make_unique<FloatSequenceWeightFunction>(WeightValues::Vetoed);
            auto nearEdge = std::make_unique<FloatSequenceEntry>(50.0f, WeightValues::Vetoed);
            auto farEdge = std::make_unique<FloatSequenceEntry>(300.0f, WeightValues::Neutral);
            rangeBand->AddEntry(std::move(nearEdge));
            rangeBand->AddEntry(std::move(farEdge));

            _consideration->SetWeightFunction(std::move(rangeBand));

            _positionTarget->SetPosition(Vector3(0.0f, 0.0f, 25.0f));
            _consideration->Calculate();
            WeightValues tooClose = _consideration->GetWeights();

            _positionTarget->SetPosition(Vector3(0.0f, 0.0f, 150.0f));
            _consideration->Calculate();
            WeightValues inRange = _consideration->GetWeights();

            _positionTarget->SetPosition(Vector3(0.0f, 0.0f, 400.0f));
            _consideration->Calculate();
            WeightValues tooFar = _consideration->GetWeights();

            CHECK(tooClose == WeightValues::Vetoed);
            CHECK(inRange == WeightValues::Neutral);
            CHECK(tooFar == WeightValues::Vetoed);
        }

        TEST_CASE_FIXTURE(DistanceConsiderationSpec, "LoadsItsEndsAndWeightFunction")
        {
            constexpr std::string_view snippet = "<Consideration Type=\"Distance\" IgnoreHeight=\"true\">\n"
                                                 "    <From Type=\"Position\" Position=\"(0, 50, 0)\"/>\n"
                                                 "    <To Type=\"Position\" Position=\"(0, 0, 100)\"/>\n"
                                                 "    <Missing Multiplier=\"0\"/>\n"
                                                 "    <WeightFunction Type=\"FloatSequence\">\n"
                                                 "        <Entry Threshold=\"50\" Multiplier=\"0\"/>\n"
                                                 "        <Entry Threshold=\"300\" Addend=\"1\"/>\n"
                                                 "        <Default Multiplier=\"0\"/>\n"
                                                 "    </WeightFunction>\n"
                                                 "</Consideration>";
            // Port: parsed holds the root and the factory set the creation data points at.
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;

            DistanceConsideration loaded;

            CHECK(loaded.Init(creationData) == true);
            CHECK(loaded.GetMissingTargetWeights() == WeightValues::Vetoed);

            loaded.Calculate();

            // With height ignored, the measured distance is 100, inside the loaded 50 to 300 band.
            CHECK(loaded.GetWeights() == WeightValues(1.0f, 1.0f, WeightValues::NoRank));
            CHECK(_logSink->GetEntries().empty());
        }

        TEST_CASE_FIXTURE(DistanceConsiderationSpec, "RefusesANodeMissingAnEnd")
        {
            constexpr std::string_view snippet = "<Consideration Type=\"Distance\">\n"
                                                 "    <From Type=\"Position\" Position=\"(0, 0, 0)\"/>\n"
                                                 "    <WeightFunction Type=\"Constant\"/>\n"
                                                 "</Consideration>";
            // Port: parsed holds the root and the factory set the creation data points at.
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;

            DistanceConsideration loaded;

            CHECK(loaded.Init(creationData) == false);
            CHECK(_logSink->GetEntries() ==
                  StringList{
                      "Error guard.xml Line 1, the Consideration element needs both a From and a To element",
                  });
        }

        TEST_CASE_FIXTURE(DistanceConsiderationSpec, "RefusesAnIgnoreHeightThatIsNotABoolean")
        {
            constexpr std::string_view snippet = "<Consideration Type=\"Distance\" IgnoreHeight=\"yes\">\n"
                                                 "    <From Type=\"Position\" Position=\"(0, 0, 0)\"/>\n"
                                                 "    <To Type=\"Position\" Position=\"(0, 0, 100)\"/>\n"
                                                 "    <WeightFunction Type=\"Constant\"/>\n"
                                                 "</Consideration>";
            // Port: parsed holds the root and the factory set the creation data points at.
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;

            DistanceConsideration loaded;

            CHECK(loaded.Init(creationData) == false);
            CHECK(_logSink->GetEntries() ==
                  StringList{
                      "Error guard.xml Line 1, the Consideration element's IgnoreHeight is not true or false, it reads \"yes\"",
                  });
        }
    }
}

#include <doctest.h>

#include <Blackboards/BrainBlackboard.h>
#include <Blackboards/WorldBlackboard.h>
#include <Considerations/BooleanVariableConsideration.h>
#include <Considerations/ConsiderationBase.h>
#include <Considerations/FloatVariableConsideration.h>
#include <Considerations/IntVariableConsideration.h>
#include <Considerations/StringVariableConsideration.h>
#include <Factories/AiCreationData.h>
#include <Factories/FactorySet.h>
#include <Helpers/LoadingSpecHelpers.h>
#include <Helpers/RecordingLogSink.h>
#include <Helpers/RecordingWeightFunction.h>
#include <Helpers/SpecSupport.h>
#include <Strings/AiString.h>

#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace Gaia::Core::Tests::Considerations
{
    using namespace Gaia::Core::Considerations;
    using Gaia::Core::Blackboards::BrainBlackboard;
    using Gaia::Core::Blackboards::WorldBlackboard;
    using Gaia::Core::Factories::AiCreationData;
    using Gaia::Core::Strings::AiString;
    using Gaia::Core::WeightFunctions::WeightValues;
    using Helpers::LoadingSpecHelpers;
    using Helpers::RecordingLogSink;
    using Helpers::RecordingWeightFunction;
    using Helpers::StringList;

    /// <summary>Covers what separates the four variable considerations, the type each reads and the conversion it reaches.</summary>
    /// <remarks>
    ///     The weight function is stubbed, so what is asserted is which conversion was reached and what value got there,
    ///     rather than anything about the conversion itself. The store is a <see cref="BrainBlackboard" /> because any store
    ///     would serve and nothing here depends on which kind it is.
    /// </remarks>
    class VariableConsiderationSpec
    {
    public:
        VariableConsiderationSpec()
        {
            BuildConsiderations();
        }

        void BuildConsiderations()
        {
            _logSink = std::make_unique<RecordingLogSink>();
            _blackboard = std::make_unique<BrainBlackboard>();

            _reportedWeights = WeightValues(3.0f, 0.5f, 2.0f);
            _missingWeights = WeightValues::Vetoed;

            _ownedWeightFunction = std::make_unique<RecordingWeightFunction>();
            _ownedWeightFunction->SetResult(_reportedWeights);
            _weightFunction = _ownedWeightFunction.get();
        }

    protected:
        std::unique_ptr<RecordingLogSink> _logSink;

        std::unique_ptr<BrainBlackboard> _blackboard;

        WeightValues _reportedWeights;
        WeightValues _missingWeights;

        // Port: a consideration owns its weight function, so the fixture holds it until a test moves it into the one
        // consideration that test builds, and keeps a pointer to read it afterwards.
        std::unique_ptr<RecordingWeightFunction> _ownedWeightFunction;
        RecordingWeightFunction* _weightFunction = nullptr;
    };

    TEST_SUITE("VariableConsiderationSpec")
    {
        TEST_CASE_FIXTURE(VariableConsiderationSpec, "ReadsABoolAndHandsItAlong")
        {
            _blackboard->SetBool("IsFriendly", true);

            BooleanVariableConsideration consideration;
            consideration.SetDataStore(_blackboard.get());
            consideration.SetVariableName("IsFriendly");
            consideration.SetWeightFunction(std::move(_ownedWeightFunction));

            consideration.Calculate();

            CHECK(_weightFunction->GetLastBool() == true);
            CHECK(consideration.GetWeights() == _reportedWeights);
        }

        TEST_CASE_FIXTURE(VariableConsiderationSpec, "ReadsAnIntAndHandsItAlong")
        {
            _blackboard->SetInt("Hunger", 7);

            IntVariableConsideration consideration;
            consideration.SetDataStore(_blackboard.get());
            consideration.SetVariableName("Hunger");
            consideration.SetWeightFunction(std::move(_ownedWeightFunction));

            consideration.Calculate();

            CHECK(_weightFunction->GetLastInt() == 7);
            CHECK(consideration.GetWeights() == _reportedWeights);
        }

        TEST_CASE_FIXTURE(VariableConsiderationSpec, "ReadsAFloatAndHandsItAlong")
        {
            _blackboard->SetFloat("Health", 0.25f);

            FloatVariableConsideration consideration;
            consideration.SetDataStore(_blackboard.get());
            consideration.SetVariableName("Health");
            consideration.SetWeightFunction(std::move(_ownedWeightFunction));

            consideration.Calculate();

            CHECK(_weightFunction->GetLastFloat() == 0.25f);
            CHECK(consideration.GetWeights() == _reportedWeights);
        }

        TEST_CASE_FIXTURE(VariableConsiderationSpec, "ReadsAStringAndHandsItAlong")
        {
            _blackboard->SetString("Side", "Enemy");

            StringVariableConsideration consideration;
            consideration.SetDataStore(_blackboard.get());
            consideration.SetVariableName("Side");
            consideration.SetWeightFunction(std::move(_ownedWeightFunction));

            consideration.Calculate();

            CHECK(_weightFunction->GetLastString().GetText() == "Enemy");
            CHECK(consideration.GetWeights() == _reportedWeights);
        }

        TEST_CASE_FIXTURE(VariableConsiderationSpec, "ReportsItsMissingValuesWhenTheStoreHasNothingUnderThatName")
        {
            FloatVariableConsideration consideration;
            consideration.SetDataStore(_blackboard.get());
            consideration.SetVariableName("Health");
            consideration.SetWeightFunction(std::move(_ownedWeightFunction));
            consideration.SetMissingVariableWeights(_missingWeights);

            consideration.Calculate();

            CHECK(consideration.GetWeights() == _missingWeights);

            // There is nothing to convert, so the weight function is never asked.
            CHECK(_weightFunction->GetCalculationCount() == 0);
        }

        TEST_CASE_FIXTURE(VariableConsiderationSpec, "ReportsItsMissingValuesWithNoStoreToReadFrom")
        {
            FloatVariableConsideration consideration;
            consideration.SetVariableName("Health");
            consideration.SetWeightFunction(std::move(_ownedWeightFunction));
            consideration.SetMissingVariableWeights(_missingWeights);

            consideration.Calculate();

            CHECK(consideration.GetWeights() == _missingWeights);
            CHECK(_weightFunction->GetCalculationCount() == 0);
        }

        TEST_CASE_FIXTURE(VariableConsiderationSpec, "ReportsNeutralValuesForAMissingVariableByDefault")
        {
            // A variable that has not been written yet leaves its option alone rather than vetoing it.
            FloatVariableConsideration consideration;
            consideration.SetDataStore(_blackboard.get());
            consideration.SetVariableName("Health");
            consideration.SetWeightFunction(std::move(_ownedWeightFunction));

            consideration.Calculate();

            CHECK(consideration.GetWeights() == WeightValues::Neutral);
        }

        TEST_CASE_FIXTURE(VariableConsiderationSpec, "ReadsTheVariableAgainEveryCycle")
        {
            _blackboard->SetFloat("Health", 1.0f);

            FloatVariableConsideration consideration;
            consideration.SetDataStore(_blackboard.get());
            consideration.SetVariableName("Health");
            consideration.SetWeightFunction(std::move(_ownedWeightFunction));

            consideration.Calculate();

            CHECK(_weightFunction->GetLastFloat() == 1.0f);

            _blackboard->SetFloat("Health", 0.25f);

            consideration.Calculate();

            CHECK(_weightFunction->GetLastFloat() == 0.25f);
        }

        TEST_CASE_FIXTURE(VariableConsiderationSpec, "LoadsItsConfigurationFromANode")
        {
            constexpr std::string_view snippet = "<Consideration Type=\"FloatVariable\" Variable=\"Health\">\n"
                                                 "    <Missing Multiplier=\"0\"/>\n"
                                                 "    <WeightFunction Type=\"Constant\" Addend=\"2\"/>\n"
                                                 "</Consideration>";
            // Port: parsed holds the root and the factory set the creation data points at.
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;
            creationData.SetBrainBlackboard(_blackboard.get());

            AiString healthName = "Health";
            FloatVariableConsideration loaded;

            CHECK(loaded.Init(creationData) == true);
            CHECK_MESSAGE(loaded.GetDataStore() == _blackboard.get(), "the brain store is the default");
            CHECK(loaded.GetVariableName() == healthName);
            CHECK(loaded.GetMissingVariableWeights() == WeightValues::Vetoed);
            // Port: Is.InstanceOf is the type name, since the port has no RTTI, and a null is no instance, as in NUnit.
            CHECK((loaded.GetWeightFunction() != nullptr &&
                   loaded.GetWeightFunction()->GetTypeName() == "ConstantWeightFunction"));
            CHECK(_logSink->GetEntries().empty());
        }

        TEST_CASE_FIXTURE(VariableConsiderationSpec, "ReadsTheWorldStoreWhenAsked")
        {
            constexpr std::string_view snippet = "<Consideration Type=\"BooleanVariable\" Variable=\"IsRaining\" Store=\"World\">\n"
                                                 "    <WeightFunction Type=\"Constant\"/>\n"
                                                 "</Consideration>";
            // Port: parsed holds the root and the factory set the creation data points at.
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;

            WorldBlackboard worldBlackboard;
            creationData.SetBrainBlackboard(_blackboard.get());
            creationData.SetWorldBlackboard(&worldBlackboard);

            BooleanVariableConsideration loaded;

            CHECK(loaded.Init(creationData) == true);
            CHECK(loaded.GetDataStore() == &worldBlackboard);
        }

        TEST_CASE_FIXTURE(VariableConsiderationSpec, "RefusesAStoreItDoesNotKnow")
        {
            constexpr std::string_view snippet = "<Consideration Type=\"BooleanVariable\" Variable=\"IsRaining\" Store=\"Global\"/>";
            // Port: parsed holds the root and the factory set the creation data points at.
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;

            BooleanVariableConsideration loaded;

            CHECK(loaded.Init(creationData) == false);
            CHECK(_logSink->GetEntries() ==
                  StringList{
                      "Error guard.xml Line 1, the Consideration element's Store is not Brain or World, it reads \"Global\"",
                  });
        }

        TEST_CASE_FIXTURE(VariableConsiderationSpec, "RefusesANodeWithNoWeightFunction")
        {
            constexpr std::string_view snippet = "<Consideration Type=\"FloatVariable\" Variable=\"Health\"/>";
            // Port: parsed holds the root and the factory set the creation data points at.
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;

            // The factory refuses the short slot after Init returns true, so the test loads through the factory rather than
            // calling Init.
            std::unique_ptr<ConsiderationBase> loaded;
            bool wasCreated = creationData.GetFactories().GetConsiderations().TryCreate(creationData, loaded);

            CHECK(wasCreated == false);
            CHECK(loaded == nullptr);
            CHECK(_logSink->GetEntries() ==
                  StringList{
                      "Error guard.xml Line 1, the Consideration element has no WeightFunction element",
                  });
        }

        TEST_CASE_FIXTURE(VariableConsiderationSpec, "ReadsTheBrainStoreWhenNamedExplicitly")
        {
            constexpr std::string_view snippet = "<Consideration Type=\"BooleanVariable\" Variable=\"UnderFire\" Store=\"Brain\">\n"
                                                 "    <WeightFunction Type=\"Constant\"/>\n"
                                                 "</Consideration>";
            // Port: parsed holds the root and the factory set the creation data points at.
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;
            creationData.SetBrainBlackboard(_blackboard.get());

            BooleanVariableConsideration loaded;

            CHECK(loaded.Init(creationData) == true);
            CHECK(loaded.GetDataStore() == _blackboard.get());
            CHECK(_logSink->GetEntries().empty());
        }

        TEST_CASE_FIXTURE(VariableConsiderationSpec, "WarnsOnceWhenItsVariableWasNeverWritten")
        {
            BooleanVariableConsideration consideration;
            consideration.SetDataStore(_blackboard.get());
            consideration.SetVariableName("IsUnderFire");
            consideration.SetWeightFunction(std::move(_ownedWeightFunction));
            consideration.SetLogSink(*_logSink);

            consideration.Calculate();
            consideration.Calculate();

            CHECK_MESSAGE((_logSink->GetEntries() ==
                           std::vector<std::string>{
                               "Warning  the IsUnderFire variable has never been written as a bool, returning the default missing variable weight values",
                           }),
                          "the second read stays quiet, one warning per consideration");
        }

        TEST_CASE_FIXTURE(VariableConsiderationSpec, "StaysQuietWhenMissingWasConfiguredExplicitly")
        {
            constexpr std::string_view snippet = "<Consideration Type=\"FloatVariable\" Variable=\"Health\">\n"
                                                 "    <Missing Multiplier=\"0\"/>\n"
                                                 "    <WeightFunction Type=\"Constant\" Addend=\"2\"/>\n"
                                                 "</Consideration>";
            // Port: parsed holds the root and the factory set the creation data points at.
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;
            creationData.SetBrainBlackboard(_blackboard.get());

            FloatVariableConsideration loaded;

            CHECK(loaded.Init(creationData) == true);

            loaded.Calculate();

            CHECK_MESSAGE(_logSink->GetEntries().empty(),
                          "an authored Missing element makes serving those values the designed expectation");
        }

        TEST_CASE_FIXTURE(VariableConsiderationSpec, "RefusesAWeightFunctionThatCannotConvertItsValue")
        {
            // A Boolean function converts a bool and nothing else, so handing it the float this consideration reads
            // would throw on the decision path. Loading refuses the pairing instead.
            constexpr std::string_view snippet = "<Consideration Type=\"FloatVariable\" Variable=\"Health\">\n"
                                                 "    <WeightFunction Type=\"Boolean\"/>\n"
                                                 "</Consideration>";
            // Port: parsed holds the root and the factory set the creation data points at.
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;
            creationData.SetBrainBlackboard(_blackboard.get());

            FloatVariableConsideration loaded;

            CHECK(loaded.Init(creationData) == false);
            CHECK(_logSink->GetEntries() ==
                  StringList{
                      "Error guard.xml Line 2, the WeightFunction element's type Boolean does not convert a float",
                  });
        }

        TEST_CASE_FIXTURE(VariableConsiderationSpec, "NamesTheWeightFunctionElementAsTheDocumentSpellsIt")
        {
            // The element matches its slot in any casing, and the refusal spells it as the document does.
            constexpr std::string_view snippet = "<Consideration Type=\"FloatVariable\" Variable=\"Health\">\n"
                                                 "    <weightfunction Type=\"Boolean\"/>\n"
                                                 "</Consideration>";
            // Port: parsed holds the root and the factory set the creation data points at.
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;
            creationData.SetBrainBlackboard(_blackboard.get());

            FloatVariableConsideration loaded;

            CHECK(loaded.Init(creationData) == false);
            CHECK(_logSink->GetEntries() ==
                  StringList{
                      "Error guard.xml Line 2, the weightfunction element's type Boolean does not convert a float",
                  });
        }

        TEST_CASE_FIXTURE(VariableConsiderationSpec, "RefusesTheWorldStoreWhenNoneWasSupplied")
        {
            // The loader knows at load time that no world blackboard exists, so a configuration that asks for one is
            // refused there rather than silently reading missing values forever.
            constexpr std::string_view snippet = "<Consideration Type=\"BooleanVariable\" Variable=\"IsRaining\" Store=\"World\">\n"
                                                 "    <WeightFunction Type=\"Boolean\"/>\n"
                                                 "</Consideration>";
            // Port: parsed holds the root and the factory set the creation data points at.
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;

            BooleanVariableConsideration loaded;

            CHECK(loaded.Init(creationData) == false);
            CHECK(_logSink->GetEntries() ==
                  StringList{
                      "Error guard.xml Line 1, the Consideration element's Store is World and no world blackboard was supplied",
                  });
        }
    }
}

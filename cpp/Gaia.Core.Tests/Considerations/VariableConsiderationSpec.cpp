#include <doctest.h>

#include <Blackboards/BrainBlackboard.h>
#include <Considerations/BooleanVariableConsideration.h>
#include <Considerations/FloatVariableConsideration.h>
#include <Considerations/IntVariableConsideration.h>
#include <Considerations/StringVariableConsideration.h>
#include <Helpers/RecordingLogSink.h>
#include <Helpers/RecordingWeightFunction.h>
#include <Helpers/SpecSupport.h>

#include <memory>
#include <string>
#include <vector>

namespace Gaia::Core::Tests::Considerations
{
    using namespace Gaia::Core::Considerations;
    using Gaia::Core::Blackboards::BrainBlackboard;
    using Gaia::Core::WeightFunctions::WeightValues;
    using Helpers::RecordingLogSink;
    using Helpers::RecordingWeightFunction;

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

        // Skipped: LoadsItsConfigurationFromANode, which covers only Init, loading from a file.

        // Skipped: ReadsTheWorldStoreWhenAsked, which covers only Init, loading from a file.

        // Skipped: RefusesAStoreItDoesNotKnow, which covers only Init, loading from a file.

        // Skipped: RefusesANodeWithNoWeightFunction, which covers only the factory, loading from a file.

        // Skipped: ReadsTheBrainStoreWhenNamedExplicitly, which covers only Init, loading from a file.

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

        // Skipped: StaysQuietWhenMissingWasConfiguredExplicitly, which covers only Init, loading from a file.

        // Skipped: RefusesAWeightFunctionThatCannotConvertItsValue, which covers only Init, loading from a file.

        // Skipped: NamesTheWeightFunctionElementAsTheDocumentSpellsIt, which covers only Init, loading from a file.

        // Skipped: RefusesTheWorldStoreWhenNoneWasSupplied, which covers only Init, loading from a file.
    }
}

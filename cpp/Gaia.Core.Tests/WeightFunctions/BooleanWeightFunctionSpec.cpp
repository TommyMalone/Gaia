#include <doctest.h>

#include <Helpers/AssertRecorder.h>
#include <Helpers/RecordingLogSink.h>
#include <Helpers/SpecSupport.h>
#include <WeightFunctions/BooleanWeightFunction.h>

#include <memory>

namespace Gaia::Core::Tests::WeightFunctions
{
    using namespace Gaia::Core::WeightFunctions;
    using Helpers::RecordingLogSink;

    /// <summary>Covers <see cref="BooleanWeightFunction" />.</summary>
    class BooleanWeightFunctionSpec
    {
    public:
        BooleanWeightFunctionSpec()
        {
            BuildWeightFunction();
        }

        void BuildWeightFunction()
        {
            _logSink = std::make_unique<RecordingLogSink>();
            _trueWeights = WeightValues(2.0f, 1.0f, WeightValues::NoRank);
            _falseWeights = WeightValues::Vetoed;

            _weightFunction = std::make_unique<BooleanWeightFunction>(_trueWeights, _falseWeights);
        }

    protected:
        std::unique_ptr<RecordingLogSink> _logSink;

        WeightValues _trueWeights;
        WeightValues _falseWeights;

        std::unique_ptr<BooleanWeightFunction> _weightFunction;
    };

    TEST_SUITE("BooleanWeightFunctionSpec")
    {
        TEST_CASE_FIXTURE(BooleanWeightFunctionSpec, "ReportsADifferentSetOfValuesForEachAnswer")
        {
            CHECK(_weightFunction->CalculateBool(true) == _trueWeights);
            CHECK(_weightFunction->CalculateBool(false) == _falseWeights);
        }

        TEST_CASE_FIXTURE(BooleanWeightFunctionSpec, "RefusesAnythingButABool")
        {
            CHECK_ASSERTS(_weightFunction->CalculateFloat(1.0f));
            CHECK_ASSERTS(_weightFunction->CalculateInt(1));
            CHECK_ASSERTS(_weightFunction->CalculateString("true"));
        }

        // Skipped: LoadsEachAnswersValuesFromItsElement, which covers only Init, loading from a file.

        // Skipped: LeavesAnUnmentionedAnswerNeutral, which covers only Init, loading from a file.

        // Skipped: RefusesElementsItDoesNotTake, which covers only the factory, loading from a file.
    }
}

#include <doctest.h>

#include <Helpers/RecordingLogSink.h>
#include <Helpers/SpecSupport.h>
#include <WeightFunctions/StringWeightFunction.h>
#include <WeightFunctions/WeightValues.h>

#include <memory>

namespace Gaia::Core::Tests::WeightFunctions
{
    using namespace Gaia::Core::WeightFunctions;
    using Helpers::RecordingLogSink;

    /// <summary>Covers <see cref="StringWeightFunction" />.</summary>
    class StringWeightFunctionSpec
    {
    public:
        StringWeightFunctionSpec()
        {
            BuildWeightFunction();
        }

        void BuildWeightFunction()
        {
            _logSink = std::make_unique<RecordingLogSink>();
            _enemyWeights = WeightValues(2.0f, 1.0f, WeightValues::NoRank);

            _weightFunction = std::make_unique<StringWeightFunction>(WeightValues::Vetoed);
            _weightFunction->AddEntry("Enemy", _enemyWeights);
        }

    protected:
        std::unique_ptr<RecordingLogSink> _logSink;

        WeightValues _enemyWeights;

        std::unique_ptr<StringWeightFunction> _weightFunction;
    };

    TEST_SUITE("StringWeightFunctionSpec")
    {
        TEST_CASE_FIXTURE(StringWeightFunctionSpec, "ReportsTheValuesOfTheEntryThatMatched")
        {
            CHECK(_weightFunction->CalculateString("Enemy") == _enemyWeights);
        }

        TEST_CASE_FIXTURE(StringWeightFunctionSpec, "ReportsTheDefaultWhenNothingMatched")
        {
            CHECK(_weightFunction->CalculateString("Ally") == WeightValues::Vetoed);
        }

        TEST_CASE_FIXTURE(StringWeightFunctionSpec, "IgnoresCaseWhileMatching")
        {
            CHECK(_weightFunction->CalculateString("enemy") == _enemyWeights);
        }

        TEST_CASE_FIXTURE(StringWeightFunctionSpec, "ReplacesAnEntryConfiguredTwice")
        {
            WeightValues replacementWeights(9.0f, 1.0f, WeightValues::NoRank);

            _weightFunction->AddEntry("Enemy", replacementWeights);

            CHECK(_weightFunction->CalculateString("Enemy") == replacementWeights);
        }

        TEST_CASE_FIXTURE(StringWeightFunctionSpec, "ReportsTheDefaultWhenThereAreNoEntries")
        {
            StringWeightFunction emptyWeightFunction(WeightValues::Vetoed);

            CHECK(emptyWeightFunction.CalculateString("Enemy") == WeightValues::Vetoed);
        }

        // Pending loading: LoadsItsEntriesAndDefault.

        // Pending loading: RefusesAnEntryWithNoText.
    }
}

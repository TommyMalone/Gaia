#include <doctest.h>

#include <Factories/AiCreationData.h>
#include <Helpers/LoadingSpecHelpers.h>
#include <Helpers/RecordingLogSink.h>
#include <Helpers/SpecSupport.h>
#include <WeightFunctions/StringWeightFunction.h>
#include <WeightFunctions/WeightValues.h>

#include <memory>
#include <string_view>

namespace Gaia::Core::Tests::WeightFunctions
{
    using namespace Gaia::Core::WeightFunctions;
    using Gaia::Core::Factories::AiCreationData;
    using Helpers::LoadingSpecHelpers;
    using Helpers::RecordingLogSink;
    using Helpers::StringList;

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

        TEST_CASE_FIXTURE(StringWeightFunctionSpec, "LoadsItsEntriesAndDefault")
        {
            constexpr std::string_view snippet = "<WeightFunction Type=\"String\">\n"
                                                 "    <Entry Text=\"Enemy\" Multiplier=\"0\"/>\n"
                                                 "    <Default Addend=\"1\"/>\n"
                                                 "</WeightFunction>";
            // Port: the creation data lives in the parsed snippet, beside the node and the factory set it points at.
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;

            StringWeightFunction loaded;

            CHECK(loaded.Init(creationData) == true);
            CHECK(loaded.CalculateString("Enemy") == WeightValues::Vetoed);
            CHECK(loaded.CalculateString("Friend") == WeightValues(1.0f, 1.0f, WeightValues::NoRank));
            CHECK(_logSink->GetEntries().empty());
        }

        TEST_CASE_FIXTURE(StringWeightFunctionSpec, "RefusesAnEntryWithNoText")
        {
            constexpr std::string_view snippet = "<WeightFunction Type=\"String\">\n"
                                                 "    <Entry Multiplier=\"0\"/>\n"
                                                 "</WeightFunction>";
            // Port: the creation data lives in the parsed snippet, beside the node and the factory set it points at.
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;

            StringWeightFunction loaded;

            CHECK(loaded.Init(creationData) == false);
            CHECK(_logSink->GetEntries() ==
                  StringList{
                      "Error guard.xml Line 2, the Entry element has no Text attribute",
                  });
        }
    }
}

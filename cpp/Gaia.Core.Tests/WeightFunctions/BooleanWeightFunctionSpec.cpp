#include <doctest.h>

#include <Factories/AiCreationData.h>
#include <Factories/FactorySet.h>
#include <Helpers/AssertRecorder.h>
#include <Helpers/LoadingSpecHelpers.h>
#include <Helpers/RecordingLogSink.h>
#include <Helpers/SpecSupport.h>
#include <WeightFunctions/BooleanWeightFunction.h>
#include <WeightFunctions/WeightFunctionBase.h>

#include <memory>
#include <string_view>

namespace Gaia::Core::Tests::WeightFunctions
{
    using namespace Gaia::Core::WeightFunctions;
    using Gaia::Core::Factories::AiCreationData;
    using Helpers::LoadingSpecHelpers;
    using Helpers::RecordingLogSink;
    using Helpers::StringList;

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

        TEST_CASE_FIXTURE(BooleanWeightFunctionSpec, "LoadsEachAnswersValuesFromItsElement")
        {
            constexpr std::string_view snippet = "<WeightFunction Type=\"Boolean\">\n"
                                                 "    <True Addend=\"2\"/>\n"
                                                 "    <False Multiplier=\"0\"/>\n"
                                                 "</WeightFunction>";
            // Port: the creation data lives in the parsed snippet, beside the node and the factory set it points at.
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;

            BooleanWeightFunction loaded;

            CHECK(loaded.Init(creationData) == true);
            CHECK(loaded.CalculateBool(true) == WeightValues(2.0f, 1.0f, WeightValues::NoRank));
            CHECK(loaded.CalculateBool(false) == WeightValues::Vetoed);
            CHECK(_logSink->GetEntries().empty());
        }

        TEST_CASE_FIXTURE(BooleanWeightFunctionSpec, "LeavesAnUnmentionedAnswerNeutral")
        {
            constexpr std::string_view snippet = "<WeightFunction Type=\"Boolean\">\n"
                                                 "    <False Multiplier=\"0\"/>\n"
                                                 "</WeightFunction>";
            // Port: the creation data lives in the parsed snippet, beside the node and the factory set it points at.
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;

            BooleanWeightFunction loaded;

            CHECK(loaded.Init(creationData) == true);
            CHECK(loaded.CalculateBool(true) == WeightValues::Neutral);
        }

        TEST_CASE_FIXTURE(BooleanWeightFunctionSpec, "RefusesElementsItDoesNotTake")
        {
            constexpr std::string_view snippet = "<WeightFunction Type=\"Boolean\">\n"
                                                 "    <Maybe/>\n"
                                                 "</WeightFunction>";
            // Port: the creation data lives in the parsed snippet, beside the node and the factory set it points at.
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;

            // The factory refuses the child before Init runs, so the test loads through the factory rather than calling
            // Init.
            // Port only: the local the C# declares inside the call as out WeightFunctionBase? loaded.
            std::unique_ptr<WeightFunctionBase> loaded;
            bool wasCreated = creationData.GetFactories().GetWeightFunctions().TryCreate(creationData, loaded);

            CHECK(wasCreated == false);
            CHECK(loaded == nullptr);
            CHECK(_logSink->GetEntries() ==
                  StringList{
                      "Error guard.xml Line 2, the WeightFunction element does not take Maybe elements",
                  });
        }
    }
}

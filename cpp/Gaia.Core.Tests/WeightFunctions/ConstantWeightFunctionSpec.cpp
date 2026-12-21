#include <doctest.h>

#include <Factories/AiCreationData.h>
#include <Factories/FactorySet.h>
#include <Helpers/LoadingSpecHelpers.h>
#include <Helpers/RecordingLogSink.h>
#include <Helpers/SpecSupport.h>
#include <WeightFunctions/ConstantWeightFunction.h>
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

    /// <summary>Covers <see cref="ConstantWeightFunction" />.</summary>
    class ConstantWeightFunctionSpec
    {
    public:
        ConstantWeightFunctionSpec()
        {
            BuildWeightFunction();
        }

        void BuildWeightFunction()
        {
            _logSink = std::make_unique<RecordingLogSink>();
            _configuredWeights = WeightValues(3.0f, 0.5f, 2.0f);

            _weightFunction = std::make_unique<ConstantWeightFunction>();
            _weightFunction->SetWeights(_configuredWeights);
        }

    protected:
        std::unique_ptr<RecordingLogSink> _logSink;

        WeightValues _configuredWeights;

        std::unique_ptr<ConstantWeightFunction> _weightFunction;
    };

    TEST_SUITE("ConstantWeightFunctionSpec")
    {
        TEST_CASE_FIXTURE(ConstantWeightFunctionSpec, "ReportsItsConfiguredValuesWhateverTheInput")
        {
            CHECK(_weightFunction->CalculateInt(4) == _configuredWeights);
            CHECK(_weightFunction->CalculateBool(true) == _configuredWeights);
            CHECK(_weightFunction->CalculateBool(false) == _configuredWeights);
            CHECK(_weightFunction->CalculateFloat(0.0f) == _configuredWeights);
            CHECK(_weightFunction->CalculateFloat(9999.0f) == _configuredWeights);
            CHECK(_weightFunction->CalculateString("anything") == _configuredWeights);
        }

        TEST_CASE_FIXTURE(ConstantWeightFunctionSpec, "LoadsItsValuesFromItsAttributes")
        {
            constexpr std::string_view snippet = "<WeightFunction Type=\"Constant\" Addend=\"3\" Multiplier=\"0.5\" Rank=\"2\"/>";
            // Port: the creation data lives in the parsed snippet, beside the node and the factory set it points at.
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;

            ConstantWeightFunction loaded;

            CHECK(loaded.Init(creationData) == true);
            CHECK(loaded.GetWeights() == WeightValues(3.0f, 0.5f, 2.0f));
            CHECK(_logSink->GetEntries().empty());
        }

        TEST_CASE_FIXTURE(ConstantWeightFunctionSpec, "LoadsNeutralValuesFromABareElement")
        {
            constexpr std::string_view snippet = "<WeightFunction Type=\"Constant\"/>";
            // Port: the creation data lives in the parsed snippet, beside the node and the factory set it points at.
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;

            ConstantWeightFunction loaded;

            CHECK(loaded.Init(creationData) == true);
            CHECK(loaded.GetWeights() == WeightValues::Neutral);
        }

        TEST_CASE_FIXTURE(ConstantWeightFunctionSpec, "ContributesNothingBeforeAnythingSetsIt")
        {
            ConstantWeightFunction built;

            CHECK(built.CalculateFloat(1.0f) == WeightValues::Neutral);
        }

        TEST_CASE_FIXTURE(ConstantWeightFunctionSpec, "ReadsAVetoWrittenAsAnAttribute")
        {
            // Every weight element reads its values through the same method, so this covers the attribute for all
            // ten of them, and the constant is the one with nothing else in the way.
            constexpr std::string_view snippet = "<WeightFunction Type=\"Constant\" Addend=\"5\" Veto=\"true\"/>";
            // Port: the creation data lives in the parsed snippet, beside the node and the factory set it points at.
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;

            ConstantWeightFunction loaded;

            CHECK(loaded.Init(creationData) == true);
            CHECK_MESSAGE(loaded.GetWeights() == WeightValues(5.0f, 0.0f, WeightValues::NoRank),
                          "the veto is the multiplier, and the addend beside it is kept as written");
            CHECK(_logSink->GetEntries().empty());
        }

        TEST_CASE_FIXTURE(ConstantWeightFunctionSpec, "KeepsItsDefaultsForAVetoWrittenFalse")
        {
            constexpr std::string_view snippet = "<WeightFunction Type=\"Constant\" Veto=\"false\"/>";
            // Port: the creation data lives in the parsed snippet, beside the node and the factory set it points at.
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;

            ConstantWeightFunction loaded;

            CHECK(loaded.Init(creationData) == true);
            CHECK(loaded.GetWeights() == WeightValues::Neutral);
            CHECK(_logSink->GetEntries().empty());
        }

        TEST_CASE_FIXTURE(ConstantWeightFunctionSpec, "RefusesAVetoWrittenBesideAMultiplier")
        {
            // Both say what the multiplier is. An author who wrote both has two opinions and the reader picks
            // neither.
            constexpr std::string_view snippet = "<WeightFunction Type=\"Constant\" Veto=\"true\" Multiplier=\"0.5\"/>";
            // Port: the creation data lives in the parsed snippet, beside the node and the factory set it points at.
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;

            ConstantWeightFunction loaded;

            CHECK(loaded.Init(creationData) == false);
            CHECK(_logSink->GetEntries() ==
                  StringList{
                      "Error guard.xml Line 1, the WeightFunction element mixes Veto with Multiplier",
                  });
        }

        TEST_CASE_FIXTURE(ConstantWeightFunctionSpec, "RefusesAVetoOfFalseWrittenBesideAMultiplier")
        {
            // A Veto beside a Multiplier is refused whatever the Veto says. Veto="false" beside a Multiplier of 0 is what a
            // designer writes when removing a veto through the wrong attribute.
            constexpr std::string_view snippet = "<WeightFunction Type=\"Constant\" Veto=\"false\" Multiplier=\"0\"/>";
            // Port: the creation data lives in the parsed snippet, beside the node and the factory set it points at.
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;

            ConstantWeightFunction loaded;

            CHECK(loaded.Init(creationData) == false);
            CHECK(_logSink->GetEntries() ==
                  StringList{
                      "Error guard.xml Line 1, the WeightFunction element mixes Veto with Multiplier",
                  });
        }

        TEST_CASE_FIXTURE(ConstantWeightFunctionSpec, "RefusesANegativeMultiplier")
        {
            // Two multipliers of -1 would cancel to a positive weight, so a negative multiplier is refused where text
            // becomes values.
            constexpr std::string_view snippet = "<WeightFunction Type=\"Constant\" Multiplier=\"-1\"/>";
            // Port: the creation data lives in the parsed snippet, beside the node and the factory set it points at.
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;

            ConstantWeightFunction loaded;

            CHECK(loaded.Init(creationData) == false);
            CHECK(_logSink->GetEntries() ==
                  StringList{
                      "Error guard.xml Line 1, the WeightFunction element's Multiplier is not 0 or above, it reads \"-1\"",
                  });
        }

        TEST_CASE_FIXTURE(ConstantWeightFunctionSpec, "RefusesAMalformedAttribute")
        {
            constexpr std::string_view snippet = "<WeightFunction Type=\"Constant\" Multiplier=\"high\"/>";
            // Port: the creation data lives in the parsed snippet, beside the node and the factory set it points at.
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;

            ConstantWeightFunction loaded;

            CHECK(loaded.Init(creationData) == false);
            CHECK(_logSink->GetEntries() ==
                  StringList{
                      "Error guard.xml Line 1, the WeightFunction element's Multiplier is not a number, it reads \"high\"",
                  });
        }

        TEST_CASE_FIXTURE(ConstantWeightFunctionSpec, "RefusesElementsItDoesNotTake")
        {
            constexpr std::string_view snippet = "<WeightFunction Type=\"Constant\">\n"
                                                 "    <Extra/>\n"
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
                      "Error guard.xml Line 2, the WeightFunction element does not take Extra elements",
                  });
        }
    }
}

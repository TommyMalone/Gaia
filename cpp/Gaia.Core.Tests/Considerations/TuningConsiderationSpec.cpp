#include <doctest.h>

#include <Considerations/ConsiderationBase.h>
#include <Considerations/TuningConsideration.h>
#include <Factories/AiCreationData.h>
#include <Factories/FactorySet.h>
#include <Helpers/LoadingSpecHelpers.h>
#include <Helpers/RecordingLogSink.h>
#include <Helpers/SpecSupport.h>

#include <memory>

namespace Gaia::Core::Tests::Considerations
{
    using namespace Gaia::Core::Considerations;
    using Gaia::Core::Factories::AiCreationData;
    using Gaia::Core::WeightFunctions::WeightValues;
    using Helpers::LoadingSpecHelpers;
    using Helpers::RecordingLogSink;
    using Helpers::StringList;

    /// <summary>Covers <see cref="TuningConsideration" />, the fixed values it reports and how it loads them.</summary>
    class TuningConsiderationSpec
    {
    public:
        TuningConsiderationSpec()
        {
            BuildSink();
        }

        void BuildSink()
        {
            _logSink = std::make_unique<RecordingLogSink>();
        }

    protected:
        std::unique_ptr<RecordingLogSink> _logSink;
    };

    TEST_SUITE("TuningConsiderationSpec")
    {
        TEST_CASE_FIXTURE(TuningConsiderationSpec, "ReportsItsConfiguredValuesWithoutCalculating")
        {
            WeightValues configuredWeights(2.0f, 0.5f, 1.0f);

            TuningConsideration consideration(configuredWeights);

            consideration.Calculate();

            CHECK(consideration.GetWeights() == configuredWeights);
        }

        TEST_CASE_FIXTURE(TuningConsiderationSpec, "LoadsItsValuesFromItsAttributes")
        {
            constexpr std::string_view snippet = "<Consideration Type=\"Tuning\" Addend=\"1\" Multiplier=\"0.5\" Rank=\"2\"/>";
            // Port: parsed holds the root and the factory set the creation data points at.
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;

            TuningConsideration loaded;

            CHECK(loaded.Init(creationData) == true);
            CHECK(loaded.GetWeights() == WeightValues(1.0f, 0.5f, 2.0f));
            CHECK(_logSink->GetEntries().empty());
        }

        TEST_CASE_FIXTURE(TuningConsiderationSpec, "KeepsAnAddendOfOneWhenOnlyAMultiplierIsWritten")
        {
            constexpr std::string_view snippet = "<Consideration Type=\"Tuning\" Multiplier=\"0.5\"/>";
            // Port: parsed holds the root and the factory set the creation data points at.
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;

            TuningConsideration loaded;

            CHECK(loaded.Init(creationData) == true);
            CHECK(loaded.GetWeights() == WeightValues(1.0f, 0.5f, WeightValues::NoRank));
            CHECK(_logSink->GetEntries().empty());
        }

        TEST_CASE_FIXTURE(TuningConsiderationSpec, "RefusesElementsItDoesNotTake")
        {
            constexpr std::string_view snippet = "<Consideration Type=\"Tuning\">\n"
                                                 "    <Extra/>\n"
                                                 "</Consideration>";
            // Port: parsed holds the root and the factory set the creation data points at.
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;

            // The factory refuses the child before Init runs, so the test loads through the factory rather than calling
            // Init.
            std::unique_ptr<ConsiderationBase> loaded;
            bool wasCreated = creationData.GetFactories().GetConsiderations().TryCreate(creationData, loaded);

            CHECK(wasCreated == false);
            CHECK(loaded == nullptr);
            CHECK(_logSink->GetEntries() ==
                  StringList{
                      "Error guard.xml Line 2, the Consideration element does not take Extra elements",
                  });
        }
    }
}

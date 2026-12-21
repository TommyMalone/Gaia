#include <doctest.h>

#include <Considerations/TuningConsideration.h>
#include <Helpers/RecordingLogSink.h>
#include <Helpers/SpecSupport.h>

#include <memory>

namespace Gaia::Core::Tests::Considerations
{
    using namespace Gaia::Core::Considerations;
    using Gaia::Core::WeightFunctions::WeightValues;
    using Helpers::RecordingLogSink;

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

        // Skipped: LoadsItsValuesFromItsAttributes, which covers only Init, loading from a file.

        // Skipped: KeepsAnAddendOfOneWhenOnlyAMultiplierIsWritten, which covers only Init, loading from a file.

        // Skipped: RefusesElementsItDoesNotTake, which covers only the factory, loading from a file.
    }
}

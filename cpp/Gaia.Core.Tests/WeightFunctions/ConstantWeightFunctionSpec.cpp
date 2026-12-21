#include <doctest.h>

#include <Helpers/RecordingLogSink.h>
#include <Helpers/SpecSupport.h>
#include <WeightFunctions/ConstantWeightFunction.h>

#include <memory>

namespace Gaia::Core::Tests::WeightFunctions
{
    using namespace Gaia::Core::WeightFunctions;
    using Helpers::RecordingLogSink;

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

        // Skipped: LoadsItsValuesFromItsAttributes, which covers only Init, loading from a file.

        // Skipped: LoadsNeutralValuesFromABareElement, which covers only Init, loading from a file.

        TEST_CASE_FIXTURE(ConstantWeightFunctionSpec, "ContributesNothingBeforeAnythingSetsIt")
        {
            ConstantWeightFunction built;

            CHECK(built.CalculateFloat(1.0f) == WeightValues::Neutral);
        }

        // Skipped: ReadsAVetoWrittenAsAnAttribute, which covers only Init, loading from a file.

        // Skipped: KeepsItsDefaultsForAVetoWrittenFalse, which covers only Init, loading from a file.

        // Skipped: RefusesAVetoWrittenBesideAMultiplier, which covers only Init, loading from a file.

        // Skipped: RefusesAVetoOfFalseWrittenBesideAMultiplier, which covers only Init, loading from a file.

        // Skipped: RefusesANegativeMultiplier, which covers only Init, loading from a file.

        // Skipped: RefusesAMalformedAttribute, which covers only Init, loading from a file.

        // Skipped: RefusesElementsItDoesNotTake, which covers only the factory, loading from a file.
    }
}

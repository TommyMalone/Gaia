#include <memory>
#include <utility>

#include <doctest.h>

#include <Curves/Curve.h>
#include <Curves/CurveKeyframe.h>
#include <Helpers/AssertRecorder.h>
#include <Helpers/RecordingLogSink.h>
#include <Helpers/SpecSupport.h>
#include <WeightFunctions/CurveWeightFunction.h>
#include <WeightFunctions/WeightValues.h>

namespace Gaia::Core::Tests::WeightFunctions
{
    using namespace Gaia::Core::WeightFunctions;
    using Gaia::Core::Curves::Curve;
    using Gaia::Core::Curves::CurveKeyframe;
    using Helpers::IsWithin;
    using Helpers::RecordingLogSink;

    /// <summary>Covers <see cref="CurveWeightFunction" />.</summary>
    class CurveWeightFunctionSpec
    {
    public:
        CurveWeightFunctionSpec()
        {
            BuildCurves();
        }

        void BuildCurves()
        {
            _logSink = std::make_unique<RecordingLogSink>();
            _risingCurve = BuildStraightLine(0.0f, 4.0f);
            _fallingCurve = BuildStraightLine(1.0f, 0.0f);
        }

    protected:
        std::unique_ptr<RecordingLogSink> _logSink;

        static constexpr float Tolerance = 0.0001f;

        // Port: each curve is held here until a test hands it to the function, which owns it from then on.
        std::unique_ptr<Curve> _risingCurve;
        std::unique_ptr<Curve> _fallingCurve;

        /// <summary>Builds a curve running straight from one value to another across inputs of 0 to 10.</summary>
        static std::unique_ptr<Curve> BuildStraightLine(float valueAtZero, float valueAtTen)
        {
            auto curve = std::make_unique<Curve>();

            CurveKeyframe start(0.0f, valueAtZero);
            CurveKeyframe end(10.0f, valueAtTen);

            curve->AddKeyframe(start);
            curve->AddKeyframe(end);

            curve->SetLinearTangents();

            return curve;
        }
    };

    TEST_SUITE("CurveWeightFunctionSpec")
    {
        TEST_CASE_FIXTURE(CurveWeightFunctionSpec, "ReportsAnAddendFromItsAddendCurveAndLeavesTheMultiplierAlone")
        {
            CurveWeightFunction weightFunction;
            weightFunction.SetAddendCurve(std::move(_risingCurve));

            WeightValues weights = weightFunction.CalculateFloat(5.0f);

            CHECK(IsWithin(weights.GetAddend(), 2.0f, Tolerance));
            CHECK(weights.GetMultiplier() == 1.0f);
        }

        TEST_CASE_FIXTURE(CurveWeightFunctionSpec, "ReportsAMultiplierFromItsMultiplierCurveAndContributesNoAddend")
        {
            CurveWeightFunction weightFunction;
            weightFunction.SetMultiplierCurve(std::move(_fallingCurve));

            WeightValues weights = weightFunction.CalculateFloat(5.0f);

            CHECK(weights.GetAddend() == 0.0f);
            CHECK(IsWithin(weights.GetMultiplier(), 0.5f, Tolerance));
        }

        TEST_CASE_FIXTURE(CurveWeightFunctionSpec, "UsesEachCurveForItsOwnChannel")
        {
            CurveWeightFunction weightFunction;
            weightFunction.SetAddendCurve(std::move(_risingCurve));
            weightFunction.SetMultiplierCurve(std::move(_fallingCurve));

            WeightValues weights = weightFunction.CalculateFloat(5.0f);

            CHECK(IsWithin(weights.GetAddend(), 2.0f, Tolerance));
            CHECK(IsWithin(weights.GetMultiplier(), 0.5f, Tolerance));
        }

        TEST_CASE_FIXTURE(CurveWeightFunctionSpec, "ClampsAMultiplierCurveAtTheVeto")
        {
            std::unique_ptr<Curve> divingCurve = BuildStraightLine(1.0f, -1.0f);

            CurveWeightFunction weightFunction;
            weightFunction.SetMultiplierCurve(std::move(divingCurve));

            CHECK(IsWithin(weightFunction.CalculateFloat(0.0f).GetMultiplier(), 1.0f, Tolerance));
            CHECK_MESSAGE(weightFunction.CalculateFloat(10.0f).GetMultiplier() == 0.0f,
                          "below 0 clamps to the veto rather than flipping the weight");
        }

        TEST_CASE_FIXTURE(CurveWeightFunctionSpec, "ReportsNeutralValuesWithNoCurves")
        {
            CurveWeightFunction weightFunction;

            CHECK(weightFunction.CalculateFloat(5.0f) == WeightValues::Neutral);
        }

        TEST_CASE_FIXTURE(CurveWeightFunctionSpec, "ReportsTheSameRankWhateverTheInput")
        {
            // Rank names a tier rather than a quantity, so it is configured rather than curved.
            CurveWeightFunction weightFunction;
            weightFunction.SetAddendCurve(std::move(_risingCurve));
            weightFunction.SetRank(2.0f);

            CHECK(weightFunction.CalculateFloat(0.0f).GetRank() == 2.0f);
            CHECK(weightFunction.CalculateFloat(5.0f).GetRank() == 2.0f);
            CHECK(weightFunction.CalculateFloat(10.0f).GetRank() == 2.0f);
        }

        TEST_CASE_FIXTURE(CurveWeightFunctionSpec, "ConvertsAnIntAsAFloat")
        {
            CurveWeightFunction weightFunction;
            weightFunction.SetAddendCurve(std::move(_risingCurve));

            CHECK(IsWithin(weightFunction.CalculateInt(5).GetAddend(), 2.0f, Tolerance));
        }

        TEST_CASE_FIXTURE(CurveWeightFunctionSpec, "RefusesInputTypesItHasNoConversionFor")
        {
            CurveWeightFunction weightFunction;
            weightFunction.SetAddendCurve(std::move(_risingCurve));

            CHECK_ASSERTS(weightFunction.CalculateBool(true));
            CHECK_ASSERTS(weightFunction.CalculateString("Enemy"));
        }

        // Pending loading: LoadsItsCurvesAndRank.

        // Pending loading: LoadsEveryAttributeItsDescriptionNames.

        // Pending loading: StraightensACurveMarkedLinear.

        // Pending loading: WarnsAboutAMultiplierCurveAuthoredBelowZero.

        // Pending loading: RefusesACurveThatRepeatsAnInput.

        // Pending loading: RefusesAnAttributeOnAKeyframe.

        // Pending loading: RefusesACurveElementWithNoKeyframes.

        // Pending loading: RefusesEachMalformedPieceOfACurve.
    }
}

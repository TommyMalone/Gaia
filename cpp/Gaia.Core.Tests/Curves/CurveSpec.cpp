#include <cmath>
#include <limits>
#include <memory>

#include <doctest.h>

#include <Curves/Curve.h>
#include <Curves/CurveKeyframe.h>

#include "Helpers/AssertRecorder.h"
#include "Helpers/SpecSupport.h"

namespace Gaia::Core::Tests::Curves
{
    using namespace Gaia::Core::Curves;
    using Gaia::Core::Tests::Helpers::IsWithin;

    /// <summary>
    ///     Covers <see cref="Curve" />, an arbitrary mapping from one float to another defined by keyframes and
    ///     interpolated between them with a cubic Hermite spline.
    /// </summary>
    /// <remarks>Most of what is asserted here is float arithmetic, so comparisons carry a tolerance.</remarks>
    class CurveSpec
    {
    public:
        CurveSpec()
        {
            BuildCurve();
        }

        void BuildCurve()
        {
            _curve = std::make_unique<Curve>();
        }

    protected:
        static constexpr float Tolerance = 0.0001f;

        std::unique_ptr<Curve> _curve;

        /// <summary>Adds two keyframes running from 0 to 10 with tangents that leave the segment straight.</summary>
        void AddStraightLine()
        {
            CurveKeyframe start(0.0f, 0.0f);
            CurveKeyframe end(10.0f, 10.0f);

            _curve->AddKeyframe(start);
            _curve->AddKeyframe(end);

            _curve->SetLinearTangents();
        }
    };

    TEST_SUITE("CurveSpec")
    {
        TEST_CASE_FIXTURE(CurveSpec, "SortsKeyframesByInputWhateverOrderTheyWereAddedIn")
        {
            CurveKeyframe last(10.0f, 10.0f);
            CurveKeyframe first(0.0f, 0.0f);
            CurveKeyframe middle(5.0f, 5.0f);

            _curve->AddKeyframe(last);
            _curve->AddKeyframe(first);
            _curve->AddKeyframe(middle);

            CHECK(_curve->GetKeyframes()[0].GetInput() == 0.0f);
            CHECK(_curve->GetKeyframes()[1].GetInput() == 5.0f);
            CHECK(_curve->GetKeyframes()[2].GetInput() == 10.0f);
        }

        TEST_CASE_FIXTURE(CurveSpec, "RefusesASecondKeyframeAtAnInputItAlreadyHolds")
        {
            // Without the refusal, twin would be inserted ahead of held, so evaluating the curve at 5 would report twin's 8
            // where the configuration wrote held's 3.
            CurveKeyframe held(5.0f, 3.0f);
            CurveKeyframe twin(5.0f, 8.0f);

            _curve->AddKeyframe(held);

            CHECK_ASSERTS(_curve->AddKeyframe(twin));
            CHECK(_curve->GetKeyframes().size() == 1);
        }

        TEST_CASE_FIXTURE(CurveSpec, "ReplacesTheKeyframeAtAnInput")
        {
            CurveKeyframe only(5.0f, 3.0f);
            CurveKeyframe replacement(5.0f, 8.0f, 1.0f, 1.0f);

            _curve->AddKeyframe(only);

            bool replaced = _curve->SetKeyframe(replacement);

            CHECK(replaced == true);
            CHECK(_curve->GetKeyframes().size() == 1);
            CHECK(_curve->GetKeyframes()[0].GetValue() == 8.0f);
            CHECK(_curve->GetKeyframes()[0].GetOutTangent() == 1.0f);
        }

        TEST_CASE_FIXTURE(CurveSpec, "SetsNothingAtAnInputNoKeyframeHolds")
        {
            CurveKeyframe only(5.0f, 3.0f);
            CurveKeyframe outOfBounds(6.0f, 8.0f);

            _curve->AddKeyframe(only);

            CHECK(_curve->SetKeyframe(outOfBounds) == false);
            CHECK(_curve->GetKeyframes().size() == 1);
            CHECK(_curve->GetKeyframes()[0].GetValue() == 3.0f);
        }

        TEST_CASE_FIXTURE(CurveSpec, "RemovesTheKeyframeAtAnInput")
        {
            CurveKeyframe first(0.0f, 0.0f);
            CurveKeyframe peak(5.0f, 10.0f);
            CurveKeyframe last(10.0f, 0.0f);

            _curve->AddKeyframe(first);
            _curve->AddKeyframe(peak);
            _curve->AddKeyframe(last);

            bool removed = _curve->RemoveKeyframe(5.0f);

            CHECK(removed == true);
            CHECK(_curve->GetKeyframes().size() == 2);
            CHECK(_curve->GetKeyframes()[1].GetInput() == 10.0f);
        }

        TEST_CASE_FIXTURE(CurveSpec, "RemovesNothingAtAnInputNoKeyframeHolds")
        {
            CurveKeyframe only(5.0f, 3.0f);
            _curve->AddKeyframe(only);

            CHECK(_curve->RemoveKeyframe(6.0f) == false);
            CHECK(_curve->GetKeyframes().size() == 1);
        }

        TEST_CASE_FIXTURE(CurveSpec, "KeepsItsLastKeyframe")
        {
            // An empty curve reports 0 for every input, which loading refuses, so RemoveKeyframe refuses to empty one from
            // code as well.
            CurveKeyframe only(5.0f, 3.0f);
            _curve->AddKeyframe(only);

            CHECK_ASSERTS(_curve->RemoveKeyframe(5.0f));
            CHECK(_curve->GetKeyframes().size() == 1);
        }

        TEST_CASE_FIXTURE(CurveSpec, "ReportsZeroWithNoKeyframes")
        {
            CHECK(_curve->Evaluate(5.0f) == 0.0f);
        }

        TEST_CASE_FIXTURE(CurveSpec, "ReportsItsOnlyKeyframesValueForAnyInput")
        {
            CurveKeyframe only(5.0f, 3.0f);
            _curve->AddKeyframe(only);

            CHECK(_curve->Evaluate(-100.0f) == 3.0f);
            CHECK(_curve->Evaluate(5.0f) == 3.0f);
            CHECK(_curve->Evaluate(100.0f) == 3.0f);
        }

        TEST_CASE_FIXTURE(CurveSpec, "ClampsRatherThanExtrapolatingPastItsEnds")
        {
            AddStraightLine();

            CHECK(IsWithin(_curve->Evaluate(-50.0f), 0.0f, Tolerance));
            CHECK(IsWithin(_curve->Evaluate(50.0f), 10.0f, Tolerance));
        }

        TEST_CASE_FIXTURE(CurveSpec, "ReportsAKeyframesOwnValueAtItsInput")
        {
            AddStraightLine();

            CHECK(IsWithin(_curve->Evaluate(0.0f), 0.0f, Tolerance));
            CHECK(IsWithin(_curve->Evaluate(10.0f), 10.0f, Tolerance));
        }

        TEST_CASE_FIXTURE(CurveSpec, "RunsStraightBetweenKeyframesWithLinearTangents")
        {
            AddStraightLine();

            // Tangents matching the slope of the segment leave no curvature at all, so the value tracks the input.
            CHECK(IsWithin(_curve->Evaluate(2.5f), 2.5f, Tolerance));
            CHECK(IsWithin(_curve->Evaluate(5.0f), 5.0f, Tolerance));
            CHECK(IsWithin(_curve->Evaluate(7.5f), 7.5f, Tolerance));
        }

        TEST_CASE_FIXTURE(CurveSpec, "FlattensAtTheKeyframesWithZeroTangents")
        {
            CurveKeyframe start(0.0f, 0.0f);
            CurveKeyframe end(10.0f, 10.0f);

            _curve->AddKeyframe(start);
            _curve->AddKeyframe(end);

            // Symmetry still puts the midpoint at 5, so only a sample away from the middle shows the ease in and out.
            CHECK(IsWithin(_curve->Evaluate(5.0f), 5.0f, Tolerance));
            CHECK(_curve->Evaluate(2.5f) < 2.5f);
            CHECK(_curve->Evaluate(7.5f) > 7.5f);
        }

        TEST_CASE_FIXTURE(CurveSpec, "FollowsAPeakThatFallsAwayAtBothEnds")
        {
            // The value peaks in the middle of its range and falls away at both ends. No single power of the input produces
            // that shape.
            CurveKeyframe start(0.0f, 0.0f);
            CurveKeyframe peak(5.0f, 1.0f);
            CurveKeyframe end(10.0f, 0.0f);

            _curve->AddKeyframe(start);
            _curve->AddKeyframe(peak);
            _curve->AddKeyframe(end);

            _curve->SetLinearTangents();

            CHECK(IsWithin(_curve->Evaluate(5.0f), 1.0f, Tolerance));
            CHECK(IsWithin(_curve->Evaluate(2.5f), 0.5f, Tolerance));
            CHECK(IsWithin(_curve->Evaluate(7.5f), 0.5f, Tolerance));
        }

        TEST_CASE_FIXTURE(CurveSpec, "SetsLinearTangentsToTheSlopeOfALineAwayFromTheOrigin")
        {
            // For a line from the origin the slope is its far end's value over its input whether the ends are subtracted
            // or added, so this line starts away from it. From (2, 3) to (6, 11) the slope is 8 over 4, which a sum in
            // place of either difference makes 14 over 4 or 8 over 8. Every loaded Linear curve takes its tangents this
            // way.
            CurveKeyframe start(2.0f, 3.0f);
            CurveKeyframe end(6.0f, 11.0f);
            const float slope = 2.0f;

            _curve->AddKeyframe(start);
            _curve->AddKeyframe(end);

            _curve->SetLinearTangents();

            CHECK(IsWithin(_curve->GetKeyframes()[0].GetOutTangent(), slope, Tolerance));
            CHECK(IsWithin(_curve->GetKeyframes()[1].GetInTangent(), slope, Tolerance));
        }

        TEST_CASE_FIXTURE(CurveSpec, "ThrowsNothingSettingLinearTangentsWithFewerThanTwoKeyframes")
        {
            Curve emptyCurve;

            CurveKeyframe only(5.0f, 3.0f);
            Curve singleKeyframeCurve;
            singleKeyframeCurve.AddKeyframe(only);

            CHECK_NO_ASSERTS(emptyCurve.SetLinearTangents());
            CHECK_NO_ASSERTS(singleKeyframeCurve.SetLinearTangents());
        }

        TEST_CASE_FIXTURE(CurveSpec, "ClampsInfiniteInputsToItsEnds")
        {
            AddStraightLine();

            CHECK(IsWithin(_curve->Evaluate(-std::numeric_limits<float>::infinity()), 0.0f, Tolerance));
            CHECK(IsWithin(_curve->Evaluate(std::numeric_limits<float>::infinity()), 10.0f, Tolerance));
        }

        TEST_CASE_FIXTURE(CurveSpec, "ReportsNotANumberForAnInputThatIsNotANumber")
        {
            AddStraightLine();

            // No comparison against a NaN is ever true, so it falls past both clamps and out of the segment search on the
            // first segment, and the arithmetic reports NaN in turn. A NaN weight fails the option's screening comparison
            // in OptionBase.PassesScreening the same way, so the option's Weight reads 0 and it cannot be selected, which
            // is silent but safe. The alternative would be substituting a number the configuration never specified.
            CHECK(std::isnan(_curve->Evaluate(std::numeric_limits<float>::quiet_NaN())));
        }

        // Port only, from here to the end of the fixture: a test with no C# twin. On a curve of one keyframe a NaN input
        // falls past both clamps, and the segment search reads past the only keyframe, where C#'s list indexer throws.
        // The C++ asserts there and gives the only keyframe's value, rather than read past the end, which the memory
        // checkers would report.
        TEST_CASE_FIXTURE(CurveSpec, "AssertsWhereTheSearchWouldReadPastACurveOfOneKeyframe")
        {
            CurveKeyframe only(5.0f, 3.0f);
            _curve->AddKeyframe(only);

            float value = 0.0f;

            CHECK_ASSERTS(value = _curve->Evaluate(std::numeric_limits<float>::quiet_NaN()));
            CHECK(value == 3.0f);
        }
    }
}

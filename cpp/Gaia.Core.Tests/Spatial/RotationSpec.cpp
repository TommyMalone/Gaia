#include <cmath>
#include <numbers>

#include <doctest.h>

#include <Spatial/Rotation.h>
#include <Spatial/Vector3.h>

#include "Helpers/SpecSupport.h"

namespace Gaia::Core::Tests::Spatial
{
    using namespace Gaia::Core::Spatial;
    using Gaia::Core::Tests::Helpers::IsWithin;

    /// <summary>
    ///     Covers <see cref="Rotation" />, its direction vectors, its Euler report and construction, and its value
    ///     equality.
    /// </summary>
    /// <remarks>
    ///     The rotations under test are built from single-axis half-angle quaternions and combined with a Hamilton
    ///     product written out at the bottom of the fixture, so the Euler report and FromEulerAngles are each checked against
    ///     an independent construction, and one test besides closes the round trip by feeding the report back into the
    ///     construction. Angle and direction asserts are tolerant because the trigonometry does not come out exact in floats.
    /// </remarks>
    class RotationSpec
    {
    public:
        RotationSpec()
        {
            BuildWorldAxes();
        }

        void BuildWorldAxes()
        {
            _worldRight = Vector3(1.0f, 0.0f, 0.0f);
            _worldUp = Vector3(0.0f, 1.0f, 0.0f);
            _worldForward = Vector3(0.0f, 0.0f, 1.0f);
        }

    protected:
        static constexpr float Tolerance = 0.001f;

        Vector3 _worldRight;
        Vector3 _worldUp;
        Vector3 _worldForward;

        static Rotation YawOf(float degrees)
        {
            // A quaternion stores half its rotation angle, here around the Y axis.
            float halfAngle = degrees * std::numbers::pi_v<float> / 360.0f;

            return Rotation(0.0f, std::sin(halfAngle), 0.0f, std::cos(halfAngle));
        }

        static Rotation PitchOf(float degrees)
        {
            float halfAngle = degrees * std::numbers::pi_v<float> / 360.0f;

            return Rotation(std::sin(halfAngle), 0.0f, 0.0f, std::cos(halfAngle));
        }

        static Rotation RollOf(float degrees)
        {
            float halfAngle = degrees * std::numbers::pi_v<float> / 360.0f;

            return Rotation(0.0f, 0.0f, std::sin(halfAngle), std::cos(halfAngle));
        }

        /// <summary>
        ///     Composes two rotations with the Hamilton product, under which yaw times pitch times roll builds the turns in
        ///     the order the Euler report describes.
        /// </summary>
        static Rotation Multiply(Rotation left, Rotation right)
        {
            return Rotation(
                left.GetW() * right.GetX() + left.GetX() * right.GetW() + left.GetY() * right.GetZ() - left.GetZ() * right.GetY(),
                left.GetW() * right.GetY() - left.GetX() * right.GetZ() + left.GetY() * right.GetW() + left.GetZ() * right.GetX(),
                left.GetW() * right.GetZ() + left.GetX() * right.GetY() - left.GetY() * right.GetX() + left.GetZ() * right.GetW(),
                left.GetW() * right.GetW() - left.GetX() * right.GetX() - left.GetY() * right.GetY() - left.GetZ() * right.GetZ());
        }

        static void AssertNearly(Vector3 actual, Vector3 expected)
        {
            CHECK(IsWithin(actual.GetX(), expected.GetX(), Tolerance));
            CHECK(IsWithin(actual.GetY(), expected.GetY(), Tolerance));
            CHECK(IsWithin(actual.GetZ(), expected.GetZ(), Tolerance));
        }

        static void AssertNearly(Rotation actual, Rotation expected)
        {
            CHECK(IsWithin(actual.GetX(), expected.GetX(), Tolerance));
            CHECK(IsWithin(actual.GetY(), expected.GetY(), Tolerance));
            CHECK(IsWithin(actual.GetZ(), expected.GetZ(), Tolerance));
            CHECK(IsWithin(actual.GetW(), expected.GetW(), Tolerance));
        }
    };

    TEST_SUITE("RotationSpec")
    {
        TEST_CASE_FIXTURE(RotationSpec, "PointsAlongTheWorldAxesWithNoRotation")
        {
            CHECK(Rotation::Identity.GetForward() == _worldForward);
            CHECK(Rotation::Identity.GetRight() == _worldRight);
            CHECK(Rotation::Identity.GetUp() == _worldUp);
        }

        TEST_CASE_FIXTURE(RotationSpec, "TurnsItsDirectionsWithAQuarterTurnToTheRight")
        {
            // A yaw of 90 degrees turns Forward onto the world's right and Right onto the world's back.
            Vector3 worldBack(0.0f, 0.0f, -1.0f);
            Rotation quarterTurnRight = YawOf(90.0f);

            AssertNearly(quarterTurnRight.GetForward(), _worldRight);
            AssertNearly(quarterTurnRight.GetRight(), worldBack);
            AssertNearly(quarterTurnRight.GetUp(), _worldUp);
        }

        TEST_CASE_FIXTURE(RotationSpec, "TiltsItsDirectionsWithAQuarterTurnDown")
        {
            // A positive pitch tilts the view toward the ground, so a quarter turn leaves forward straight down and up
            // pointing where forward used to.
            Vector3 worldDown(0.0f, -1.0f, 0.0f);
            Rotation quarterTurnDown = PitchOf(90.0f);

            AssertNearly(quarterTurnDown.GetForward(), worldDown);
            AssertNearly(quarterTurnDown.GetUp(), _worldForward);
            AssertNearly(quarterTurnDown.GetRight(), _worldRight);
        }

        TEST_CASE_FIXTURE(RotationSpec, "ReportsEachSingleAxisTurnInItsOwnSlot")
        {
            Vector3 pitchAlone(40.0f, 0.0f, 0.0f);
            Vector3 yawAlone(0.0f, 30.0f, 0.0f);
            Vector3 rollAlone(0.0f, 0.0f, 25.0f);

            AssertNearly(PitchOf(40.0f).ToEulerAngles(), pitchAlone);
            AssertNearly(YawOf(30.0f).ToEulerAngles(), yawAlone);
            AssertNearly(RollOf(25.0f).ToEulerAngles(), rollAlone);
        }

        TEST_CASE_FIXTURE(RotationSpec, "RecoversTheAnglesACombinedTurnWasBuiltFrom")
        {
            // Yaw, then pitch, then roll, which is the order the report promises to describe.
            Rotation combined = Multiply(Multiply(YawOf(30.0f), PitchOf(40.0f)), RollOf(25.0f));
            Vector3 anglesBuiltFrom(40.0f, 30.0f, 25.0f);

            AssertNearly(combined.ToEulerAngles(), anglesBuiltFrom);
        }

        TEST_CASE_FIXTURE(RotationSpec, "ReportsTheWholeTurnAsYawNearStraightUpAndDown")
        {
            // With forward on the vertical axis there is no single split between yaw and roll, and the report resolves
            // the ambiguity by calling all of it yaw.
            Rotation straightDown = Multiply(YawOf(30.0f), PitchOf(90.0f));
            Rotation straightUp = Multiply(YawOf(30.0f), PitchOf(-90.0f));
            Vector3 downWithYawOnly(90.0f, 30.0f, 0.0f);
            Vector3 upWithYawOnly(-90.0f, 30.0f, 0.0f);

            AssertNearly(straightDown.ToEulerAngles(), downWithYawOnly);
            AssertNearly(straightUp.ToEulerAngles(), upWithYawOnly);
        }

        TEST_CASE_FIXTURE(RotationSpec, "CombinesRollIntoYawWhenPointingStraightDown")
        {
            // Pitched a quarter turn down, the roll axis lies along the world vertical, where rolling turns against the
            // yaw. A yaw of 30 and a roll of 20 amount to one turn of 10, reported entirely as yaw.
            Rotation rolledStraightDown = Multiply(Multiply(YawOf(30.0f), PitchOf(90.0f)), RollOf(20.0f));
            Vector3 oneFoldedTurn(90.0f, 10.0f, 0.0f);

            AssertNearly(rolledStraightDown.ToEulerAngles(), oneFoldedTurn);
        }

        TEST_CASE_FIXTURE(RotationSpec, "BuildsTheTurnTheHamiltonProductOfYawPitchAndRollComposes")
        {
            // Yaw, then pitch, then roll, the order the report describes and the constructor promises to apply.
            Rotation composed = Multiply(Multiply(YawOf(30.0f), PitchOf(40.0f)), RollOf(25.0f));

            AssertNearly(Rotation::FromEulerAngles(40.0f, 30.0f, 25.0f), composed);
        }

        TEST_CASE_FIXTURE(RotationSpec, "TurnsByTheRightOperandAboutTheAxesTheLeftOneSets")
        {
            // A yaw and a pitch share no axis, so their order shows. Yawed a quarter right, forward points along the
            // world's right. Pitched a quarter about the yawed right axis, it points at the ground. The other order ends
            // facing along the world's right.
            Rotation yawTimesPitch = YawOf(90.0f) * PitchOf(90.0f);
            Rotation pitchTimesYaw = PitchOf(90.0f) * YawOf(90.0f);
            Vector3 worldDown(0.0f, -1.0f, 0.0f);

            AssertNearly(yawTimesPitch.GetForward(), worldDown);
            AssertNearly(pitchTimesYaw.GetForward(), _worldRight);
        }

        TEST_CASE_FIXTURE(RotationSpec, "BuildsTheEulerFormAsAProduct")
        {
            // The yaw times the pitch, the order FromEulerAngles multiplies its turns in, worked by hand from the two
            // single-axis quaternions.
            Rotation workedByHand(0.5f, 0.5f, -0.5f, 0.5f);
            Rotation yawTimesPitch = YawOf(90.0f) * PitchOf(90.0f);

            AssertNearly(Rotation::FromEulerAngles(90.0f, 90.0f, 0.0f), workedByHand);
            AssertNearly(yawTimesPitch, workedByHand);
        }

        TEST_CASE_FIXTURE(RotationSpec, "MultipliesTwoTurnsOffTheAxes")
        {
            // No component of either turn is zero, so every term of the product counts. A yaw and a pitch each have two
            // zero components, and most terms of their product multiply a zero. Swapping the sign of such a term changes
            // nothing, and neither does dividing the zero by the other factor in place of multiplying the two. Both turns
            // have length 1, and the product was worked by hand.
            Rotation firstTurn(0.1f, 0.5f, 0.7f, 0.5f);
            Rotation secondTurn(0.5f, 0.7f, 0.1f, 0.5f);
            Rotation workedByHand(-0.14f, 0.94f, 0.22f, -0.22f);

            AssertNearly(firstTurn * secondTurn, workedByHand);
        }

        TEST_CASE_FIXTURE(RotationSpec, "BuildsNoRotationFromNoAngles")
        {
            CHECK(Rotation::FromEulerAngles(0.0f, 0.0f, 0.0f) == Rotation::Identity);
        }

        TEST_CASE_FIXTURE(RotationSpec, "RebuildsARotationFromItsOwnReport")
        {
            Rotation original = Multiply(Multiply(YawOf(-100.0f), PitchOf(-20.0f)), RollOf(60.0f));
            Vector3 reported = original.ToEulerAngles();

            Rotation rebuilt = Rotation::FromEulerAngles(reported.GetX(), reported.GetY(), reported.GetZ());

            AssertNearly(rebuilt.GetForward(), original.GetForward());
            AssertNearly(rebuilt.GetRight(), original.GetRight());
            AssertNearly(rebuilt.GetUp(), original.GetUp());
        }

        TEST_CASE_FIXTURE(RotationSpec, "EqualsAnotherRotationWithTheSameComponents")
        {
            Rotation facing(0.0f, 0.6f, 0.0f, 0.8f);
            Rotation sameFacing(0.0f, 0.6f, 0.0f, 0.8f);

            CHECK((facing == sameFacing) == true);
            CHECK((facing != sameFacing) == false);

            Rotation oppositeFacing(facing.GetX(), -facing.GetY(), facing.GetZ(), facing.GetW());

            CHECK((facing == oppositeFacing) == false);
            CHECK((facing != oppositeFacing) == true);
            CHECK(facing.GetY() == 0.6f);
            CHECK(oppositeFacing.GetY() == -0.6f);
        }

        // Skipped: EqualsTheSameRotationArrivingBoxed, which covers only Equals(object), and C++ has no common object type
        // to box a value into.

        TEST_CASE_FIXTURE(RotationSpec, "HashesEqualRotationsAlike")
        {
            // Equal rotations hash alike, the one promise a hash makes. No test asks two different rotations to hash
            // differently, since a hash that ignored a component would keep the promise and only collide more often.
            // In C#, HashCode.Combine takes a new seed each process, so two different rotations can share a hash in one
            // run and not the next. The C++ combination has no seed, but the promise is still only that equal rotations
            // hash alike.
            Rotation facing(0.0f, 0.6f, 0.0f, 0.8f);
            Rotation sameFacing(0.0f, 0.6f, 0.0f, 0.8f);

            CHECK(facing.GetHashCode() == sameFacing.GetHashCode());
        }

        TEST_CASE_FIXTURE(RotationSpec, "PrintsItsFourComponents")
        {
            CHECK(Rotation::Identity.ToString() == "(0, 0, 0, 1)");
        }
    }
}

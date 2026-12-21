#include <doctest.h>

#include <Spatial/Rotation.h>
#include <Spatial/Transform.h>
#include <Spatial/Vector3.h>

#include "Helpers/SpecSupport.h"

namespace Gaia::Core::Tests::Spatial
{
    using namespace Gaia::Core::Spatial;
    using Gaia::Core::Tests::Helpers::IsWithin;

    /// <summary>
    ///     Covers <see cref="Transform" />, carrying points in and out of its local coordinates, placing one transform
    ///     inside another, moving one to another origin, and its value equality.
    /// </summary>
    /// <remarks>
    ///     Each turn is built with <see cref="Rotation.FromEulerAngles" />, and what each conversion is expected to give
    ///     was worked by hand from the turned directions, so none of it comes from the conversions under test. Positions are
    ///     compared within a tolerance because the directions come out of trigonometry in floats.
    /// </remarks>
    class TransformSpec
    {
    protected:
        static constexpr float Tolerance = 0.001f;

        static void AssertNearly(Vector3 actual, Vector3 expected)
        {
            CHECK(IsWithin(actual.GetX(), expected.GetX(), Tolerance));
            CHECK(IsWithin(actual.GetY(), expected.GetY(), Tolerance));
            CHECK(IsWithin(actual.GetZ(), expected.GetZ(), Tolerance));
        }
    };

    TEST_SUITE("TransformSpec")
    {
        TEST_CASE_FIXTURE(TransformSpec, "PutsALocalPointAlongItsDirections")
        {
            // A quarter turn, since with no turn or a half turn a conversion that turns the wrong way gives the same
            // answer. Turned a quarter right, Forward lies along the world's X and Right along the world's -Z.
            Vector3 origin(10.0f, 0.0f, 0.0f);
            Rotation quarterTurnRight = Rotation::FromEulerAngles(0.0f, 90.0f, 0.0f);
            Transform turned(origin, quarterTurnRight);

            Vector3 oneAhead(0.0f, 0.0f, 1.0f);
            Vector3 oneAheadInTheWorld(11.0f, 0.0f, 0.0f);
            Vector3 oneAlongTheWorldsZ(10.0f, 0.0f, 1.0f);
            Vector3 oneToTheLeft(-1.0f, 0.0f, 0.0f);

            AssertNearly(turned.ToWorld(oneAhead), oneAheadInTheWorld);
            AssertNearly(turned.ToLocal(oneAlongTheWorldsZ), oneToTheLeft);
        }

        TEST_CASE_FIXTURE(TransformSpec, "BringsAPositionInAndBackOut")
        {
            // A turn about all three axes leaves no direction along a world axis, so a direction or a component swapped in
            // either conversion moves the position.
            Vector3 origin(3.0f, -2.0f, 5.0f);
            Rotation turnedAboutEveryAxis = Rotation::FromEulerAngles(40.0f, 30.0f, 25.0f);
            Transform turned(origin, turnedAboutEveryAxis);
            Vector3 position(7.0f, -3.0f, 12.0f);

            Vector3 local = turned.ToLocal(position);

            AssertNearly(turned.ToWorld(local), position);
        }

        TEST_CASE_FIXTURE(TransformSpec, "PlacesALocalFrameInsideItsParent")
        {
            // The parent turns a quarter right and the local transform pitches a quarter down inside it. The two
            // turns share no axis, so their order shows. Turned by the parent first and then pitched about the
            // parent's axes, the placed transform faces down, and the other order ends facing along the world's
            // X.
            Vector3 parentOrigin(100.0f, 0.0f, 0.0f);
            Rotation quarterTurnRight = Rotation::FromEulerAngles(0.0f, 90.0f, 0.0f);
            Transform parent(parentOrigin, quarterTurnRight);

            Vector3 localOrigin(2.0f, 0.0f, 5.0f);
            Rotation quarterTurnDown = Rotation::FromEulerAngles(90.0f, 0.0f, 0.0f);
            Transform local(localOrigin, quarterTurnDown);

            Transform placed = parent.ToWorld(local);

            // Two along the parent's Right is two along the world's -Z, and five along its Forward is five along the
            // world's X.
            Vector3 placedOrigin(105.0f, 0.0f, -2.0f);
            Vector3 worldDown(0.0f, -1.0f, 0.0f);

            AssertNearly(placed.GetOrigin(), placedOrigin);
            AssertNearly(placed.GetForward(), worldDown);
        }

        TEST_CASE_FIXTURE(TransformSpec, "ScalesBeforeItTurns")
        {
            // Stretched to twice its length along its own Right, which the quarter turn lays along the world's -Z. A local
            // step along X therefore lands two along -Z rather than being stretched along the world's X.
            Rotation quarterTurnRight = Rotation::FromEulerAngles(0.0f, 90.0f, 0.0f);
            Vector3 twiceAlongRight(2.0f, 1.0f, 1.0f);
            Transform stretched(Vector3::Zero, quarterTurnRight, twiceAlongRight);
            Vector3 oneAlongX(1.0f, 0.0f, 0.0f);

            Vector3 placed = stretched.ToWorld(oneAlongX);

            Vector3 twoAlongTheWorldsBack(0.0f, 0.0f, -2.0f);

            AssertNearly(placed, twoAlongTheWorldsBack);
            AssertNearly(stretched.ToLocal(placed), oneAlongX);
        }

        TEST_CASE_FIXTURE(TransformSpec, "UndoesItsStretchWhenBringingAPositionIn")
        {
            // No scale is 1, so multiplying a distance by its scale gives another answer than dividing it. No two scales
            // match, so dividing by the wrong axis's scale does too. With no turn each local axis lies along the world's.
            Vector3 differentStretchAlongEachAxis(2.0f, 4.0f, 8.0f);
            Transform stretched(Vector3::Zero, Rotation::Identity, differentStretchAlongEachAxis);
            Vector3 position(2.0f, 4.0f, 8.0f);

            Vector3 oneAlongEachAxis(1.0f, 1.0f, 1.0f);

            AssertNearly(stretched.ToLocal(position), oneAlongEachAxis);
        }

        TEST_CASE_FIXTURE(TransformSpec, "ComposesScalesAxisByAxis")
        {
            // Neither transform is turned, which is a case the axis-by-axis product composes exactly. The parent stretches
            // only Y, so the local origin moves along Y alone.
            Vector3 parentScale(1.0f, 2.0f, 1.0f);
            Transform parent(Vector3::Zero, Rotation::Identity, parentScale);

            Vector3 localOrigin(1.0f, 4.0f, 2.0f);
            Vector3 localScale(2.0f, 3.0f, 1.0f);
            Transform local(localOrigin, Rotation::Identity, localScale);

            Transform placed = parent.ToWorld(local);

            Vector3 multipliedScale(2.0f, 6.0f, 1.0f);
            Vector3 originStretchedAlongY(1.0f, 8.0f, 2.0f);

            AssertNearly(placed.GetScale(), multipliedScale);
            AssertNearly(placed.GetOrigin(), originStretchedAlongY);
        }

        TEST_CASE_FIXTURE(TransformSpec, "MultipliesTheScalesOfAllThreeAxes")
        {
            // Neither transform has a scale of 1 on any axis, so dividing the two scales on an axis gives another answer
            // than multiplying them. Neither transform is turned, a case the axis-by-axis product composes exactly.
            Vector3 parentScale(2.0f, 3.0f, 4.0f);
            Transform parent(Vector3::Zero, Rotation::Identity, parentScale);

            Vector3 localScale(5.0f, 6.0f, 7.0f);
            Transform local(Vector3::Zero, Rotation::Identity, localScale);

            Transform placed = parent.ToWorld(local);

            Vector3 multipliedScale(10.0f, 18.0f, 28.0f);

            AssertNearly(placed.GetScale(), multipliedScale);
        }

        TEST_CASE_FIXTURE(TransformSpec, "MirrorsTheLocalTurnUnderAFlippedScale")
        {
            // Port: the three [TestCase] rows, each run in turn as scaleX, scaleY and scaleZ.
            struct Row
            {
                float scaleX;
                float scaleY;
                float scaleZ;
            };
            const Row rows[] = {{-1.0f, 1.0f, 1.0f}, {1.0f, -1.0f, 1.0f}, {1.0f, 1.0f, -1.0f}};

            for (const Row& row : rows)
            {
                float scaleX = row.scaleX;
                float scaleY = row.scaleY;
                float scaleZ = row.scaleZ;
                CAPTURE(scaleX);
                CAPTURE(scaleY);
                CAPTURE(scaleZ);

                // A local point carried out through the placed transform must land where the parent carries the local
                // transform's answer, the product of the two conversions, which the rows above pin one at a time. The parent is
                // flipped along one axis in each case and turned, the local transform is turned about all three axes, and the
                // point lies off every local axis. So a sign taken from the wrong axis, or dropped, moves the point by more
                // than 2 in at least one case, and the local turn kept unmirrored moves it by more than 2 in every case.
                Vector3 parentOrigin(10.0f, 2.0f, 0.0f);
                Vector3 flippedScale(scaleX, scaleY, scaleZ);
                Transform parent(parentOrigin, Rotation::FromEulerAngles(0.0f, 30.0f, 0.0f), flippedScale);

                Vector3 localOrigin(1.0f, 2.0f, 3.0f);
                Transform local(localOrigin, Rotation::FromEulerAngles(20.0f, 35.0f, 10.0f));

                Vector3 point(1.0f, 2.0f, 4.0f);

                Transform placed = parent.ToWorld(local);

                AssertNearly(placed.ToWorld(point), parent.ToWorld(local.ToWorld(point)));
            }
        }

        TEST_CASE_FIXTURE(TransformSpec, "EqualsAnotherTransformWithTheSameParts")
        {
            Vector3 origin(3.0f, -2.0f, 5.0f);
            Rotation quarterTurnRight = Rotation::FromEulerAngles(0.0f, 90.0f, 0.0f);
            Vector3 twiceAlongUp(1.0f, 2.0f, 1.0f);
            Transform stretched(origin, quarterTurnRight, twiceAlongUp);
            Transform sameStretched(origin, quarterTurnRight, twiceAlongUp);

            CHECK((stretched == sameStretched) == true);
            CHECK((stretched != sameStretched) == false);

            // The same origin and turn with no stretch, so only Scale tells this transform from the stretched one.
            Vector3 noStretch(1.0f, 1.0f, 1.0f);
            Transform unstretched(origin, quarterTurnRight, noStretch);

            CHECK((stretched == unstretched) == false);
            CHECK((stretched != unstretched) == true);
            CHECK(stretched.GetScale() == twiceAlongUp);
            CHECK(unstretched.GetScale() == noStretch);
        }

        TEST_CASE_FIXTURE(TransformSpec, "EqualsOnlyATransformWithTheSameOriginTurnAndScale")
        {
            // The moved transform differs from the stretched one in its origin alone, and the unturned one in its turn
            // alone. A comparison that took a match in either part as enough would call one of them equal.
            // EqualsAnotherTransformWithTheSameParts tells two transforms apart by Scale alone.
            Vector3 origin(3.0f, -2.0f, 5.0f);
            Rotation quarterTurnRight = Rotation::FromEulerAngles(0.0f, 90.0f, 0.0f);
            Vector3 twiceAlongUp(1.0f, 2.0f, 1.0f);
            Transform stretched(origin, quarterTurnRight, twiceAlongUp);

            Vector3 oneFurtherAlongX(4.0f, -2.0f, 5.0f);
            Transform moved(oneFurtherAlongX, quarterTurnRight, twiceAlongUp);
            Transform unturned(origin, Rotation::Identity, twiceAlongUp);

            CHECK((stretched == moved) == false);
            CHECK((stretched != moved) == true);
            CHECK((stretched == unturned) == false);
            CHECK((stretched != unturned) == true);
        }

        // Skipped: EqualsTheSameTransformArrivingBoxed, which covers only Equals(object), and C++ has no common object
        // type to box a value into.

        TEST_CASE_FIXTURE(TransformSpec, "HashesEqualTransformsAlike")
        {
            // Equal transforms hash alike, the one promise a hash makes. No test asks two different transforms to hash
            // differently, since a hash that ignored a part would keep the promise and only collide more often.
            // In C#, HashCode.Combine takes a new seed each process, so two different transforms can share a hash in one
            // run and not the next. The C++ combination has no seed, but the promise is still only that equal transforms
            // hash alike.
            Vector3 origin(3.0f, -2.0f, 5.0f);
            Rotation quarterTurnRight = Rotation::FromEulerAngles(0.0f, 90.0f, 0.0f);
            Vector3 twiceAlongUp(1.0f, 2.0f, 1.0f);
            Transform stretched(origin, quarterTurnRight, twiceAlongUp);
            Transform sameStretched(origin, quarterTurnRight, twiceAlongUp);

            CHECK(stretched.GetHashCode() == sameStretched.GetHashCode());
        }

        TEST_CASE_FIXTURE(TransformSpec, "ChangesOnlyItsOriginWhenMoved")
        {
            // Turned and stretched, so a move that dropped the turn or the stretch would change Right or Scale.
            Rotation quarterTurnRight = Rotation::FromEulerAngles(0.0f, 90.0f, 0.0f);
            Vector3 twiceAlongUp(1.0f, 2.0f, 1.0f);
            Transform stretched(Vector3::Zero, quarterTurnRight, twiceAlongUp);
            Vector3 elsewhere(3.0f, -2.0f, 5.0f);

            Transform moved = stretched.WithOrigin(elsewhere);

            CHECK(moved.GetOrigin() == elsewhere);
            CHECK(moved.GetScale() == twiceAlongUp);
            CHECK(moved.GetRight() == stretched.GetRight());
        }

        TEST_CASE_FIXTURE(TransformSpec, "PrintsItsThreeParts")
        {
            CHECK(Transform::Identity().ToString() == "(0, 0, 0) turned (0, 0, 0, 1) scaled (1, 1, 1)");
        }
    }
}

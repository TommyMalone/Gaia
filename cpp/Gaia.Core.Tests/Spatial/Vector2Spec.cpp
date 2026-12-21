#include <doctest.h>

#include <Spatial/Vector2.h>
#include <Spatial/Vector3.h>

namespace Gaia::Core::Tests::Spatial
{
    using namespace Gaia::Core::Spatial;

    /// <summary>
    ///     Covers <see cref="Vector2" /> as a value, its <see cref="Vector2.GetPerpendicular" />, and the
    ///     <see cref="Vector2.Cross" /> that reports a signed area where <see cref="Vector3" />'s reports a vector.
    /// </summary>
    /// <remarks>
    ///     The equality asserts are exact because every value here is chosen to add, scale and divide without rounding,
    ///     and each length measured is a 3-4-5, whose root is exact as well. The reading of a Vector2 attribute is covered
    ///     where the other kinds are, in SpecificationNodeSpec.
    /// </remarks>
    TEST_SUITE("Vector2Spec")
    {
        TEST_CASE("AddsSubtractsScalesAndDivides")
        {
            Vector2 left(3.0f, 4.0f);
            Vector2 right(1.0f, 2.0f);

            CHECK(left + right == Vector2(4.0f, 6.0f));
            CHECK(left - right == Vector2(2.0f, 2.0f));
            CHECK(left * 2.0f == Vector2(6.0f, 8.0f));
            CHECK(left / 2.0f == Vector2(1.5f, 2.0f));
        }

        TEST_CASE("ReportsItsLengthAndTheDistanceToAnother")
        {
            Vector2 threeFourFive(3.0f, 4.0f);

            CHECK(threeFourFive.GetMagnitude() == 5.0f);
            CHECK(threeFourFive.GetSquaredMagnitude() == 25.0f);
            CHECK(Vector2::Distance(Vector2::Zero, threeFourFive) == 5.0f);
            CHECK(Vector2::SquaredDistance(Vector2::Zero, threeFourFive) == 25.0f);
        }

        TEST_CASE("MeasuresTheDistanceBetweenTwoPositionsAwayFromTheOrigin")
        {
            // From the origin, the distance is the other position's length whether the two are subtracted or added, so
            // both positions stand away from it. From (1, 2) to (4, 6) is 3 along X and 4 along Y, where adding them
            // would give (5, 8).
            Vector2 from(1.0f, 2.0f);
            Vector2 to(4.0f, 6.0f);

            CHECK(Vector2::Distance(from, to) == 5.0f);
            CHECK(Vector2::SquaredDistance(from, to) == 25.0f);
        }

        TEST_CASE("HoldsTheEqualityContract")
        {
            Vector2 value(1.5f, -2.0f);
            Vector2 same(1.5f, -2.0f);
            Vector2 other(1.5f, 2.0f);

            CHECK(value.Equals(same) == true);
            CHECK((value == same) == true);
            CHECK((value != other) == true);
            // Not in C++: the Equals(object) assert, "equality survives boxing", since C++ has no common object type
            // to box a value into.
            CHECK(value.GetHashCode() == same.GetHashCode());
        }

        TEST_CASE("ReportsTheSignedAreaTwoVectorsSpan")
        {
            Vector2 alongX(2.0f, 0.0f);
            Vector2 alongY(0.0f, 3.0f);

            CHECK_MESSAGE(Vector2::Cross(alongX, alongY) == 6.0f, "counterclockwise reads positive");
            CHECK_MESSAGE(Vector2::Cross(alongY, alongX) == -6.0f, "and the other way round reads negative");
            CHECK_MESSAGE(Vector2::Cross(alongX, alongX) == 0.0f, "two vectors along one line span nothing");
        }

        TEST_CASE("TurnsAQuarterTurnAndAgreesWithCross")
        {
            Vector2 edge(2.0f, 1.0f);
            Vector2 point(-1.0f, 4.0f);

            CHECK(edge.GetPerpendicular() == Vector2(-1.0f, 2.0f));
            CHECK_MESSAGE(Vector2::Dot(edge, edge.GetPerpendicular()) == 0.0f, "a quarter turn is at right angles");
            CHECK_MESSAGE(Vector2::Dot(edge.GetPerpendicular(), point) == Vector2::Cross(edge, point),
                          "the dot with the perpendicular is the cross product, so the sign of either says which side "
                          "of the edge the point lies on");
        }
    }
}

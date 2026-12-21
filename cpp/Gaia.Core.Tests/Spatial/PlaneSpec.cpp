#include <doctest.h>

#include <Spatial/Plane.h>
#include <Spatial/Vector3.h>

#include "Helpers/AssertRecorder.h"

namespace Gaia::Core::Tests::Spatial
{
    using namespace Gaia::Core::Spatial;

    /// <summary>Covers <see cref="Plane" /> as a value, its front side test and its refusal of a zero normal.</summary>
    /// <remarks>
    ///     The equality asserts are exact because construction only divides by the normal's length, and the lengths
    ///     chosen here divide without rounding.
    /// </remarks>
    class PlaneSpec
    {
    public:
        PlaneSpec()
        {
            BuildWall();
        }

        void BuildWall()
        {
            _towardPositiveX = Vector3(1.0f, 0.0f, 0.0f);
            _wall = Plane(_towardPositiveX, 10.0f);
        }

    protected:
        Vector3 _towardPositiveX;
        Plane _wall;
    };

    TEST_SUITE("PlaneSpec")
    {
        TEST_CASE_FIXTURE(PlaneSpec, "RefusesANormalWithNoLength")
        {
            CHECK_ASSERTS(Plane(Vector3::Zero, 5.0f));
        }

        TEST_CASE_FIXTURE(PlaneSpec, "TellsTheFrontFromTheBack")
        {
            Vector3 inFront(11.0f, 0.0f, 0.0f);
            Vector3 onThePlane(10.0f, 5.0f, -3.0f);
            Vector3 behind(9.0f, 0.0f, 0.0f);

            CHECK(_wall.IsInFront(inFront) == true);
            CHECK_MESSAGE(_wall.IsInFront(onThePlane) == true, "the plane itself counts as in front");
            CHECK(_wall.IsInFront(behind) == false);
        }

        TEST_CASE_FIXTURE(PlaneSpec, "EqualsAnotherPlaneDescribingTheSameSurface")
        {
            // The same wall handed over with a longer normal, which construction scales away.
            Vector3 longerNormal(2.0f, 0.0f, 0.0f);
            Plane sameWall(longerNormal, 20.0f);

            CHECK((_wall == sameWall) == true);
            CHECK((_wall != sameWall) == false);

            Plane fartherWall(_towardPositiveX, 11.0f);

            CHECK((_wall == fartherWall) == false);
            CHECK((_wall != fartherWall) == true);
            CHECK(_wall.GetDistance() == 10.0f);
            CHECK(fartherWall.GetDistance() == 11.0f);
        }

        // Skipped: EqualsTheSamePlaneArrivingBoxed, which covers only Equals(object), and C++ has no common object type
        // to box a value into.

        TEST_CASE_FIXTURE(PlaneSpec, "HashesEqualPlanesAlike")
        {
            Plane sameWall(_towardPositiveX, 10.0f);

            CHECK(_wall.GetHashCode() == sameWall.GetHashCode());
        }

        TEST_CASE_FIXTURE(PlaneSpec, "PrintsItsNormalAndDistance")
        {
            CHECK(_wall.ToString() == "Normal (1, 0, 0), Distance 10");
        }
    }
}

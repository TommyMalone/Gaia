#include <cmath>
#include <memory>
#include <vector>

#include <doctest.h>

#include <Regions/ConvexHullRegion.h>
#include <Services/Random/Xoshiro128RandomSource.h>
#include <Spatial/Plane.h>
#include <Spatial/Rotation.h>
#include <Spatial/Vector3.h>

#include "Helpers/RecordingLogSink.h"
#include "Regions/RegionSpecHelpers.h"

namespace Gaia::Core::Tests::Regions
{
    using Gaia::Core::Regions::ConvexHullRegion;
    using Gaia::Core::Services::Random::Xoshiro128RandomSource;
    using Gaia::Core::Spatial::Plane;
    using Gaia::Core::Spatial::Rotation;
    using Gaia::Core::Spatial::Vector3;
    using Helpers::RecordingLogSink;

    /// <summary>Covers <see cref="ConvexHullRegion" />.</summary>
    /// <remarks>
    ///     The hulls under test are a box, whose answers <see cref="BoxRegion" /> makes obvious, and a wedge, because the
    ///     interesting failure is a normal pointing the wrong way and a symmetric shape hides it.
    /// </remarks>
    class ConvexHullRegionSpec
    {
    public:
        ConvexHullRegionSpec()
        {
            BuildRegions();
        }

        void BuildRegions()
        {
            _randomSource = std::make_unique<Xoshiro128RandomSource>(12345);
            _logSink = std::make_unique<RecordingLogSink>();

            Plane leftWall(TowardNegativeX, 0.0f);
            Plane rightWall(TowardPositiveX, 10.0f);
            Plane floor(TowardNegativeY, 0.0f);
            Plane ceiling(TowardPositiveY, 3.0f);
            Plane nearWall(TowardNegativeZ, 0.0f);
            Plane farWall(TowardPositiveZ, 20.0f);

            // A box from the origin to (10, 3, 20), as six outward-facing planes.
            _hullBox = std::make_unique<ConvexHullRegion>();
            _hullBox->SetRandomSource(*_randomSource);
            _hullBox->AddPlane(leftWall);
            _hullBox->AddPlane(rightWall);
            _hullBox->AddPlane(floor);
            _hullBox->AddPlane(ceiling);
            _hullBox->AddPlane(nearWall);
            _hullBox->AddPlane(farWall);

            // A wedge, the box above cut by the diagonal plane x + z <= 10, keeping the corner at the origin. The right
            // and far walls are left out, since the diagonal with the near and left walls already caps x and z at 10.
            Vector3 pointOnDiagonal(10.0f, 0.0f, 0.0f);
            Plane diagonal = Plane::FromPointAndNormal(pointOnDiagonal, DiagonalNormal);

            _hullWedge = std::make_unique<ConvexHullRegion>();
            _hullWedge->SetRandomSource(*_randomSource);
            _hullWedge->AddPlane(leftWall);
            _hullWedge->AddPlane(floor);
            _hullWedge->AddPlane(ceiling);
            _hullWedge->AddPlane(nearWall);
            _hullWedge->AddPlane(diagonal);
        }

    protected:
        static constexpr Vector3 TowardNegativeX = Vector3(-1.0f, 0.0f, 0.0f);
        static constexpr Vector3 TowardPositiveX = Vector3(1.0f, 0.0f, 0.0f);
        static constexpr Vector3 TowardNegativeY = Vector3(0.0f, -1.0f, 0.0f);
        static constexpr Vector3 TowardPositiveY = Vector3(0.0f, 1.0f, 0.0f);
        static constexpr Vector3 TowardNegativeZ = Vector3(0.0f, 0.0f, -1.0f);
        static constexpr Vector3 TowardPositiveZ = Vector3(0.0f, 0.0f, 1.0f);
        static constexpr Vector3 DiagonalNormal = Vector3(1.0f, 0.0f, 1.0f);

        std::unique_ptr<Xoshiro128RandomSource> _randomSource;
        std::unique_ptr<RecordingLogSink> _logSink;

        std::unique_ptr<ConvexHullRegion> _hullBox;
        std::unique_ptr<ConvexHullRegion> _hullWedge;
    };

    TEST_SUITE("ConvexHullRegionSpec")
    {
        TEST_CASE_FIXTURE(ConvexHullRegionSpec, "ContainsWhatIsInsideABoxShapedHull")
        {
            Vector3 middle(5.0f, 1.0f, 10.0f);
            Vector3 farCorner(10.0f, 3.0f, 20.0f);
            Vector3 pastTheRightWall(11.0f, 1.0f, 10.0f);
            Vector3 aboveCeiling(5.0f, 4.0f, 10.0f);
            Vector3 pastTheNearWall(5.0f, 1.0f, -1.0f);

            CHECK(_hullBox->IsInRegion(middle) == true);
            CHECK_MESSAGE(_hullBox->IsInRegion(farCorner) == true, "the far corner counts as inside");
            CHECK(_hullBox->IsInRegion(pastTheRightWall) == false);
            CHECK(_hullBox->IsInRegion(aboveCeiling) == false);
            CHECK(_hullBox->IsInRegion(pastTheNearWall) == false);
        }

        TEST_CASE_FIXTURE(ConvexHullRegionSpec, "ContainsWhatIsInsideAWedge")
        {
            // The corner near the origin is kept and the corner away from it is cut off.
            Vector3 nearTheOrigin(1.0f, 1.0f, 1.0f);
            Vector3 justShortOfTheDiagonal(4.0f, 1.0f, 5.0f);
            Vector3 cutOffCorner(9.0f, 1.0f, 9.0f);
            Vector3 pastTheLeftWall(-1.0f, 1.0f, 1.0f);

            CHECK(_hullWedge->IsInRegion(nearTheOrigin) == true);
            CHECK_MESSAGE(_hullWedge->IsInRegion(justShortOfTheDiagonal) == true, "just short of the diagonal is inside");
            CHECK_MESSAGE(_hullWedge->IsInRegion(cutOffCorner) == false, "the far corner was cut off");
            CHECK(_hullWedge->IsInRegion(pastTheLeftWall) == false);
        }

        TEST_CASE_FIXTURE(ConvexHullRegionSpec, "ContainsItsPlanesFarFromTheWorldsOriginOnceTurned")
        {
            // A point on each of the box's six walls and four of its corners, and three points on the wedge's diagonal
            // and two of its corners.
            std::vector<Vector3> onTheBoxsBoundary = {
                Vector3(0.0f, 1.0f, 5.0f),  Vector3(10.0f, 2.0f, 15.0f), Vector3(5.0f, 0.0f, 10.0f),
                Vector3(5.0f, 3.0f, 10.0f), Vector3(5.0f, 1.0f, 0.0f),   Vector3(5.0f, 1.0f, 20.0f),
                Vector3(0.0f, 0.0f, 0.0f),  Vector3(10.0f, 3.0f, 20.0f), Vector3(10.0f, 0.0f, 0.0f),
                Vector3(0.0f, 3.0f, 20.0f),
            };
            std::vector<Vector3> onTheWedgesBoundary = {
                Vector3(2.5f, 1.0f, 7.5f), Vector3(5.0f, 2.0f, 5.0f), Vector3(7.5f, 0.5f, 2.5f), Vector3(10.0f, 0.0f, 0.0f),
                Vector3(0.0f, 3.0f, 10.0f),
            };

            RegionSpecHelpers::AssertItsBoundaryHoldsFarFromTheWorldsOrigin(*_hullBox, onTheBoxsBoundary);
            RegionSpecHelpers::AssertItsBoundaryHoldsFarFromTheWorldsOrigin(*_hullWedge, onTheWedgesBoundary);
        }

        TEST_CASE_FIXTURE(ConvexHullRegionSpec, "HoldsItsPlanesWithinAMillimeter")
        {
            Vector3 alongX(1.0f, 0.0f, 0.0f);
            Vector3 againstX(-1.0f, 0.0f, 0.0f);
            Vector3 up(0.0f, 1.0f, 0.0f);
            Vector3 outOfTheDiagonal = Vector3(1.0f, 0.0f, 1.0f) / std::sqrt(2.0f);

            RegionSpecHelpers::AssertItHoldsHalfAMillimeterOutButNotTwo(*_hullBox, Vector3(10.0f, 1.0f, 10.0f), alongX);
            RegionSpecHelpers::AssertItHoldsHalfAMillimeterOutButNotTwo(*_hullBox, Vector3(0.0f, 1.0f, 10.0f), againstX);
            RegionSpecHelpers::AssertItHoldsHalfAMillimeterOutButNotTwo(*_hullBox, Vector3(5.0f, 3.0f, 10.0f), up);
            RegionSpecHelpers::AssertItHoldsHalfAMillimeterOutButNotTwo(*_hullWedge, Vector3(5.0f, 1.0f, 5.0f),
                                                                        outOfTheDiagonal);
        }

        TEST_CASE_FIXTURE(ConvexHullRegionSpec, "HoldsAPositionExactlyTheTolerancePastAPlane")
        {
            // The box hull stands at the world's origin, unturned, and its left wall faces against X through its own
            // origin, so a position at -0.001 lies exactly the tolerance in front of that wall, worked in float, which the
            // hull holds since it refuses only a position farther in front than that.
            Vector3 exactlyTheTolerancePast(-0.001f, 1.0f, 5.0f);

            CHECK(_hullBox->IsInRegion(exactlyTheTolerancePast) == true);
        }

        TEST_CASE_FIXTURE(ConvexHullRegionSpec, "HoldsItsPlanesWithinAMillimeterInTheWorldAtAnyScale")
        {
            // Port: the three [TestCase] rows, each run in turn as scaleX, scaleY and scaleZ.
            struct Row
            {
                float scaleX;
                float scaleY;
                float scaleZ;
            };
            const Row rows[] = {{100.0f, 100.0f, 100.0f}, {0.01f, 0.01f, 0.01f}, {8.0f, 0.5f, 2.0f}};

            for (const Row& row : rows)
            {
                float scaleX = row.scaleX;
                float scaleY = row.scaleY;
                float scaleZ = row.scaleZ;
                CAPTURE(scaleX);
                CAPTURE(scaleY);
                CAPTURE(scaleZ);

                // A distance from a plane mixes all three axes, so the tolerance is taken along the axis with the smallest
                // scale, up in each case here, and is 1 mm in the world out from the ceiling and the floor.
                Vector3 onTheCeiling(5.0f, 3.0f, 10.0f);
                Vector3 onTheFloor(5.0f, 0.0f, 10.0f);
                Vector3 up(0.0f, 1.0f, 0.0f);
                Vector3 down(0.0f, -1.0f, 0.0f);

                _hullBox->SetRotation(RegionSpecHelpers::AwkwardTurn());
                _hullBox->SetScale(Vector3(scaleX, scaleY, scaleZ));

                RegionSpecHelpers::AssertItHoldsHalfAMillimeterOutInTheWorldButNotTwo(*_hullBox, onTheCeiling, up);
                RegionSpecHelpers::AssertItHoldsHalfAMillimeterOutInTheWorldButNotTwo(*_hullBox, onTheFloor, down);
            }
        }

        TEST_CASE_FIXTURE(ConvexHullRegionSpec, "SamplesInsideItself")
        {
            RegionSpecHelpers::AssertEverySampleLandsInside(*_hullBox);
            RegionSpecHelpers::AssertEverySampleLandsInside(*_hullWedge);
        }

        TEST_CASE_FIXTURE(ConvexHullRegionSpec, "ContainsNothingWithNoPlanes")
        {
            // No planes would otherwise mean everywhere, and a region that contains the whole world is never what a
            // configuration meant.
            ConvexHullRegion empty;
            empty.SetRandomSource(*_randomSource);

            // Port only: the local the C# discards as out _.
            Vector3 position;
            CHECK(empty.IsInRegion(Vector3::Zero) == false);
            CHECK(empty.TryGetRandomPosition(position) == false);
        }

        TEST_CASE_FIXTURE(ConvexHullRegionSpec, "WorksOutItsBoundsFromWhereItsPlanesMeet")
        {
            Vector3 origin(0.0f, 0.0f, 0.0f);
            Vector3 boxFarCorner(10.0f, 3.0f, 20.0f);
            Vector3 wedgeFarCorner(10.0f, 3.0f, 10.0f);

            // Port only: the locals the C# declares inside the asserts as out Vector3 boxMin, boxMax, wedgeMin and
            // wedgeMax.
            Vector3 boxMin;
            Vector3 boxMax;
            Vector3 wedgeMin;
            Vector3 wedgeMax;
            CHECK(_hullBox->TryGetLocalBounds(boxMin, boxMax) == true);
            RegionSpecHelpers::AssertNearly(boxMin, origin);
            RegionSpecHelpers::AssertNearly(boxMax, boxFarCorner);

            // The diagonal plane's normal is not a round number, so the corners it produces are not either.
            CHECK(_hullWedge->TryGetLocalBounds(wedgeMin, wedgeMax) == true);
            RegionSpecHelpers::AssertNearly(wedgeMin, origin);
            RegionSpecHelpers::AssertNearly(wedgeMax, wedgeFarCorner);
        }

        TEST_CASE_FIXTURE(ConvexHullRegionSpec, "TakesIntoItsBoundsOnlyWhereThreePlanesMeetBehindEveryOtherPlane")
        {
            // A box reaching 1 from its middle each way, with a second top plane at 0.5 below the first at 1. The first top
            // meets the four side walls at four points 0.5 above the second, outside the hull, which the bounds leave out.
            Plane secondTop(TowardPositiveY, 0.5f);
            Vector3 lowest(-1.0f, -1.0f, -1.0f);
            Vector3 highest(1.0f, 0.5f, 1.0f);

            ConvexHullRegion cutBox;
            cutBox.SetRandomSource(*_randomSource);
            cutBox.AddPlane(Plane(TowardNegativeX, 1.0f));
            cutBox.AddPlane(Plane(TowardPositiveX, 1.0f));
            cutBox.AddPlane(Plane(TowardNegativeY, 1.0f));
            cutBox.AddPlane(Plane(TowardPositiveY, 1.0f));
            cutBox.AddPlane(Plane(TowardNegativeZ, 1.0f));
            cutBox.AddPlane(Plane(TowardPositiveZ, 1.0f));
            cutBox.AddPlane(secondTop);

            // Port only: the locals the C# declares inside the assert as out Vector3 min and max.
            Vector3 min;
            Vector3 max;
            CHECK(cutBox.TryGetLocalBounds(min, max) == true);
            RegionSpecHelpers::AssertNearly(min, lowest);
            RegionSpecHelpers::AssertNearly(max, highest);
        }

        TEST_CASE_FIXTURE(ConvexHullRegionSpec, "HasNoBoundsWhenItsPlanesDoNotEncloseAnything")
        {
            // A slab between two parallel planes goes on forever, so there is nowhere to sample from, and the region has
            // to say so rather than hand back a position outside itself.
            Plane upperFace(TowardPositiveX, 8.0f);
            Plane lowerFace(TowardNegativeX, -2.0f);
            Vector3 farFromTheOriginInsideTheSlab(5.0f, 100.0f, -100.0f);

            ConvexHullRegion slab;
            slab.SetRandomSource(*_randomSource);
            slab.AddPlane(upperFace);
            slab.AddPlane(lowerFace);

            // Port only: the locals the C# discards as out _.
            Vector3 min;
            Vector3 max;
            Vector3 position;
            CHECK_MESSAGE(slab.IsInRegion(farFromTheOriginInsideTheSlab) == true, "the slab is unbounded in Y and Z");
            CHECK(slab.TryGetLocalBounds(min, max) == false);
            CHECK(slab.TryGetRandomPosition(position) == false);
        }

        TEST_CASE_FIXTURE(ConvexHullRegionSpec, "HasNoBoundsWithThreePlanesThatMeetAtACorner")
        {
            // The left wall, the floor and the near wall meet at one corner, the origin, and leave every other way open.
            // Three planes are fewer than the four a closed volume needs, so TryGetLocalBounds reports no bounds before the
            // region looks for corners, where it would find the one at the origin and put bounds around it.
            Plane leftWall(TowardNegativeX, 0.0f);
            Plane floor(TowardNegativeY, 0.0f);
            Plane nearWall(TowardNegativeZ, 0.0f);

            ConvexHullRegion corner;
            corner.SetRandomSource(*_randomSource);
            corner.AddPlane(leftWall);
            corner.AddPlane(floor);
            corner.AddPlane(nearWall);

            // Port only: the locals the C# discards as out _.
            Vector3 min;
            Vector3 max;
            CHECK(corner.TryGetLocalBounds(min, max) == false);
        }

        TEST_CASE_FIXTURE(ConvexHullRegionSpec, "HasNoBoundsWhenFourWallsLeaveAnOpenEndAroundTheOrigin")
        {
            // Four walls 1 from the Y axis make a square tube with no top or bottom. Every three of them hold two parallel
            // walls, so no three meet at a point. The origin is inside the tube, so a meeting point left at the origin when
            // three planes do not meet would pass as a corner and give the tube bounds.
            Plane leftWall(TowardNegativeX, 1.0f);
            Plane rightWall(TowardPositiveX, 1.0f);
            Plane nearWall(TowardNegativeZ, 1.0f);
            Plane farWall(TowardPositiveZ, 1.0f);

            ConvexHullRegion tube;
            tube.SetRandomSource(*_randomSource);
            tube.AddPlane(leftWall);
            tube.AddPlane(rightWall);
            tube.AddPlane(nearWall);
            tube.AddPlane(farWall);

            // Port only: the locals the C# discards as out _.
            Vector3 min;
            Vector3 max;
            Vector3 position;
            CHECK(tube.TryGetLocalBounds(min, max) == false);
            CHECK(tube.TryGetRandomPosition(position) == false);
        }

        // Pending loading: LoadsItsPlanesFromPlaneElements.

        // Pending loading: LoadsAndSamplesAHullOfExactlyFourPlanes.

        // Pending loading: RefusesAHullWithTooFewPlanes.

        // Pending loading: RefusesAPlaneWhoseNormalHasNoLength.

        // Pending loading: LoadsAWedgeThatFollowsItsTarget.

        // Pending loading: LoadsADistanceAsWrittenWhateverTheNormalsLength.

        TEST_CASE_FIXTURE(ConvexHullRegionSpec, "AddsAPlaneInItsOwnCoordinatesOnceTurned")
        {
            // Turned a quarter right, the box's own Z runs along the world's X. A plane keeping its own Z at or below 5
            // then cuts it where the world's X is 5. Read in the world's coordinates the same plane would cut nothing,
            // since the turned box lies where the world's Z is 0 or less.
            Plane shortWall(TowardPositiveZ, 5.0f);
            Vector3 pastTheShortWall(10.0f, 1.0f, -5.0f);
            Vector3 shortOfTheShortWall(2.0f, 1.0f, -5.0f);

            _hullBox->SetRotation(Rotation::FromEulerAngles(0.0f, 90.0f, 0.0f));
            _hullBox->AddPlane(shortWall);

            CHECK(_hullBox->IsInRegion(pastTheShortWall) == false);
            CHECK(_hullBox->IsInRegion(shortOfTheShortWall) == true);
        }

        TEST_CASE_FIXTURE(ConvexHullRegionSpec, "SamplesInsideItselfOnceTurned")
        {
            Rotation quarterTurnRight = Rotation::FromEulerAngles(0.0f, 90.0f, 0.0f);

            _hullBox->SetRotation(quarterTurnRight);
            _hullWedge->SetRotation(quarterTurnRight);

            RegionSpecHelpers::AssertEverySampleLandsInside(*_hullBox);
            RegionSpecHelpers::AssertEverySampleLandsInside(*_hullWedge);
        }

        TEST_CASE_FIXTURE(ConvexHullRegionSpec, "ContainsNothingWhenScaledToNothing")
        {
            // Each of the box's planes faces along one axis, so its distance multiplies two of a point's coordinates by
            // zero. Scaled to nothing, farOutside and middle come in with infinite coordinates. Flattened along Y,
            // farOutsideOnTheFlatteningPlane comes in with a Y that is not a number. Either way every distance is not a
            // number, which no plane rejects, so the planes alone would hold each of these positions.
            Vector3 farOutside(1000.0f, 1000.0f, 1000.0f);
            Vector3 middle(5.0f, 1.0f, 10.0f);
            Vector3 farOutsideOnTheFlatteningPlane(1000.0f, 0.0f, 1000.0f);

            _hullBox->SetScale(Vector3(0.0f, 0.0f, 0.0f));

            // Port only: the local the C# discards as out _.
            Vector3 position;
            CHECK(_hullBox->IsInRegion(farOutside) == false);
            CHECK(_hullBox->IsInRegion(middle) == false);
            CHECK(_hullBox->TryGetRandomPosition(position) == false);

            _hullBox->SetScale(Vector3(1.0f, 0.0f, 1.0f));

            CHECK_MESSAGE(_hullBox->IsInRegion(farOutsideOnTheFlatteningPlane) == false, "one zero component is enough");
        }
    }
}

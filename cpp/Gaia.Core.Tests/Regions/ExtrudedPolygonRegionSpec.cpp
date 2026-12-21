#include <memory>
#include <vector>

#include <doctest.h>

#include <Regions/ExtrudedPolygonRegion.h>
#include <Services/Random/Xoshiro128RandomSource.h>
#include <Spatial/Rotation.h>
#include <Spatial/Vector2.h>
#include <Spatial/Vector3.h>

#include "Regions/RegionSpecHelpers.h"

namespace Gaia::Core::Tests::Regions
{
    using Gaia::Core::Regions::ExtrudedPolygonRegion;
    using Gaia::Core::Services::Random::Xoshiro128RandomSource;
    using Gaia::Core::Spatial::Rotation;
    using Gaia::Core::Spatial::Vector2;
    using Gaia::Core::Spatial::Vector3;

    /// <summary>Covers <see cref="ExtrudedPolygonRegion" />.</summary>
    /// <remarks>
    ///     The footprint is an L, since a rectangular footprint would not tell <see cref="PolygonRegionBase" />'s
    ///     crossing test from a bounding box. It is a 10 by 10 square with its upper right quarter missing. Its plane is
    ///     raised to 1.5, so that a half-height of 1.5 puts the floor on the ground.
    /// </remarks>
    class ExtrudedPolygonRegionSpec
    {
    public:
        ExtrudedPolygonRegionSpec()
        {
            BuildRegion();
        }

        void BuildRegion()
        {
            _randomSource = std::make_unique<Xoshiro128RandomSource>(12345);

            _extrudedPolygon = std::make_unique<ExtrudedPolygonRegion>();
            _extrudedPolygon->SetOrigin(Vector3(0.0f, 1.5f, 0.0f));
            _extrudedPolygon->SetHalfHeight(1.5f);
            _extrudedPolygon->SetRandomSource(*_randomSource);
            RegionSpecHelpers::AddLShapedFootprint(*_extrudedPolygon);
        }

    protected:
        std::unique_ptr<Xoshiro128RandomSource> _randomSource;

        std::unique_ptr<ExtrudedPolygonRegion> _extrudedPolygon;
    };

    TEST_SUITE("ExtrudedPolygonRegionSpec")
    {
        TEST_CASE_FIXTURE(ExtrudedPolygonRegionSpec, "ContainsItsFootprintOnlyWithinItsHalfHeight")
        {
            Vector3 lowerLeftQuarter(2.0f, 1.0f, 2.0f);
            Vector3 onTop(2.0f, 3.0f, 2.0f);
            Vector3 aboveTheTop(2.0f, 4.0f, 2.0f);
            Vector3 belowTheBottom(2.0f, -1.0f, 2.0f);
            Vector3 missingQuarter(8.0f, 1.0f, 8.0f);

            CHECK(_extrudedPolygon->IsInRegion(lowerLeftQuarter) == true);
            CHECK_MESSAGE(_extrudedPolygon->IsInRegion(onTop) == true, "the top counts as inside");
            CHECK(_extrudedPolygon->IsInRegion(aboveTheTop) == false);
            CHECK(_extrudedPolygon->IsInRegion(belowTheBottom) == false);
            CHECK_MESSAGE(_extrudedPolygon->IsInRegion(missingQuarter) == false, "the missing quarter is still missing");
        }

        TEST_CASE_FIXTURE(ExtrudedPolygonRegionSpec, "ContainsEveryPointOnItsEdgesFromItsBottomToItsTop")
        {
            const float bottomPlaneAndTop[] = {0.0f, 1.5f, 3.0f};

            for (float height : bottomPlaneAndTop)
            {
                for (Vector2 boundaryPoint : RegionSpecHelpers::LShapedFootprintBoundaryPoints)
                {
                    Vector3 onTheBoundary(boundaryPoint.GetX(), height, boundaryPoint.GetY());

                    CHECK_MESSAGE(_extrudedPolygon->IsInRegion(onTheBoundary) == true,
                                  (onTheBoundary.ToString() + " is on the boundary"));
                }
            }
        }

        TEST_CASE_FIXTURE(ExtrudedPolygonRegionSpec, "ContainsItsSurfaceFarFromTheWorldsOriginOnceTurned")
        {
            // The L's twelve boundary points at its bottom, its plane and its top, and three points inside the L on its top
            // and its bottom.
            const float bottomPlaneAndTop[] = {-1.5f, 0.0f, 1.5f};
            std::vector<Vector3> onTheBoundary = {
                Vector3(2.0f, 1.5f, 2.0f), Vector3(7.5f, 1.5f, 2.5f), Vector3(2.5f, 1.5f, 7.5f),
                Vector3(2.0f, -1.5f, 2.0f), Vector3(7.5f, -1.5f, 2.5f), Vector3(2.5f, -1.5f, 7.5f),
            };

            for (float height : bottomPlaneAndTop)
            {
                // Port: the AddRange of a Select over the boundary points, written as a loop that adds each.
                for (Vector2 point : RegionSpecHelpers::LShapedFootprintBoundaryPoints)
                {
                    onTheBoundary.push_back(Vector3(point.GetX(), height, point.GetY()));
                }
            }

            RegionSpecHelpers::AssertItsBoundaryHoldsFarFromTheWorldsOrigin(*_extrudedPolygon, onTheBoundary);
        }

        TEST_CASE_FIXTURE(ExtrudedPolygonRegionSpec, "HoldsItsTopBottomAndEdgesWithinAMillimeter")
        {
            Vector3 up(0.0f, 1.0f, 0.0f);
            Vector3 down(0.0f, -1.0f, 0.0f);
            Vector3 right(1.0f, 0.0f, 0.0f);

            RegionSpecHelpers::AssertItHoldsHalfAMillimeterOutButNotTwo(*_extrudedPolygon, Vector3(2.0f, 1.5f, 2.0f), up);
            RegionSpecHelpers::AssertItHoldsHalfAMillimeterOutButNotTwo(*_extrudedPolygon, Vector3(2.0f, -1.5f, 2.0f),
                                                                        down);
            RegionSpecHelpers::AssertItHoldsHalfAMillimeterOutButNotTwo(*_extrudedPolygon, Vector3(10.0f, 0.0f, 2.5f),
                                                                        right);
        }

        TEST_CASE_FIXTURE(ExtrudedPolygonRegionSpec, "HoldsAPositionExactlyTheToleranceAboveItsTop")
        {
            // At the world's origin and unturned, a position comes into the shape's own coordinates unchanged, so this
            // one's height, over a point inside the L, is exactly the sum the shape compares with, its half height and the
            // tolerance added in float, which only an inclusive comparison holds.
            Vector3 exactlyTheToleranceAbove(2.0f, 1.5f + 0.001f, 2.0f);

            _extrudedPolygon->SetOrigin(Vector3::Zero);

            CHECK(_extrudedPolygon->IsInRegion(exactlyTheToleranceAbove) == true);
        }

        TEST_CASE_FIXTURE(ExtrudedPolygonRegionSpec, "HoldsItsEndsWithinAMillimeterInTheWorldAtAnyScale")
        {
            // Port: the three [TestCase] rows, each run in turn as scaleX, scaleY and scaleZ. Each row starts with
            // BuildRegion, as NUnit runs SetUp before each row.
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

                BuildRegion();

                Vector3 onTheTop(2.0f, 1.5f, 2.0f);
                Vector3 onTheBottom(2.0f, -1.5f, 2.0f);
                Vector3 up(0.0f, 1.0f, 0.0f);
                Vector3 down(0.0f, -1.0f, 0.0f);

                _extrudedPolygon->SetRotation(RegionSpecHelpers::AwkwardTurn());
                _extrudedPolygon->SetScale(Vector3(scaleX, scaleY, scaleZ));

                RegionSpecHelpers::AssertItHoldsHalfAMillimeterOutInTheWorldButNotTwo(*_extrudedPolygon, onTheTop, up);
                RegionSpecHelpers::AssertItHoldsHalfAMillimeterOutInTheWorldButNotTwo(*_extrudedPolygon, onTheBottom, down);
            }
        }

        TEST_CASE_FIXTURE(ExtrudedPolygonRegionSpec, "SamplesInsideItself")
        {
            RegionSpecHelpers::AssertEverySampleLandsInside(*_extrudedPolygon);
        }

        TEST_CASE_FIXTURE(ExtrudedPolygonRegionSpec, "SpreadsSamplesAlongItsHeight")
        {
            bool sawLowerHalf = false;
            bool sawUpperHalf = false;

            for (int sampleIndex = 0; sampleIndex < RegionSpecHelpers::SampleCount; sampleIndex++)
            {
                // Port only: the local the C# declares inside the call as out Vector3 position.
                Vector3 position;
                _extrudedPolygon->TryGetRandomPosition(position);

                sawLowerHalf |= position.GetY() < 1.5f;
                sawUpperHalf |= position.GetY() >= 1.5f;
            }

            CHECK(sawLowerHalf == true);
            CHECK(sawUpperHalf == true);
        }

        TEST_CASE_FIXTURE(ExtrudedPolygonRegionSpec, "TurnsAboutItsOriginWithItsRotation")
        {
            // A quarter turn to the right lays the L along the world's X, between Z of 0 and -10, at the same height.
            Vector3 lowerRightQuarterOnceTurned(2.0f, 1.0f, -8.0f);
            Vector3 lowerLeftQuarterBeforeTurning(2.0f, 1.0f, 2.0f);

            _extrudedPolygon->SetRotation(Rotation::FromEulerAngles(0.0f, 90.0f, 0.0f));

            CHECK(_extrudedPolygon->IsInRegion(lowerRightQuarterOnceTurned) == true);
            CHECK(_extrudedPolygon->IsInRegion(lowerLeftQuarterBeforeTurning) == false);
        }

        TEST_CASE_FIXTURE(ExtrudedPolygonRegionSpec, "SamplesInsideItselfOnceTurned")
        {
            _extrudedPolygon->SetRotation(Rotation::FromEulerAngles(0.0f, 90.0f, 0.0f));

            RegionSpecHelpers::AssertEverySampleLandsInside(*_extrudedPolygon);
        }

        TEST_CASE_FIXTURE(ExtrudedPolygonRegionSpec, "SamplesNothingWithFewerThanThreeCorners")
        {
            Vector2 lineStart(0.0f, 0.0f);
            Vector2 lineEnd(10.0f, 0.0f);

            ExtrudedPolygonRegion line;
            line.SetHalfHeight(1.5f);
            line.SetRandomSource(*_randomSource);
            line.AddCorner(lineStart);
            line.AddCorner(lineEnd);

            // Port only: the local the C# discards as out _.
            Vector3 position;
            CHECK(line.TryGetRandomPosition(position) == false);
        }

        TEST_CASE_FIXTURE(ExtrudedPolygonRegionSpec, "ReadsANegativeHalfHeightAsItsSize")
        {
            Vector3 lowerLeftQuarterBelowThePlane(2.0f, 1.0f, 2.0f);

            _extrudedPolygon->SetHalfHeight(-1.5f);

            CHECK_MESSAGE(_extrudedPolygon->IsInRegion(lowerLeftQuarterBelowThePlane) == true,
                          "a HalfHeight of -1.5 stored as given holds nothing");
            CHECK(_extrudedPolygon->GetHalfHeight() == 1.5f);
        }
    }
}

#include <cmath>
#include <limits>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include <doctest.h>

#include <Factories/AiCreationData.h>
#include <Factories/FactorySet.h>
#include <Porting/Invariant.h>
#include <Regions/PolygonRegion.h>
#include <Regions/RegionBase.h>
#include <Services/Random/FixedRandomSource.h>
#include <Services/Random/Xoshiro128RandomSource.h>
#include <Spatial/Rotation.h>
#include <Spatial/Vector2.h>
#include <Spatial/Vector3.h>

#include "Helpers/LoadingSpecHelpers.h"
#include "Helpers/RecordingLogSink.h"
#include "Helpers/SpecSupport.h"
#include "Regions/RegionSpecHelpers.h"

namespace Gaia::Core::Tests::Regions
{
    using Gaia::Core::Factories::AiCreationData;
    using Gaia::Core::Porting::FormatInvariant;
    using Gaia::Core::Regions::PolygonRegion;
    using Gaia::Core::Regions::RegionBase;
    using Gaia::Core::Services::Random::FixedRandomSource;
    using Gaia::Core::Services::Random::Xoshiro128RandomSource;
    using Gaia::Core::Spatial::Rotation;
    using Gaia::Core::Spatial::Vector2;
    using Gaia::Core::Spatial::Vector3;
    using Helpers::LoadingSpecHelpers;
    using Helpers::RecordingLogSink;
    using Helpers::StringList;

    /// <summary>Covers <see cref="PolygonRegion" />.</summary>
    /// <remarks>
    ///     The footprint is an L, since a rectangular footprint would not tell <see cref="PolygonRegionBase" />'s
    ///     crossing test from a bounding box. It is a 10 by 10 square with its upper right quarter missing.
    /// </remarks>
    class PolygonRegionSpec
    {
    public:
        PolygonRegionSpec()
        {
            BuildRegion();
        }

        void BuildRegion()
        {
            _logSink = std::make_unique<RecordingLogSink>();
            _randomSource = std::make_unique<Xoshiro128RandomSource>(12345);

            _polygon = std::make_unique<PolygonRegion>();
            _polygon->SetRandomSource(*_randomSource);
            RegionSpecHelpers::AddLShapedFootprint(*_polygon);
        }

    protected:
        std::unique_ptr<RecordingLogSink> _logSink;

        std::unique_ptr<Xoshiro128RandomSource> _randomSource;

        // Port only: the source ReportsNoPositionWhenEveryGuessMisses hands the polygon, owned here and declared before
        // the polygon, which only refers to it.
        std::unique_ptr<FixedRandomSource> _highRoll;

        std::unique_ptr<PolygonRegion> _polygon;
    };

    TEST_SUITE("PolygonRegionSpec")
    {
        TEST_CASE_FIXTURE(PolygonRegionSpec, "ContainsWhatIsInsideItsFootprint")
        {
            Vector3 lowerLeftQuarter(2.0f, 0.0f, 2.0f);
            Vector3 lowerRightQuarter(8.0f, 0.0f, 2.0f);
            Vector3 upperLeftQuarter(2.0f, 0.0f, 8.0f);
            Vector3 missingQuarter(8.0f, 0.0f, 8.0f);
            Vector3 pastTheLeftSide(-1.0f, 0.0f, 2.0f);
            Vector3 pastTheTop(2.0f, 0.0f, 11.0f);

            CHECK(_polygon->IsInRegion(lowerLeftQuarter) == true);
            CHECK(_polygon->IsInRegion(lowerRightQuarter) == true);
            CHECK(_polygon->IsInRegion(upperLeftQuarter) == true);
            CHECK_MESSAGE(_polygon->IsInRegion(missingQuarter) == false, "the missing quarter is outside the L");
            CHECK(_polygon->IsInRegion(pastTheLeftSide) == false);
            CHECK(_polygon->IsInRegion(pastTheTop) == false);
        }

        TEST_CASE_FIXTURE(PolygonRegionSpec, "ContainsEveryPointOnItsEdgesAndCorners")
        {
            for (Vector2 boundaryPoint : RegionSpecHelpers::LShapedFootprintBoundaryPoints)
            {
                Vector3 onTheBoundary(boundaryPoint.GetX(), 0.0f, boundaryPoint.GetY());

                CHECK_MESSAGE(_polygon->IsInRegion(onTheBoundary) == true, (onTheBoundary.ToString() + " is on the boundary"));
            }
        }

        TEST_CASE_FIXTURE(PolygonRegionSpec, "ContainsEveryPointJustInsideItsEdgesAndCorners")
        {
            // Each point is inside the L, half a millimeter or two millimeters in from the middle of an edge, square to it,
            // or from a corner along the diagonal, the inner corner's into the solid part. Two millimeters is past the
            // tolerance, so no edge holds that point and the crossings alone must count it inside.
            float diagonal = 1.0f / std::sqrt(2.0f);
            // Port only: the C# tuple of OnTheBoundary and Inward, as a struct of the same two names.
            struct BoundaryAndInward
            {
                Vector2 OnTheBoundary;
                Vector2 Inward;
            };
            const BoundaryAndInward boundaryAndInward[] = {
                {Vector2(0.0f, 0.0f), Vector2(diagonal, diagonal)},
                {Vector2(10.0f, 0.0f), Vector2(-diagonal, diagonal)},
                {Vector2(10.0f, 5.0f), Vector2(-diagonal, -diagonal)},
                {Vector2(5.0f, 5.0f), Vector2(-diagonal, -diagonal)},
                {Vector2(5.0f, 10.0f), Vector2(-diagonal, -diagonal)},
                {Vector2(0.0f, 10.0f), Vector2(diagonal, -diagonal)},
                {Vector2(5.0f, 0.0f), Vector2(0.0f, 1.0f)},
                {Vector2(10.0f, 2.5f), Vector2(-1.0f, 0.0f)},
                {Vector2(7.5f, 5.0f), Vector2(0.0f, -1.0f)},
                {Vector2(5.0f, 7.5f), Vector2(-1.0f, 0.0f)},
                {Vector2(2.5f, 10.0f), Vector2(0.0f, -1.0f)},
                {Vector2(0.0f, 5.0f), Vector2(1.0f, 0.0f)},
            };

            for (const auto& [onTheBoundary, inward] : boundaryAndInward)
            {
                for (float distanceIn : {0.0005f, 0.002f})
                {
                    Vector2 inside = onTheBoundary + inward * distanceIn;
                    Vector3 justInside(inside.GetX(), 0.0f, inside.GetY());

                    CHECK_MESSAGE(_polygon->IsInRegion(justInside) == true,
                                  (justInside.ToString() + " is " + FormatInvariant(distanceIn) + " in from " +
                                   onTheBoundary.ToString()));
                }
            }
        }

        TEST_CASE_FIXTURE(PolygonRegionSpec, "ContainsEveryPointOnASlantedEdge")
        {
            // (6, 6) is inside the bounds of the slanted edge's corners and beside the edge, so the test fails if the
            // bounds alone decide. The nearest float past the middle is less than a thousandth of a millimeter outside the
            // edge, so it counts as on it. A cross product is the edge's length, about 14, times the distance from the
            // edge. Compared with the tolerance as a distance, it holds a point only within 0.07 millimeters, so the point
            // half a millimeter out fails it.
            float justPastFive = std::nextafter(5.0f, std::numeric_limits<float>::infinity());
            Vector2 rightAngleCorner(0.0f, 0.0f);
            Vector2 cornerAlongX(10.0f, 0.0f);
            Vector2 cornerAlongZ(0.0f, 10.0f);
            Vector3 nearTheTopOfTheSlantedEdge(2.0f, 0.0f, 8.0f);
            Vector3 middleOfTheSlantedEdge(5.0f, 0.0f, 5.0f);
            Vector3 nearTheFootOfTheSlantedEdge(7.5f, 0.0f, 2.5f);
            Vector3 besideTheSlantedEdge(6.0f, 0.0f, 6.0f);
            Vector3 justPastTheMiddleOfTheSlantedEdge(justPastFive, 0.0f, justPastFive);
            Vector3 outOfTheSlantedEdge = Vector3(1.0f, 0.0f, 1.0f) / std::sqrt(2.0f);

            PolygonRegion triangle;
            triangle.AddCorner(rightAngleCorner);
            triangle.AddCorner(cornerAlongZ);
            triangle.AddCorner(cornerAlongX);

            CHECK(triangle.IsInRegion(nearTheTopOfTheSlantedEdge) == true);
            CHECK(triangle.IsInRegion(middleOfTheSlantedEdge) == true);
            CHECK(triangle.IsInRegion(nearTheFootOfTheSlantedEdge) == true);
            CHECK(triangle.IsInRegion(besideTheSlantedEdge) == false);
            CHECK_MESSAGE(triangle.IsInRegion(justPastTheMiddleOfTheSlantedEdge) == true,
                          "the nearest float past the middle of the edge");
            RegionSpecHelpers::AssertItHoldsHalfAMillimeterOutButNotTwo(triangle, middleOfTheSlantedEdge,
                                                                        outOfTheSlantedEdge);
        }

        TEST_CASE_FIXTURE(PolygonRegionSpec, "ContainsWhatIsInsideASlantedEdge")
        {
            // The slanted edge runs from (0, 10) down to (10, 0), so where it crosses a point's ray is worked out over the
            // difference of its ends' Y, 10 and 0, which their sum would get wrong. Every point is a meter or more from
            // every edge, so no edge holds it and the crossings alone decide. The ray from each point inside crosses the
            // slanted edge alone.
            Vector2 rightAngleCorner(0.0f, 0.0f);
            Vector2 cornerAlongZ(0.0f, 10.0f);
            Vector2 cornerAlongX(10.0f, 0.0f);
            const Vector3 insideTheSlantedEdge[] = {Vector3(1.0f, 0.0f, 1.0f), Vector3(2.0f, 0.0f, 6.0f),
                                                    Vector3(6.0f, 0.0f, 2.0f)};
            const Vector3 outsideTheSlantedEdge[] = {Vector3(4.0f, 0.0f, 8.0f), Vector3(8.0f, 0.0f, 4.0f),
                                                     Vector3(7.0f, 0.0f, 7.0f)};

            PolygonRegion triangle;
            triangle.AddCorner(rightAngleCorner);
            triangle.AddCorner(cornerAlongZ);
            triangle.AddCorner(cornerAlongX);

            for (Vector3 inside : insideTheSlantedEdge)
            {
                CHECK_MESSAGE(triangle.IsInRegion(inside) == true, (inside.ToString() + " is inside the slanted edge"));
            }

            for (Vector3 outside : outsideTheSlantedEdge)
            {
                CHECK_MESSAGE(triangle.IsInRegion(outside) == false, (outside.ToString() + " is outside the slanted edge"));
            }
        }

        TEST_CASE_FIXTURE(PolygonRegionSpec, "ContainsNothingPastItsEdges")
        {
            // The L is moved to (100, 0, 100). Each position is 2 millimeters, twice the tolerance, outside the middle of
            // an edge, past a corner along an edge, or into the notch from its inner corner.
            const float twoMillimetersUnder100 = 99.998f;
            const float twoMillimetersOver105 = 105.002f;
            const float twoMillimetersOver110 = 110.002f;
            const Vector3 outsideTheMiddleOfEachEdge[] = {
                Vector3(105.0f, 0.0f, twoMillimetersUnder100), Vector3(twoMillimetersOver110, 0.0f, 102.5f),
                Vector3(107.5f, 0.0f, twoMillimetersOver105), Vector3(twoMillimetersOver105, 0.0f, 107.5f),
                Vector3(102.5f, 0.0f, twoMillimetersOver110), Vector3(twoMillimetersUnder100, 0.0f, 105.0f),
            };
            const Vector3 pastACornerAlongEachEdge[] = {
                Vector3(twoMillimetersOver110, 0.0f, 100.0f), Vector3(110.0f, 0.0f, twoMillimetersOver105),
                Vector3(twoMillimetersOver110, 0.0f, 105.0f), Vector3(105.0f, 0.0f, twoMillimetersOver110),
                Vector3(twoMillimetersOver105, 0.0f, 110.0f), Vector3(100.0f, 0.0f, twoMillimetersUnder100),
            };
            Vector3 intoTheNotchFromItsInnerCorner(twoMillimetersOver105, 0.0f, twoMillimetersOver105);

            _polygon->SetOrigin(Vector3(100.0f, 0.0f, 100.0f));

            for (Vector3 outsideAnEdge : outsideTheMiddleOfEachEdge)
            {
                CHECK_MESSAGE(_polygon->IsInRegion(outsideAnEdge) == false, (outsideAnEdge.ToString() + " is outside an edge"));
            }

            for (Vector3 pastACorner : pastACornerAlongEachEdge)
            {
                CHECK_MESSAGE(_polygon->IsInRegion(pastACorner) == false, (pastACorner.ToString() + " is past a corner"));
            }

            CHECK(_polygon->IsInRegion(intoTheNotchFromItsInnerCorner) == false);
        }

        TEST_CASE_FIXTURE(PolygonRegionSpec, "ContainsItsEdgesFarFromTheWorldsOriginOnceTurned")
        {
            // Port: the Select over the boundary points, written as a loop that fills the list.
            std::vector<Vector3> onTheBoundary;
            for (Vector2 point : RegionSpecHelpers::LShapedFootprintBoundaryPoints)
            {
                onTheBoundary.push_back(Vector3(point.GetX(), 0.0f, point.GetY()));
            }

            RegionSpecHelpers::AssertItsBoundaryHoldsFarFromTheWorldsOrigin(*_polygon, onTheBoundary);
        }

        TEST_CASE_FIXTURE(PolygonRegionSpec, "HoldsItsEdgesAndCornersWithinAMillimeter")
        {
            // A position out from the inner corner along the diagonal into the notch is nearer the corner's two edges than
            // the corner, by a factor of the square root of 2. The position half a millimeter out is about 0.35
            // millimeters from both edges and the one two millimeters out about 1.41, still past the tolerance.
            Vector3 middleOfTheBottomEdge(5.0f, 0.0f, 0.0f);
            Vector3 middleOfTheRightEdge(10.0f, 0.0f, 2.5f);
            Vector3 middleOfTheNotchsFloor(7.5f, 0.0f, 5.0f);
            Vector3 lowerLeftCorner(0.0f, 0.0f, 0.0f);
            Vector3 innerCorner(5.0f, 0.0f, 5.0f);
            Vector3 down(0.0f, 0.0f, -1.0f);
            Vector3 right(1.0f, 0.0f, 0.0f);
            Vector3 up(0.0f, 0.0f, 1.0f);
            Vector3 downAndLeft = Vector3(-1.0f, 0.0f, -1.0f) / std::sqrt(2.0f);
            Vector3 upAndRight = Vector3(1.0f, 0.0f, 1.0f) / std::sqrt(2.0f);

            RegionSpecHelpers::AssertItHoldsHalfAMillimeterOutButNotTwo(*_polygon, middleOfTheBottomEdge, down);
            RegionSpecHelpers::AssertItHoldsHalfAMillimeterOutButNotTwo(*_polygon, middleOfTheRightEdge, right);
            RegionSpecHelpers::AssertItHoldsHalfAMillimeterOutButNotTwo(*_polygon, middleOfTheNotchsFloor, up);
            RegionSpecHelpers::AssertItHoldsHalfAMillimeterOutButNotTwo(*_polygon, lowerLeftCorner, downAndLeft);
            RegionSpecHelpers::AssertItHoldsHalfAMillimeterOutButNotTwo(*_polygon, innerCorner, upAndRight);
        }

        TEST_CASE_FIXTURE(PolygonRegionSpec, "HoldsItsEdgesWithinAMillimeterInTheWorldAtAnyScale")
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

                // A distance from an edge mixes the plane's two axes, local X and Z, so the tolerance is taken along the one
                // with the smaller scale, Z in each case here, and is 1 mm in the world across the edges along X.
                Vector3 middleOfTheBottomEdge(5.0f, 0.0f, 0.0f);
                Vector3 middleOfTheNotchsFloor(7.5f, 0.0f, 5.0f);
                Vector3 down(0.0f, 0.0f, -1.0f);
                Vector3 up(0.0f, 0.0f, 1.0f);

                _polygon->SetRotation(RegionSpecHelpers::AwkwardTurn());
                _polygon->SetScale(Vector3(scaleX, scaleY, scaleZ));

                RegionSpecHelpers::AssertItHoldsHalfAMillimeterOutInTheWorldButNotTwo(*_polygon, middleOfTheBottomEdge, down);
                RegionSpecHelpers::AssertItHoldsHalfAMillimeterOutInTheWorldButNotTwo(*_polygon, middleOfTheNotchsFloor, up);
            }
        }

        TEST_CASE_FIXTURE(PolygonRegionSpec, "HoldsAPositionExactlyTheTolerancePastAnEdge")
        {
            // At the world's origin and unturned, a position comes into the footprint's plane unchanged, so this one, out
            // from the middle of the bottom edge, has exactly the squared distance from it that the polygon compares with,
            // the tolerance squared in float, which only an inclusive comparison holds.
            Vector3 exactlyTheTolerancePast(5.0f, 0.0f, -0.001f);

            CHECK(_polygon->IsInRegion(exactlyTheTolerancePast) == true);
        }

        TEST_CASE_FIXTURE(PolygonRegionSpec, "IgnoresHeight")
        {
            Vector3 farAboveLowerLeftQuarter(2.0f, 100.0f, 2.0f);

            CHECK(_polygon->IsInRegion(farAboveLowerLeftQuarter) == true);
        }

        TEST_CASE_FIXTURE(PolygonRegionSpec, "SamplesInsideItself")
        {
            RegionSpecHelpers::AssertEverySampleLandsInside(*_polygon);
        }

        TEST_CASE_FIXTURE(PolygonRegionSpec, "TurnsAboutItsOriginWithItsRotation")
        {
            // A quarter turn to the right lays the L along the world's X, between Z of 0 and -10, with the missing quarter
            // now at the far end.
            Vector3 lowerRightQuarterOnceTurned(2.0f, 0.0f, -8.0f);
            Vector3 missingQuarterOnceTurned(8.0f, 0.0f, -8.0f);
            Vector3 lowerLeftQuarterBeforeTurning(2.0f, 0.0f, 2.0f);

            _polygon->SetRotation(Rotation::FromEulerAngles(0.0f, 90.0f, 0.0f));

            CHECK(_polygon->IsInRegion(lowerRightQuarterOnceTurned) == true);
            CHECK_MESSAGE(_polygon->IsInRegion(missingQuarterOnceTurned) == false, "the missing quarter turns with it");
            CHECK(_polygon->IsInRegion(lowerLeftQuarterBeforeTurning) == false);
        }

        TEST_CASE_FIXTURE(PolygonRegionSpec, "SamplesInsideItselfOnceTurned")
        {
            _polygon->SetRotation(Rotation::FromEulerAngles(0.0f, 90.0f, 0.0f));

            RegionSpecHelpers::AssertEverySampleLandsInside(*_polygon);
        }

        TEST_CASE_FIXTURE(PolygonRegionSpec, "SpreadsSamplesAcrossAFootprintAwayFromTheOrigin")
        {
            // A 2 by 2 square 100 along each axis from the origin. Bounds that took in the origin as well would hold it in
            // fewer than one guess in two thousand, so a sample would seldom be found. Bounds that kept only its lowest or
            // only its highest Y would put every guess on its bottom or top edge, in two of its four quarters. Fifty
            // uniform samples leave some quarter empty with a chance of about one in four hundred thousand, and the
            // seeded source draws the same fifty every run.
            const float middle = 101.0f;
            bool sawLowerLeft = false;
            bool sawLowerRight = false;
            bool sawUpperLeft = false;
            bool sawUpperRight = false;

            PolygonRegion square;
            square.SetRandomSource(*_randomSource);
            square.AddCorner(Vector2(100.0f, 100.0f));
            square.AddCorner(Vector2(102.0f, 100.0f));
            square.AddCorner(Vector2(102.0f, 102.0f));
            square.AddCorner(Vector2(100.0f, 102.0f));

            for (int sampleIndex = 0; sampleIndex < RegionSpecHelpers::SampleCount; sampleIndex++)
            {
                // Port only: the local the C# declares inside the assert as out Vector3 position.
                Vector3 position;
                CHECK_MESSAGE(square.TryGetRandomPosition(position) == true,
                              ("sample " + std::to_string(sampleIndex) + " was not found"));
                CHECK_MESSAGE(square.IsInRegion(position) == true,
                              ("sample " + std::to_string(sampleIndex) + " at " + position.ToString() + " landed outside"));

                sawLowerLeft |= position.GetX() < middle && position.GetZ() < middle;
                sawLowerRight |= position.GetX() > middle && position.GetZ() < middle;
                sawUpperLeft |= position.GetX() < middle && position.GetZ() > middle;
                sawUpperRight |= position.GetX() > middle && position.GetZ() > middle;
            }

            CHECK_MESSAGE(sawLowerLeft == true, "a sample in the lower left quarter");
            CHECK_MESSAGE(sawLowerRight == true, "a sample in the lower right quarter");
            CHECK_MESSAGE(sawUpperLeft == true, "a sample in the upper left quarter");
            CHECK_MESSAGE(sawUpperRight == true, "a sample in the upper right quarter");
        }

        TEST_CASE_FIXTURE(PolygonRegionSpec, "SpreadsItsSamplesEvenlyOverItsFootprint")
        {
            // The footprint is a 10 by 10 square with a 5 by 10 column standing on its left half. The square's left half,
            // its right half and the column each hold a third of the area, and the bounds are twice as tall as they are
            // wide. Guesses whose footprint Y, the world's Z here, is drawn between the bounds of X land inside every time,
            // in the square, and put none in the column. Each window is about five spreads of 2,000 samples either side of
            // the third expected, so a uniform pick falls outside one with a chance under one in a million. The seeded
            // source draws the same 2,000 every run. The extruded polygon guesses its footprint through the same
            // TryGetRandomFootprintPoint.
            const int sampleCount = 2000;
            int inTheLeftOfTheSquare = 0;
            int inTheRightOfTheSquare = 0;
            int inTheColumn = 0;

            PolygonRegion squareAndColumn;
            squareAndColumn.SetRandomSource(*_randomSource);
            squareAndColumn.AddCorner(Vector2(0.0f, 0.0f));
            squareAndColumn.AddCorner(Vector2(10.0f, 0.0f));
            squareAndColumn.AddCorner(Vector2(10.0f, 10.0f));
            squareAndColumn.AddCorner(Vector2(5.0f, 10.0f));
            squareAndColumn.AddCorner(Vector2(5.0f, 20.0f));
            squareAndColumn.AddCorner(Vector2(0.0f, 20.0f));

            for (int sampleIndex = 0; sampleIndex < sampleCount; sampleIndex++)
            {
                // Port only: the local the C# declares inside the call as out Vector3 position.
                Vector3 position;
                squareAndColumn.TryGetRandomPosition(position);

                inTheColumn += position.GetZ() >= 10.0f ? 1 : 0;
                inTheLeftOfTheSquare += position.GetZ() < 10.0f && position.GetX() < 5.0f ? 1 : 0;
                inTheRightOfTheSquare += position.GetZ() < 10.0f && position.GetX() >= 5.0f ? 1 : 0;
            }

            // Port: each share is taken into a local, since Is.InRange compares the one value with both bounds.
            float inTheLeftOfTheSquareShare = static_cast<float>(inTheLeftOfTheSquare) / static_cast<float>(sampleCount);
            float inTheRightOfTheSquareShare = static_cast<float>(inTheRightOfTheSquare) / static_cast<float>(sampleCount);
            float inTheColumnShare = static_cast<float>(inTheColumn) / static_cast<float>(sampleCount);
            CHECK_MESSAGE((inTheLeftOfTheSquareShare >= 0.28f && inTheLeftOfTheSquareShare <= 0.39f),
                          "in the square's left half");
            CHECK_MESSAGE((inTheRightOfTheSquareShare >= 0.28f && inTheRightOfTheSquareShare <= 0.39f),
                          "in the square's right half");
            CHECK_MESSAGE((inTheColumnShare >= 0.28f && inTheColumnShare <= 0.39f), "in the column");
        }

        TEST_CASE_FIXTURE(PolygonRegionSpec, "ReportsNoPositionWhenEveryGuessMisses")
        {
            // A source that always gives 0.9 guesses (9, 9) in the bounds from (0, 0) to (10, 10), the missing quarter, so
            // every attempt misses and the search has to give up.
            // Port only: the source the C# makes with new in the assignment, which the fixture owns, since the polygon
            // only refers to it.
            _highRoll = std::make_unique<FixedRandomSource>(0.9f);
            _polygon->SetRandomSource(*_highRoll);

            // Port only: the local the C# discards as out _.
            Vector3 position;
            CHECK(_polygon->TryGetRandomPosition(position) == false);
        }

        TEST_CASE_FIXTURE(PolygonRegionSpec, "ContainsNothingWithFewerThanThreeCorners")
        {
            Vector2 lineStart(0.0f, 0.0f);
            Vector2 lineEnd(10.0f, 0.0f);
            Vector3 onTheLine(5.0f, 0.0f, 0.0f);

            PolygonRegion line;
            line.SetRandomSource(*_randomSource);
            line.AddCorner(lineStart);
            line.AddCorner(lineEnd);

            // Port only: the local the C# discards as out _.
            Vector3 position;
            CHECK(line.IsInRegion(onTheLine) == false);
            CHECK(line.TryGetRandomPosition(position) == false);
        }

        TEST_CASE_FIXTURE(PolygonRegionSpec, "ContainsTheSegmentOfCornersInALine")
        {
            // Every guess inside the bounds of three corners along X lies on their line, so the first guess is kept.
            Vector2 lineStart(0.0f, 0.0f);
            Vector2 lineMiddle(5.0f, 0.0f);
            Vector2 lineEnd(10.0f, 0.0f);
            Vector3 onTheLine(2.0f, 0.0f, 0.0f);
            Vector3 atTheEndOfTheLine(10.0f, 0.0f, 0.0f);
            Vector3 besideTheLine(2.0f, 0.0f, 1.0f);
            Vector3 pastTheEndOfTheLine(11.0f, 0.0f, 0.0f);
            Vector3 firstGuess(5.3889074f, 0.0f, 0.0f);

            PolygonRegion line;
            line.SetRandomSource(*_randomSource);
            line.AddCorner(lineStart);
            line.AddCorner(lineMiddle);
            line.AddCorner(lineEnd);

            // Port only: the local the C# declares inside the call as out Vector3 sample.
            Vector3 sample;
            bool wasSampled = line.TryGetRandomPosition(sample);

            CHECK(line.IsInRegion(onTheLine) == true);
            CHECK(line.IsInRegion(atTheEndOfTheLine) == true);
            CHECK(line.IsInRegion(besideTheLine) == false);
            CHECK(line.IsInRegion(pastTheEndOfTheLine) == false);
            CHECK(wasSampled == true);
            CHECK(sample == firstGuess);
            CHECK(line.IsInRegion(sample) == true);
        }

        TEST_CASE_FIXTURE(PolygonRegionSpec, "ContainsThePlaceOfCornersAllAtOnePlace")
        {
            // Every edge between corners at one place has no length, so its nearest point is that place. Measured along
            // an edge of no length, the fraction would be zero over zero, which is not a number, and nothing would be held.
            Vector2 onePlace(2.0f, 3.0f);
            Vector3 atThatPlace(2.0f, 0.0f, 3.0f);
            Vector3 twoMillimetersAway(2.002f, 0.0f, 3.0f);

            PolygonRegion point;
            point.AddCorner(onePlace);
            point.AddCorner(onePlace);
            point.AddCorner(onePlace);

            CHECK(point.IsInRegion(atThatPlace) == true);
            CHECK(point.IsInRegion(twoMillimetersAway) == false);
        }

        TEST_CASE_FIXTURE(PolygonRegionSpec, "MirrorsUnderANegativeScale")
        {
            // A Scale of -1 along its right mirrors the L, so its lower right quarter lies left of Origin. (-8, 0, 2) comes
            // in at (8, 0, 2), inside that quarter. (8, 0, 2) comes in at (-8, 0, 2), outside the L, though a Scale read as
            // its size would hold it.
            Vector3 inTheMirroredQuarter(-8.0f, 0.0f, 2.0f);
            Vector3 whereTheQuarterLiesUnmirrored(8.0f, 0.0f, 2.0f);

            PolygonRegion mirrored;
            mirrored.SetScale(Vector3(-1.0f, 1.0f, 1.0f));
            RegionSpecHelpers::AddLShapedFootprint(mirrored);

            CHECK(mirrored.IsInRegion(inTheMirroredQuarter) == true);
            CHECK(mirrored.IsInRegion(whereTheQuarterLiesUnmirrored) == false);
        }

        TEST_CASE_FIXTURE(PolygonRegionSpec, "LoadsItsCornersFromCornerElements")
        {
            constexpr std::string_view snippet =
                "<Region Type=\"Polygon\">\n"
                "    <Corner Position=\"(0, 0)\"/>\n"
                "    <Corner Position=\"(10, 0)\"/>\n"
                "    <Corner Position=\"(0, 10)\"/>\n"
                "</Region>";
            // Port: the parsed snippet holds the creation data and the node and factory set it points at.
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;

            PolygonRegion loaded;

            CHECK(loaded.Init(creationData) == true);
            CHECK(loaded.GetCorners().size() == 3);
            CHECK(loaded.IsInRegion(Vector3(2.0f, 0.0f, 2.0f)) == true);
            CHECK_MESSAGE(loaded.IsInRegion(Vector3(9.0f, 0.0f, 9.0f)) == false, "beyond the diagonal edge");
            CHECK(_logSink->GetEntries().empty());
        }

        TEST_CASE_FIXTURE(PolygonRegionSpec, "RefusesAFootprintWithoutArea")
        {
            constexpr std::string_view snippet =
                "<Region Type=\"Polygon\">\n"
                "    <Corner Position=\"(0, 0)\"/>\n"
                "    <Corner Position=\"(10, 0)\"/>\n"
                "</Region>";
            // Port: the parsed snippet holds the creation data and the node and factory set it points at.
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;

            // The factory refuses the short slot after Init returns true, so the test loads through the factory rather
            // than calling Init.
            // Port only: the local the C# declares inside the call as out RegionBase? loaded.
            std::unique_ptr<RegionBase> loaded;
            bool wasCreated = creationData.GetFactories().GetRegions().TryCreate(creationData, loaded);

            CHECK(wasCreated == false);
            CHECK(loaded == nullptr);
            CHECK(_logSink->GetEntries() ==
                  StringList{
                      "Error guard.xml Line 1, the Region element has fewer than 3 Corner elements",
                  });
        }
    }
}

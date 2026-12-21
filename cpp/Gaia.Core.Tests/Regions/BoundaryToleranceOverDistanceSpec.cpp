#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <memory>
#include <span>
#include <string>
#include <vector>

#include <doctest.h>

#include <Porting/Invariant.h>
#include <Regions/BoxRegion.h>
#include <Regions/PolygonRegion.h>
#include <Regions/RectangleRegion.h>
#include <Regions/RegionBase.h>
#include <Regions/SphereRegion.h>
#include <Spatial/Rotation.h>
#include <Spatial/Transform.h>
#include <Spatial/Vector2.h>
#include <Spatial/Vector3.h>

namespace Gaia::Core::Tests::Regions
{
    using Gaia::Core::Porting::FormatInvariant;
    using Gaia::Core::Regions::BoxRegion;
    using Gaia::Core::Regions::PolygonRegion;
    using Gaia::Core::Regions::RectangleRegion;
    using Gaia::Core::Regions::RegionBase;
    using Gaia::Core::Regions::SphereRegion;
    using Gaia::Core::Spatial::Rotation;
    using Gaia::Core::Spatial::Transform;
    using Gaia::Core::Spatial::Vector2;
    using Gaia::Core::Spatial::Vector3;

    /// <summary>
    ///     Covers how far from the world's origin <see cref="RegionBase.BoundaryTolerance" /> holds a shape's boundary,
    ///     at fixed places worked out in float, so a change that lets a point there drift past the tolerance fails here.
    /// </summary>
    /// <remarks>
    ///     <para>
    ///         Each shape reaches less than 500 meters from its own origin, the size the tolerance's remarks give its reach
    ///         for. Each test places two or three of a box, a ball, a footprint and a rectangle at one distance and carries
    ///         points exactly on their boundaries out to the world through <see cref="Transform.ToWorld(Vector3)" />. Every
    ///         one of them must count as inside, and a point 2 millimeters out from the boundary in the world must count as
    ///         outside.
    ///     </para>
    ///     <para>
    ///         A float's step doubles with each doubling of the distance from the world's origin, and the most a point can
    ///         move on its way out to the world and back grows with it. Each test's comment gives the step there and how far
    ///         its worst point comes back past the boundary. A smaller tolerance, or a transform that rounds a point there
    ///         past the tolerance, fails the test.
    ///     </para>
    ///     <para>
    ///         Each test also brings every point back through the same placement and holds the worst of them under about one
    ///         and a half times how far it comes back today, so a transform that loses precision fails here before any point
    ///         passes the tolerance. Rewriting the transform's arithmetic in ways that are equal in exact arithmetic, adding a
    ///         dot product's terms in another order, fusing its multiplies, or writing the turn's diagonal another way, moved
    ///         these worst points up by at most 0.015 millimeters on October 11, 2026, where taking each dot product before
    ///         subtracting the origin doubled the turned ones. A test that fails only its limit after such a rewrite is
    ///         measured again, and its limit and comment brought up to date.
    ///     </para>
    /// </remarks>
    class BoundaryToleranceOverDistanceSpec
    {
    protected:
        // Port only: the C# tuple of OnTheBoundary and Outward, as a struct of the same two names.
        struct WayOut
        {
            Vector3 OnTheBoundary;
            Vector3 Outward;
        };

        /// <summary>
        ///     The turn <see cref="Rotation.FromEulerAngles" /> gives for (20, 35, 10),
        ///     <see cref="RegionSpecHelpers.AwkwardTurn" />, written as its four components so the tests do not depend on the
        ///     platform's sine.
        /// </summary>
        static constexpr Rotation Turned = Rotation(0.19079109f, 0.28057653f, 0.029840775f, 0.9402048f);

        /// <summary>
        ///     The box's extents, about 401 meters to a corner. Its X and Z extents are floats whose last bits lie below a
        ///     float's step 32 kilometers out, chosen so the box's faces along X and Z round outward there on their way out to the
        ///     world, by about 0.7 millimeters.
        /// </summary>
        static constexpr Vector3 BoxExtents = Vector3(320.3704f, 25.13f, 240.6106f);

        /// <summary>
        ///     A fifteenth of the ball's radius, about 29.9 meters, the radius about 448.5 meters. Fifteen times it, and
        ///     every other whole number of it used here, is exactly a float, so each point below lies exactly on the ball's
        ///     surface. Its last bits lie below a float's step 16 kilometers out, so those points round on their way out to the
        ///     world there.
        /// </summary>
        static constexpr float BallUnit = 29.9000244140625f;

        /// <summary>
        ///     A quarter of the footprint's width along its own X, about 160 meters, chosen as BallUnit is, so the points
        ///     below lie exactly on the footprint's slanted edge and round on their way out to the world.
        /// </summary>
        static constexpr float FootprintUnit = 159.9000244140625f;

        /// <summary>The box's eight corners, the middle of each of its six faces, and four points elsewhere on its faces.</summary>
        /// <remarks>
        ///     Port: reached through a function holding it as a local static, since it is built by BoxBoundaryPoints, which
        ///     is declared below it.
        /// </remarks>
        static const std::array<Vector3, 18>& BoxBoundary()
        {
            static const std::array<Vector3, 18> boxBoundary =
                BoxBoundaryPoints(BoxExtents.GetX(), BoxExtents.GetY(), BoxExtents.GetZ());
            return boxBoundary;
        }

        /// <summary>The middle of each of the box's six faces, with the way out of it.</summary>
        /// <remarks>
        ///     Port: reached through a function holding it as a local static, since its points read the box's extents
        ///     through Vector3's getters, which are not constexpr.
        /// </remarks>
        static const std::array<WayOut, 6>& BoxWaysOut()
        {
            static const std::array<WayOut, 6> boxWaysOut = {
                WayOut{Vector3(BoxExtents.GetX(), 0.0f, 0.0f), Vector3(1.0f, 0.0f, 0.0f)},
                WayOut{Vector3(-BoxExtents.GetX(), 0.0f, 0.0f), Vector3(-1.0f, 0.0f, 0.0f)},
                WayOut{Vector3(0.0f, BoxExtents.GetY(), 0.0f), Vector3(0.0f, 1.0f, 0.0f)},
                WayOut{Vector3(0.0f, -BoxExtents.GetY(), 0.0f), Vector3(0.0f, -1.0f, 0.0f)},
                WayOut{Vector3(0.0f, 0.0f, BoxExtents.GetZ()), Vector3(0.0f, 0.0f, 1.0f)},
                WayOut{Vector3(0.0f, 0.0f, -BoxExtents.GetZ()), Vector3(0.0f, 0.0f, -1.0f)},
            };
            return boxWaysOut;
        }

        /// <summary>
        ///     Points of the ball's surface where its axes meet it and in between, each made of three whole numbers of
        ///     BallUnit whose squares add to 15 squared.
        /// </summary>
        static constexpr std::array<Vector3, 12> BallBoundary = {
            Vector3(15.0f * BallUnit, 0.0f, 0.0f), Vector3(0.0f, 15.0f * BallUnit, 0.0f), Vector3(0.0f, 0.0f, -15.0f * BallUnit),
            Vector3(9.0f * BallUnit, 12.0f * BallUnit, 0.0f), Vector3(0.0f, -9.0f * BallUnit, 12.0f * BallUnit),
            Vector3(-12.0f * BallUnit, 0.0f, -9.0f * BallUnit), Vector3(5.0f * BallUnit, 10.0f * BallUnit, 10.0f * BallUnit),
            Vector3(-10.0f * BallUnit, 5.0f * BallUnit, -10.0f * BallUnit), Vector3(10.0f * BallUnit, -10.0f * BallUnit, 5.0f * BallUnit),
            Vector3(2.0f * BallUnit, -11.0f * BallUnit, 10.0f * BallUnit), Vector3(-14.0f * BallUnit, 5.0f * BallUnit, 2.0f * BallUnit),
            Vector3(11.0f * BallUnit, 2.0f * BallUnit, -10.0f * BallUnit),
        };

        /// <summary>Five points of the ball's surface, with the way out of it there.</summary>
        /// <remarks>
        ///     Port: reached through a function holding it as a local static, since its ways out divide a Vector3, which
        ///     is not constexpr.
        /// </remarks>
        static const std::array<WayOut, 5>& BallWaysOut()
        {
            static const std::array<WayOut, 5> ballWaysOut = {
                WayOut{Vector3(15.0f * BallUnit, 0.0f, 0.0f), Vector3(1.0f, 0.0f, 0.0f)},
                WayOut{Vector3(0.0f, 15.0f * BallUnit, 0.0f), Vector3(0.0f, 1.0f, 0.0f)},
                WayOut{Vector3(9.0f * BallUnit, 12.0f * BallUnit, 0.0f), Vector3(9.0f, 12.0f, 0.0f) / 15.0f},
                WayOut{Vector3(-12.0f * BallUnit, 0.0f, -9.0f * BallUnit), Vector3(-12.0f, 0.0f, -9.0f) / 15.0f},
                WayOut{Vector3(-14.0f * BallUnit, 5.0f * BallUnit, 2.0f * BallUnit), Vector3(-14.0f, 5.0f, 2.0f) / 15.0f},
            };
            return ballWaysOut;
        }

        /// <summary>The footprint's three corners, in its own coordinates, where the plane's Y is local Z.</summary>
        static constexpr std::array<Vector3, 3> FootprintCorners = {
            Vector3(-2.0f * FootprintUnit, 0.0f, -1.5f * FootprintUnit), Vector3(2.0f * FootprintUnit, 0.0f, -1.5f * FootprintUnit),
            Vector3(-2.0f * FootprintUnit, 0.0f, 1.5f * FootprintUnit),
        };

        /// <summary>
        ///     Points of the footprint's two edges along its own axes, away from its corners, in the shape's own coordinates,
        ///     where the plane's Y is local Z.
        /// </summary>
        static constexpr std::array<Vector3, 6> FootprintEdgesAlongItsAxes = {
            Vector3(-FootprintUnit, 0.0f, -1.5f * FootprintUnit), Vector3(0.0f, 0.0f, -1.5f * FootprintUnit),
            Vector3(FootprintUnit, 0.0f, -1.5f * FootprintUnit), Vector3(-2.0f * FootprintUnit, 0.0f, -0.75f * FootprintUnit),
            Vector3(-2.0f * FootprintUnit, 0.0f, 0.0f), Vector3(-2.0f * FootprintUnit, 0.0f, 0.75f * FootprintUnit),
        };

        /// <summary>A quarter and three quarters of the way along the footprint's slanted edge.</summary>
        static constexpr std::array<Vector3, 2> FootprintSlantedEdge = {
            Vector3(FootprintUnit, 0.0f, -0.75f * FootprintUnit), Vector3(-FootprintUnit, 0.0f, 0.75f * FootprintUnit),
        };

        /// <summary>A point of each of the footprint's two edges along its own axes, with the way out of it there.</summary>
        static constexpr std::array<WayOut, 2> FootprintWaysOutAlongItsAxes = {
            WayOut{Vector3(-FootprintUnit, 0.0f, -1.5f * FootprintUnit), Vector3(0.0f, 0.0f, -1.0f)},
            WayOut{Vector3(-2.0f * FootprintUnit, 0.0f, 0.75f * FootprintUnit), Vector3(-1.0f, 0.0f, 0.0f)},
        };

        /// <summary>
        ///     The rectangle's four corners, the middle of each of its four edges, and two points elsewhere on them, its half
        ///     width and half depth the box's X and Z extents, in its own coordinates, where the plane's Y is local Z.
        /// </summary>
        /// <remarks>
        ///     Port: reached through a function holding it as a local static, since its points read the box's extents
        ///     through Vector3's getters, which are not constexpr.
        /// </remarks>
        static const std::array<Vector3, 10>& RectangleBoundary()
        {
            static const std::array<Vector3, 10> rectangleBoundary = {
                Vector3(-BoxExtents.GetX(), 0.0f, -BoxExtents.GetZ()), Vector3(BoxExtents.GetX(), 0.0f, -BoxExtents.GetZ()),
                Vector3(-BoxExtents.GetX(), 0.0f, BoxExtents.GetZ()),
                Vector3(BoxExtents.GetX(), 0.0f, BoxExtents.GetZ()), Vector3(BoxExtents.GetX(), 0.0f, 0.0f), Vector3(-BoxExtents.GetX(), 0.0f, 0.0f),
                Vector3(0.0f, 0.0f, BoxExtents.GetZ()), Vector3(0.0f, 0.0f, -BoxExtents.GetZ()), Vector3(BoxExtents.GetX(), 0.0f, -153.9f),
                Vector3(-87.3f, 0.0f, BoxExtents.GetZ()),
            };
            return rectangleBoundary;
        }

        /// <summary>The middle of each of the rectangle's four edges, with the way out of it.</summary>
        /// <remarks>
        ///     Port: reached through a function holding it as a local static, since its points read the box's extents
        ///     through Vector3's getters, which are not constexpr.
        /// </remarks>
        static const std::array<WayOut, 4>& RectangleWaysOut()
        {
            static const std::array<WayOut, 4> rectangleWaysOut = {
                WayOut{Vector3(BoxExtents.GetX(), 0.0f, 0.0f), Vector3(1.0f, 0.0f, 0.0f)},
                WayOut{Vector3(-BoxExtents.GetX(), 0.0f, 0.0f), Vector3(-1.0f, 0.0f, 0.0f)},
                WayOut{Vector3(0.0f, 0.0f, BoxExtents.GetZ()), Vector3(0.0f, 0.0f, 1.0f)},
                WayOut{Vector3(0.0f, 0.0f, -BoxExtents.GetZ()), Vector3(0.0f, 0.0f, -1.0f)},
            };
            return rectangleWaysOut;
        }

        /// <summary>The two points of the footprint's slanted edge, with the way out of it, square to the edge.</summary>
        static constexpr std::array<WayOut, 2> FootprintWaysOutOfTheSlantedEdge = {
            WayOut{Vector3(FootprintUnit, 0.0f, -0.75f * FootprintUnit), Vector3(0.6f, 0.0f, 0.8f)},
            WayOut{Vector3(-FootprintUnit, 0.0f, 0.75f * FootprintUnit), Vector3(0.6f, 0.0f, 0.8f)},
        };

        /// <summary>The box's points on its boundary, built from its extents.</summary>
        static std::array<Vector3, 18> BoxBoundaryPoints(float x, float y, float z)
        {
            return std::array<Vector3, 18>{
                Vector3(-x, -y, -z), Vector3(x, -y, -z), Vector3(-x, y, -z), Vector3(x, y, -z), Vector3(-x, -y, z), Vector3(x, -y, z),
                Vector3(-x, y, z), Vector3(x, y, z), Vector3(x, 0.0f, 0.0f), Vector3(-x, 0.0f, 0.0f), Vector3(0.0f, y, 0.0f), Vector3(0.0f, -y, 0.0f),
                Vector3(0.0f, 0.0f, z), Vector3(0.0f, 0.0f, -z), Vector3(x, 11.7f, -153.9f), Vector3(-87.3f, y, 201.6f),
                Vector3(233.1f, -18.4f, -z), Vector3(-x, -7.25f, 66.6f),
            };
        }

        static std::unique_ptr<BoxRegion> Box()
        {
            auto box = std::make_unique<BoxRegion>();
            box->SetExtents(BoxExtents);
            return box;
        }

        static std::unique_ptr<SphereRegion> Ball()
        {
            auto ball = std::make_unique<SphereRegion>();
            ball->SetRadius(15.0f * BallUnit);
            return ball;
        }

        /// <summary>
        ///     A right triangle whose two short edges lie along its own axes and whose slanted edge passes through its own
        ///     origin, each of its corners about 400 meters from that origin.
        /// </summary>
        static std::unique_ptr<PolygonRegion> Footprint()
        {
            auto footprint = std::make_unique<PolygonRegion>();

            footprint->AddCorner(Vector2(-2.0f * FootprintUnit, -1.5f * FootprintUnit));
            footprint->AddCorner(Vector2(2.0f * FootprintUnit, -1.5f * FootprintUnit));
            footprint->AddCorner(Vector2(-2.0f * FootprintUnit, 1.5f * FootprintUnit));

            return footprint;
        }

        /// <summary>A rectangle with the box's X and Z extents as its half width and half depth.</summary>
        static std::unique_ptr<RectangleRegion> Rectangle()
        {
            auto rectangle = std::make_unique<RectangleRegion>();
            rectangle->SetExtents(Vector2(BoxExtents.GetX(), BoxExtents.GetZ()));
            return rectangle;
        }

        // Port only: double.Max, written out in .NET's order of tests, as Porting::Max is for MathF.Max, so a NaN reaches
        // the result as it does in the C#, where std::max drops a NaN that comes second.
        static double DoubleMax(double first, double second)
        {
            if (first != second)
            {
                if (!std::isnan(first))
                {
                    return second < first ? first : second;
                }

                return first;
            }

            return std::signbit(second) ? first : second;
        }

        // Port only: double.Min, written out in .NET's order of tests, as Porting::Min is for MathF.Min, so a NaN reaches
        // the result as it does in the C#, where std::min drops a NaN that comes second.
        static double DoubleMin(double first, double second)
        {
            if (first != second)
            {
                if (!std::isnan(first))
                {
                    return first < second ? first : second;
                }

                return first;
            }

            return std::signbit(first) ? first : second;
        }

        /// <summary>How far a point in the box's own coordinates lies past its boundary along any one axis, in meters.</summary>
        static double PastTheBox(Vector3 local)
        {
            // Port: each float is widened to double before its absolute value is taken, as double.Abs takes it.
            double alongX = std::fabs(static_cast<double>(local.GetX())) - BoxExtents.GetX();
            double alongY = std::fabs(static_cast<double>(local.GetY())) - BoxExtents.GetY();
            double alongZ = std::fabs(static_cast<double>(local.GetZ())) - BoxExtents.GetZ();

            return DoubleMax(DoubleMax(alongX, alongY), alongZ);
        }

        /// <summary>How far a point in the ball's own coordinates lies past its surface, in meters.</summary>
        static double PastTheBall(Vector3 local)
        {
            double x = local.GetX();
            double y = local.GetY();
            double z = local.GetZ();

            return std::sqrt(x * x + y * y + z * z) - 15.0 * BallUnit;
        }

        /// <summary>How far a point in the rectangle's own coordinates lies past its boundary along either of its axes, in meters.</summary>
        static double PastTheRectangle(Vector3 local)
        {
            // Port: each float is widened to double before its absolute value is taken, as double.Abs takes it.
            return DoubleMax(std::fabs(static_cast<double>(local.GetX())) - BoxExtents.GetX(),
                             std::fabs(static_cast<double>(local.GetZ())) - BoxExtents.GetZ());
        }

        /// <summary>
        ///     How far a point in the footprint's own coordinates lies past its boundary, in meters. Outside, it is the
        ///     point's distance from the nearest point of the nearest edge, as the footprint measures it, and inside, that
        ///     distance taken as less than 0.
        /// </summary>
        static double PastTheFootprint(Vector3 local)
        {
            // Port only: the C# tuple of X and Z, as a struct of the same two names.
            struct Corner
            {
                double X;
                double Z;
            };
            const Corner corners[] = {
                {-2.0 * FootprintUnit, -1.5 * FootprintUnit}, {2.0 * FootprintUnit, -1.5 * FootprintUnit},
                {-2.0 * FootprintUnit, 1.5 * FootprintUnit},
            };
            double nearest = std::numeric_limits<double>::max();
            bool isInside = true;

            for (int i = 0; i < static_cast<int>(std::size(corners)); i++)
            {
                auto [startX, startZ] = corners[static_cast<std::size_t>(i)];
                auto [endX, endZ] = corners[static_cast<std::size_t>((i + 1) % static_cast<int>(std::size(corners)))];
                double edgeX = endX - startX;
                double edgeZ = endZ - startZ;
                double pointX = local.GetX() - startX;
                double pointZ = local.GetZ() - startZ;
                double along = std::clamp((pointX * edgeX + pointZ * edgeZ) / (edgeX * edgeX + edgeZ * edgeZ), 0.0, 1.0);
                double offX = pointX - along * edgeX;
                double offZ = pointZ - along * edgeZ;

                // The corners run counterclockwise, so the inside lies to the left of every edge.
                isInside &= edgeX * pointZ - edgeZ * pointX >= 0.0;
                nearest = DoubleMin(nearest, std::sqrt(offX * offX + offZ * offZ));
            }

            return isInside ? -nearest : nearest;
        }

        /// <summary>
        ///     Asserts that the box, the ball and the footprint each hold their boundary at the place and turn given, their
        ///     worst points within the limit.
        /// </summary>
        static void AssertEveryShapeHoldsItsBoundary(Vector3 origin, Rotation rotation, double limit)
        {
            AssertItsBoundaryHolds(*Box(), PastTheBox, origin, rotation, BoxBoundary(), BoxWaysOut(), limit);
            AssertItsBoundaryHolds(*Ball(), PastTheBall, origin, rotation, BallBoundary, BallWaysOut(), limit);
            AssertItsBoundaryHolds(*Footprint(), PastTheFootprint, origin, rotation,
                                   Concat(Concat(FootprintCorners, FootprintEdgesAlongItsAxes), FootprintSlantedEdge),
                                   Concat(FootprintWaysOutAlongItsAxes, FootprintWaysOutOfTheSlantedEdge), limit);
        }

        /// <summary>
        ///     Places the region, carries each point of its boundary out to the world, and asserts that it is inside, that
        ///     brought back through the same placement the worst of them lies no farther past the boundary than the limit, and
        ///     that the position 2 millimeters out in the world from each point given with a way out is outside.
        /// </summary>
        /// <param name="region">The region to place.</param>
        /// <param name="pastItsBoundary">How far a point in the region's own coordinates lies past its boundary, in meters.</param>
        /// <param name="origin">Where to place it.</param>
        /// <param name="rotation">How to turn it.</param>
        /// <param name="onTheBoundary">Points exactly on its boundary, in its own coordinates.</param>
        /// <param name="waysOut">
        ///     Points on its boundary, each with the way out of the region from it, one unit long and square to
        ///     the boundary there, in its own coordinates.
        /// </param>
        /// <param name="limit">How far past the boundary, in millimeters, the worst point may come back.</param>
        static void AssertItsBoundaryHolds(
            RegionBase& region,
            double (&pastItsBoundary)(Vector3),
            Vector3 origin,
            Rotation rotation,
            std::span<const Vector3> onTheBoundary,
            std::span<const WayOut> waysOut,
            double limit)
        {
            region.SetOrigin(origin);
            region.SetRotation(rotation);

            Transform placement(origin, rotation);
            Transform turn(Vector3::Zero, rotation);
            std::string shape(region.GetTypeName());
            double worst = std::numeric_limits<double>::lowest();

            for (Vector3 point : onTheBoundary)
            {
                Vector3 inTheWorld = placement.ToWorld(point);

                CHECK_MESSAGE(region.IsInRegion(inTheWorld) == true,
                              (shape + ", " + point.ToString() + " is on the boundary, carried out to " +
                               inTheWorld.ToString()));

                worst = DoubleMax(worst, pastItsBoundary(placement.ToLocal(inTheWorld)));
            }

            // Port: the worst point's distance is written with FormatInvariant, the shortest text that reads back to it,
            // where the C# writes it with three decimals, F3.
            CHECK_MESSAGE(worst * 1000.0 <= limit,
                          (shape + ", its worst point comes back " + FormatInvariant(worst * 1000.0) +
                           " mm past its boundary, over the limit of " + FormatInvariant(limit) + " mm"));

            for (const auto& [point, outward] : waysOut)
            {
                Vector3 twoMillimetersOut = placement.ToWorld(point) + turn.ToWorld(outward) * 0.002f;

                CHECK_MESSAGE(region.IsInRegion(twoMillimetersOut) == false,
                              (shape + ", two millimeters out from " + point.ToString() + ", at " +
                               twoMillimetersOut.ToString()));
            }
        }

        // Port only: what Enumerable.Concat gives, the first list's items and then the second's, as one vector.
        template <typename First, typename Second>
        static std::vector<typename First::value_type> Concat(const First& first, const Second& second)
        {
            std::vector<typename First::value_type> joined(first.begin(), first.end());
            joined.insert(joined.end(), second.begin(), second.end());
            return joined;
        }
    };

    TEST_SUITE("BoundaryToleranceOverDistanceSpec")
    {
        TEST_CASE_FIXTURE(BoundaryToleranceOverDistanceSpec, "HoldsATurnedBoundaryAHundredMetersFromTheWorldsOrigin")
        {
            // About 100 meters out, with every coordinate under about 470 meters, a float's step is about 0.03 mm. The
            // worst point here comes back 0.03 mm past its boundary, leaving almost all of the 1 mm tolerance, and is held
            // under 0.05 mm.
            AssertEveryShapeHoldsItsBoundary(Vector3(70.37f, 5.3f, -70.81f), Turned, 0.05);
        }

        TEST_CASE_FIXTURE(BoundaryToleranceOverDistanceSpec, "HoldsATurnedBoundaryAKilometerFromTheWorldsOrigin")
        {
            // About 1 kilometer out, with every coordinate under about 1.1 kilometers, a float's step is about 0.12 mm. The
            // worst point here comes back 0.06 mm past its boundary, 0.94 mm inside the tolerance, and is held under
            // 0.10 mm.
            AssertEveryShapeHoldsItsBoundary(Vector3(707.37f, 10.3f, -707.81f), Turned, 0.10);
        }

        TEST_CASE_FIXTURE(BoundaryToleranceOverDistanceSpec, "HoldsATurnedBoundaryFourKilometersFromTheWorldsOrigin")
        {
            // About 4 kilometers out, with every coordinate under about 3.2 kilometers, a float's step is about 0.24 mm.
            // The worst point here comes back 0.23 mm past its boundary, 0.77 mm inside the tolerance, and is held under
            // 0.34 mm.
            AssertEveryShapeHoldsItsBoundary(Vector3(2828.37f, 15.3f, -2828.81f), Turned, 0.34);
        }

        TEST_CASE_FIXTURE(BoundaryToleranceOverDistanceSpec, "HoldsATurnedBoundaryJustInsideEightKilometersFromTheWorldsOrigin")
        {
            // About 7.8 kilometers out, with every coordinate under 8,192 meters, a float's step is about 0.49 mm. The
            // worst point here comes back 0.41 mm past its boundary, 0.59 mm inside the tolerance, and is held under
            // 0.62 mm. Past 8,192 meters the step doubles to about 1 mm, and a point of a turned shape can come back past
            // the tolerance.
            AssertEveryShapeHoldsItsBoundary(Vector3(5500.37f, 20.3f, -5500.81f), Turned, 0.62);
        }

        TEST_CASE_FIXTURE(BoundaryToleranceOverDistanceSpec, "HoldsARoundOrSlantedBoundaryUnturnedSixteenKilometersFromTheWorldsOrigin")
        {
            // About 16 kilometers out, with every coordinate under 16,384 meters, a float's step is about 0.98 mm.
            // Unturned, each coordinate rounds by at most half a step, and a round or slanted boundary, or a footprint's
            // corner, takes the rounding of two or three coordinates together. The worst point here comes back 0.39 mm past
            // its boundary, 0.61 mm inside the tolerance, and is held under 0.59 mm. Past 16,384 meters the step doubles to
            // about 2 mm, and a round or slanted boundary, or a footprint's corner, can come back past the tolerance.
            Vector3 origin(11300.37f, 25.3f, -11300.81f);
            const double limit = 0.59;

            AssertItsBoundaryHolds(*Ball(), PastTheBall, origin, Rotation::Identity, BallBoundary, BallWaysOut(), limit);
            AssertItsBoundaryHolds(*Footprint(), PastTheFootprint, origin, Rotation::Identity,
                                   Concat(Concat(FootprintCorners, FootprintEdgesAlongItsAxes), FootprintSlantedEdge),
                                   Concat(FootprintWaysOutAlongItsAxes, FootprintWaysOutOfTheSlantedEdge), limit);
        }

        TEST_CASE_FIXTURE(BoundaryToleranceOverDistanceSpec, "HoldsAFaceAlongItsAxesUnturnedThirtyTwoKilometersFromTheWorldsOrigin")
        {
            // About 32 kilometers out, with every coordinate under 32,768 meters, a float's step is about 1.95 mm.
            // Unturned, each coordinate rounds by at most half a step, 0.98 mm. A box and a rectangle compare one axis at a
            // time and take each coordinate's rounding alone, so they hold their whole boundaries as far as 32,768 meters
            // and no farther, and so does a footprint's edge along its axes, away from its corners. At a footprint's corner
            // the rounding of two coordinates adds up, to as much as about 1.4 mm, so its corners are left out here, and a
            // footprint holds only to about 16 kilometers. The worst point here comes back 0.73 mm past its boundary,
            // 0.27 mm inside the tolerance, and is held under 0.9 mm, since one and a half times it would pass the
            // tolerance. A point 2 mm out along X or Z is about one step out here, and comes back at least 1.5 mm out.
            Vector3 origin(22600.37f, 30.3f, -22600.81f);
            const double limit = 0.9;

            AssertItsBoundaryHolds(*Box(), PastTheBox, origin, Rotation::Identity, BoxBoundary(), BoxWaysOut(), limit);
            AssertItsBoundaryHolds(*Rectangle(), PastTheRectangle, origin, Rotation::Identity, RectangleBoundary(),
                                   RectangleWaysOut(), limit);
            AssertItsBoundaryHolds(*Footprint(), PastTheFootprint, origin, Rotation::Identity, FootprintEdgesAlongItsAxes,
                                   FootprintWaysOutAlongItsAxes, limit);
        }
    }
}

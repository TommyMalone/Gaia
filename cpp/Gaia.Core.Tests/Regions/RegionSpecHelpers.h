#pragma once

#include <array>
#include <vector>

#include <Regions/PolygonRegionBase.h>
#include <Regions/RegionBase.h>
#include <Spatial/Rotation.h>
#include <Spatial/Vector2.h>
#include <Spatial/Vector3.h>

namespace Gaia::Core::Tests::Regions
{
    /// <summary>The asserts and builders the region specs share.</summary>
    class RegionSpecHelpers
    {
    public:
        // Port only: the deleted constructor, which keeps the class static as C# declares it.
        RegionSpecHelpers() = delete;

        /// <summary>How many random positions the sampling asserts draw.</summary>
        static constexpr int SampleCount = 50;

        /// <summary>
        ///     Where the boundary tests place a shape, about 5.5 kilometers from the world's origin, where a float's step is
        ///     half a millimeter. A point worked out onto a turned shape's boundary there comes back into the shape's own
        ///     coordinates up to about 0.7 millimeters to either side of it, so about half of them come back outside it.
        /// </summary>
        static constexpr Spatial::Vector3 FarFromTheWorldsOrigin = Spatial::Vector3(4321.09f, 0.0f, -3456.78f);

        /// <summary>The turn the boundary tests give a shape, so that none of its own axes lies along one of the world's.</summary>
        /// <remarks>
        ///     Port: reached through a function holding it as a local static, since Rotation.FromEulerAngles cannot run
        ///     before any code does.
        /// </remarks>
        static const Spatial::Rotation& AwkwardTurn();

        /// <summary>
        ///     The six corners of the L shaped footprint and the middle of each of its six edges, every one of them on its
        ///     boundary.
        /// </summary>
        static constexpr std::array<Spatial::Vector2, 12> LShapedFootprintBoundaryPoints = {
            Spatial::Vector2(0.0f, 0.0f),  Spatial::Vector2(10.0f, 0.0f), Spatial::Vector2(10.0f, 5.0f),
            Spatial::Vector2(5.0f, 5.0f),  Spatial::Vector2(5.0f, 10.0f), Spatial::Vector2(0.0f, 10.0f),
            Spatial::Vector2(5.0f, 0.0f),  Spatial::Vector2(10.0f, 2.5f), Spatial::Vector2(7.5f, 5.0f),
            Spatial::Vector2(5.0f, 7.5f),  Spatial::Vector2(2.5f, 10.0f), Spatial::Vector2(0.0f, 5.0f),
        };

        /// <summary>
        ///     Draws SampleCount random positions from the region and asserts that each lands inside, since that is the only
        ///     promise a random position makes.
        /// </summary>
        static void AssertEverySampleLandsInside(Core::Regions::RegionBase& region);

        /// <summary>
        ///     Places the region at FarFromTheWorldsOrigin, turned by AwkwardTurn, works out where each point of its boundary
        ///     lands in the world, and asserts that each of those positions is inside.
        /// </summary>
        /// <param name="region">The region to place, which is left where this puts it.</param>
        /// <param name="boundary">Points on the region's boundary, in its own coordinates.</param>
        static void AssertItsBoundaryHoldsFarFromTheWorldsOrigin(Core::Regions::RegionBase& region,
                                                                 const std::vector<Spatial::Vector3>& boundary);

        /// <summary>
        ///     Asserts that the region holds the position half a millimeter out from a point of its boundary and not the one
        ///     two millimeters out, where the region stands.
        /// </summary>
        /// <param name="region">The region, standing near the world's origin, where a float's step is far under 1 mm.</param>
        /// <param name="onTheBoundary">A point on the region's boundary, in its own coordinates.</param>
        /// <param name="outward">The way out of the region from that point, in its own coordinates, one unit long.</param>
        static void AssertItHoldsHalfAMillimeterOutButNotTwo(
            Core::Regions::RegionBase& region,
            Spatial::Vector3 onTheBoundary,
            Spatial::Vector3 outward);

        /// <summary>
        ///     Asserts that the region holds the position half a millimeter out in the world from a point of its boundary and
        ///     not the one two millimeters out, whatever its Scale, since the tolerance is a length in the world.
        /// </summary>
        /// <param name="region">The region, standing near the world's origin, where a float's step is far under 1 mm.</param>
        /// <param name="onTheBoundary">A point on the region's boundary, in its own coordinates.</param>
        /// <param name="outward">
        ///     The way out of the region from that point, along one of its own axes and square to the boundary
        ///     there, which it stays however the axes are scaled.
        /// </param>
        static void AssertItHoldsHalfAMillimeterOutInTheWorldButNotTwo(
            Core::Regions::RegionBase& region,
            Spatial::Vector3 onTheBoundary,
            Spatial::Vector3 outward);

        /// <summary>Asserts that two vectors are equal within a small tolerance, component by component.</summary>
        static void AssertNearly(Spatial::Vector3 actual, Spatial::Vector3 expected);

        /// <summary>Adds an L shaped footprint, a 10 by 10 square with its upper right quarter missing.</summary>
        static void AddLShapedFootprint(Core::Regions::PolygonRegionBase& region);
    };
}

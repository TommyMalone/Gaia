#pragma once

#include <vector>

#include "Regions/PlanarRegionBase.h"
#include "Spatial/Vector2.h"

namespace Gaia::Core::Regions
{
    /// <summary>
    ///     What <see cref="PolygonRegion" /> and <see cref="ExtrudedPolygonRegion" /> share, which is a footprint made of
    ///     corners in its own plane.
    /// </summary>
    /// <remarks>The footprint may be concave, which is what a polygon offers over a rectangle.</remarks>
    /// <seealso>"Modular AI", Section 8.5.6</seealso>
    /// <seealso>W. Randolph Franklin, PNPOLY, described at https://wrfranklin.org/Research/Short_Notes/pnpoly.html</seealso>
    class PolygonRegionBase : public PlanarRegionBase
    {
    private:
        /// <summary>The fewest corners that enclose any area at all.</summary>
        static constexpr int MinCornerCount = 3;

        // Pending loading: CornerBuilder.

        // Pending loading: PositionAttribute.

        // Pending loading: CornerSlot.

        std::vector<Spatial::Vector2> _corners;
        Spatial::Vector2 _boundsMax;
        Spatial::Vector2 _boundsMin;

    public:
        /// <summary>The corners of the footprint, in order around its edge, measured from Origin.</summary>
        const std::vector<Spatial::Vector2>& GetCorners() const;

        /// <summary>True once Corners has at least MinCornerCount entries.</summary>
        bool HasArea() const;

    protected:
        // Pending loading: LoadFootprint.

    public:
        /// <summary>Adds the next corner around the edge, widening the bounds to hold it.</summary>
        void AddCorner(Spatial::Vector2 corner);

    protected:
        // Pending loading: DescribeFootprint.

        /// <summary>Tests whether a point of the plane is inside the footprint.</summary>
        /// <remarks>
        ///     Nothing is inside a footprint with fewer than three corners. Otherwise a point on an edge or at a corner
        ///     counts as inside, and so does a point within 1 millimeter of one in the world, which absorbs the rounding of
        ///     bringing it into the shape's plane. Any other point is judged by the PNPOLY even-odd crossing test, in which a ray
        ///     cast from the point along X crosses the boundary an odd number of times if the point is inside.
        /// </remarks>
        bool IsInFootprint(Spatial::Vector2 point) const;

    private:
        /// <summary>Tests whether the ray cast from a point toward positive X crosses an odd number of edges.</summary>
        bool CrossesAnOddNumberOfEdges(Spatial::Vector2 point) const;

        /// <summary>Tests whether a point lies on an edge or a corner of the footprint, or within ToleranceInPlane of one.</summary>
        bool IsOnAnEdge(Spatial::Vector2 point) const;

    protected:
        /// <summary>Guesses points inside the bounds until one is inside the footprint, or the attempts run out.</summary>
        /// <returns>True if a guess landed inside. False when there is no area, or every attempt missed.</returns>
        bool TryGetRandomFootprintPoint(Spatial::Vector2& point);

    private:
        /// <summary>Tests whether an edge crosses the ray cast from the point toward positive X.</summary>
        static bool EdgeCrossesRay(Spatial::Vector2 edgeStart, Spatial::Vector2 edgeEnd, Spatial::Vector2 point);

        /// <summary>
        ///     Tests whether a point lies on the edge between two corners, either corner included, or within a tolerance of
        ///     it, which is given squared.
        /// </summary>
        static bool IsOnEdge(Spatial::Vector2 edgeStart, Spatial::Vector2 edgeEnd, Spatial::Vector2 point,
                             float squaredTolerance);
    };
}

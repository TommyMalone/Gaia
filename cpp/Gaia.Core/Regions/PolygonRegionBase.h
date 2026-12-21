#pragma once

#include <string_view>
#include <vector>

#include "Factories/AttributeDescription.h"
#include "Factories/DescriptionBuilder.h"
#include "Factories/SlotDescription.h"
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
        // Port only: StaticFields, the static readonly fields of the C# class, made once in the C# order the first time
        // one is read.
        struct StaticFields;

        // Port only: the shared StaticFields.
        static const StaticFields& GetStaticFields();

        /// <summary>The fewest corners that enclose any area at all.</summary>
        static constexpr int MinCornerCount = 3;

        static const Factories::DescriptionBuilder& CornerBuilder();

        /// <summary>Describes the Position attribute <see cref="LoadFootprint" /> reads a corner by.</summary>
        static const Factories::AttributeDescription& PositionAttribute();

        /// <summary>Describes the Corner children <see cref="LoadFootprint" /> reads by.</summary>
        static const Factories::SlotDescription& CornerSlot();

        std::vector<Spatial::Vector2> _corners;
        Spatial::Vector2 _boundsMax;
        Spatial::Vector2 _boundsMin;

    public:
        /// <summary>The corners of the footprint, in order around its edge, measured from Origin.</summary>
        const std::vector<Spatial::Vector2>& GetCorners() const;

        /// <summary>True once Corners has at least MinCornerCount entries.</summary>
        bool HasArea() const;

    protected:
        /// <summary>Loads the footprint's corners from the node's Corner children.</summary>
        /// <remarks>
        ///     Only the Corner children are read, so an OriginTarget beside them, which Init has loaded, is left alone. A
        ///     Corner with no Position fails the read here. The factory refuses fewer than three corners once the shape's Init
        ///     returns, since a footprint without area contains nothing and can only have been a mistake.
        /// </remarks>
        /// <returns>True when the corners loaded. False after reporting what went wrong.</returns>
        bool LoadFootprint(Factories::AiCreationData& creationData);

    public:
        /// <summary>Adds the next corner around the edge, widening the bounds to hold it.</summary>
        void AddCorner(Spatial::Vector2 corner);

    protected:
        /// <summary>
        ///     Starts the description of a footprint shape, carrying the Corner children <see cref="LoadFootprint" /> reads
        ///     by on top of what DescribeShape carries, so a shape adds what it reads of its own and nothing else.
        /// </summary>
        /// <param name="summary">One line saying what the shape is, in a designer's words.</param>
        static Factories::DescriptionBuilder DescribeFootprint(std::string_view summary);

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

    public:
        // Internal to the library.
        // Port only: answers this region, standing in for the type test region is PolygonRegionBase.
        PolygonRegionBase* AsPolygonRegionBase() final;
    };
}

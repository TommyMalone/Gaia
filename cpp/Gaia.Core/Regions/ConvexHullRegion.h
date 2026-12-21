#pragma once

#include <string_view>
#include <vector>

#include "Factories/AttributeDescription.h"
#include "Factories/ComponentDescription.h"
#include "Factories/DescriptionBuilder.h"
#include "Factories/SlotDescription.h"
#include "Regions/RegionBase.h"
#include "Spatial/Plane.h"
#include "Spatial/Vector3.h"

namespace Gaia::Core::Regions
{
    /// <summary>A convex volume described by the planes that bound it, with their normals facing outward.</summary>
    /// <remarks>
    ///     <para>
    ///         Containment is one dot product per plane with no ray casting, since a position is inside a convex volume
    ///         exactly when it is behind every plane. Neither OnInit nor AddPlane checks which way a normal faces. A plane
    ///         whose normal points into the volume has the volume in front of it, so IsInRegion rejects the positions the hull
    ///         was meant to hold and accepts only those past that plane that the other planes allow.
    ///     </para>
    ///     <para>
    ///         The planes are written in the hull's own coordinates, each Distance measured along its normal from Origin, so
    ///         a hull left at the world's origin, unturned and unscaled, reads them as world planes. Nothing about the hull is
    ///         stored in the world's coordinates, so moving or turning it changes no plane and no bound.
    ///     </para>
    /// </remarks>
    /// <seealso>"Modular AI", Section 8.5.6</seealso>
    class ConvexHullRegion final : public RegionBase
    {
    private:
        /// <summary>The fewest planes that can enclose a volume.</summary>
        static constexpr int MinPlaneCount = 4;

        /// <summary>How far outside a plane a corner may sit and still pass IsOnHull, to absorb rounding.</summary>
        static constexpr float CornerTolerance = 0.0001f;

        /// <summary>
        ///     How close three planes may come to having coplanar normals before TryIntersect treats them as not meeting at a
        ///     single point, measured on the determinant it computes.
        /// </summary>
        static constexpr float ParallelTolerance = 0.000001f;

        // Port only: StaticFields, the static readonly fields of the C# class, made once in the C# order the first time
        // one is read.
        struct StaticFields;

        // Port only: the shared StaticFields.
        static const StaticFields& GetStaticFields();

        static const Factories::DescriptionBuilder& PlaneBuilder();

        static const Factories::AttributeDescription& NormalAttribute();

        static const Factories::AttributeDescription& DistanceAttribute();

        static const Factories::DescriptionBuilder& Builder();

        static const Factories::SlotDescription& PlaneSlot();

    public:
        // Internal to the library.
        static const Factories::ComponentDescription& Description();

    private:
        std::vector<Spatial::Plane> _planes;

        /// <summary>True while the cached bounds reflect the current planes, so EnsureBounds can skip recomputing.</summary>
        bool _boundsAreCurrent = false;

        Spatial::Vector3 _boundsMax;
        Spatial::Vector3 _boundsMin;

        /// <summary>True if the planes enclosed any corners the last time the bounds were computed.</summary>
        bool _hasBounds = false;

    public:
        /// <summary>The planes bounding the volume, in the hull's own coordinates, normals facing outward.</summary>
        const std::vector<Spatial::Plane>& GetLocalPlanes() const;

    protected:
        /// <inheritdoc />
        bool OnInit(Factories::AiCreationData& creationData) override;

    public:
        /// <summary>Adds another plane to the boundary, in the hull's own coordinates.</summary>
        void AddPlane(Spatial::Plane plane);

        /// <summary>Finds the box around the hull's corners, in the hull's own coordinates.</summary>
        /// <returns>True if the hull has corners to put a box around.</returns>
        bool TryGetLocalBounds(Spatial::Vector3& min, Spatial::Vector3& max);

    protected:
        /// <inheritdoc />
        bool IsInShape(Spatial::Vector3 local) override;

        /// <inheritdoc />
        /// <remarks>
        ///     <para>
        ///         The point is guessed inside the box <see cref="TryGetLocalBounds" /> finds, in the hull's own coordinates,
        ///         and the first guess behind every plane is kept.
        ///     </para>
        ///     <para>
        ///         A hull whose planes meet at no corner has no box, so the pick fails. A hull open on one side can still have
        ///         corners, and then its box spans those corners alone, so every guess comes from the closed end. A box with no
        ///         lid is one. Its corners do not show that it is open, so the region cannot report the mistake.
        ///     </para>
        /// </remarks>
        bool TryGetRandomLocalPosition(Spatial::Vector3& local) override;

    private:
        /// <summary>
        ///     Recomputes the bounds around the hull's corners if a plane has been added since they were last computed. The
        ///     corners come from intersecting every combination of three planes, which is worth caching.
        /// </summary>
        void EnsureBounds();

        /// <summary>Finds the one point where three planes meet, if they meet at a point rather than along a line.</summary>
        /// <seealso>Ronald Goldman, "Intersection of Three Planes", Graphics Gems, Academic Press, 1990</seealso>
        static bool TryIntersect(Spatial::Plane first, Spatial::Plane second, Spatial::Plane third,
                                 Spatial::Vector3& point);

        /// <summary>Tests whether a point where three planes meet is also behind every other plane.</summary>
        bool IsOnHull(Spatial::Vector3 corner) const;

        /// <summary>Widens the bounds to take in another corner, or starts them at it for the first corner found.</summary>
        void IncludeInBounds(Spatial::Vector3 corner);

    public:
        // Port only: GetTypeName, the C# type name, which a message that prints GetType().Name prints.
        std::string_view GetTypeName() const override;
    };
}

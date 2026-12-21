#pragma once

#include <string_view>

#include "Factories/AttributeDescription.h"
#include "Factories/ComponentDescription.h"
#include "Factories/DescriptionBuilder.h"
#include "Regions/PlanarRegionBase.h"
#include "Spatial/Vector2.h"
#include "Spatial/Vector3.h"

namespace Gaia::Core::Regions
{
    /// <summary>
    ///     A rectangle around its Origin in its own plane, reaching Extents along its right and forward, which ignores
    ///     height.
    /// </summary>
    /// <seealso>"Modular AI", Section 8.5.6</seealso>
    class RectangleRegion final : public PlanarRegionBase
    {
    private:
        // Port only: StaticFields, the static readonly fields of the C# class, made once in the C# order the first time
        // one is read.
        struct StaticFields;

        // Port only: the shared StaticFields.
        static const StaticFields& GetStaticFields();

        static const Factories::DescriptionBuilder& Builder();

        static const Factories::AttributeDescription& ExtentsAttribute();

    public:
        // Internal to the library.
        static const Factories::ComponentDescription& Description();

    private:
        Spatial::Vector2 _extents;

    public:
        /// <summary>Creates a rectangle at the world's origin whose size is set through Extents.</summary>
        RectangleRegion();

        /// <summary>Creates a rectangle reaching the given extents out from a center.</summary>
        /// <param name="center">Where the middle of the rectangle is, which becomes Origin.</param>
        /// <param name="extents">
        ///     How far the rectangle reaches from center along its own right and forward, half of its size along
        ///     each, a negative component read as its size.
        /// </param>
        RectangleRegion(Spatial::Vector3 center, Spatial::Vector2 extents);

        /// <summary>
        ///     How far the rectangle reaches from Origin, half of its size along each axis of its plane. X runs along its own
        ///     right and Y along its forward, the world's X and Z while it is unturned.
        /// </summary>
        /// <remarks>A negative component is stored as its size, so (-5, 10) reads back as (5, 10).</remarks>
        Spatial::Vector2 GetExtents() const;

        /// <summary>
        ///     How far the rectangle reaches from Origin, half of its size along each axis of its plane. X runs along its own
        ///     right and Y along its forward, the world's X and Z while it is unturned.
        /// </summary>
        void SetExtents(Spatial::Vector2 value);

    protected:
        /// <inheritdoc />
        bool OnInit(Factories::AiCreationData& creationData) override;

        /// <inheritdoc />
        bool IsInShape(Spatial::Vector3 local) override;

        /// <inheritdoc />
        /// <remarks>
        ///     Never fails, since the point is picked inside Extents directly rather than guessed and checked. The point lies
        ///     in the rectangle's own plane, since the rectangle ignores height.
        /// </remarks>
        bool TryGetRandomLocalPosition(Spatial::Vector3& local) override;

    public:
        // Port only: GetTypeName, the C# type name, which a message that prints GetType().Name prints.
        std::string_view GetTypeName() const override;
    };
}

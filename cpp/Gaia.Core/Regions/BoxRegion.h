#pragma once

#include <string_view>

#include "Factories/AttributeDescription.h"
#include "Factories/ComponentDescription.h"
#include "Factories/DescriptionBuilder.h"
#include "Regions/RegionBase.h"
#include "Spatial/Vector3.h"

namespace Gaia::Core::Regions
{
    /// <summary>A box around its Origin, reaching Extents along its own right, up and forward.</summary>
    /// <seealso>"Modular AI", Section 8.5.6</seealso>
    class BoxRegion final : public RegionBase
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
        Spatial::Vector3 _extents;

    public:
        /// <summary>Creates a box at the world's origin whose size is set through Extents.</summary>
        BoxRegion();

        /// <summary>Creates a box reaching the given extents out from a center.</summary>
        /// <param name="center">Where the middle of the box is, which becomes Origin.</param>
        /// <param name="extents">
        ///     How far the box reaches from center along each of its own axes, half of its size along each, a
        ///     negative component read as its size.
        /// </param>
        BoxRegion(Spatial::Vector3 center, Spatial::Vector3 extents);

        /// <summary>How far the box reaches from Origin along its own right, up and forward, half of its size along each.</summary>
        /// <remarks>A negative component is stored as its size, so (-5, 1, 1) reads back as (5, 1, 1).</remarks>
        Spatial::Vector3 GetExtents() const;

        /// <summary>How far the box reaches from Origin along its own right, up and forward, half of its size along each.</summary>
        void SetExtents(Spatial::Vector3 value);

    protected:
        /// <inheritdoc />
        bool OnInit(Factories::AiCreationData& creationData) override;

        /// <inheritdoc />
        bool IsInShape(Spatial::Vector3 local) override;

        /// <inheritdoc />
        /// <remarks>Never fails, since the point is picked inside Extents directly rather than guessed and checked.</remarks>
        bool TryGetRandomLocalPosition(Spatial::Vector3& local) override;

    public:
        // Port only: GetTypeName, the C# type name, which a message that prints GetType().Name prints.
        std::string_view GetTypeName() const override;
    };
}

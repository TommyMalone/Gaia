#pragma once

#include <string_view>

#include "Regions/PlanarRegionBase.h"
#include "Spatial/Vector3.h"

namespace Gaia::Core::Regions
{
    /// <summary>A disc extruded a half-height either side of its plane, which makes a cylinder.</summary>
    /// <remarks>Origin is the middle of the cylinder. Unturned, the cylinder stands upright.</remarks>
    /// <seealso>"Modular AI", Section 8.5.6</seealso>
    class CylinderRegion final : public PlanarRegionBase
    {
    private:
        // Pending loading: Builder.

        // Pending loading: RadiusAttribute.

        // Pending loading: HalfHeightAttribute.

    public:
        // Pending loading: Description.

    private:
        float _halfHeight = 0.0f;

    public:
        /// <summary>How far the region reaches from its axis.</summary>
        float GetRadius() const;

        /// <summary>How far the region reaches from its axis.</summary>
        void SetRadius(float value);

        /// <summary>How far the region reaches either side of its plane.</summary>
        /// <remarks>A negative value is stored as its size, so -1.5 reads back as 1.5.</remarks>
        float GetHalfHeight() const;

        /// <summary>How far the region reaches either side of its plane.</summary>
        void SetHalfHeight(float value);

    protected:
        // Pending loading: OnInit.

        /// <inheritdoc />
        bool IsInShape(Spatial::Vector3 local) override;

        /// <inheritdoc />
        /// <remarks>
        ///     The point is picked on the disc as <see cref="CircleRegion" /> picks one and spread evenly along the height,
        ///     so the pick never fails.
        /// </remarks>
        bool TryGetRandomLocalPosition(Spatial::Vector3& local) override;

    private:
        // Backing field of the auto-property above.
        float _radius = 0.0f;

    public:
        // Port only: GetTypeName, the C# type name, which a message that prints GetType().Name prints.
        std::string_view GetTypeName() const override;
    };
}

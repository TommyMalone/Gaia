#pragma once

#include <string_view>

#include "Regions/PolygonRegionBase.h"
#include "Spatial/Vector3.h"

namespace Gaia::Core::Regions
{
    /// <summary>A footprint of any shape extruded a half-height either side of its plane.</summary>
    /// <remarks>A room is a footprint of any shape with a floor and a ceiling, and Origin sits halfway between the two.</remarks>
    /// <seealso>"Modular AI", Section 8.5.6</seealso>
    class ExtrudedPolygonRegion final : public PolygonRegionBase
    {
    private:
        // Pending loading: Builder.

        // Pending loading: HalfHeightAttribute.

    public:
        // Pending loading: Description.

    private:
        float _halfHeight = 0.0f;

    public:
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
        ///     The point is a random point of the footprint spread evenly along the height, so the pick fails only when the
        ///     footprint's does.
        /// </remarks>
        bool TryGetRandomLocalPosition(Spatial::Vector3& local) override;

    public:
        // Port only: GetTypeName, the C# type name, which a message that prints GetType().Name prints.
        std::string_view GetTypeName() const override;
    };
}

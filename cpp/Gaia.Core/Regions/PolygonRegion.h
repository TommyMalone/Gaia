#pragma once

#include <string_view>

#include "Regions/PolygonRegionBase.h"
#include "Spatial/Vector3.h"

namespace Gaia::Core::Regions
{
    /// <summary>A footprint of any shape in its own plane, one ring of corners in either winding, which ignores height.</summary>
    /// <seealso>"Modular AI", Section 8.5.6</seealso>
    class PolygonRegion final : public PolygonRegionBase
    {
    public:
        // Pending loading: Description.

    protected:
        // Pending loading: OnInit.

        /// <inheritdoc />
        bool IsInShape(Spatial::Vector3 local) override;

        /// <inheritdoc />
        /// <remarks>The point lies in the footprint's own plane, since the footprint ignores height.</remarks>
        bool TryGetRandomLocalPosition(Spatial::Vector3& local) override;

    public:
        // Port only: GetTypeName, the C# type name, which a message that prints GetType().Name prints.
        std::string_view GetTypeName() const override;
    };
}

#pragma once

#include "Regions/PlanarRegionBase.h"
#include "Spatial/Vector3.h"

namespace Gaia::Core::Regions
{
    /// <summary>A disc in its own plane, which ignores height.</summary>
    /// <seealso>"Modular AI", Section 8.5.6</seealso>
    class CircleRegion final : public PlanarRegionBase
    {
    private:
        // Pending loading: Builder.

        // Pending loading: RadiusAttribute.

    public:
        // Pending loading: Description.

        /// <summary>How far the region reaches from its middle.</summary>
        float GetRadius() const;

        /// <summary>How far the region reaches from its middle.</summary>
        void SetRadius(float value);

    protected:
        // Pending loading: OnInit.

        /// <inheritdoc />
        bool IsInShape(Spatial::Vector3 local) override;

        /// <inheritdoc />
        /// <remarks>A random point lies in the disc's own plane, since the disc ignores height.</remarks>
        bool TryGetRandomLocalPosition(Spatial::Vector3& local) override;

    private:
        // Backing field of the auto-property above.
        float _radius = 0.0f;
    };
}

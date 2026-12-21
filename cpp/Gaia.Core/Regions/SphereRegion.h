#pragma once

#include <string_view>

#include "Regions/RegionBase.h"
#include "Spatial/Vector3.h"

namespace Gaia::Core::Regions
{
    /// <summary>A ball around an origin, which takes height into account.</summary>
    /// <remarks>A turn leaves the ball as it was, and a Scale that differs along its axes stretches it into an ellipsoid.</remarks>
    /// <seealso>"Modular AI", Section 8.5.6</seealso>
    class SphereRegion final : public RegionBase
    {
    private:
        // Pending loading: Builder.

        // Pending loading: RadiusAttribute.

    public:
        // Pending loading: Description.

        /// <summary>How far the region reaches from its origin.</summary>
        float GetRadius() const;

        /// <summary>How far the region reaches from its origin.</summary>
        void SetRadius(float value);

    protected:
        // Pending loading: OnInit.

        /// <inheritdoc />
        bool IsInShape(Spatial::Vector3 local) override;

        /// <inheritdoc />
        /// <remarks>
        ///     Guesses inside the cube around the ball and keeps the first guess inside it. The pick fails when the attempts
        ///     <see cref="RegionBase.TryRejectionSample" /> makes run out, which is unlikely, since a ball fills over half its
        ///     cube.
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

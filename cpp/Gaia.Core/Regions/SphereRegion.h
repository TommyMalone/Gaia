#pragma once

#include <string_view>

#include "Factories/AttributeDescription.h"
#include "Factories/ComponentDescription.h"
#include "Factories/DescriptionBuilder.h"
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
        // Port only: StaticFields, the static readonly fields of the C# class, made once in the C# order the first time
        // one is read.
        struct StaticFields;

        // Port only: the shared StaticFields.
        static const StaticFields& GetStaticFields();

        static const Factories::DescriptionBuilder& Builder();

        static const Factories::AttributeDescription& RadiusAttribute();

    public:
        // Internal to the library.
        static const Factories::ComponentDescription& Description();

        /// <summary>How far the region reaches from its origin.</summary>
        float GetRadius() const;

        /// <summary>How far the region reaches from its origin.</summary>
        void SetRadius(float value);

    protected:
        /// <inheritdoc />
        bool OnInit(Factories::AiCreationData& creationData) override;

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

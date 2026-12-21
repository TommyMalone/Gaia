#pragma once

#include <string_view>

#include "Factories/AttributeDescription.h"
#include "Factories/ComponentDescription.h"
#include "Factories/DescriptionBuilder.h"
#include "Regions/RegionBase.h"
#include "Spatial/Vector3.h"

namespace Gaia::Core::Regions
{
    /// <summary>A ball swept along a segment on its own up axis, which takes height into account.</summary>
    /// <remarks>
    ///     HalfHeight is half the capsule's full height, caps included, so for a HalfHeight of at least Radius the
    ///     segment runs along local Y from Radius - HalfHeight to HalfHeight - Radius, and a smaller HalfHeight leaves no
    ///     segment, so the capsule is the ball of Radius. A position is inside if it is within Radius of the nearest point of
    ///     the segment, which caps the ends with hemispheres rather than cutting them flat.
    /// </remarks>
    /// <seealso>"Modular AI", Section 8.5.6</seealso>
    class CapsuleRegion final : public RegionBase
    {
    private:
        // Port only: StaticFields, the static readonly fields of the C# class, made once in the C# order the first time
        // one is read.
        struct StaticFields;

        // Port only: the shared StaticFields.
        static const StaticFields& GetStaticFields();

        static const Factories::DescriptionBuilder& Builder();

        static const Factories::AttributeDescription& RadiusAttribute();

        static const Factories::AttributeDescription& HalfHeightAttribute();

    public:
        // Internal to the library.
        static const Factories::ComponentDescription& Description();

    private:
        float _radius = 0.0f;

    public:
        /// <summary>Half the capsule's full height along its own up, from its middle to the tip of either cap.</summary>
        /// <remarks>
        ///     A value under Radius leaves no segment, so the capsule is the ball of Radius and the tip of either cap is
        ///     Radius from its middle.
        /// </remarks>
        float GetHalfHeight() const;

        /// <summary>Half the capsule's full height along its own up, from its middle to the tip of either cap.</summary>
        void SetHalfHeight(float value);

        /// <summary>How far the region reaches from the segment.</summary>
        /// <remarks>A negative value is stored as its size, so -1 reads back as 1.</remarks>
        float GetRadius() const;

        /// <summary>How far the region reaches from the segment.</summary>
        void SetRadius(float value);

    protected:
        /// <inheritdoc />
        bool OnInit(Factories::AiCreationData& creationData) override;

        /// <inheritdoc />
        bool IsInShape(Spatial::Vector3 local) override;

        /// <inheritdoc />
        /// <remarks>
        ///     Guesses inside the box around the capsule and keeps the first guess inside it, as <see cref="SphereRegion" />
        ///     does. A capsule is a ball of the same Radius cut in half with a cylinder between the halves, and a cylinder fills
        ///     more of its box than a ball fills of its cube. A capsule therefore fills at least as much of its box as a ball
        ///     fills of its cube, so the attempts are no more likely to run out than for a SphereRegion.
        /// </remarks>
        bool TryGetRandomLocalPosition(Spatial::Vector3& local) override;

    private:
        // Backing field of the auto-property above.
        float _halfHeight = 0.0f;

    public:
        // Port only: GetTypeName, the C# type name, which a message that prints GetType().Name prints.
        std::string_view GetTypeName() const override;
    };
}

#pragma once

#include <string_view>

#include "Factories/AttributeDescription.h"
#include "Factories/ComponentDescription.h"
#include "Factories/DescriptionBuilder.h"
#include "Spatial/Vector3.h"
#include "Targets/TargetBase.h"

namespace Gaia::Core::Targets
{
    /// <summary>A fixed position, written into the configuration or set by the host.</summary>
    /// <remarks><see cref="TargetBase.HasEntity" /> is always false and <see cref="TargetBase.IsValid" /> is always true.</remarks>
    /// <seealso>"Modular AI", Section 8.5.5</seealso>
    class PositionTarget final : public TargetBase
    {
    private:
        // Port only: StaticFields, the static readonly fields of the C# class, made once in the C# order the first time
        // one is read.
        struct StaticFields;

        // Port only: the shared StaticFields.
        static const StaticFields& GetStaticFields();

        static const Factories::DescriptionBuilder& Builder();

        static const Factories::AttributeDescription& PositionAttribute();

    public:
        // Internal to the library.
        static const Factories::ComponentDescription& Description();

        /// <summary>Where this target is.</summary>
        Spatial::Vector3 GetPosition() const;

        /// <summary>Where this target is.</summary>
        void SetPosition(Spatial::Vector3 value);

    protected:
        /// <inheritdoc />
        bool OnInit(Factories::AiCreationData& creationData) override;

    public:
        /// <inheritdoc />
        bool TryGetPosition(Spatial::Vector3& position) override;

    private:
        // Backing field of the auto-property above.
        Spatial::Vector3 _position;

    public:
        // Port only: GetTypeName, the C# type name, which a message that prints GetType().Name prints.
        std::string_view GetTypeName() const override;
    };
}

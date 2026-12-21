#pragma once

#include <string_view>

#include "Entities/Actor.h"
#include "Entities/EntityBase.h"
#include "Factories/ComponentDescription.h"
#include "Spatial/Transform.h"
#include "Spatial/Vector3.h"
#include "Targets/TargetBase.h"

namespace Gaia::Core::Targets
{
    /// <summary>The character the AI controls.</summary>
    /// <remarks>Init reads Self from <see cref="AiCreationData.GetSelf" />, and a host or a test sets it directly.</remarks>
    /// <seealso>"Modular AI", Section 8.5.5</seealso>
    class SelfTarget final : public TargetBase
    {
    private:
        // Port only: StaticFields, the static readonly fields of the C# class, made once in the C# order the first time
        // one is read.
        struct StaticFields;

        // Port only: the shared StaticFields.
        static const StaticFields& GetStaticFields();

    public:
        // Internal to the library.
        static const Factories::ComponentDescription& Description();

        /// <summary>The actor this AI controls.</summary>
        Entities::Actor* GetSelf() const;

        /// <summary>The actor this AI controls.</summary>
        /// <remarks>Port: the game owns the actor, and keeps it alive for as long as the target names it.</remarks>
        void SetSelf(Entities::Actor* value);

        /// <summary>Always true, since this kind of target stands for the actor itself.</summary>
        bool HasEntity() const override;

        /// <summary>Self, or null if none has been configured.</summary>
        Entities::EntityBase* GetEntity() const override;

        /// <summary>True while Self is not null and its IsValid is true.</summary>
        bool IsValid() const override;

    protected:
        /// <inheritdoc />
        bool OnInit(Factories::AiCreationData& creationData) override;

    public:
        /// <inheritdoc />
        bool TryGetPosition(Spatial::Vector3& position) override;

        /// <inheritdoc />
        /// <remarks>
        ///     The transform is Self's Position, Rotation and Scale, and the call fails while Self is null, as TryGetPosition
        ///     does.
        /// </remarks>
        bool TryGetTransform(Spatial::Transform& transform) override;

    private:
        // Backing field of the auto-property above.
        Entities::Actor* _self = nullptr;

    public:
        // Port only: GetTypeName, the C# type name, which a message that prints GetType().Name prints.
        std::string_view GetTypeName() const override;
    };
}

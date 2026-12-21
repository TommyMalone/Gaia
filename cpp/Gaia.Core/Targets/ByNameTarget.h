#pragma once

#include <string_view>

#include "DataStores/DataStoreBase.h"
#include "Entities/EntityBase.h"
#include "Factories/AttributeDescription.h"
#include "Factories/ComponentDescription.h"
#include "Factories/DescriptionBuilder.h"
#include "Spatial/Transform.h"
#include "Spatial/Vector3.h"
#include "Strings/AiString.h"
#include "Targets/TargetBase.h"

namespace Gaia::Core::Targets
{
    /// <summary>An entity looked up by name in a named entity list.</summary>
    /// <remarks>
    ///     <para>
    ///         The chapter's ByName target searches the actors or the contacts depending on its configuration. Its contacts
    ///         already live on the brain's blackboard, while its actors are held by a manager singleton, and there is no
    ///         manager here. Both cases therefore read the same way, as a data store and the name of an entity list on it,
    ///         which is the same pair <see cref="EntityExistsConsideration" /> reads. A contact list on the
    ///         <see cref="BrainBlackboard" /> and an actor list on the <see cref="WorldBlackboard" /> are the two cases the
    ///         chapter describes.
    ///     </para>
    ///     <para>
    ///         Find runs on every ask rather than once. An entity can leave the list, or be replaced by a new one under the
    ///         same name, and a cached reference would keep pointing at the old one. An entity that is in the list but no
    ///         longer valid is skipped, so Entity is the first valid entity of the name further along the list, and when there
    ///         is none IsValid is false and Entity is null rather than that entity.
    ///     </para>
    /// </remarks>
    /// <seealso>"Modular AI", Section 8.5.5</seealso>
    class ByNameTarget final : public TargetBase
    {
    private:
        // Port only: StaticFields, the static readonly fields of the C# class, made once in the C# order the first time
        // one is read.
        struct StaticFields;

        // Port only: the shared StaticFields.
        static const StaticFields& GetStaticFields();

        static const Factories::DescriptionBuilder& Builder();

        static const Factories::AttributeDescription& ListAttribute();

        static const Factories::AttributeDescription& EntityAttribute();

    public:
        // Internal to the library.
        static const Factories::ComponentDescription& Description();

        /// <summary>The store holding the list to search.</summary>
        DataStores::DataStoreBase* GetDataStore() const;

        /// <summary>The store holding the list to search.</summary>
        /// <remarks>Port: the game owns the store, and keeps it alive for as long as the target searches it.</remarks>
        void SetDataStore(DataStores::DataStoreBase* value);

        /// <summary>The name of the entity list on the store.</summary>
        Strings::AiString GetListName() const;

        /// <summary>The name of the entity list on the store.</summary>
        void SetListName(Strings::AiString value);

        /// <summary>The name of the entity to find in the list.</summary>
        Strings::AiString GetEntityName() const;

        /// <summary>The name of the entity to find in the list.</summary>
        void SetEntityName(Strings::AiString value);

        /// <summary>Always true, since this kind of target is a way of naming an entity.</summary>
        bool HasEntity() const override;

        /// <summary>The valid entity with EntityName in the list, or null if there is none.</summary>
        Entities::EntityBase* GetEntity() const override;

        /// <summary>True while a valid entity with EntityName is in the list.</summary>
        bool IsValid() const override;

    protected:
        /// <inheritdoc />
        bool OnInit(Factories::AiCreationData& creationData) override;

    public:
        /// <inheritdoc />
        bool TryGetPosition(Spatial::Vector3& position) override;

        /// <inheritdoc />
        /// <remarks>
        ///     The transform is the found entity's Position, Rotation and Scale, from one Find, so the three belong to the
        ///     same entity.
        /// </remarks>
        bool TryGetTransform(Spatial::Transform& transform) override;

    private:
        /// <summary>
        ///     Searches the list under ListName for a valid entity named EntityName. Null when the store, the list or the
        ///     entity is missing.
        /// </summary>
        Entities::EntityBase* Find() const;

        // Backing fields of the auto-properties above.
        DataStores::DataStoreBase* _dataStore = nullptr;
        Strings::AiString _listName = Strings::AiString::Empty;
        Strings::AiString _entityName = Strings::AiString::Empty;

    public:
        // Port only: GetTypeName, the C# type name, which a message that prints GetType().Name prints.
        std::string_view GetTypeName() const override;
    };
}

#include "Targets/ByNameTarget.h"

#include <string>
#include <vector>

#include "Factories/AiCreationData.h"
#include "Factories/ConceptualAbstraction.h"
#include "Specifications/SpecificationNode.h"

namespace Gaia::Core::Targets
{
    using DataStores::DataStoreBase;
    using DataStores::DataStoreValueType;
    using Entities::EntityBase;
    using Factories::AiCreationData;
    using Factories::AttributeDescription;
    using Factories::AttributeKind;
    using Factories::ComponentDescription;
    using Factories::ConceptualAbstraction;
    using Factories::DescriptionBuilder;
    using Spatial::Transform;
    using Spatial::Vector3;
    using Specifications::SpecificationNode;
    using Strings::AiString;

    struct ByNameTarget::StaticFields
    {
        DescriptionBuilder Builder =
            DescriptionBuilder(ConceptualAbstraction::Targets, "An entity found by name in a list on a blackboard.");

        AttributeDescription ListAttribute =
            Builder.VariableName("List", DataStoreValueType::EntityList, "The name of the entity list to search.");

        AttributeDescription EntityAttribute =
            Builder.Required("Entity", AttributeKind::String, "The name of the entity to find in the list.");

        ComponentDescription Description = Builder.Add(AiCreationData::StoreAttribute()).Build();
    };

    const ByNameTarget::StaticFields& ByNameTarget::GetStaticFields()
    {
        static const StaticFields staticFields;
        return staticFields;
    }

    const DescriptionBuilder& ByNameTarget::Builder()
    {
        return GetStaticFields().Builder;
    }

    const AttributeDescription& ByNameTarget::ListAttribute()
    {
        return GetStaticFields().ListAttribute;
    }

    const AttributeDescription& ByNameTarget::EntityAttribute()
    {
        return GetStaticFields().EntityAttribute;
    }

    const ComponentDescription& ByNameTarget::Description()
    {
        return GetStaticFields().Description;
    }

    DataStoreBase* ByNameTarget::GetDataStore() const
    {
        return _dataStore;
    }

    void ByNameTarget::SetDataStore(DataStoreBase* value)
    {
        _dataStore = value;
    }

    AiString ByNameTarget::GetListName() const
    {
        return _listName;
    }

    void ByNameTarget::SetListName(AiString value)
    {
        _listName = value;
    }

    AiString ByNameTarget::GetEntityName() const
    {
        return _entityName;
    }

    void ByNameTarget::SetEntityName(AiString value)
    {
        _entityName = value;
    }

    bool ByNameTarget::HasEntity() const
    {
        return true;
    }

    EntityBase* ByNameTarget::GetEntity() const
    {
        return Find();
    }

    bool ByNameTarget::IsValid() const
    {
        return Find() != nullptr;
    }

    bool ByNameTarget::OnInit(AiCreationData& creationData)
    {
        SpecificationNode& node = creationData.GetNode();

        // Port only: the locals the C# declares inside the calls as out string listName and out string entityName.
        std::string listName;
        std::string entityName;

        if (!node.ReadString(ListAttribute().GetName(), listName) ||
            !node.ReadString(EntityAttribute().GetName(), entityName))
        {
            return false;
        }

        // Port only: the local the C# declares inside the call as out DataStoreBase? store.
        DataStoreBase* store = nullptr;

        if (!creationData.TryReadStore(node, store))
        {
            return false;
        }

        SetDataStore(store);
        SetListName(listName);
        SetEntityName(entityName);
        return true;
    }

    bool ByNameTarget::TryGetPosition(Vector3& position)
    {
        EntityBase* entity = Find();

        if (entity == nullptr)
        {
            position = Vector3::Zero;

            return false;
        }

        position = entity->GetPosition();

        return true;
    }

    bool ByNameTarget::TryGetTransform(Transform& transform)
    {
        EntityBase* entity = Find();

        if (entity == nullptr)
        {
            transform = Transform::Identity();

            return false;
        }

        transform = Transform(entity->GetPosition(), entity->GetRotation(), entity->GetScale());

        return true;
    }

    EntityBase* ByNameTarget::Find() const
    {
        // Port only: the local the C# declares inside the call as out List<EntityBase>? entities.
        std::vector<EntityBase*>* entities = nullptr;

        if (GetDataStore() == nullptr || !GetDataStore()->TryGetEntityList(GetListName(), entities))
        {
            return nullptr;
        }

        for (EntityBase* entity : *entities)
        {
            if (entity->IsValid() && entity->GetName() == GetEntityName())
            {
                return entity;
            }
        }

        return nullptr;
    }

    std::string_view ByNameTarget::GetTypeName() const
    {
        return "ByNameTarget";
    }
}

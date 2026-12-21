#include "Targets/ByNameTarget.h"

#include <vector>

namespace Gaia::Core::Targets
{
    using DataStores::DataStoreBase;
    using Entities::EntityBase;
    using Spatial::Transform;
    using Spatial::Vector3;
    using Strings::AiString;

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

    // Pending loading: OnInit.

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

#include "Targets/TargetBase.h"

namespace Gaia::Core::Targets
{
    using Entities::EntityBase;
    using Spatial::Transform;
    using Spatial::Vector3;

    TargetBase::TargetBase() = default;

    TargetBase::~TargetBase() = default;

    bool TargetBase::HasEntity() const
    {
        return false;
    }

    EntityBase* TargetBase::GetEntity() const
    {
        return nullptr;
    }

    bool TargetBase::IsValid() const
    {
        return true;
    }

    bool TargetBase::Init(Factories::AiCreationData& creationData)
    {
        return OnInit(creationData);
    }

    bool TargetBase::OnInit([[maybe_unused]] Factories::AiCreationData& creationData)
    {
        return true;
    }

    bool TargetBase::TryGetTransform(Transform& transform)
    {
        // Port only: the local the C# declares inside the call as out Vector3 position.
        Vector3 position;
        bool found = TryGetPosition(position);
        transform = Transform::Identity().WithOrigin(position);
        return found;
    }
}

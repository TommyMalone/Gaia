#include "Targets/SelfTarget.h"

namespace Gaia::Core::Targets
{
    using Entities::Actor;
    using Entities::EntityBase;
    using Spatial::Transform;
    using Spatial::Vector3;

    Actor* SelfTarget::GetSelf() const
    {
        return _self;
    }

    void SelfTarget::SetSelf(Actor* value)
    {
        _self = value;
    }

    bool SelfTarget::HasEntity() const
    {
        return true;
    }

    EntityBase* SelfTarget::GetEntity() const
    {
        return GetSelf();
    }

    bool SelfTarget::IsValid() const
    {
        return GetSelf() != nullptr && GetSelf()->IsValid();
    }

    // Pending loading: OnInit.

    bool SelfTarget::TryGetPosition(Vector3& position)
    {
        if (GetSelf() == nullptr)
        {
            position = Vector3::Zero;

            return false;
        }

        position = GetSelf()->GetPosition();

        return true;
    }

    bool SelfTarget::TryGetTransform(Transform& transform)
    {
        if (GetSelf() == nullptr)
        {
            transform = Transform::Identity();

            return false;
        }

        transform = Transform(GetSelf()->GetPosition(), GetSelf()->GetRotation(), GetSelf()->GetScale());

        return true;
    }

    std::string_view SelfTarget::GetTypeName() const
    {
        return "SelfTarget";
    }
}

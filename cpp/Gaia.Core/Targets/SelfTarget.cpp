#include "Targets/SelfTarget.h"

#include "Factories/AiCreationData.h"
#include "Factories/ConceptualAbstraction.h"
#include "Factories/DescriptionBuilder.h"

namespace Gaia::Core::Targets
{
    using Entities::Actor;
    using Entities::EntityBase;
    using Factories::AiCreationData;
    using Factories::ComponentDescription;
    using Factories::ConceptualAbstraction;
    using Factories::DescriptionBuilder;
    using Spatial::Transform;
    using Spatial::Vector3;

    struct SelfTarget::StaticFields
    {
        ComponentDescription Description =
            DescriptionBuilder(ConceptualAbstraction::Targets, "The character itself.").Build();
    };

    const SelfTarget::StaticFields& SelfTarget::GetStaticFields()
    {
        static const StaticFields staticFields;
        return staticFields;
    }

    const ComponentDescription& SelfTarget::Description()
    {
        return GetStaticFields().Description;
    }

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

    bool SelfTarget::OnInit(AiCreationData& creationData)
    {
        SetSelf(creationData.GetSelf());
        return true;
    }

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

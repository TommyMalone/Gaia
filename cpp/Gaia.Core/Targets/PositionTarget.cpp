#include "Targets/PositionTarget.h"

#include "Factories/AiCreationData.h"
#include "Factories/ConceptualAbstraction.h"
#include "Specifications/SpecificationNode.h"

namespace Gaia::Core::Targets
{
    using Factories::AiCreationData;
    using Factories::AttributeDescription;
    using Factories::AttributeKind;
    using Factories::ComponentDescription;
    using Factories::ConceptualAbstraction;
    using Factories::DescriptionBuilder;
    using Spatial::Vector3;
    using Specifications::SpecificationNode;

    struct PositionTarget::StaticFields
    {
        DescriptionBuilder Builder =
            DescriptionBuilder(ConceptualAbstraction::Targets, "A fixed position in the world.");

        AttributeDescription PositionAttribute =
            Builder.Required("Position", AttributeKind::Vector3, "Where the target is, as (x, y, z).");

        ComponentDescription Description = Builder.Build();
    };

    const PositionTarget::StaticFields& PositionTarget::GetStaticFields()
    {
        static const StaticFields staticFields;
        return staticFields;
    }

    const DescriptionBuilder& PositionTarget::Builder()
    {
        return GetStaticFields().Builder;
    }

    const AttributeDescription& PositionTarget::PositionAttribute()
    {
        return GetStaticFields().PositionAttribute;
    }

    const ComponentDescription& PositionTarget::Description()
    {
        return GetStaticFields().Description;
    }

    Vector3 PositionTarget::GetPosition() const
    {
        return _position;
    }

    void PositionTarget::SetPosition(Vector3 value)
    {
        _position = value;
    }

    bool PositionTarget::OnInit(AiCreationData& creationData)
    {
        SpecificationNode& node = creationData.GetNode();

        // Port only: the local the C# declares inside the call as out Vector3 position.
        Vector3 position;

        if (!node.ReadVector3(PositionAttribute().GetName(), position))
        {
            return false;
        }

        SetPosition(position);
        return true;
    }

    bool PositionTarget::TryGetPosition(Vector3& position)
    {
        position = GetPosition();

        return true;
    }

    std::string_view PositionTarget::GetTypeName() const
    {
        return "PositionTarget";
    }
}

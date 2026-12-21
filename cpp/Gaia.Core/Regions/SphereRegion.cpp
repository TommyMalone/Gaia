#include "Regions/SphereRegion.h"

#include "Factories/AiCreationData.h"
#include "Factories/AttributeKind.h"
#include "Spatial/MathHelpers.h"
#include "Specifications/SpecificationNode.h"

namespace Gaia::Core::Regions
{
    using Factories::AiCreationData;
    using Factories::AttributeDescription;
    using Factories::AttributeKind;
    using Factories::ComponentDescription;
    using Factories::DescriptionBuilder;
    using Spatial::MathHelpers;
    using Spatial::Vector3;
    using Specifications::SpecificationNode;

    struct SphereRegion::StaticFields
    {
        DescriptionBuilder Builder = DescribeShape("A ball.");

        AttributeDescription RadiusAttribute =
            Builder.Required("Radius", AttributeKind::Float, "How far the ball reaches from its middle.");

        ComponentDescription Description = Builder.Build();
    };

    const SphereRegion::StaticFields& SphereRegion::GetStaticFields()
    {
        static const StaticFields staticFields;
        return staticFields;
    }

    const DescriptionBuilder& SphereRegion::Builder()
    {
        return GetStaticFields().Builder;
    }

    const AttributeDescription& SphereRegion::RadiusAttribute()
    {
        return GetStaticFields().RadiusAttribute;
    }

    const ComponentDescription& SphereRegion::Description()
    {
        return GetStaticFields().Description;
    }

    float SphereRegion::GetRadius() const
    {
        return _radius;
    }

    void SphereRegion::SetRadius(float value)
    {
        _radius = value;
    }

    bool SphereRegion::OnInit(AiCreationData& creationData)
    {
        SpecificationNode& node = creationData.GetNode();

        // Port only: the local the C# declares inside the call as out float radius.
        float radius;

        if (!node.ReadFloat(RadiusAttribute().GetName(), radius))
        {
            return false;
        }

        SetRadius(radius);
        return true;
    }

    bool SphereRegion::IsInShape(Vector3 local)
    {
        return local.GetSquaredMagnitude() <= MathHelpers::SquaredReach(GetRadius(), GetToleranceInAnyDirection());
    }

    bool SphereRegion::TryGetRandomLocalPosition(Vector3& local)
    {
        Vector3 reach(GetRadius(), GetRadius(), GetRadius());

        return TryRejectionSample(Vector3::Zero - reach, reach, local);
    }

    std::string_view SphereRegion::GetTypeName() const
    {
        return "SphereRegion";
    }
}

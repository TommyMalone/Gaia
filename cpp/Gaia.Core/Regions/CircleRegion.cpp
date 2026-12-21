#include "Regions/CircleRegion.h"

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

    struct CircleRegion::StaticFields
    {
        DescriptionBuilder Builder = DescribeShape("A disc on the ground, which ignores height.");

        AttributeDescription RadiusAttribute =
            Builder.Required("Radius", AttributeKind::Float, "How far the disc reaches from its middle.");

        ComponentDescription Description = Builder.Build();
    };

    const CircleRegion::StaticFields& CircleRegion::GetStaticFields()
    {
        static const StaticFields staticFields;
        return staticFields;
    }

    const DescriptionBuilder& CircleRegion::Builder()
    {
        return GetStaticFields().Builder;
    }

    const AttributeDescription& CircleRegion::RadiusAttribute()
    {
        return GetStaticFields().RadiusAttribute;
    }

    const ComponentDescription& CircleRegion::Description()
    {
        return GetStaticFields().Description;
    }

    float CircleRegion::GetRadius() const
    {
        return _radius;
    }

    void CircleRegion::SetRadius(float value)
    {
        _radius = value;
    }

    bool CircleRegion::OnInit(AiCreationData& creationData)
    {
        // Port only: the local the C# declares inside the call as out float radius.
        float radius;

        if (!creationData.GetNode().ReadFloat(RadiusAttribute().GetName(), radius))
        {
            return false;
        }

        SetRadius(radius);
        return true;
    }

    bool CircleRegion::IsInShape(Vector3 local)
    {
        // Port only: the local the C# discards as out _.
        float height;
        return InPlane(local, height).GetSquaredMagnitude() <=
               MathHelpers::SquaredReach(GetRadius(), GetToleranceInPlane());
    }

    bool CircleRegion::TryGetRandomLocalPosition(Vector3& local)
    {
        local = OutOfPlane(MathHelpers::RandomInDisc(GetRandomSource(), GetRadius()), 0.0f);

        return true;
    }

    std::string_view CircleRegion::GetTypeName() const
    {
        return "CircleRegion";
    }
}

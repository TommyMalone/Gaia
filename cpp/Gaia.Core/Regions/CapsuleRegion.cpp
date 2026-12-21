#include "Regions/CapsuleRegion.h"

#include <algorithm>
#include <cmath>

#include "Factories/AiCreationData.h"
#include "Factories/AttributeKind.h"
#include "Porting/Numbers.h"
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

    struct CapsuleRegion::StaticFields
    {
        DescriptionBuilder Builder = DescribeShape("A cylinder with a rounded top and bottom.");

        AttributeDescription RadiusAttribute =
            Builder.Required("Radius", AttributeKind::Float,
                             "How far the region reaches from the segment. A negative value is read as its size.");

        AttributeDescription HalfHeightAttribute = Builder.Required(
            "HalfHeight", AttributeKind::Float,
            "Half the capsule's height, from its middle to the tip of either cap. A value under Radius makes the "
            "capsule the ball of Radius.");

        ComponentDescription Description = Builder.Build();
    };

    const CapsuleRegion::StaticFields& CapsuleRegion::GetStaticFields()
    {
        static const StaticFields staticFields;
        return staticFields;
    }

    const DescriptionBuilder& CapsuleRegion::Builder()
    {
        return GetStaticFields().Builder;
    }

    const AttributeDescription& CapsuleRegion::RadiusAttribute()
    {
        return GetStaticFields().RadiusAttribute;
    }

    const AttributeDescription& CapsuleRegion::HalfHeightAttribute()
    {
        return GetStaticFields().HalfHeightAttribute;
    }

    const ComponentDescription& CapsuleRegion::Description()
    {
        return GetStaticFields().Description;
    }

    float CapsuleRegion::GetHalfHeight() const
    {
        return _halfHeight;
    }

    void CapsuleRegion::SetHalfHeight(float value)
    {
        _halfHeight = value;
    }

    float CapsuleRegion::GetRadius() const
    {
        return _radius;
    }

    void CapsuleRegion::SetRadius(float value)
    {
        _radius = Porting::Abs(value);
    }

    bool CapsuleRegion::OnInit(AiCreationData& creationData)
    {
        SpecificationNode& node = creationData.GetNode();

        // Port only: the locals the C# declares inside the calls as out float radius and out float halfHeight.
        float radius;
        float halfHeight;

        if (!node.ReadFloat(RadiusAttribute().GetName(), radius) ||
            !node.ReadFloat(HalfHeightAttribute().GetName(), halfHeight))
        {
            return false;
        }

        SetRadius(radius);
        SetHalfHeight(halfHeight);
        return true;
    }

    bool CapsuleRegion::IsInShape(Vector3 local)
    {
        float segmentReach = Porting::Max(GetHalfHeight() - GetRadius(), 0.0f);
        float clampedY = std::clamp(local.GetY(), -segmentReach, segmentReach);
        Vector3 nearestOnSegment(0.0f, clampedY, 0.0f);

        return Vector3::SquaredDistance(nearestOnSegment, local) <=
               MathHelpers::SquaredReach(GetRadius(), GetToleranceInAnyDirection());
    }

    bool CapsuleRegion::TryGetRandomLocalPosition(Vector3& local)
    {
        Vector3 reach(GetRadius(), Porting::Max(GetHalfHeight(), GetRadius()), GetRadius());

        return TryRejectionSample(Vector3::Zero - reach, reach, local);
    }

    std::string_view CapsuleRegion::GetTypeName() const
    {
        return "CapsuleRegion";
    }
}

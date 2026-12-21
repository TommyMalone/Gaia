#include "Regions/CylinderRegion.h"

#include <cmath>

#include "Factories/AiCreationData.h"
#include "Factories/AttributeKind.h"
#include "Spatial/MathHelpers.h"
#include "Spatial/Vector2.h"
#include "Specifications/SpecificationNode.h"

namespace Gaia::Core::Regions
{
    using Factories::AiCreationData;
    using Factories::AttributeDescription;
    using Factories::AttributeKind;
    using Factories::ComponentDescription;
    using Factories::DescriptionBuilder;
    using Spatial::MathHelpers;
    using Spatial::Vector2;
    using Spatial::Vector3;
    using Specifications::SpecificationNode;

    struct CylinderRegion::StaticFields
    {
        DescriptionBuilder Builder = DescribeShape("An upright cylinder around its Origin.");

        AttributeDescription RadiusAttribute =
            Builder.Required("Radius", AttributeKind::Float, "How far the cylinder reaches from its axis.");

        AttributeDescription HalfHeightAttribute = Builder.Required(
            "HalfHeight", AttributeKind::Float,
            "How far the cylinder reaches either side of its plane, which runs through Origin at its middle. A "
            "negative value is read as its size.");

        ComponentDescription Description = Builder.Build();
    };

    const CylinderRegion::StaticFields& CylinderRegion::GetStaticFields()
    {
        static const StaticFields staticFields;
        return staticFields;
    }

    const DescriptionBuilder& CylinderRegion::Builder()
    {
        return GetStaticFields().Builder;
    }

    const AttributeDescription& CylinderRegion::RadiusAttribute()
    {
        return GetStaticFields().RadiusAttribute;
    }

    const AttributeDescription& CylinderRegion::HalfHeightAttribute()
    {
        return GetStaticFields().HalfHeightAttribute;
    }

    const ComponentDescription& CylinderRegion::Description()
    {
        return GetStaticFields().Description;
    }

    float CylinderRegion::GetRadius() const
    {
        return _radius;
    }

    void CylinderRegion::SetRadius(float value)
    {
        _radius = value;
    }

    float CylinderRegion::GetHalfHeight() const
    {
        return _halfHeight;
    }

    void CylinderRegion::SetHalfHeight(float value)
    {
        _halfHeight = std::fabs(value);
    }

    bool CylinderRegion::OnInit(AiCreationData& creationData)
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

    bool CylinderRegion::IsInShape(Vector3 local)
    {
        // Port only: the local the C# declares inside the call as out float height.
        float height;
        Vector2 point = InPlane(local, height);

        // Height is local Y, so the half height takes the tolerance along it.
        return std::fabs(height) <= GetHalfHeight() + GetToleranceAlongAxes().GetY() &&
               point.GetSquaredMagnitude() <= MathHelpers::SquaredReach(GetRadius(), GetToleranceInPlane());
    }

    bool CylinderRegion::TryGetRandomLocalPosition(Vector3& local)
    {
        Vector2 point = MathHelpers::RandomInDisc(GetRandomSource(), GetRadius());
        float height = MathHelpers::RandomInRange(GetRandomSource(), -GetHalfHeight(), GetHalfHeight());

        local = OutOfPlane(point, height);

        return true;
    }

    std::string_view CylinderRegion::GetTypeName() const
    {
        return "CylinderRegion";
    }
}

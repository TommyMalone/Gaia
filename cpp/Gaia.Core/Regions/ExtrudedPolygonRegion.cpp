#include "Regions/ExtrudedPolygonRegion.h"

#include <cmath>

#include "Factories/AiCreationData.h"
#include "Factories/AttributeKind.h"
#include "Porting/Numbers.h"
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

    struct ExtrudedPolygonRegion::StaticFields
    {
        DescriptionBuilder Builder =
            DescribeFootprint("A footprint of any shape given a height, with its Origin halfway up.");

        AttributeDescription HalfHeightAttribute = Builder.Required(
            "HalfHeight", AttributeKind::Float,
            "How far the shape reaches either side of its plane, which runs through Origin halfway up, so a room 3 "
            "high on a floor at 0 has Origin y 1.5 and HalfHeight 1.5. A negative value is read as its size.");

        ComponentDescription Description = Builder.Build();
    };

    const ExtrudedPolygonRegion::StaticFields& ExtrudedPolygonRegion::GetStaticFields()
    {
        static const StaticFields staticFields;
        return staticFields;
    }

    const DescriptionBuilder& ExtrudedPolygonRegion::Builder()
    {
        return GetStaticFields().Builder;
    }

    const AttributeDescription& ExtrudedPolygonRegion::HalfHeightAttribute()
    {
        return GetStaticFields().HalfHeightAttribute;
    }

    const ComponentDescription& ExtrudedPolygonRegion::Description()
    {
        return GetStaticFields().Description;
    }

    float ExtrudedPolygonRegion::GetHalfHeight() const
    {
        return _halfHeight;
    }

    void ExtrudedPolygonRegion::SetHalfHeight(float value)
    {
        _halfHeight = Porting::Abs(value);
    }

    bool ExtrudedPolygonRegion::OnInit(AiCreationData& creationData)
    {
        // Port only: the local the C# declares inside the call as out float halfHeight.
        float halfHeight;

        if (!creationData.GetNode().ReadFloat(HalfHeightAttribute().GetName(), halfHeight))
        {
            return false;
        }

        SetHalfHeight(halfHeight);
        return LoadFootprint(creationData);
    }

    bool ExtrudedPolygonRegion::IsInShape(Vector3 local)
    {
        // Port only: the local the C# declares inside the call as out float height.
        float height;
        Vector2 point = InPlane(local, height);

        // Height is local Y, so the half height takes the tolerance along it.
        return Porting::Abs(height) <= GetHalfHeight() + GetToleranceAlongAxes().GetY() && IsInFootprint(point);
    }

    bool ExtrudedPolygonRegion::TryGetRandomLocalPosition(Vector3& local)
    {
        // Port only: the local the C# declares inside the call as out Vector2 point.
        Vector2 point;
        if (!TryGetRandomFootprintPoint(point))
        {
            local = Vector3::Zero;

            return false;
        }

        local = OutOfPlane(point, MathHelpers::RandomInRange(GetRandomSource(), -GetHalfHeight(), GetHalfHeight()));

        return true;
    }

    std::string_view ExtrudedPolygonRegion::GetTypeName() const
    {
        return "ExtrudedPolygonRegion";
    }
}

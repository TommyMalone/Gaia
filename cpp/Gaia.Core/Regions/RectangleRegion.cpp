#include "Regions/RectangleRegion.h"

#include <cmath>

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
    using Spatial::Vector2;
    using Spatial::Vector3;

    struct RectangleRegion::StaticFields
    {
        DescriptionBuilder Builder = DescribeShape("A rectangle on the ground, which ignores height.");

        AttributeDescription ExtentsAttribute = Builder.Required(
            "Extents", AttributeKind::Vector2,
            "Half the rectangle's size, the first number along its own right and the second along its forward, the "
            "world's X and Z while it is unturned. A negative component is read as its size.");

        ComponentDescription Description = Builder.Build();
    };

    const RectangleRegion::StaticFields& RectangleRegion::GetStaticFields()
    {
        static const StaticFields staticFields;
        return staticFields;
    }

    const DescriptionBuilder& RectangleRegion::Builder()
    {
        return GetStaticFields().Builder;
    }

    const AttributeDescription& RectangleRegion::ExtentsAttribute()
    {
        return GetStaticFields().ExtentsAttribute;
    }

    const ComponentDescription& RectangleRegion::Description()
    {
        return GetStaticFields().Description;
    }

    RectangleRegion::RectangleRegion()
    {
    }

    RectangleRegion::RectangleRegion(Vector3 center, Vector2 extents)
    {
        SetOrigin(center);
        SetExtents(extents);
    }

    Vector2 RectangleRegion::GetExtents() const
    {
        return _extents;
    }

    void RectangleRegion::SetExtents(Vector2 value)
    {
        _extents = Vector2(std::fabs(value.GetX()), std::fabs(value.GetY()));
    }

    bool RectangleRegion::OnInit(AiCreationData& creationData)
    {
        // Port only: the local the C# declares inside the call as out Vector2 extents.
        Vector2 extents;

        if (!creationData.GetNode().ReadVector2(ExtentsAttribute().GetName(), extents))
        {
            return false;
        }

        SetExtents(extents);
        return true;
    }

    bool RectangleRegion::IsInShape(Vector3 local)
    {
        // Port only: the locals the C# discards as out _.
        float height;
        float toleranceHeight;
        Vector2 point = InPlane(local, height);
        Vector2 tolerance = InPlane(GetToleranceAlongAxes(), toleranceHeight);

        return std::fabs(point.GetX()) <= GetExtents().GetX() + tolerance.GetX() &&
               std::fabs(point.GetY()) <= GetExtents().GetY() + tolerance.GetY();
    }

    bool RectangleRegion::TryGetRandomLocalPosition(Vector3& local)
    {
        // Port: each pick is taken into a local first, since C++ leaves the order of a call's arguments open and C#
        // evaluates them left to right, picking X, then Y from the source.
        float x = MathHelpers::RandomInRange(GetRandomSource(), -GetExtents().GetX(), GetExtents().GetX());
        float y = MathHelpers::RandomInRange(GetRandomSource(), -GetExtents().GetY(), GetExtents().GetY());
        Vector2 point(x, y);

        local = OutOfPlane(point, 0.0f);

        return true;
    }

    std::string_view RectangleRegion::GetTypeName() const
    {
        return "RectangleRegion";
    }
}

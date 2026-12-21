#include "Regions/BoxRegion.h"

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
    using Spatial::Vector3;

    struct BoxRegion::StaticFields
    {
        DescriptionBuilder Builder = DescribeShape("A box that can be placed and turned.");

        AttributeDescription ExtentsAttribute = Builder.Required(
            "Extents", AttributeKind::Vector3,
            "Half the box's size along its own right, up and forward. A negative component is read as its size.");

        ComponentDescription Description = Builder.Build();
    };

    const BoxRegion::StaticFields& BoxRegion::GetStaticFields()
    {
        static const StaticFields staticFields;
        return staticFields;
    }

    const DescriptionBuilder& BoxRegion::Builder()
    {
        return GetStaticFields().Builder;
    }

    const AttributeDescription& BoxRegion::ExtentsAttribute()
    {
        return GetStaticFields().ExtentsAttribute;
    }

    const ComponentDescription& BoxRegion::Description()
    {
        return GetStaticFields().Description;
    }

    BoxRegion::BoxRegion()
    {
    }

    BoxRegion::BoxRegion(Vector3 center, Vector3 extents)
    {
        SetOrigin(center);
        SetExtents(extents);
    }

    Vector3 BoxRegion::GetExtents() const
    {
        return _extents;
    }

    void BoxRegion::SetExtents(Vector3 value)
    {
        _extents = Vector3(std::fabs(value.GetX()), std::fabs(value.GetY()), std::fabs(value.GetZ()));
    }

    bool BoxRegion::OnInit(AiCreationData& creationData)
    {
        // Port only: the local the C# declares inside the call as out Vector3 extents.
        Vector3 extents;

        if (!creationData.GetNode().ReadVector3(ExtentsAttribute().GetName(), extents))
        {
            return false;
        }

        SetExtents(extents);
        return true;
    }

    bool BoxRegion::IsInShape(Vector3 local)
    {
        Vector3 tolerance = GetToleranceAlongAxes();

        return std::fabs(local.GetX()) <= GetExtents().GetX() + tolerance.GetX() &&
               std::fabs(local.GetY()) <= GetExtents().GetY() + tolerance.GetY() &&
               std::fabs(local.GetZ()) <= GetExtents().GetZ() + tolerance.GetZ();
    }

    bool BoxRegion::TryGetRandomLocalPosition(Vector3& local)
    {
        local = MathHelpers::RandomInBox(GetRandomSource(), Vector3::Zero - GetExtents(), GetExtents());

        return true;
    }

    std::string_view BoxRegion::GetTypeName() const
    {
        return "BoxRegion";
    }
}

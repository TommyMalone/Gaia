#include "Regions/PolygonRegion.h"

#include "Factories/AiCreationData.h"
#include "Factories/DescriptionBuilder.h"
#include "Spatial/Vector2.h"

namespace Gaia::Core::Regions
{
    using Factories::AiCreationData;
    using Factories::ComponentDescription;
    using Spatial::Vector2;
    using Spatial::Vector3;

    struct PolygonRegion::StaticFields
    {
        ComponentDescription Description =
            DescribeFootprint("A footprint of any shape on the ground, which ignores height.").Build();
    };

    const PolygonRegion::StaticFields& PolygonRegion::GetStaticFields()
    {
        static const StaticFields staticFields;
        return staticFields;
    }

    const ComponentDescription& PolygonRegion::Description()
    {
        return GetStaticFields().Description;
    }

    bool PolygonRegion::OnInit(AiCreationData& creationData)
    {
        return LoadFootprint(creationData);
    }

    bool PolygonRegion::IsInShape(Vector3 local)
    {
        // Port only: the local the C# discards as out _.
        float height;
        return IsInFootprint(InPlane(local, height));
    }

    bool PolygonRegion::TryGetRandomLocalPosition(Vector3& local)
    {
        // Port only: the local the C# declares inside the call as out Vector2 point.
        Vector2 point;
        if (!TryGetRandomFootprintPoint(point))
        {
            local = Vector3::Zero;

            return false;
        }

        local = OutOfPlane(point, 0.0f);

        return true;
    }

    std::string_view PolygonRegion::GetTypeName() const
    {
        return "PolygonRegion";
    }
}

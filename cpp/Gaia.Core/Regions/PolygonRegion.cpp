#include "Regions/PolygonRegion.h"

#include "Spatial/Vector2.h"

namespace Gaia::Core::Regions
{
    using Spatial::Vector2;
    using Spatial::Vector3;

    // Pending loading: OnInit.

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

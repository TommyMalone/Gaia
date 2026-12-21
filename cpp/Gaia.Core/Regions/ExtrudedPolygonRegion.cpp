#include "Regions/ExtrudedPolygonRegion.h"

#include <cmath>

#include "Spatial/MathHelpers.h"
#include "Spatial/Vector2.h"

namespace Gaia::Core::Regions
{
    using Spatial::MathHelpers;
    using Spatial::Vector2;
    using Spatial::Vector3;

    float ExtrudedPolygonRegion::GetHalfHeight() const
    {
        return _halfHeight;
    }

    void ExtrudedPolygonRegion::SetHalfHeight(float value)
    {
        _halfHeight = std::fabs(value);
    }

    // Pending loading: OnInit.

    bool ExtrudedPolygonRegion::IsInShape(Vector3 local)
    {
        // Port only: the local the C# declares inside the call as out float height.
        float height;
        Vector2 point = InPlane(local, height);

        // Height is local Y, so the half height takes the tolerance along it.
        return std::fabs(height) <= GetHalfHeight() + GetToleranceAlongAxes().GetY() && IsInFootprint(point);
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

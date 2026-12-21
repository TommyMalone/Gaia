#include "Regions/CylinderRegion.h"

#include <cmath>

#include "Spatial/MathHelpers.h"
#include "Spatial/Vector2.h"

namespace Gaia::Core::Regions
{
    using Spatial::MathHelpers;
    using Spatial::Vector2;
    using Spatial::Vector3;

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

    // Pending loading: OnInit.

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

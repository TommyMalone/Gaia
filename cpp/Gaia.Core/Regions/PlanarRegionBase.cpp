#include "Regions/PlanarRegionBase.h"

#include "Porting/Numbers.h"

namespace Gaia::Core::Regions
{
    using Spatial::Vector2;
    using Spatial::Vector3;

    float PlanarRegionBase::GetToleranceInPlane() const
    {
        return Porting::Max(GetToleranceAlongAxes().GetX(), GetToleranceAlongAxes().GetZ());
    }

    Vector2 PlanarRegionBase::InPlane(Vector3 local, float& height)
    {
        height = local.GetY();

        return Vector2(local.GetX(), local.GetZ());
    }

    Vector3 PlanarRegionBase::OutOfPlane(Vector2 point, float height)
    {
        return Vector3(point.GetX(), height, point.GetY());
    }
}

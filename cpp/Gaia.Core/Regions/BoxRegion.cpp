#include "Regions/BoxRegion.h"

#include <cmath>

#include "Spatial/MathHelpers.h"

namespace Gaia::Core::Regions
{
    using Spatial::MathHelpers;
    using Spatial::Vector3;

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

    // Pending loading: OnInit.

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

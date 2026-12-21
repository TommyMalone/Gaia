#include "Regions/RectangleRegion.h"

#include <cmath>

#include "Spatial/MathHelpers.h"

namespace Gaia::Core::Regions
{
    using Spatial::MathHelpers;
    using Spatial::Vector2;
    using Spatial::Vector3;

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

    // Pending loading: OnInit.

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

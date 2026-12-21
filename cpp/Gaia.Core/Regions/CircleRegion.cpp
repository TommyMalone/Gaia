#include "Regions/CircleRegion.h"

#include "Spatial/MathHelpers.h"

namespace Gaia::Core::Regions
{
    using Spatial::MathHelpers;
    using Spatial::Vector3;

    float CircleRegion::GetRadius() const
    {
        return _radius;
    }

    void CircleRegion::SetRadius(float value)
    {
        _radius = value;
    }

    // Pending loading: OnInit.

    bool CircleRegion::IsInShape(Vector3 local)
    {
        // Port only: the local the C# discards as out _.
        float height;
        return InPlane(local, height).GetSquaredMagnitude() <=
               MathHelpers::SquaredReach(GetRadius(), GetToleranceInPlane());
    }

    bool CircleRegion::TryGetRandomLocalPosition(Vector3& local)
    {
        local = OutOfPlane(MathHelpers::RandomInDisc(GetRandomSource(), GetRadius()), 0.0f);

        return true;
    }

    std::string_view CircleRegion::GetTypeName() const
    {
        return "CircleRegion";
    }
}

#include "Regions/CapsuleRegion.h"

#include <algorithm>
#include <cmath>

#include "Porting/Numbers.h"
#include "Spatial/MathHelpers.h"

namespace Gaia::Core::Regions
{
    using Spatial::MathHelpers;
    using Spatial::Vector3;

    float CapsuleRegion::GetHalfHeight() const
    {
        return _halfHeight;
    }

    void CapsuleRegion::SetHalfHeight(float value)
    {
        _halfHeight = value;
    }

    float CapsuleRegion::GetRadius() const
    {
        return _radius;
    }

    void CapsuleRegion::SetRadius(float value)
    {
        _radius = std::fabs(value);
    }

    // Pending loading: OnInit.

    bool CapsuleRegion::IsInShape(Vector3 local)
    {
        float segmentReach = Porting::Max(GetHalfHeight() - GetRadius(), 0.0f);
        float clampedY = std::clamp(local.GetY(), -segmentReach, segmentReach);
        Vector3 nearestOnSegment(0.0f, clampedY, 0.0f);

        return Vector3::SquaredDistance(nearestOnSegment, local) <=
               MathHelpers::SquaredReach(GetRadius(), GetToleranceInAnyDirection());
    }

    bool CapsuleRegion::TryGetRandomLocalPosition(Vector3& local)
    {
        Vector3 reach(GetRadius(), Porting::Max(GetHalfHeight(), GetRadius()), GetRadius());

        return TryRejectionSample(Vector3::Zero - reach, reach, local);
    }

    std::string_view CapsuleRegion::GetTypeName() const
    {
        return "CapsuleRegion";
    }
}

#include "Regions/SphereRegion.h"

#include "Spatial/MathHelpers.h"

namespace Gaia::Core::Regions
{
    using Spatial::MathHelpers;
    using Spatial::Vector3;

    float SphereRegion::GetRadius() const
    {
        return _radius;
    }

    void SphereRegion::SetRadius(float value)
    {
        _radius = value;
    }

    // Pending loading: OnInit.

    bool SphereRegion::IsInShape(Vector3 local)
    {
        return local.GetSquaredMagnitude() <= MathHelpers::SquaredReach(GetRadius(), GetToleranceInAnyDirection());
    }

    bool SphereRegion::TryGetRandomLocalPosition(Vector3& local)
    {
        Vector3 reach(GetRadius(), GetRadius(), GetRadius());

        return TryRejectionSample(Vector3::Zero - reach, reach, local);
    }

    std::string_view SphereRegion::GetTypeName() const
    {
        return "SphereRegion";
    }
}

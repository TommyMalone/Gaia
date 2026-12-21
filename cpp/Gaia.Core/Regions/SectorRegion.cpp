#include "Regions/SectorRegion.h"

#include <cmath>

#include "Porting/Numbers.h"
#include "Spatial/MathHelpers.h"

namespace Gaia::Core::Regions
{
    using Spatial::MathHelpers;
    using Spatial::Vector2;
    using Spatial::Vector3;

    float SectorRegion::GetAngle() const
    {
        return _angle;
    }

    void SectorRegion::SetAngle(float value)
    {
        _angle = value;

        // Halved, converted to radians and its cosine and sine taken once here rather than on every containment
        // test and pick.
        _halfAngleInRadians = value * 0.5f * MathHelpers::DegreesToRadians;
        _cosineOfHalfAngle = std::cos(_halfAngleInRadians);
        _sineOfHalfAngle = std::sin(_halfAngleInRadians);
    }

    float SectorRegion::GetRange() const
    {
        return _range;
    }

    void SectorRegion::SetRange(float value)
    {
        _range = value;
    }

    float SectorRegion::GetHalfHeight() const
    {
        return _halfHeight;
    }

    void SectorRegion::SetHalfHeight(float value)
    {
        _halfHeight = std::fabs(value);
    }

    // Pending loading: OnInit.

    bool SectorRegion::IsInShape(Vector3 local)
    {
        // Port only: the local the C# declares inside the call as out float height.
        float height;
        Vector2 point = InPlane(local, height);
        float squaredDistance = point.GetSquaredMagnitude();

        // Height is local Y, so the half height takes the tolerance along it.
        if (std::fabs(height) > _halfHeight + GetToleranceAlongAxes().GetY() ||
            squaredDistance > MathHelpers::SquaredReach(GetRange(), GetToleranceInPlane()))
        {
            return false;
        }

        // A point is within half of Angle of forward when its forward component is at least its distance times the
        // cosine of that half. Both sides are squared to leave out the root, which needs a second form once the
        // opening passes a half turn and the cosine is negative.
        float ahead = point.GetY();
        float squaredBound = _cosineOfHalfAngle * _cosineOfHalfAngle * squaredDistance;

        bool isWithinTheOpening = _cosineOfHalfAngle >= 0.0f
            ? ahead >= 0.0f && ahead * ahead >= squaredBound
            : ahead >= 0.0f || ahead * ahead <= squaredBound;

        return isWithinTheOpening || IsNearAStraightSide(point);
    }

    bool SectorRegion::TryGetRandomLocalPosition(Vector3& local)
    {
        // The square root keeps the points even across the area, as in MathHelpers.RandomInDisc. The turn is
        // measured from forward toward the right, so its sine gives the plane's X and its cosine the plane's Y.
        float distance = GetRange() * std::sqrt(GetRandomSource().NextFloat());
        float turn = MathHelpers::RandomInRange(GetRandomSource(), -_halfAngleInRadians, _halfAngleInRadians);
        float height = MathHelpers::RandomInRange(GetRandomSource(), -_halfHeight, _halfHeight);

        local = OutOfPlane(Vector2(distance * std::sin(turn), distance * std::cos(turn)), height);
        return true;
    }

    bool SectorRegion::IsNearAStraightSide(Vector2 point) const
    {
        // Folded across forward, the point lies nearer the right side, which runs from Origin along the
        // half-angle's sine and cosine. The side's nearest point to it is the point's projection onto the side,
        // held between Origin and Range, so a point past either end is measured from that end, as PolygonRegionBase
        // measures a footprint's edge.
        Vector2 folded(std::fabs(point.GetX()), point.GetY());
        Vector2 alongTheSide(_sineOfHalfAngle, _cosineOfHalfAngle);
        float distanceAlong = Porting::Max(Porting::Min(Vector2::Dot(folded, alongTheSide), GetRange()), 0.0f);
        float tolerance = GetToleranceInPlane();

        return Vector2::SquaredDistance(alongTheSide * distanceAlong, folded) <= tolerance * tolerance;
    }

    std::string_view SectorRegion::GetTypeName() const
    {
        return "SectorRegion";
    }
}

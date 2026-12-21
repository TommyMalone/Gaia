#include "Regions/SectorRegion.h"

#include <cmath>
#include <string>

#include "Factories/AiCreationData.h"
#include "Factories/AttributeKind.h"
#include "Porting/Numbers.h"
#include "Spatial/MathHelpers.h"
#include "Specifications/SpecificationNode.h"

namespace Gaia::Core::Regions
{
    using Factories::AiCreationData;
    using Factories::AttributeDescription;
    using Factories::AttributeKind;
    using Factories::ComponentDescription;
    using Factories::DescriptionBuilder;
    using Spatial::MathHelpers;
    using Spatial::Vector2;
    using Spatial::Vector3;
    using Specifications::SpecificationNode;

    struct SectorRegion::StaticFields
    {
        DescriptionBuilder Builder = DescribeShape(
            "An upright slice of a cylinder around its Origin, opening ahead, such as a field of view.");

        AttributeDescription AngleAttribute = Builder.Required(
            "Angle", AttributeKind::Float,
            "How wide the sector opens, in degrees, half to either side of its forward. Above 0 and at most 360, where "
            "360 is the whole disc. A half-angle from forward to one edge, such as Unreal's Peripheral Vision Half "
            "Angle, is doubled to give Angle.");

        AttributeDescription RangeAttribute = Builder.Required(
            "Range", AttributeKind::Float,
            "How far the sector reaches from its Origin, measured in its plane. Above 0. Scale multiplies it, and so "
            "does the scale of an OriginTarget the sector follows unless AbsoluteScale is true.");

        AttributeDescription HalfHeightAttribute = Builder.Required(
            "HalfHeight", AttributeKind::Float,
            "How far the sector reaches either side of its plane, which runs through Origin at its middle. A negative "
            "value is read as its size.");

        ComponentDescription Description = Builder.Build();
    };

    const SectorRegion::StaticFields& SectorRegion::GetStaticFields()
    {
        static const StaticFields staticFields;
        return staticFields;
    }

    const DescriptionBuilder& SectorRegion::Builder()
    {
        return GetStaticFields().Builder;
    }

    const AttributeDescription& SectorRegion::AngleAttribute()
    {
        return GetStaticFields().AngleAttribute;
    }

    const AttributeDescription& SectorRegion::RangeAttribute()
    {
        return GetStaticFields().RangeAttribute;
    }

    const AttributeDescription& SectorRegion::HalfHeightAttribute()
    {
        return GetStaticFields().HalfHeightAttribute;
    }

    const ComponentDescription& SectorRegion::Description()
    {
        return GetStaticFields().Description;
    }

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
        _halfHeight = Porting::Abs(value);
    }

    bool SectorRegion::OnInit(AiCreationData& creationData)
    {
        SpecificationNode& node = creationData.GetNode();

        float angle;
        float range;
        float halfHeight;

        if (!node.ReadFloat(AngleAttribute().GetName(), angle))
        {
            return false;
        }

        // A width at or below 0 or past 360 could mean the rest of the disc or more than a whole turn, so a file
        // that writes one is refused rather than read.
        if (angle <= 0.0f || angle > 360.0f)
        {
            // Port only: the local the C# declares inside the call as out string angleText.
            std::string angleText;
            node.TryGetString(AngleAttribute().GetName(), angleText);
            node.ReportMalformed(AngleAttribute().GetName(), angleText, "above 0 and at most 360");
            return false;
        }

        if (!node.ReadFloat(RangeAttribute().GetName(), range))
        {
            return false;
        }

        // A range of 0 holds nothing, and a negative one could mean a slice opening behind Origin, so a file that
        // writes either is refused rather than read.
        if (range <= 0.0f)
        {
            // Port only: the local the C# declares inside the call as out string rangeText.
            std::string rangeText;
            node.TryGetString(RangeAttribute().GetName(), rangeText);
            node.ReportMalformed(RangeAttribute().GetName(), rangeText, "above 0");
            return false;
        }

        if (!node.ReadFloat(HalfHeightAttribute().GetName(), halfHeight))
        {
            return false;
        }

        SetAngle(angle);
        SetRange(range);
        SetHalfHeight(halfHeight);
        return true;
    }

    bool SectorRegion::IsInShape(Vector3 local)
    {
        // Port only: the local the C# declares inside the call as out float height.
        float height;
        Vector2 point = InPlane(local, height);
        float squaredDistance = point.GetSquaredMagnitude();

        // Height is local Y, so the half height takes the tolerance along it.
        if (Porting::Abs(height) > _halfHeight + GetToleranceAlongAxes().GetY() ||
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
        Vector2 folded(Porting::Abs(point.GetX()), point.GetY());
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

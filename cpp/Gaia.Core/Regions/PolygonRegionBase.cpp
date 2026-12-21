#include "Regions/PolygonRegionBase.h"

#include <algorithm>
#include <cstddef>

#include "Factories/AiCreationData.h"
#include "Factories/ComponentDescription.h"
#include "Porting/Numbers.h"
#include "Specifications/SpecificationNode.h"
#include "Spatial/MathHelpers.h"

namespace Gaia::Core::Regions
{
    using Factories::AiCreationData;
    using Factories::AttributeDescription;
    using Factories::AttributeKind;
    using Factories::ComponentDescription;
    using Factories::DescriptionBuilder;
    using Factories::SlotDescription;
    using Spatial::MathHelpers;
    using Spatial::Vector2;
    using Specifications::SpecificationNode;

    struct PolygonRegionBase::StaticFields
    {
        DescriptionBuilder CornerBuilder = DescriptionBuilder("One corner of the footprint.");

        AttributeDescription PositionAttribute = CornerBuilder.Required(
            "Position", AttributeKind::Vector2,
            "Where the corner is in the shape's plane, measured from Origin, the first number along the shape's right and "
            "the second along its forward, the world's X and Z while the shape is unturned.");

        // Port only: CornerDescription, the description CornerBuilder.Build() makes for CornerSlot, held here because
        // the slot points at it.
        ComponentDescription CornerDescription = CornerBuilder.Build();

        SlotDescription CornerSlot = SlotDescription("Corner", "Corner", CornerDescription, MinCornerCount,
                                                     SlotDescription::Unbounded);
    };

    const PolygonRegionBase::StaticFields& PolygonRegionBase::GetStaticFields()
    {
        static const StaticFields staticFields;
        return staticFields;
    }

    const DescriptionBuilder& PolygonRegionBase::CornerBuilder()
    {
        return GetStaticFields().CornerBuilder;
    }

    const AttributeDescription& PolygonRegionBase::PositionAttribute()
    {
        return GetStaticFields().PositionAttribute;
    }

    const SlotDescription& PolygonRegionBase::CornerSlot()
    {
        return GetStaticFields().CornerSlot;
    }

    const std::vector<Vector2>& PolygonRegionBase::GetCorners() const
    {
        return _corners;
    }

    bool PolygonRegionBase::HasArea() const
    {
        return static_cast<int>(_corners.size()) >= MinCornerCount;
    }

    bool PolygonRegionBase::LoadFootprint(AiCreationData& creationData)
    {
        SpecificationNode& node = creationData.GetNode();

        for (const std::shared_ptr<SpecificationNode>& child : node.GetChildren())
        {
            if (child->GetName() != CornerSlot().GetName())
            {
                continue;
            }

            // Port only: the local the C# declares inside the call as out Vector2 corner.
            Vector2 corner;

            if (!child->ReadVector2(PositionAttribute().GetName(), corner))
            {
                return false;
            }

            AddCorner(corner);
        }

        return true;
    }

    void PolygonRegionBase::AddCorner(Vector2 corner)
    {
        if (_corners.size() == 0)
        {
            _boundsMin = _boundsMax = corner;
        }
        else
        {
            _boundsMin = Vector2(Porting::Min(_boundsMin.GetX(), corner.GetX()),
                                 Porting::Min(_boundsMin.GetY(), corner.GetY()));
            _boundsMax = Vector2(Porting::Max(_boundsMax.GetX(), corner.GetX()),
                                 Porting::Max(_boundsMax.GetY(), corner.GetY()));
        }

        _corners.push_back(corner);
    }

    DescriptionBuilder PolygonRegionBase::DescribeFootprint(std::string_view summary)
    {
        // Port: the builder is moved out of the chain, since it is never copied.
        return std::move(DescribeShape(summary).Add(CornerSlot()));
    }

    bool PolygonRegionBase::IsInFootprint(Vector2 point) const
    {
        // The on-edge walk can only turn an outside into an inside, so it runs only for the points the crossings
        // call outside. A point they call inside measures no edge's distance.
        return HasArea() && (CrossesAnOddNumberOfEdges(point) || IsOnAnEdge(point));
    }

    bool PolygonRegionBase::CrossesAnOddNumberOfEdges(Vector2 point) const
    {
        bool isInside = false;

        // Each edge runs from the previous corner to the current one. The previous index starts at the last corner
        // so that the first edge tested is the closing edge, from the last corner back around to the first.
        int previousCornerIndex = static_cast<int>(_corners.size()) - 1;

        for (int cornerIndex = 0; cornerIndex < static_cast<int>(_corners.size()); cornerIndex++)
        {
            if (EdgeCrossesRay(_corners[static_cast<std::size_t>(previousCornerIndex)],
                               _corners[static_cast<std::size_t>(cornerIndex)], point))
            {
                isInside = !isInside;
            }

            previousCornerIndex = cornerIndex;
        }

        return isInside;
    }

    bool PolygonRegionBase::IsOnAnEdge(Vector2 point) const
    {
        // Squared once for the walk rather than at every edge.
        float tolerance = GetToleranceInPlane();
        float squaredTolerance = tolerance * tolerance;

        int previousCornerIndex = static_cast<int>(_corners.size()) - 1;

        for (int cornerIndex = 0; cornerIndex < static_cast<int>(_corners.size()); cornerIndex++)
        {
            if (IsOnEdge(_corners[static_cast<std::size_t>(previousCornerIndex)],
                         _corners[static_cast<std::size_t>(cornerIndex)], point, squaredTolerance))
            {
                return true;
            }

            previousCornerIndex = cornerIndex;
        }

        return false;
    }

    bool PolygonRegionBase::TryGetRandomFootprintPoint(Vector2& point)
    {
        if (HasArea())
        {
            for (int attempt = 0; attempt < MathHelpers::MaxSampleAttempts; attempt++)
            {
                // Port: each pick is taken into a local first, since C++ leaves the order of a call's arguments open
                // and C# evaluates them left to right, picking X, then Y from the source.
                float x = MathHelpers::RandomInRange(GetRandomSource(), _boundsMin.GetX(), _boundsMax.GetX());
                float y = MathHelpers::RandomInRange(GetRandomSource(), _boundsMin.GetY(), _boundsMax.GetY());
                point = Vector2(x, y);

                if (IsInFootprint(point))
                {
                    return true;
                }
            }
        }

        point = Vector2::Zero;

        return false;
    }

    bool PolygonRegionBase::EdgeCrossesRay(Vector2 edgeStart, Vector2 edgeEnd, Vector2 point)
    {
        // An edge can only cross the ray if its two ends lie on opposite sides of the ray's Y.
        bool straddlesRay = (edgeStart.GetY() > point.GetY()) != (edgeEnd.GetY() > point.GetY());

        if (!straddlesRay)
        {
            return false;
        }

        // Where along X the edge passes through the ray's Y. The division is safe, since straddling the ray means
        // the two ends have different Y.
        float fractionAlongEdge = (point.GetY() - edgeStart.GetY()) / (edgeEnd.GetY() - edgeStart.GetY());
        float crossingX = edgeStart.GetX() + (edgeEnd.GetX() - edgeStart.GetX()) * fractionAlongEdge;

        // The ray runs toward positive X, so only a crossing ahead of the point counts.
        return crossingX > point.GetX();
    }

    bool PolygonRegionBase::IsOnEdge(Vector2 edgeStart, Vector2 edgeEnd, Vector2 point, float squaredTolerance)
    {
        Vector2 edge = edgeEnd - edgeStart;
        Vector2 startToPoint = point - edgeStart;
        float squaredEdgeLength = edge.GetSquaredMagnitude();

        // Where the edge's nearest point to the point lies along it, from 0 at its start to 1 at its end. Held to
        // that range, a point beyond either end is measured from the corner there. Two corners at the same place
        // make an edge with no length, whose nearest point is that place.
        float fractionAlongEdge = squaredEdgeLength > 0.0f
            ? std::clamp(Vector2::Dot(startToPoint, edge) / squaredEdgeLength, 0.0f, 1.0f)
            : 0.0f;
        Vector2 nearestOnEdge = edgeStart + edge * fractionAlongEdge;

        return Vector2::SquaredDistance(nearestOnEdge, point) <= squaredTolerance;
    }

    PolygonRegionBase* PolygonRegionBase::AsPolygonRegionBase()
    {
        return this;
    }
}

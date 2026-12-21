#include "Regions/ConvexHullRegion.h"

#include <cmath>
#include <cstddef>
#include <memory>

#include "Factories/AiCreationData.h"
#include "Factories/AttributeKind.h"
#include "Porting/Invariant.h"
#include "Porting/Numbers.h"
#include "Specifications/SpecificationNode.h"

namespace Gaia::Core::Regions
{
    using Factories::AiCreationData;
    using Factories::AttributeDescription;
    using Factories::AttributeKind;
    using Factories::ComponentDescription;
    using Factories::DescriptionBuilder;
    using Factories::SlotDescription;
    using Spatial::Plane;
    using Spatial::Vector3;
    using Specifications::SpecificationNode;

    struct ConvexHullRegion::StaticFields
    {
        DescriptionBuilder PlaneBuilder = DescriptionBuilder("One plane bounding the volume.");

        AttributeDescription NormalAttribute = PlaneBuilder.Required(
            "Normal", AttributeKind::Vector3, "Which way the plane faces, pointing out of the volume.");

        AttributeDescription DistanceAttribute = PlaneBuilder.Required(
            "Distance", AttributeKind::Float,
            "How far the plane sits from the hull's Origin along its normal, in the hull's own coordinates. The "
            "Normal's length does not change it. This is the negative of Unity's Plane.distance.");

        DescriptionBuilder Builder = DescribeShape("A volume bounded by planes.");

        // Port only: PlaneDescription, the description PlaneBuilder.Build() makes for PlaneSlot, held here because the
        // slot points at it.
        ComponentDescription PlaneDescription = PlaneBuilder.Build();

        SlotDescription PlaneSlot = Builder.Slot("Plane", PlaneDescription, MinPlaneCount, SlotDescription::Unbounded);

        ComponentDescription Description = Builder.Build();
    };

    const ConvexHullRegion::StaticFields& ConvexHullRegion::GetStaticFields()
    {
        static const StaticFields staticFields;
        return staticFields;
    }

    const DescriptionBuilder& ConvexHullRegion::PlaneBuilder()
    {
        return GetStaticFields().PlaneBuilder;
    }

    const AttributeDescription& ConvexHullRegion::NormalAttribute()
    {
        return GetStaticFields().NormalAttribute;
    }

    const AttributeDescription& ConvexHullRegion::DistanceAttribute()
    {
        return GetStaticFields().DistanceAttribute;
    }

    const DescriptionBuilder& ConvexHullRegion::Builder()
    {
        return GetStaticFields().Builder;
    }

    const SlotDescription& ConvexHullRegion::PlaneSlot()
    {
        return GetStaticFields().PlaneSlot;
    }

    const ComponentDescription& ConvexHullRegion::Description()
    {
        return GetStaticFields().Description;
    }

    const std::vector<Plane>& ConvexHullRegion::GetLocalPlanes() const
    {
        return _planes;
    }

    bool ConvexHullRegion::OnInit(AiCreationData& creationData)
    {
        SpecificationNode& node = creationData.GetNode();

        // The factory refused any child the description does not name, and Init has loaded the OriginTarget, so
        // only the Plane children are read here.
        for (const std::shared_ptr<SpecificationNode>& child : node.GetChildren())
        {
            if (child->GetName() != PlaneSlot().GetName())
            {
                continue;
            }

            // Port only: the locals the C# declares inside the calls as out Vector3 normal and out float distance.
            Vector3 normal;
            float distance;

            // In the C#, a Stryker directive stands here, turning off a mutant of an out variable's condition used
            // after the if, which does not compile. The C++ declares the locals before the if, and Stryker does not
            // run on it.
            if (!child->ReadVector3(NormalAttribute().GetName(), normal) ||
                !child->ReadFloat(DistanceAttribute().GetName(), distance))
            {
                return false;
            }

            if (normal.GetSquaredMagnitude() == 0.0f)
            {
                creationData.ReportError("Line " + Porting::FormatInvariant(child->GetLineNumber()) + ", the " +
                                         child->GetNameSpelling() + " element's Normal has no length");
                return false;
            }

            // The Normal is brought to unit length here, so the plane stands at the Distance written. The Plane
            // constructor would otherwise divide the Distance by the Normal's length as well.
            AddPlane(Plane(normal / normal.GetMagnitude(), distance));
        }

        // Refused here rather than left to the factory's count of the slot, since the sentence gives the reason
        // for the minimum, which a count alone cannot.
        if (static_cast<int>(_planes.size()) < MinPlaneCount)
        {
            creationData.ReportError("Line " + Porting::FormatInvariant(node.GetLineNumber()) + ", the " +
                                     node.GetNameSpelling() + " element has fewer than " +
                                     Porting::FormatInvariant(MinPlaneCount) +
                                     " Plane elements, too few to close a volume");
            return false;
        }

        return true;
    }

    void ConvexHullRegion::AddPlane(Plane plane)
    {
        _planes.push_back(plane);
        _boundsAreCurrent = false;
    }

    bool ConvexHullRegion::TryGetLocalBounds(Vector3& min, Vector3& max)
    {
        EnsureBounds();

        min = _boundsMin;
        max = _boundsMax;

        return _hasBounds;
    }

    bool ConvexHullRegion::IsInShape(Vector3 local)
    {
        if (_planes.size() == 0)
        {
            return false;
        }

        float tolerance = GetToleranceInAnyDirection();

        for (const Plane& plane : _planes)
        {
            if (plane.SignedDistance(local) > tolerance)
            {
                return false;
            }
        }

        return true;
    }

    bool ConvexHullRegion::TryGetRandomLocalPosition(Vector3& local)
    {
        // Port only: the locals the C# declares inside the call as out Vector3 min and out Vector3 max.
        Vector3 min;
        Vector3 max;
        if (!TryGetLocalBounds(min, max))
        {
            local = Vector3::Zero;

            return false;
        }

        return TryRejectionSample(min, max, local);
    }

    void ConvexHullRegion::EnsureBounds()
    {
        if (_boundsAreCurrent)
        {
            return;
        }

        _boundsAreCurrent = true;
        _hasBounds = false;

        if (static_cast<int>(_planes.size()) < MinPlaneCount)
        {
            return;
        }

        for (int firstIndex = 0; firstIndex < static_cast<int>(_planes.size()); firstIndex++)
        {
            for (int secondIndex = firstIndex + 1; secondIndex < static_cast<int>(_planes.size()); secondIndex++)
            {
                for (int thirdIndex = secondIndex + 1; thirdIndex < static_cast<int>(_planes.size()); thirdIndex++)
                {
                    // Port only: the local the C# declares inside the call as out Vector3 corner.
                    Vector3 corner;
                    if (!TryIntersect(_planes[static_cast<std::size_t>(firstIndex)],
                                      _planes[static_cast<std::size_t>(secondIndex)],
                                      _planes[static_cast<std::size_t>(thirdIndex)], corner))
                    {
                        continue;
                    }

                    if (IsOnHull(corner))
                    {
                        IncludeInBounds(corner);
                    }
                }
            }
        }
    }

    bool ConvexHullRegion::TryIntersect(Plane first, Plane second, Plane third, Vector3& point)
    {
        // Each plane is the equation Dot(Normal, point) = Distance, so a meeting point solves three linear
        // equations at once with the cited closed form. The determinant is zero when the normals are coplanar,
        // and then the planes have no single meeting point.
        Vector3 secondCrossThird = Vector3::Cross(second.GetNormal(), third.GetNormal());
        float determinant = Vector3::Dot(first.GetNormal(), secondCrossThird);

        if (Porting::Abs(determinant) < ParallelTolerance)
        {
            point = Vector3::Zero;

            return false;
        }

        Vector3 thirdCrossFirst = Vector3::Cross(third.GetNormal(), first.GetNormal());
        Vector3 firstCrossSecond = Vector3::Cross(first.GetNormal(), second.GetNormal());

        point = (secondCrossThird * first.GetDistance() + thirdCrossFirst * second.GetDistance() +
                 firstCrossSecond * third.GetDistance()) /
                determinant;

        return true;
    }

    bool ConvexHullRegion::IsOnHull(Vector3 corner) const
    {
        for (const Plane& plane : _planes)
        {
            if (plane.SignedDistance(corner) > CornerTolerance)
            {
                return false;
            }
        }

        return true;
    }

    void ConvexHullRegion::IncludeInBounds(Vector3 corner)
    {
        if (!_hasBounds)
        {
            _hasBounds = true;
            _boundsMin = corner;
            _boundsMax = corner;

            return;
        }

        _boundsMin = Vector3(Porting::Min(_boundsMin.GetX(), corner.GetX()), Porting::Min(_boundsMin.GetY(), corner.GetY()),
                             Porting::Min(_boundsMin.GetZ(), corner.GetZ()));

        _boundsMax = Vector3(Porting::Max(_boundsMax.GetX(), corner.GetX()), Porting::Max(_boundsMax.GetY(), corner.GetY()),
                             Porting::Max(_boundsMax.GetZ(), corner.GetZ()));
    }

    std::string_view ConvexHullRegion::GetTypeName() const
    {
        return "ConvexHullRegion";
    }
}

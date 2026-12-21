#include "Regions/ConvexHullRegion.h"

#include <cmath>
#include <cstddef>

#include "Porting/Numbers.h"

namespace Gaia::Core::Regions
{
    using Spatial::Plane;
    using Spatial::Vector3;

    const std::vector<Plane>& ConvexHullRegion::GetLocalPlanes() const
    {
        return _planes;
    }

    // Pending loading: OnInit.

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

        if (std::fabs(determinant) < ParallelTolerance)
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

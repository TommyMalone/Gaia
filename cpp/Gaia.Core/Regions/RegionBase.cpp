#include "Regions/RegionBase.h"

#include <cmath>

#include "Porting/Numbers.h"
#include "Spatial/MathHelpers.h"

namespace Gaia::Core::Regions
{
    using Services::Random::IRandomSource;
    using Spatial::MathHelpers;
    using Spatial::Rotation;
    using Spatial::Transform;
    using Spatial::Vector3;
    using Targets::TargetBase;

    RegionBase::RegionBase() = default;

    RegionBase::~RegionBase() = default;

    Vector3 RegionBase::GetOrigin() const
    {
        return _transform.GetOrigin();
    }

    void RegionBase::SetOrigin(Vector3 value)
    {
        _transform = _transform.WithOrigin(value);
    }

    Rotation RegionBase::GetRotation() const
    {
        return _transform.GetRotation();
    }

    void RegionBase::SetRotation(Rotation value)
    {
        _transform = Transform(_transform.GetOrigin(), value, _transform.GetScale());
    }

    Vector3 RegionBase::GetScale() const
    {
        return _transform.GetScale();
    }

    void RegionBase::SetScale(Vector3 value)
    {
        _transform = Transform(_transform.GetOrigin(), _transform.GetRotation(), value);
        _ownTolerance = TolerancesFor(value);
        SetToleranceAlongAxes(_ownTolerance);
    }

    bool RegionBase::GetAbsoluteRotation() const
    {
        return _absoluteRotation;
    }

    void RegionBase::SetAbsoluteRotation(bool value)
    {
        _absoluteRotation = value;
    }

    bool RegionBase::GetAbsoluteScale() const
    {
        return _absoluteScale;
    }

    void RegionBase::SetAbsoluteScale(bool value)
    {
        _absoluteScale = value;
    }

    TargetBase* RegionBase::GetOriginTarget() const
    {
        return _originTarget.get();
    }

    void RegionBase::SetOriginTarget(std::unique_ptr<TargetBase> value)
    {
        _originTarget = std::move(value);
    }

    IRandomSource& RegionBase::GetRandomSource() const
    {
        return *_randomSource;
    }

    void RegionBase::SetRandomSource(IRandomSource& value)
    {
        _randomSource = &value;
    }

    Vector3 RegionBase::GetToleranceAlongAxes() const
    {
        return _toleranceAlongAxes;
    }

    void RegionBase::SetToleranceAlongAxes(Vector3 value)
    {
        _toleranceAlongAxes = value;
    }

    float RegionBase::GetToleranceInAnyDirection() const
    {
        return Porting::Max(Porting::Max(GetToleranceAlongAxes().GetX(), GetToleranceAlongAxes().GetY()),
                            GetToleranceAlongAxes().GetZ());
    }

    // Pending loading: Init.

    // Pending loading: DescribeShape.

    // Pending loading: OnInit.

    // Pending loading: LoadOriginTarget.

    bool RegionBase::IsInRegion(Vector3 position)
    {
        // Port only: the local the C# declares inside the call as out Transform world.
        Transform world;
        return TryGetWorldTransform(world) && IsInShape(world.ToLocal(position));
    }

    bool RegionBase::TryGetRandomPosition(Vector3& position)
    {
        // Port only: the locals the C# declares inside the calls as out Transform world and out Vector3 local.
        Transform world;
        Vector3 local;
        if (!TryGetWorldTransform(world) || !TryGetRandomLocalPosition(local))
        {
            position = Vector3::Zero;

            return false;
        }

        position = world.ToWorld(local);

        return true;
    }

    bool RegionBase::TryRejectionSample(Vector3 min, Vector3 max, Vector3& local)
    {
        for (int attempt = 0; attempt < MathHelpers::MaxSampleAttempts; attempt++)
        {
            local = MathHelpers::RandomInBox(GetRandomSource(), min, max);

            if (IsInShape(local))
            {
                return true;
            }
        }

        local = Vector3::Zero;

        return false;
    }

    bool RegionBase::TryGetWorldTransform(Transform& world)
    {
        if (GetOriginTarget() == nullptr)
        {
            world = _transform;
        }
        else
        {
            // Port only: the local the C# declares inside the call as out Transform target.
            Transform target;
            if (!GetOriginTarget()->TryGetTransform(target))
            {
                world = Transform();

                return false;
            }

            // Under either flag the origin still swings and stretches with the target, and only the rotation or
            // the scale stays the shape's own.
            world = Transform(target.ToWorld(_transform.GetOrigin()),
                              GetAbsoluteRotation() ? _transform.GetRotation()
                                                    : target.ToWorldRotation(_transform.GetRotation()),
                              GetAbsoluteScale() ? _transform.GetScale() : target.ToWorldScale(_transform.GetScale()));
        }

        if (world.GetScale().GetX() == 0.0f || world.GetScale().GetY() == 0.0f || world.GetScale().GetZ() == 0.0f)
        {
            world = Transform();

            return false;
        }

        SetToleranceAlongAxes(GetOriginTarget() != nullptr && !GetAbsoluteScale() ? TolerancesFor(world.GetScale())
                                                                                   : _ownTolerance);

        return true;
    }

    Vector3 RegionBase::TolerancesFor(Vector3 scale)
    {
        return Vector3(ToleranceAlong(scale.GetX()), ToleranceAlong(scale.GetY()), ToleranceAlong(scale.GetZ()));
    }

    float RegionBase::ToleranceAlong(float scale)
    {
        return scale == 0.0f ? 0.0f : BoundaryTolerance / std::fabs(scale);
    }
}

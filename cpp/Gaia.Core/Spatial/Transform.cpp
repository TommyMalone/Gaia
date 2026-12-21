#include "Spatial/Transform.h"

#include "Porting/Numbers.h"

namespace Gaia::Core::Spatial
{
    Transform::Transform() : _origin(), _rotation(), _scale(), _right(), _up(), _forward()
    {
    }

    Transform::Transform(Vector3 origin, Rotation rotation)
        : Transform(origin, rotation, Vector3(1.0f, 1.0f, 1.0f))
    {
    }

    Transform::Transform(Vector3 origin, Rotation rotation, Vector3 scale)
    {
        _origin = origin;
        _rotation = rotation;
        _scale = scale;
        _right = rotation.GetRight();
        _forward = rotation.GetForward();
        _up = rotation.GetUp();
    }

    Transform::Transform(Vector3 origin, Transform directions)
    {
        _origin = origin;
        _rotation = directions.GetRotation();
        _scale = directions.GetScale();
        _right = directions.GetRight();
        _forward = directions.GetForward();
        _up = directions.GetUp();
    }

    const Transform& Transform::Identity()
    {
        static const Transform identity = Transform(Vector3::Zero, Rotation::Identity);

        return identity;
    }

    Vector3 Transform::GetOrigin() const
    {
        return _origin;
    }

    Rotation Transform::GetRotation() const
    {
        return _rotation;
    }

    Vector3 Transform::GetScale() const
    {
        return _scale;
    }

    Vector3 Transform::GetRight() const
    {
        return _right;
    }

    Vector3 Transform::GetUp() const
    {
        return _up;
    }

    Vector3 Transform::GetForward() const
    {
        return _forward;
    }

    Transform Transform::WithOrigin(Vector3 origin) const
    {
        return Transform(origin, *this);
    }

    Vector3 Transform::ToLocal(Vector3 position) const
    {
        Vector3 offset = position - GetOrigin();

        return Vector3(Vector3::Dot(offset, GetRight()) / GetScale().GetX(),
                       Vector3::Dot(offset, GetUp()) / GetScale().GetY(),
                       Vector3::Dot(offset, GetForward()) / GetScale().GetZ());
    }

    Vector3 Transform::ToWorld(Vector3 point) const
    {
        return GetOrigin() + GetRight() * (GetScale().GetX() * point.GetX()) +
               GetUp() * (GetScale().GetY() * point.GetY()) + GetForward() * (GetScale().GetZ() * point.GetZ());
    }

    Transform Transform::ToWorld(Transform local) const
    {
        return Transform(ToWorld(local.GetOrigin()), ToWorldRotation(local.GetRotation()),
                         ToWorldScale(local.GetScale()));
    }

    Rotation Transform::ToWorldRotation(Rotation local) const
    {
        Rotation turn = local;

        if (GetScale().GetX() < 0.0f || GetScale().GetY() < 0.0f || GetScale().GetZ() < 0.0f)
        {
            float signX = GetScale().GetX() < 0.0f ? -1.0f : 1.0f;
            float signY = GetScale().GetY() < 0.0f ? -1.0f : 1.0f;
            float signZ = GetScale().GetZ() < 0.0f ? -1.0f : 1.0f;

            turn = Rotation(turn.GetX() * signY * signZ, turn.GetY() * signX * signZ,
                                     turn.GetZ() * signX * signY, turn.GetW());
        }

        return GetRotation() * turn;
    }

    Vector3 Transform::ToWorldScale(Vector3 local) const
    {
        return Vector3(GetScale().GetX() * local.GetX(), GetScale().GetY() * local.GetY(),
                       GetScale().GetZ() * local.GetZ());
    }

    bool Transform::Equals(Transform other) const
    {
        return GetOrigin().Equals(other.GetOrigin()) && GetRotation().Equals(other.GetRotation()) &&
               GetScale().Equals(other.GetScale());
    }

    int Transform::GetHashCode() const
    {
        return Porting::CombineHashCodes(
            Porting::CombineHashCodes(GetOrigin().GetHashCode(), GetRotation().GetHashCode()),
            GetScale().GetHashCode());
    }

    bool operator==(Transform left, Transform right)
    {
        return left.Equals(right);
    }

    bool operator!=(Transform left, Transform right)
    {
        return !left.Equals(right);
    }

    std::string Transform::ToString() const
    {
        return GetOrigin().ToString() + " turned " + GetRotation().ToString() + " scaled " + GetScale().ToString();
    }
}

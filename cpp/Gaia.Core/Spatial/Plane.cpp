#include "Spatial/Plane.h"

#include "Porting/GaiaAssert.h"
#include "Porting/Invariant.h"
#include "Porting/Numbers.h"

namespace Gaia::Core::Spatial
{
    Vector3 Plane::GetNormal() const
    {
        return _normal;
    }

    float Plane::GetDistance() const
    {
        return _distance;
    }

    Plane::Plane() : _normal(), _distance(0.0f)
    {
    }

    Plane::Plane(Vector3 normal, float distance) : _normal(), _distance(0.0f)
    {
        float length = normal.GetMagnitude();

        if (length <= 0.0f)
        {
            GAIA_ASSERT(length > 0.0f, "A plane needs a normal with some length.");
            // Port only: the safe value once the assert is compiled out, the default plane with a zero normal and a
            // distance of 0, which C# never makes here because it throws. Every position reads as on that plane.
            return;
        }

        _normal = normal / length;
        _distance = distance / length;
    }

    Plane Plane::FromPointAndNormal(Vector3 point, Vector3 normal)
    {
        // Dot(normal, point) overstates the distance by the normal's length whenever the normal is not unit, but
        // the constructor divides the normal and the distance by that same length, so the plane comes out right.
        return Plane(normal, Vector3::Dot(normal, point));
    }

    float Plane::SignedDistance(Vector3 position) const
    {
        return Vector3::Dot(GetNormal(), position) - GetDistance();
    }

    bool Plane::IsInFront(Vector3 position) const
    {
        return SignedDistance(position) >= 0.0f;
    }

    bool Plane::Equals(Plane other) const
    {
        return GetNormal().Equals(other.GetNormal()) && Porting::Equals(GetDistance(), other.GetDistance());
    }

    int Plane::GetHashCode() const
    {
        return Porting::CombineHashCodes(GetNormal().GetHashCode(), Porting::GetHashCode(GetDistance()));
    }

    bool operator==(Plane left, Plane right)
    {
        return left.Equals(right);
    }

    bool operator!=(Plane left, Plane right)
    {
        return !left.Equals(right);
    }

    std::string Plane::ToString() const
    {
        return "Normal " + GetNormal().ToString() + ", Distance " + Porting::FormatInvariant(GetDistance());
    }
}

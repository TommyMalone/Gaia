#include "Spatial/Vector3.h"

#include <cmath>

#include "Porting/Invariant.h"
#include "Porting/Numbers.h"

namespace Gaia::Core::Spatial
{
    float Vector3::GetX() const
    {
        return _x;
    }

    float Vector3::GetY() const
    {
        return _y;
    }

    float Vector3::GetZ() const
    {
        return _z;
    }

    Vector3::Vector3() : _x(0.0f), _y(0.0f), _z(0.0f)
    {
    }

    Vector3::Vector3(float x, float y, float z)
    {
        _x = x;
        _y = y;
        _z = z;
    }

    const Vector3 Vector3::Zero = Vector3(0.0f, 0.0f, 0.0f);

    float Vector3::GetMagnitude() const
    {
        return std::sqrt(GetSquaredMagnitude());
    }

    float Vector3::GetSquaredMagnitude() const
    {
        return GetX() * GetX() + GetY() * GetY() + GetZ() * GetZ();
    }

    float Vector3::Distance(Vector3 from, Vector3 to)
    {
        return (to - from).GetMagnitude();
    }

    float Vector3::SquaredDistance(Vector3 from, Vector3 to)
    {
        return (to - from).GetSquaredMagnitude();
    }

    float Vector3::Dot(Vector3 left, Vector3 right)
    {
        return left.GetX() * right.GetX() + left.GetY() * right.GetY() + left.GetZ() * right.GetZ();
    }

    Vector3 Vector3::Cross(Vector3 left, Vector3 right)
    {
        return Vector3(left.GetY() * right.GetZ() - left.GetZ() * right.GetY(),
                       left.GetZ() * right.GetX() - left.GetX() * right.GetZ(),
                       left.GetX() * right.GetY() - left.GetY() * right.GetX());
    }

    Vector3 operator+(Vector3 left, Vector3 right)
    {
        return Vector3(left.GetX() + right.GetX(), left.GetY() + right.GetY(), left.GetZ() + right.GetZ());
    }

    Vector3 operator-(Vector3 left, Vector3 right)
    {
        return Vector3(left.GetX() - right.GetX(), left.GetY() - right.GetY(), left.GetZ() - right.GetZ());
    }

    Vector3 operator*(Vector3 vector, float scale)
    {
        return Vector3(vector.GetX() * scale, vector.GetY() * scale, vector.GetZ() * scale);
    }

    Vector3 operator/(Vector3 vector, float divisor)
    {
        return Vector3(vector.GetX() / divisor, vector.GetY() / divisor, vector.GetZ() / divisor);
    }

    bool Vector3::Equals(Vector3 other) const
    {
        return Porting::Equals(GetX(), other.GetX()) && Porting::Equals(GetY(), other.GetY()) &&
               Porting::Equals(GetZ(), other.GetZ());
    }

    int Vector3::GetHashCode() const
    {
        return Porting::CombineHashCodes(
            Porting::CombineHashCodes(Porting::GetHashCode(GetX()), Porting::GetHashCode(GetY())),
            Porting::GetHashCode(GetZ()));
    }

    bool operator==(Vector3 left, Vector3 right)
    {
        return left.Equals(right);
    }

    bool operator!=(Vector3 left, Vector3 right)
    {
        return !left.Equals(right);
    }

    std::string Vector3::ToString() const
    {
        return "(" + Porting::FormatInvariant(GetX()) + ", " + Porting::FormatInvariant(GetY()) + ", " +
               Porting::FormatInvariant(GetZ()) + ")";
    }
}

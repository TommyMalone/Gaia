#include "Spatial/Vector2.h"

#include <cmath>

#include "Porting/Invariant.h"
#include "Porting/Numbers.h"

namespace Gaia::Core::Spatial
{
    float Vector2::GetX() const
    {
        return _x;
    }

    float Vector2::GetY() const
    {
        return _y;
    }

    Vector2::Vector2() : _x(0.0f), _y(0.0f)
    {
    }

    constinit const Vector2 Vector2::Zero = Vector2(0.0f, 0.0f);

    float Vector2::GetMagnitude() const
    {
        return std::sqrt(GetSquaredMagnitude());
    }

    float Vector2::GetSquaredMagnitude() const
    {
        return GetX() * GetX() + GetY() * GetY();
    }

    Vector2 Vector2::GetPerpendicular() const
    {
        return Vector2(-GetY(), GetX());
    }

    float Vector2::Distance(Vector2 from, Vector2 to)
    {
        return (to - from).GetMagnitude();
    }

    float Vector2::SquaredDistance(Vector2 from, Vector2 to)
    {
        return (to - from).GetSquaredMagnitude();
    }

    float Vector2::Dot(Vector2 left, Vector2 right)
    {
        return left.GetX() * right.GetX() + left.GetY() * right.GetY();
    }

    float Vector2::Cross(Vector2 left, Vector2 right)
    {
        return left.GetX() * right.GetY() - left.GetY() * right.GetX();
    }

    Vector2 operator+(Vector2 left, Vector2 right)
    {
        return Vector2(left.GetX() + right.GetX(), left.GetY() + right.GetY());
    }

    Vector2 operator-(Vector2 left, Vector2 right)
    {
        return Vector2(left.GetX() - right.GetX(), left.GetY() - right.GetY());
    }

    Vector2 operator*(Vector2 vector, float scale)
    {
        return Vector2(vector.GetX() * scale, vector.GetY() * scale);
    }

    Vector2 operator/(Vector2 vector, float divisor)
    {
        return Vector2(vector.GetX() / divisor, vector.GetY() / divisor);
    }

    bool Vector2::Equals(Vector2 other) const
    {
        return Porting::Equals(GetX(), other.GetX()) && Porting::Equals(GetY(), other.GetY());
    }

    int Vector2::GetHashCode() const
    {
        return Porting::CombineHashCodes(Porting::GetHashCode(GetX()), Porting::GetHashCode(GetY()));
    }

    bool operator==(Vector2 left, Vector2 right)
    {
        return left.Equals(right);
    }

    bool operator!=(Vector2 left, Vector2 right)
    {
        return !left.Equals(right);
    }

    std::string Vector2::ToString() const
    {
        return "(" + Porting::FormatInvariant(GetX()) + ", " + Porting::FormatInvariant(GetY()) + ")";
    }
}

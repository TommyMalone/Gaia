#include "Spatial/Rotation.h"

#include <cmath>
#include <numbers>

#include "Porting/Invariant.h"
#include "Porting/Numbers.h"
#include "Spatial/MathHelpers.h"

namespace Gaia::Core::Spatial
{
    float Rotation::GetX() const
    {
        return _x;
    }

    float Rotation::GetY() const
    {
        return _y;
    }

    float Rotation::GetZ() const
    {
        return _z;
    }

    float Rotation::GetW() const
    {
        return _w;
    }

    Rotation::Rotation() : _x(0.0f), _y(0.0f), _z(0.0f), _w(0.0f)
    {
    }

    Rotation::Rotation(float x, float y, float z, float w)
    {
        _x = x;
        _y = y;
        _z = z;
        _w = w;
    }

    const Rotation Rotation::Identity = Rotation(0.0f, 0.0f, 0.0f, 1.0f);

    Vector3 Rotation::GetForward() const
    {
        return Vector3(2.0f * (GetX() * GetZ() + GetW() * GetY()), 2.0f * (GetY() * GetZ() - GetW() * GetX()),
                       1.0f - 2.0f * (GetX() * GetX() + GetY() * GetY()));
    }

    Vector3 Rotation::GetRight() const
    {
        return Vector3(1.0f - 2.0f * (GetY() * GetY() + GetZ() * GetZ()), 2.0f * (GetX() * GetY() + GetW() * GetZ()),
                       2.0f * (GetX() * GetZ() - GetW() * GetY()));
    }

    Vector3 Rotation::GetUp() const
    {
        return Vector3(2.0f * (GetX() * GetY() - GetW() * GetZ()), 1.0f - 2.0f * (GetX() * GetX() + GetZ() * GetZ()),
                       2.0f * (GetY() * GetZ() + GetW() * GetX()));
    }

    Rotation Rotation::FromEulerAngles(float pitch, float yaw, float roll)
    {
        float halfPitch = pitch * MathHelpers::DegreesToRadians * 0.5f;
        float halfYaw = yaw * MathHelpers::DegreesToRadians * 0.5f;
        float halfRoll = roll * MathHelpers::DegreesToRadians * 0.5f;

        float sinPitch = std::sin(halfPitch);
        float cosPitch = std::cos(halfPitch);
        float sinYaw = std::sin(halfYaw);
        float cosYaw = std::cos(halfYaw);
        float sinRoll = std::sin(halfRoll);
        float cosRoll = std::cos(halfRoll);

        return Rotation(cosYaw * sinPitch * cosRoll + sinYaw * cosPitch * sinRoll,
                        sinYaw * cosPitch * cosRoll - cosYaw * sinPitch * sinRoll,
                        cosYaw * cosPitch * sinRoll - sinYaw * sinPitch * cosRoll,
                        cosYaw * cosPitch * cosRoll + sinYaw * sinPitch * sinRoll);
    }

    Vector3 Rotation::ToEulerAngles() const
    {
        float sinPitch = 2.0f * (GetW() * GetX() - GetY() * GetZ());

        float pitch;
        float yaw;
        float roll;

        if (std::fabs(sinPitch) >= GimbalLockThreshold)
        {
            pitch = sinPitch > 0.0f ? std::numbers::pi_v<float> * 0.5f : -std::numbers::pi_v<float> * 0.5f;
            yaw = std::atan2(-2.0f * (GetX() * GetZ() - GetW() * GetY()), 1.0f - 2.0f * (GetY() * GetY() + GetZ() * GetZ()));
            roll = 0.0f;
        }
        else
        {
            pitch = std::asin(sinPitch);
            yaw = std::atan2(2.0f * (GetX() * GetZ() + GetW() * GetY()), 1.0f - 2.0f * (GetX() * GetX() + GetY() * GetY()));
            roll = std::atan2(2.0f * (GetX() * GetY() + GetW() * GetZ()), 1.0f - 2.0f * (GetX() * GetX() + GetZ() * GetZ()));
        }

        return Vector3(pitch * MathHelpers::RadiansToDegrees, yaw * MathHelpers::RadiansToDegrees,
                       roll * MathHelpers::RadiansToDegrees);
    }

    Rotation operator*(Rotation left, Rotation right)
    {
        return Rotation(
            left.GetW() * right.GetX() + left.GetX() * right.GetW() + left.GetY() * right.GetZ() - left.GetZ() * right.GetY(),
            left.GetW() * right.GetY() - left.GetX() * right.GetZ() + left.GetY() * right.GetW() + left.GetZ() * right.GetX(),
            left.GetW() * right.GetZ() + left.GetX() * right.GetY() - left.GetY() * right.GetX() + left.GetZ() * right.GetW(),
            left.GetW() * right.GetW() - left.GetX() * right.GetX() - left.GetY() * right.GetY() - left.GetZ() * right.GetZ());
    }

    bool Rotation::Equals(Rotation other) const
    {
        return Porting::Equals(GetX(), other.GetX()) && Porting::Equals(GetY(), other.GetY()) &&
               Porting::Equals(GetZ(), other.GetZ()) && Porting::Equals(GetW(), other.GetW());
    }

    int Rotation::GetHashCode() const
    {
        return Porting::CombineHashCodes(
            Porting::CombineHashCodes(
                Porting::CombineHashCodes(Porting::GetHashCode(GetX()), Porting::GetHashCode(GetY())),
                Porting::GetHashCode(GetZ())),
            Porting::GetHashCode(GetW()));
    }

    bool operator==(Rotation left, Rotation right)
    {
        return left.Equals(right);
    }

    bool operator!=(Rotation left, Rotation right)
    {
        return !left.Equals(right);
    }

    std::string Rotation::ToString() const
    {
        return "(" + Porting::FormatInvariant(GetX()) + ", " + Porting::FormatInvariant(GetY()) + ", " +
               Porting::FormatInvariant(GetZ()) + ", " + Porting::FormatInvariant(GetW()) + ")";
    }
}

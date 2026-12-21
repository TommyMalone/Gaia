#pragma once

#include <string>

namespace Gaia::Core::Spatial
{
    /// <summary>A position or direction in three dimensions.</summary>
    /// <seealso>
    ///     Fletcher Dunn and Ian Parberry, 3D Math Primer for Graphics and Game Development, described at
    ///     https://gamemath.com/book/vectors.html
    /// </seealso>
    // Port: IEquatable<Vector3>, which C++ has no interface for. Equals(Vector3) and the operators are ported.
    class Vector3
    {
    public:
        /// <summary>The component along the X axis, which is right.</summary>
        float GetX() const;

        /// <summary>The component along the Y axis, which is up.</summary>
        float GetY() const;

        /// <summary>The component along the Z axis, which is forward.</summary>
        float GetZ() const;

        // Port only: Vector3(), the default every C# struct has without declaring one, with every component 0.
        Vector3();

        /// <summary>Creates a vector from its three components.</summary>
        constexpr Vector3(float x, float y, float z);

        /// <summary>The vector with every component 0.</summary>
        static const Vector3 Zero;

        /// <summary>The length of this vector.</summary>
        float GetMagnitude() const;

        /// <summary>The length of this vector, squared.</summary>
        /// <remarks>Cheaper than Magnitude, since there is no square root. Enough for comparing two lengths.</remarks>
        float GetSquaredMagnitude() const;

        /// <summary>The straight-line distance between two positions.</summary>
        static float Distance(Vector3 from, Vector3 to);

        /// <summary>The straight-line distance between two positions, squared.</summary>
        /// <remarks>Cheaper than Distance, and enough for comparing against a radius that has itself been squared.</remarks>
        static float SquaredDistance(Vector3 from, Vector3 to);

        /// <summary>The dot product of two vectors.</summary>
        static float Dot(Vector3 left, Vector3 right);

        /// <summary>The cross product of two vectors, which is perpendicular to both.</summary>
        static Vector3 Cross(Vector3 left, Vector3 right);

        friend Vector3 operator+(Vector3 left, Vector3 right);

        friend Vector3 operator-(Vector3 left, Vector3 right);

        friend Vector3 operator*(Vector3 vector, float scale);

        friend Vector3 operator/(Vector3 vector, float divisor);

        bool Equals(Vector3 other) const;

        // Not in C++: Equals(object), C++ has no common object type to compare against, so only Equals(Vector3) is
        // ported.

        int GetHashCode() const;

        friend bool operator==(Vector3 left, Vector3 right);

        friend bool operator!=(Vector3 left, Vector3 right);

        std::string ToString() const;

    private:
        // Backing fields of the auto-properties above.
        float _x;
        float _y;
        float _z;
    };

    // Port only: the constructor is constexpr and defined here, so a named value such as Zero is set before
    // any code runs, as a C# static readonly field is set before its first use.
    constexpr Vector3::Vector3(float x, float y, float z)
    {
        _x = x;
        _y = y;
        _z = z;
    }
}

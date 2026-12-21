#pragma once

#include <string>

namespace Gaia::Core::Spatial
{
    /// <summary>A position or direction in two dimensions.</summary>
    /// <seealso>
    ///     Fletcher Dunn and Ian Parberry, 3D Math Primer for Graphics and Game Development, described at
    ///     https://gamemath.com/book/vectors.html
    /// </seealso>
    // Port: IEquatable<Vector2>, which C++ has no interface for. Equals(Vector2) and the operators are ported.
    class Vector2
    {
    public:
        /// <summary>The component along the X axis.</summary>
        float GetX() const;

        /// <summary>The component along the Y axis.</summary>
        float GetY() const;

        // Port only: Vector2(), the default every C# struct has without declaring one, with every component 0.
        Vector2();

        /// <summary>Creates a vector from its two components.</summary>
        constexpr Vector2(float x, float y);

        /// <summary>The vector with every component 0.</summary>
        static const Vector2 Zero;

        /// <summary>The length of this vector.</summary>
        float GetMagnitude() const;

        /// <summary>The length of this vector, squared.</summary>
        /// <remarks>Cheaper than Magnitude, since there is no square root. Enough for comparing two lengths.</remarks>
        float GetSquaredMagnitude() const;

        /// <summary>This vector turned a quarter turn counterclockwise, which is (-Y, X).</summary>
        Vector2 GetPerpendicular() const;

        /// <summary>The straight-line distance between two positions.</summary>
        static float Distance(Vector2 from, Vector2 to);

        /// <summary>The straight-line distance between two positions, squared.</summary>
        /// <remarks>Cheaper than Distance, and enough for comparing against a radius that has itself been squared.</remarks>
        static float SquaredDistance(Vector2 from, Vector2 to);

        /// <summary>The dot product of two vectors.</summary>
        static float Dot(Vector2 left, Vector2 right);

        /// <summary>The cross product of two vectors, which in two dimensions is a number rather than a vector.</summary>
        /// <remarks>
        ///     The signed area of the parallelogram the two vectors span. It equals the Z component of the three-dimensional
        ///     cross product of the same two vectors, each given a Z of 0. It is positive when right lies counterclockwise of
        ///     left, negative when right lies clockwise of left, and 0 when the two are parallel, so the sign identifies the side
        ///     of left on which right lies.
        /// </remarks>
        static float Cross(Vector2 left, Vector2 right);

        friend Vector2 operator+(Vector2 left, Vector2 right);

        friend Vector2 operator-(Vector2 left, Vector2 right);

        friend Vector2 operator*(Vector2 vector, float scale);

        friend Vector2 operator/(Vector2 vector, float divisor);

        bool Equals(Vector2 other) const;

        // Not in C++: Equals(object), C++ has no common object type to compare against, so only Equals(Vector2) is
        // ported.

        int GetHashCode() const;

        friend bool operator==(Vector2 left, Vector2 right);

        friend bool operator!=(Vector2 left, Vector2 right);

        std::string ToString() const;

    private:
        // Backing fields of the auto-properties above.
        float _x;
        float _y;
    };

    // Port only: the constructor is constexpr and defined here, so a named value such as Zero is set before
    // any code runs, as a C# static readonly field is set before its first use.
    constexpr Vector2::Vector2(float x, float y)
    {
        _x = x;
        _y = y;
    }
}

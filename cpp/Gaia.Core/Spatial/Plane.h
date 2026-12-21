#pragma once

#include <string>

#include "Spatial/Vector3.h"

namespace Gaia::Core::Spatial
{
    /// <summary>An infinite flat surface, held as a unit normal and the distance from the origin along it.</summary>
    /// <remarks>A position lies on the plane when the dot product of Normal with it equals Distance.</remarks>
    /// <seealso>
    ///     Fletcher Dunn and Ian Parberry, 3D Math Primer for Graphics and Game Development, described at
    ///     https://gamemath.com/book/geomprims.html#planes
    /// </seealso>
    // Port: IEquatable<Plane>, which C++ has no interface for. Equals(Plane) and the operators are ported.
    class Plane
    {
    public:
        /// <summary>The unit vector pointing out of the front of the plane.</summary>
        Vector3 GetNormal() const;

        /// <summary>How far the plane lies from the origin, measured along Normal. This is the negative of Unity's Plane.distance.</summary>
        float GetDistance() const;

        // Port only: Plane(), the default every C# struct has without declaring one, with a zero normal and a distance
        // of 0.
        Plane();

        /// <summary>Creates a plane from a normal and a distance, scaling both down by the normal's length.</summary>
        /// <remarks>
        ///     A plane is unchanged when its normal and distance are divided by the same amount, so dividing both by the
        ///     normal's length yields the same plane held with the unit normal that SignedDistance relies on.
        /// </remarks>
        /// <param name="normal">Which way the front of the plane faces. Need not be unit length, but must not be zero.</param>
        /// <param name="distance">How far the plane lies from the origin along the normal, before normalizing.</param>
        /// <exception cref="GAIA_ASSERT">The normal has no length.</exception>
        Plane(Vector3 normal, float distance);

        /// <summary>Makes the plane through a given position that faces a given way.</summary>
        /// <param name="point">A position on the plane.</param>
        /// <param name="normal">Which way the front of the plane faces. Need not be unit length, but must not be zero.</param>
        static Plane FromPointAndNormal(Vector3 point, Vector3 normal);

        /// <summary>How far a position lies in front of the plane. Negative means behind it.</summary>
        float SignedDistance(Vector3 position) const;

        /// <summary>True if the position is on the side Normal points to, or on the plane itself.</summary>
        bool IsInFront(Vector3 position) const;

        bool Equals(Plane other) const;

        // Not in C++: Equals(object), C++ has no common object type to compare against, so only Equals(Plane) is
        // ported.

        int GetHashCode() const;

        friend bool operator==(Plane left, Plane right);

        friend bool operator!=(Plane left, Plane right);

        std::string ToString() const;

    private:
        // Backing fields of the auto-properties above.
        Vector3 _normal;
        float _distance;
    };
}

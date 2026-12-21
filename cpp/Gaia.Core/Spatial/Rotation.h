#pragma once

#include <string>

#include "Spatial/Vector3.h"

namespace Gaia::Core::Spatial
{
    /// <summary>An orientation in three dimensions, held as a quaternion.</summary>
    /// <remarks>
    ///     The axes follow Unity's convention, which is Y up, Z forward and X right. An engine that arranges them
    ///     differently converts to this arrangement before handing a rotation over. Every conversion here assumes the
    ///     quaternion is unit length, as the engines require of a rotation, and nothing here normalizes one, so a quaternion
    ///     the host built from raw components or let drift over many products is the host's to normalize before it is handed
    ///     over.
    /// </remarks>
    // Port: IEquatable<Rotation>, which C++ has no interface for. Equals(Rotation) and the operators are ported.
    class Rotation
    {
    private:
        /// <summary>
        ///     The sine of the pitch beyond which yaw and roll stop being separable, just short of straight up or down, where
        ///     ToEulerAngles switches to its gimbal lock branch.
        /// </summary>
        static constexpr float GimbalLockThreshold = 0.99999f;

    public:
        /// <summary>The X component of the quaternion.</summary>
        float GetX() const;

        /// <summary>The Y component of the quaternion.</summary>
        float GetY() const;

        /// <summary>The Z component of the quaternion.</summary>
        float GetZ() const;

        /// <summary>The W component of the quaternion.</summary>
        float GetW() const;

        // Port only: Rotation(), the default every C# struct has without declaring one, with every component 0.
        Rotation();

        /// <summary>Creates a rotation from the four components of a unit quaternion.</summary>
        constexpr Rotation(float x, float y, float z, float w);

        /// <summary>No rotation at all.</summary>
        static const Rotation Identity;

        /// <summary>The direction this rotation calls forward.</summary>
        /// <remarks>The third column of the rotation matrix this quaternion describes.</remarks>
        Vector3 GetForward() const;

        /// <summary>The direction this rotation calls right.</summary>
        /// <remarks>The first column of the rotation matrix this quaternion describes.</remarks>
        Vector3 GetRight() const;

        /// <summary>The direction this rotation calls up.</summary>
        /// <remarks>The second column of the rotation matrix this quaternion describes.</remarks>
        Vector3 GetUp() const;

        /// <summary>Builds the rotation that pitch, yaw and roll in degrees describe, the inverse of ToEulerAngles.</summary>
        /// <remarks>
        ///     The turns compose in the order ToEulerAngles describes, a yaw around Y, then a pitch around X, then a roll
        ///     around Z, so the angles it reports rebuild the rotation they came from. The arithmetic is the product of the three
        ///     single-axis quaternions, multiplied out.
        /// </remarks>
        /// <param name="pitch">The turn around X in degrees, positive toward the ground.</param>
        /// <param name="yaw">The turn around Y in degrees, positive to the right.</param>
        /// <param name="roll">The turn around Z in degrees, positive raising the right side.</param>
        static Rotation FromEulerAngles(float pitch, float yaw, float roll);

        /// <summary>Reports this rotation as pitch, yaw and roll in degrees.</summary>
        /// <remarks>
        ///     <para>
        ///         The angles describe a yaw around Y, then a pitch around X, then a roll around Z, which is the order Unity
        ///         reports and the order most people mean by heading, pitch and bank. They are laid out as X for pitch, Y for yaw
        ///         and Z for roll, matching that same convention.
        ///     </para>
        ///     <para>
        ///         Pointing very nearly straight up or down leaves yaw and roll describing the same turn, so there is no single
        ///         answer. This reports the whole turn as yaw and no roll at all, which keeps the result usable and still rebuilds
        ///         the same orientation.
        ///     </para>
        ///     <para>The arithmetic is the cited conversion, with its axes relabeled to the order above.</para>
        /// </remarks>
        /// <returns>Pitch, yaw and roll in degrees, pitch from -90 to 90 and yaw and roll from -180 to 180.</returns>
        /// <seealso>
        ///     Conversion between quaternions and Euler angles, described at
        ///     https://en.wikipedia.org/wiki/Conversion_between_quaternions_and_Euler_angles
        /// </seealso>
        Vector3 ToEulerAngles() const;

        /// <summary>
        ///     The rotation that turns by the left operand first and then by the right one about the axes the first turn
        ///     sets, the Hamilton product of the two quaternions.
        /// </summary>
        /// <remarks>
        ///     FromEulerAngles builds its turn as yaw * pitch * roll, the yaw, then the pitch about the yawed axes, then the
        ///     roll about the pitched ones.
        /// </remarks>
        friend Rotation operator*(Rotation left, Rotation right);

        bool Equals(Rotation other) const;

        // Not in C++: Equals(object), C++ has no common object type to compare against, so only Equals(Rotation) is
        // ported.

        int GetHashCode() const;

        friend bool operator==(Rotation left, Rotation right);

        friend bool operator!=(Rotation left, Rotation right);

        std::string ToString() const;

    private:
        // Backing fields of the auto-properties above.
        float _x;
        float _y;
        float _z;
        float _w;
    };

    // Port only: the constructor is constexpr and defined here, so a named value such as Identity is set before
    // any code runs, as a C# static readonly field is set before its first use.
    constexpr Rotation::Rotation(float x, float y, float z, float w)
    {
        _x = x;
        _y = y;
        _z = z;
        _w = w;
    }
}

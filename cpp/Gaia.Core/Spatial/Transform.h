#pragma once

#include <string>

#include "Spatial/Rotation.h"
#include "Spatial/Vector3.h"

namespace Gaia::Core::Spatial
{
    /// <summary>
    ///     Where something is in the world, which way it faces and how it is stretched, an origin, a rotation and a
    ///     scale.
    /// </summary>
    /// <remarks>
    ///     <para>
    ///         A point in local coordinates is so far along Right, so far along Up and so far along Forward from Origin,
    ///         each distance multiplied by the matching component of Scale.
    ///     </para>
    ///     <para>The three directions are computed once, when the transform is made, rather than on every conversion.</para>
    /// </remarks>
    /// <seealso>
    ///     Unreal Engine's FTransform, described at
    ///     https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Core/Math/FTransform
    /// </seealso>
    // Port: IEquatable<Transform>, which C++ has no interface for. Equals(Transform) and the operators are ported.
    class Transform
    {
    public:
        // Port only: Transform(), the default every C# struct has without declaring one, with every component of every
        // part 0.
        Transform();

        /// <summary>Creates a transform at an origin, turned by a rotation, with a scale of (1, 1, 1).</summary>
        Transform(Vector3 origin, Rotation rotation);

        /// <summary>Creates a transform at an origin, turned by a rotation and stretched along its own axes by a scale.</summary>
        Transform(Vector3 origin, Rotation rotation, Vector3 scale);

    private:
        /// <summary>Copies a transform's directions and scale to another origin, without recomputing the directions.</summary>
        Transform(Vector3 origin, Transform directions);

    public:
        /// <summary>
        ///     The transform at the world's origin with no turn and a scale of (1, 1, 1), whose local coordinates are the
        ///     world's.
        /// </summary>
        /// <remarks>
        ///     Port: reached through a function holding it as a local static, since its directions come from Rotation's
        ///     members, which cannot run before any code does.
        /// </remarks>
        static const Transform& Identity();

        /// <summary>The world position of local (0, 0, 0).</summary>
        Vector3 GetOrigin() const;

        /// <summary>How the local axes are turned from the world's.</summary>
        Rotation GetRotation() const;

        /// <summary>How far one local unit stretches along Right, Up and Forward.</summary>
        Vector3 GetScale() const;

        /// <summary>The world direction of local X, the rotation's Right, unit length whatever Scale is.</summary>
        Vector3 GetRight() const;

        /// <summary>The world direction of local Y, the rotation's Up, unit length whatever Scale is.</summary>
        Vector3 GetUp() const;

        /// <summary>The world direction of local Z, the rotation's Forward, unit length whatever Scale is.</summary>
        Vector3 GetForward() const;

        /// <summary>
        ///     The same transform moved to another origin, keeping its rotation, its scale and the directions already
        ///     computed.
        /// </summary>
        Transform WithOrigin(Vector3 origin) const;

        /// <summary>Brings a world position into local coordinates, the inverse of ToWorld(Vector3).</summary>
        Vector3 ToLocal(Vector3 position) const;

        /// <summary>Carries a point in local coordinates out to the world.</summary>
        Vector3 ToWorld(Vector3 point) const;

        /// <summary>Places a transform given in this one's local coordinates into the world.</summary>
        /// <remarks>
        ///     The local origin is carried out as ToWorld(Vector3) carries a point, so this transform's turn and scale swing
        ///     and stretch it around Origin. The rotation is this transform's Rotation times the local one, which turns by this
        ///     transform first and then by the local rotation about this transform's axes. Where Scale has a negative component,
        ///     the local rotation is first mirrored by its signs, so a flipped transform mirrors the local turn as it mirrors the
        ///     local origin. The scales multiply axis by axis, which is exact when this transform's scale is the same size along
        ///     every axis, whatever its signs, or the local transform is unturned inside it, and otherwise stretches the local
        ///     transform along its own axes where an exact composition would shear it.
        /// </remarks>
        Transform ToWorld(Transform local) const;

        // Internal to the library.
        /// <summary>The world rotation of a local transform turned by the given rotation, as ToWorld(Transform) composes it.</summary>
        Rotation ToWorldRotation(Rotation local) const;

        // Internal to the library.
        /// <summary>The world scale of a local transform stretched by the given scale, as ToWorld(Transform) composes it.</summary>
        Vector3 ToWorldScale(Vector3 local) const;

        bool Equals(Transform other) const;

        // Not in C++: Equals(object), C++ has no common object type to compare against, so only Equals(Transform) is
        // ported.

        int GetHashCode() const;

        friend bool operator==(Transform left, Transform right);

        friend bool operator!=(Transform left, Transform right);

        std::string ToString() const;

    private:
        // Backing fields of the auto-properties above.
        Vector3 _origin;
        Rotation _rotation;
        Vector3 _scale;
        Vector3 _right;
        Vector3 _up;
        Vector3 _forward;
    };
}

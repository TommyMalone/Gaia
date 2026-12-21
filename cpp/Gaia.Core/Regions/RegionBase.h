#pragma once

#include <memory>
#include <string_view>

#include "Factories/AttributeDescription.h"
#include "Factories/DescriptionBuilder.h"
#include "Factories/IAiComponent.h"
#include "Factories/SlotDescription.h"

#include "Services/Random/IRandomSource.h"
#include "Services/Random/Xoshiro128RandomSource.h"
#include "Spatial/Rotation.h"
#include "Spatial/Transform.h"
#include "Spatial/Vector3.h"
#include "Targets/TargetBase.h"

namespace Gaia::Core::Regions
{
    // Port only: declared ahead for AsPolygonRegionBase.
    class PolygonRegionBase;

    /// <summary>An area of the world that a configuration can name, such as a kill zone or a line of retreat.</summary>
    /// <remarks>
    ///     <para>
    ///         Every shape is described in its own coordinates, as the same shape standing unturned at the world's origin
    ///         would be, and Origin, Rotation and Scale place it in the world, or inside its target's transform while it
    ///         follows OriginTarget.
    ///     </para>
    ///     <para>
    ///         A host may build a region in code rather than load it, so each shape's settings and RandomSource are set
    ///         through public members. Loading fills the same members.
    ///     </para>
    /// </remarks>
    /// <seealso>"Modular AI", Section 8.5.6, Listing 8.6</seealso>
    class RegionBase : public Factories::IAiComponent
    {
    private:
        // Port only: StaticFields, the static readonly fields of the C# class, made once in the C# order the first time
        // one is read.
        struct StaticFields;

        // Port only: the shared StaticFields.
        static const StaticFields& GetStaticFields();

    protected:
        // Port only: the protected constructor, which the deleted copy below would otherwise hide.
        RegionBase();

    public:
        // Port only: the virtual destructor, since whatever holds a region owns it through this base.
        virtual ~RegionBase();

        // Port only: the deleted copy, since a region is shared by reference in C#.
        RegionBase(const RegionBase&) = delete;
        RegionBase& operator=(const RegionBase&) = delete;

        // Internal to the library.
        /// <summary>
        ///     How far outside its boundary a point may lie and still count as inside, 1 millimeter in the world at any
        ///     Scale.
        /// </summary>
        /// <remarks>
        ///     <para>
        ///         A point exactly on a boundary in the world is brought into the shape's own coordinates through the transform
        ///         that places the shape. Each operation of that rounds in float, so the point can arrive a little outside the
        ///         boundary and count as outside. A float's step, the gap between one float and the next, grows with the size of
        ///         the coordinate it holds, and so does the drift. Worked out in float, at any Scale, a point on the boundary of a
        ///         shape reaching less than about 500 meters from its own origin drifts less than a millimeter within about 8
        ///         kilometers of the world's origin when the shape is turned, and within about 16 kilometers when it is not, or 32
        ///         for a box or a rectangle. Farther out, or on a larger shape, a point on the boundary can drift past the
        ///         tolerance and count as outside. A turn's axes, as Rotation.FromEulerAngles works them out, are not quite of
        ///         length 1, which moves a point on a turned shape up to about a millimeter for each kilometer it lies from the
        ///         shape's own origin. BoundaryToleranceOverDistanceSpec holds the boundaries of shapes at fixed places from 100
        ///         meters to 32 kilometers from the world's origin, and says how far the points at each place drift.
        ///     </para>
        ///     <para>
        ///         Each shape compares in its own coordinates, where the tolerance along one of its axes is this divided by the
        ///         size of its scale in the world on that axis, Scale multiplied by its target's while it stretches with one. A
        ///         comparison that mixes axes, a distance from a middle, an axis, a segment, a plane or an edge, divides by the
        ///         smallest size of that scale among the axes it mixes, so the tolerance is never less than 1 millimeter in the
        ///         world along any of them, and is more along an axis scaled further.
        ///     </para>
        ///     <para>
        ///         Unreal's math header defines THRESH_POINT_ON_PLANE, 0.10 centimeters, as a plane's thickness, the same
        ///         millimeter, and neither Unreal's nor Unity's box test documents a tolerance. A shape a game writes picks its
        ///         own.
        ///     </para>
        /// </remarks>
        static constexpr float BoundaryTolerance = 0.001f;

    private:
        /// <summary>Describes the optional Origin attribute <see cref="Init" /> reads by.</summary>
        static const Factories::AttributeDescription& OriginAttribute();

        /// <summary>Describes the optional Rotation attribute <see cref="Init" /> reads by.</summary>
        static const Factories::AttributeDescription& RotationAttribute();

        /// <summary>Describes the optional Scale attribute <see cref="Init" /> reads by.</summary>
        static const Factories::AttributeDescription& ScaleAttribute();

        /// <summary>Describes the optional AbsoluteRotation attribute <see cref="Init" /> reads by.</summary>
        static const Factories::AttributeDescription& AbsoluteRotationAttribute();

        /// <summary>Describes the optional AbsoluteScale attribute <see cref="Init" /> reads by.</summary>
        static const Factories::AttributeDescription& AbsoluteScaleAttribute();

        /// <summary>Describes the optional OriginTarget child <see cref="Init" /> loads, which DescribeShape gives every shape.</summary>
        /// <remarks>
        ///     Init reads only the child of this name, so a hull's Plane children and a footprint's Corner children are read
        ///     beside it as what they are.
        /// </remarks>
        static const Factories::SlotDescription& OriginTargetSlot();

        Spatial::Vector3 _ownTolerance = Spatial::Vector3(BoundaryTolerance, BoundaryTolerance, BoundaryTolerance);

        Spatial::Transform _transform = Spatial::Transform::Identity();

    public:
        /// <summary>
        ///     Where the shape's (0, 0, 0) is, in its target's coordinates while it follows OriginTarget, or else in the
        ///     world. The world's origin until it is set.
        /// </summary>
        Spatial::Vector3 GetOrigin() const;

        /// <summary>
        ///     Where the shape's (0, 0, 0) is, in its target's coordinates while it follows OriginTarget, or else in the
        ///     world. The world's origin until it is set.
        /// </summary>
        void SetOrigin(Spatial::Vector3 value);

        /// <summary>
        ///     How the shape is turned, relative to the world, or to its target while it follows OriginTarget without
        ///     AbsoluteRotation. No turn until it is set.
        /// </summary>
        Spatial::Rotation GetRotation() const;

        /// <summary>
        ///     How the shape is turned, relative to the world, or to its target while it follows OriginTarget without
        ///     AbsoluteRotation. No turn until it is set.
        /// </summary>
        void SetRotation(Spatial::Rotation value);

        /// <summary>
        ///     How far one of the shape's own units stretches along its right, up and forward, multiplied by its target's
        ///     scale while it follows OriginTarget without AbsoluteScale. (1, 1, 1) until it is set.
        /// </summary>
        /// <remarks>
        ///     A zero component of Scale, or of the target's scale while the shape follows it without AbsoluteScale, leaves
        ///     the shape containing nothing and its sampling failing. An uneven Scale stretches a round shape, a sphere into an
        ///     ellipsoid and a circle or a cylinder into an ellipse across, where Unity's and Unreal's round colliders stay round.
        ///     A negative component mirrors the shape along that axis, as both engines mirror a placed object.
        /// </remarks>
        Spatial::Vector3 GetScale() const;

        /// <summary>
        ///     How far one of the shape's own units stretches along its right, up and forward, multiplied by its target's
        ///     scale while it follows OriginTarget without AbsoluteScale. (1, 1, 1) until it is set.
        /// </summary>
        void SetScale(Spatial::Vector3 value);

        /// <summary>
        ///     Whether the shape keeps Rotation relative to the world while it follows OriginTarget, rather than turning with
        ///     the target. False until it is set.
        /// </summary>
        /// <remarks>
        ///     The target's turn still carries Origin around the target, so only the shape's own orientation is kept. Without
        ///     a target it changes nothing. A cylinder or a capsule around a character sets it to stay upright while the character
        ///     leans. A round shape loses nothing by it, since a turn about its own up leaves it as it was.
        /// </remarks>
        bool GetAbsoluteRotation() const;

        /// <summary>
        ///     Whether the shape keeps Rotation relative to the world while it follows OriginTarget, rather than turning with
        ///     the target. False until it is set.
        /// </summary>
        void SetAbsoluteRotation(bool value);

        /// <summary>
        ///     Whether the shape keeps Scale as its whole scale while it follows OriginTarget, rather than stretching with
        ///     the target. False until it is set.
        /// </summary>
        /// <remarks>
        ///     The target's scale still stretches Origin's offset from the target, so only the shape's own size is kept.
        ///     Without a target it changes nothing.
        /// </remarks>
        bool GetAbsoluteScale() const;

        /// <summary>
        ///     Whether the shape keeps Scale as its whole scale while it follows OriginTarget, rather than stretching with
        ///     the target. False until it is set.
        /// </summary>
        void SetAbsoluteScale(bool value);

        /// <summary>The target the shape follows, or null to place the shape in the world.</summary>
        /// <remarks>
        ///     While it is set, the target's transform is read at every query and the shape's own is placed inside it, so the
        ///     shape turns by the target's rotation and then by its own about the target's axes, and the two scales multiply axis
        ///     by axis. A target mirrored by a negative scale mirrors the shape's offset, and its turn as well unless
        ///     AbsoluteRotation keeps it. A target that cannot answer leaves the shape containing nothing and its sampling
        ///     failing.
        /// </remarks>
        Targets::TargetBase* GetOriginTarget() const;

        /// <summary>The target the shape follows, or null to place the shape in the world.</summary>
        /// <remarks>Port: the region owns the target, and frees the one it held before.</remarks>
        void SetOriginTarget(std::unique_ptr<Targets::TargetBase> value);

        /// <summary>Where the region draws the numbers that pick a random position.</summary>
        /// <remarks>
        ///     Set as <see cref="DualUtilityReasoner.GetRandomSource" /> is, so a test gives it a seeded source and the
        ///     positions it picks are deterministic.
        /// </remarks>
        Services::Random::IRandomSource& GetRandomSource() const;

        /// <summary>Where the region draws the numbers that pick a random position.</summary>
        /// <remarks>
        ///     Port: the source is the game's, which it keeps alive longer than the region, or the one Init sets from the
        ///     creation data: a source the loader made for the brain, which the brain owns, or the creation data's default,
        ///     which lives while a copy of that creation data, or the brain loaded with it, lives.
        /// </remarks>
        void SetRandomSource(Services::Random::IRandomSource& value);

        // Internal to the library.
        /// <summary>
        ///     <see cref="BoundaryTolerance" /> in the shape's own units along each of its own axes, 1 millimeter in the
        ///     world divided by the size of the shape's scale in the world on that axis, for a comparison along one axis.
        /// </summary>
        /// <remarks>
        ///     Divided when Scale is set, and again at each query while the shape stretches with a target, whose scale can
        ///     change between queries, so a shape reads it inside IsInShape or TryGetRandomLocalPosition and keeps nothing worked
        ///     out from it.
        /// </remarks>
        Spatial::Vector3 GetToleranceAlongAxes() const;

    private:
        /// <summary>
        ///     <see cref="BoundaryTolerance" /> in the shape's own units along each of its own axes, 1 millimeter in the
        ///     world divided by the size of the shape's scale in the world on that axis, for a comparison along one axis.
        /// </summary>
        void SetToleranceAlongAxes(Spatial::Vector3 value);

    public:
        // Internal to the library.
        /// <summary>
        ///     <see cref="BoundaryTolerance" /> in the shape's own units for a comparison that mixes all three of its axes, a
        ///     distance from its middle, its segment or a plane. It is the largest of ToleranceAlongAxes, 1 millimeter in the
        ///     world divided by the smallest size of the shape's scale in the world, so it is never less than 1 millimeter in the
        ///     world along any axis.
        /// </summary>
        float GetToleranceInAnyDirection() const;

        /// <summary>Loads this region's configuration from the creation data's node.</summary>
        /// <remarks>
        ///     Every region samples through the creation data's random source, is placed by its Origin, Rotation and Scale
        ///     attributes and its two absolute flags, and may follow an OriginTarget child, so the base takes the source, reads
        ///     the five attributes and loads the child before OnInit, keeping the default for whichever is absent. A Scale with a
        ///     zero component is refused with its line.
        /// </remarks>
        /// <returns>True when the configuration loaded. False after reporting what went wrong.</returns>
        // Port: final, since the C# implements the interface with a member no derived region overrides.
        bool Init(Factories::AiCreationData& creationData) final;

    protected:
        /// <summary>
        ///     Starts the description of a shape, carrying the Origin, Rotation, Scale, AbsoluteRotation and AbsoluteScale
        ///     attributes and the OriginTarget child that <see cref="Init" /> reads, so a shape adds what it reads of its own and
        ///     nothing else.
        /// </summary>
        /// <remarks>They are recorded first, so they come before the shape's own attributes and children in its description.</remarks>
        /// <param name="summary">One line saying what the shape is, in a designer's words.</param>
        static Factories::DescriptionBuilder DescribeShape(std::string_view summary);

        /// <summary>Loads the derived region's own configuration.</summary>
        /// <remarks>
        ///     The factory has already refused whatever the description does not name, and the default returns true, so a
        ///     region with nothing of its own to load leaves this alone.
        /// </remarks>
        /// <returns>True when the configuration loaded. False after reporting what went wrong.</returns>
        virtual bool OnInit(Factories::AiCreationData& creationData);

    private:
        /// <summary>Loads the node's OriginTarget child, if it has one.</summary>
        /// <remarks>
        ///     The factory has already refused a second OriginTarget against the shape's description. Every other child is
        ///     the shape's own and is left to it.
        /// </remarks>
        /// <param name="creationData">The creation data whose node carries the OriginTarget child, and whose factories build it.</param>
        /// <param name="originTarget">The loaded target, or null when the node has no OriginTarget child.</param>
        /// <returns>True when the OriginTarget child loaded, or there is none. False after reporting what went wrong.</returns>
        static bool LoadOriginTarget(Factories::AiCreationData& creationData,
                                     std::unique_ptr<Targets::TargetBase>& originTarget);

    public:
        /// <summary>Tests whether a position is inside the region.</summary>
        /// <remarks>A position on the shape's boundary counts as inside.</remarks>
        bool IsInRegion(Spatial::Vector3 position);

        /// <summary>Picks a random position inside the region.</summary>
        /// <remarks>
        ///     The pick fails when a shape that guesses and checks runs out of attempts, when a footprint or a hull has
        ///     nothing to pick from, when OriginTarget cannot give its transform, and when a component of the shape's scale in the
        ///     world is zero. The caller is told rather than handed a position outside the region.
        /// </remarks>
        /// <returns>True if a position was found. Some shapes can fail, and then the position is unspecified.</returns>
        bool TryGetRandomPosition(Spatial::Vector3& position);

    protected:
        /// <summary>Tests whether a point in the shape's own coordinates is inside the shape.</summary>
        /// <remarks>
        ///     The point has been brought into the shape's own coordinates through the transform that places it, so the shape
        ///     is tested as though it stood unturned at the world's origin. That step rounds, so every shape here counts a point
        ///     no more than 1 millimeter outside its boundary in the world as inside, at any Scale.
        /// </remarks>
        virtual bool IsInShape(Spatial::Vector3 local) = 0;

        /// <summary>Picks a random point inside the shape, in its own coordinates.</summary>
        /// <returns>True if a point was found. Some shapes can fail, and then the point is unspecified.</returns>
        virtual bool TryGetRandomLocalPosition(Spatial::Vector3& local) = 0;

        /// <summary>
        ///     Guesses points inside a box in the shape's own coordinates until IsInShape accepts one, or the attempts run
        ///     out.
        /// </summary>
        /// <param name="min">The lowest corner of the box to guess inside.</param>
        /// <param name="max">The highest corner of the box to guess inside.</param>
        /// <param name="local">A point inside the shape, if one was found.</param>
        /// <returns>True if a guess landed inside the shape.</returns>
        bool TryRejectionSample(Spatial::Vector3 min, Spatial::Vector3 max, Spatial::Vector3& local);

    private:
        /// <summary>
        ///     Finds the transform that places the shape at the time of the call, the stored one, or the stored one placed
        ///     inside OriginTarget's transform while a target is set, keeping the shape's own rotation under AbsoluteRotation and
        ///     its own scale under AbsoluteScale.
        /// </summary>
        /// <remarks>
        ///     It fails when the target cannot answer, and when a component of the world scale is zero, before ToLocal
        ///     divides by that zero. A zero there comes from the shape's own Scale, or from the target's scale while the shape
        ///     stretches with it. Either failure leaves the shape containing nothing and its sampling failing. On success it sets
        ///     ToleranceAlongAxes from the world scale, so a shape that stretches with its target holds 1 millimeter in the world
        ///     past its boundary and not 1 millimeter multiplied by the target's scale.
        /// </remarks>
        bool TryGetWorldTransform(Spatial::Transform& world);

        /// <summary>Divides <see cref="BoundaryTolerance" /> by the size of each component of a scale.</summary>
        static Spatial::Vector3 TolerancesFor(Spatial::Vector3 scale);

        /// <summary>Divides <see cref="BoundaryTolerance" /> by the size of one component of a scale.</summary>
        /// <remarks>
        ///     A zero component leaves the shape containing nothing, since IsInRegion and TryGetRandomPosition refuse it
        ///     before asking the shape, so the shapes here never compare with the tolerance along it, and it is 0 rather than a
        ///     division by zero.
        /// </remarks>
        static float ToleranceAlong(float scale);

    public:
        // Internal to the library.
        // Port only: this region as a PolygonRegionBase, or null for any other region, which C# learns with a type
        // pattern. The port has no RTTI, so PolygonRegionBase overrides this to answer itself.
        virtual PolygonRegionBase* AsPolygonRegionBase();

    private:
        // Port only: the source RandomSource starts at, which the C# makes with new. The region owns it.
        Services::Random::Xoshiro128RandomSource _defaultRandomSource;

        // Backing fields of the auto-properties above.
        bool _absoluteRotation = false;
        bool _absoluteScale = false;
        std::unique_ptr<Targets::TargetBase> _originTarget;
        Services::Random::IRandomSource* _randomSource = &_defaultRandomSource;
        Spatial::Vector3 _toleranceAlongAxes = Spatial::Vector3(BoundaryTolerance, BoundaryTolerance, BoundaryTolerance);
    };
}

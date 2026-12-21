#pragma once

#include <string_view>

#include "Factories/AttributeDescription.h"
#include "Factories/ComponentDescription.h"
#include "Factories/DescriptionBuilder.h"
#include "Regions/PlanarRegionBase.h"
#include "Spatial/Vector2.h"
#include "Spatial/Vector3.h"

namespace Gaia::Core::Regions
{
    /// <summary>
    ///     A slice of a disc, opening an angle either side of its forward, extruded a half-height either side of its
    ///     plane.
    /// </summary>
    /// <remarks>
    ///     <para>
    ///         Origin is where the slice's two straight edges meet, halfway up its height. The slice opens along the shape's
    ///         forward by half of Angle to either side, so unturned it stands upright and opens along the world's Z, and a
    ///         sector that follows OriginTarget opens the way the target faces, turned further by its own Rotation, or by its
    ///         own Rotation alone while AbsoluteRotation is true. Range is measured from Origin in the plane, so the far edge
    ///         is an arc.
    ///     </para>
    ///     <para>
    ///         A cone, such as the cone Unreal's sight sense describes, bounds a point above or below its axis by its angle,
    ///         as it bounds one to either side. The sector bounds its height by HalfHeight alone, so a port of such a cone
    ///         sets HalfHeight from the heights the sector must cover above and below Origin.
    ///     </para>
    ///     <para>
    ///         Angle and Range are in the sector's own coordinates, so a Scale that differs between its right and its
    ///         forward widens or narrows the opening in the world, as such a Scale stretches a sphere into an ellipsoid.
    ///     </para>
    ///     <para>
    ///         A random point is picked directly, so the sector's own pick never fails. Its distance from Origin is Range
    ///         times the square root of a roll, which spreads the points evenly over the slice, and its turn from forward and
    ///         its height are each rolled evenly between their bounds.
    ///     </para>
    /// </remarks>
    class SectorRegion final : public PlanarRegionBase
    {
    private:
        // Port only: StaticFields, the static readonly fields of the C# class, made once in the C# order the first time
        // one is read.
        struct StaticFields;

        // Port only: the shared StaticFields.
        static const StaticFields& GetStaticFields();

        static const Factories::DescriptionBuilder& Builder();

        static const Factories::AttributeDescription& AngleAttribute();

        static const Factories::AttributeDescription& RangeAttribute();

        static const Factories::AttributeDescription& HalfHeightAttribute();

    public:
        // Internal to the library.
        static const Factories::ComponentDescription& Description();

    private:
        float _angle = 0.0f;
        float _cosineOfHalfAngle = 1.0f;
        float _halfAngleInRadians = 0.0f;
        float _halfHeight = 0.0f;
        float _sineOfHalfAngle = 0.0f;

    public:
        /// <summary>
        ///     How wide the sector opens, in degrees, half to either side of its forward. Above 0 and at most 360, where 360
        ///     is the whole disc.
        /// </summary>
        /// <remarks>
        ///     The angle from forward to either edge is half of Angle, which is the angle Unreal's sight sense configures as
        ///     its peripheral vision, so a value taken from it is doubled. Unreal's camera FieldOfView is horizontal and copies
        ///     across. Unity's Camera.fieldOfView is vertical, so it is converted with Camera.VerticalToHorizontalFieldOfView
        ///     first.
        /// </remarks>
        float GetAngle() const;

        /// <summary>
        ///     How wide the sector opens, in degrees, half to either side of its forward. Above 0 and at most 360, where 360
        ///     is the whole disc.
        /// </summary>
        void SetAngle(float value);

        /// <summary>
        ///     How far the sector reaches from Origin, measured in its plane. Above 0. Scale multiplies it in the world, and
        ///     so does the scale of an OriginTarget the sector follows unless AbsoluteScale is true.
        /// </summary>
        float GetRange() const;

        /// <summary>
        ///     How far the sector reaches from Origin, measured in its plane. Above 0. Scale multiplies it in the world, and
        ///     so does the scale of an OriginTarget the sector follows unless AbsoluteScale is true.
        /// </summary>
        void SetRange(float value);

        /// <summary>How far the sector reaches either side of its plane.</summary>
        /// <remarks>A negative value is stored as its size, so -1.5 reads back as 1.5.</remarks>
        float GetHalfHeight() const;

        /// <summary>How far the sector reaches either side of its plane.</summary>
        void SetHalfHeight(float value);

    protected:
        /// <inheritdoc />
        bool OnInit(Factories::AiCreationData& creationData) override;

        /// <inheritdoc />
        bool IsInShape(Spatial::Vector3 local) override;

        /// <inheritdoc />
        bool TryGetRandomLocalPosition(Spatial::Vector3& local) override;

    private:
        /// <summary>
        ///     Tests whether a point of the plane outside the opening lies within ToleranceInPlane of the nearer straight
        ///     side, the segment from Origin out to Range along one edge of the opening.
        /// </summary>
        bool IsNearAStraightSide(Spatial::Vector2 point) const;

        // Backing field of the auto-property above.
        float _range = 0.0f;

    public:
        // Port only: GetTypeName, the C# type name, which a message that prints GetType().Name prints.
        std::string_view GetTypeName() const override;
    };
}

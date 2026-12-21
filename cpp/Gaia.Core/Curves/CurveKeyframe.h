#pragma once

namespace Gaia::Core::Curves
{
    /// <summary>A single point on a <see cref="Curve" />, along with the slope the curve arrives at and leaves with.</summary>
    /// <remarks>
    ///     <para>The tangents are the slopes of the Hermite formulation cited on Curve, in units of value per input.</para>
    ///     <para>
    ///         A two-keyframe curve whose tangents are all 0 is not a straight line. It is flat at both keyframes and
    ///         steepest midway between them.
    ///     </para>
    /// </remarks>
    class CurveKeyframe
    {
    public:
        /// <summary>The input value at which this keyframe sits.</summary>
        float GetInput() const;

        /// <summary>The value the curve reports at this input.</summary>
        float GetValue() const;

        /// <summary>The slope the curve arrives at this keyframe with.</summary>
        float GetInTangent() const;

        /// <summary>The slope the curve leaves this keyframe with.</summary>
        float GetOutTangent() const;

        // Port only: CurveKeyframe(), the default every C# struct has without declaring one, with every member 0.
        CurveKeyframe();

        /// <summary>Creates a keyframe the curve flattens out at, with InTangent and OutTangent both zero.</summary>
        CurveKeyframe(float input, float value);

        /// <summary>Creates a keyframe with the given input, value and tangents.</summary>
        CurveKeyframe(float input, float value, float inTangent, float outTangent);

        /// <summary>Returns a copy of this keyframe with the given tangents.</summary>
        CurveKeyframe WithTangents(float inTangent, float outTangent) const;

    private:
        // Backing fields of the auto-properties above.
        float _input;
        float _value;
        float _inTangent;
        float _outTangent;
    };
}

#pragma once

#include <vector>

#include "Curves/CurveKeyframe.h"

namespace Gaia::Core::Curves
{
    /// <summary>
    ///     An arbitrary mapping from one float to another, defined by a set of keyframes and interpolated between them
    ///     with a cubic Hermite spline.
    /// </summary>
    /// <remarks>
    ///     <para>
    ///         This is the same shape as an animation curve in an engine editor, and it can describe responses a power
    ///         function of the input cannot. One such response is a value that peaks in the middle of its range and falls away
    ///         at both ends.
    ///     </para>
    ///     <para>
    ///         A curve holds one keyframe per input. Two values at one input have no interpolation between them, so a second
    ///         keyframe at an input another already holds is refused rather than resolved.
    ///     </para>
    /// </remarks>
    /// <seealso>Cubic Hermite splines, described at https://en.wikibooks.org/wiki/Cg_Programming/Unity/Hermite_Curves</seealso>
    class Curve final
    {
    private:
        std::vector<CurveKeyframe> _keyframes;

    public:
        // Port only: the public constructor, which C# gives the class without declaring one.
        Curve();

        // Port only: the deleted copy, since a curve is shared by reference in C#.
        Curve(const Curve&) = delete;
        Curve& operator=(const Curve&) = delete;

        /// <summary>The keyframes, in ascending order of input.</summary>
        const std::vector<CurveKeyframe>& GetKeyframes() const;

        /// <summary>Adds a keyframe, keeping the keyframes ordered by Input.</summary>
        /// <exception cref="GAIA_ASSERT">A keyframe already holds the given <see cref="CurveKeyframe.GetInput" />.</exception>
        void AddKeyframe(CurveKeyframe keyframe);

        /// <summary>Replaces the keyframe at the given keyframe's input, if the curve holds one.</summary>
        /// <remarks>
        ///     The only way to change a curve's one remaining keyframe, since that one cannot be removed and added back. A
        ///     new value changes the slope of the straight line to each neighbor, so a host that wants straight lines runs
        ///     SetLinearTangents again.
        /// </remarks>
        /// <returns>True if a keyframe was replaced. False when no keyframe holds the input.</returns>
        bool SetKeyframe(CurveKeyframe keyframe);

        /// <summary>Removes the keyframe at an input, if the curve holds one.</summary>
        /// <remarks>
        ///     <para>
        ///         A curve's one remaining keyframe is never removed, since an empty curve reports 0 for every input and would
        ///         veto silently through a multiplier, which is why loading refuses an empty curve too.
        ///     </para>
        ///     <para>
        ///         Removing a keyframe changes its neighbors' slopes, so tangents SetLinearTangents wrote describe a curve that
        ///         no longer exists. A host that removes and wants straight lines runs it again.
        ///     </para>
        /// </remarks>
        /// <returns>True if a keyframe was removed. False when no keyframe holds the input.</returns>
        /// <exception cref="GAIA_ASSERT">The keyframe at the input is the only one the curve holds.</exception>
        bool RemoveKeyframe(float input);

        /// <summary>
        ///     Replaces every tangent with the slope of the neighboring segment, or with 0 where no segment lies on that
        ///     side, turning the curve into a series of straight lines.
        /// </summary>
        void SetLinearTangents();

        /// <summary>Reports the value of the curve at the given input.</summary>
        /// <remarks>
        ///     Inputs below the first keyframe report the first keyframe's value, and inputs above the last report the last,
        ///     so a curve never extrapolates past what it was given.
        /// </remarks>
        /// <returns>The interpolated value, or 0 if the curve has no keyframes.</returns>
        float Evaluate(float input) const;

    private:
        /// <summary>Finds the index of the keyframe at an input, or the index one would be inserted at.</summary>
        int IndexAtOrAfter(float input) const;

        /// <summary>The slope of the straight line between two keyframes.</summary>
        float LinearSlopeBetween(int firstIndex, int secondIndex) const;

        /// <summary>
        ///     Evaluates the Hermite polynomial across one segment, blending the values and tangents of the keyframes at its
        ///     ends.
        /// </summary>
        float EvaluateSegment(int segment, float input) const;
    };
}

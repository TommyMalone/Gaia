#pragma once

#include "Services/Random/IRandomSource.h"
#include "WeightFunctions/WeightValues.h"

namespace Gaia::Core::WeightFunctions
{
    /// <summary>
    ///     One threshold in a <see cref="FloatSequenceWeightFunction" />, along with the weight values to report for
    ///     inputs at or below it.
    /// </summary>
    /// <remarks>
    ///     A randomized entry takes its first roll when it is added to a function, and Threshold is ThresholdMin until
    ///     then.
    /// </remarks>
    /// <seealso>"Modular AI", Section 8.5.2</seealso>
    class FloatSequenceEntry final
    {
    public:
        // Internal to the library.
        /// <summary>Creates an entry whose threshold never changes.</summary>
        /// <param name="threshold">The highest input this entry covers.</param>
        /// <param name="weights">The values to report for an input this entry covers.</param>
        FloatSequenceEntry(float threshold, WeightValues weights);

        // Internal to the library.
        /// <summary>Creates an entry whose threshold is rolled between the two values, or fixed where they are equal.</summary>
        /// <param name="thresholdMin">The lowest threshold this entry can roll.</param>
        /// <param name="thresholdMax">The highest threshold this entry can roll.</param>
        /// <param name="weights">The values to report for an input this entry covers.</param>
        /// <exception cref="GAIA_ASSERT">thresholdMax is below thresholdMin.</exception>
        FloatSequenceEntry(float thresholdMin, float thresholdMax, WeightValues weights);

        // Port only: the deleted copy, since an entry is shared by reference in C#.
        FloatSequenceEntry(const FloatSequenceEntry&) = delete;
        FloatSequenceEntry& operator=(const FloatSequenceEntry&) = delete;

        /// <summary>The lowest value Threshold can take.</summary>
        float GetThresholdMin() const;

        // Internal to the library.
        void SetThresholdMin(float value);

        /// <summary>The highest value Threshold can take. Equal to ThresholdMin for an entry that never changes.</summary>
        float GetThresholdMax() const;

        // Internal to the library.
        void SetThresholdMax(float value);

        /// <summary>The weight values to report for an input this entry covers.</summary>
        WeightValues GetWeights() const;

        // Internal to the library.
        void SetWeights(WeightValues value);

        /// <summary>The threshold currently in effect.</summary>
        float GetThreshold() const;

    private:
        void SetThreshold(float value);

    public:
        /// <summary>Whether a randomized entry rolls again each time its option is selected, rather than once.</summary>
        /// <remarks>
        ///     True by default, so a randomized entry rolls a fresh threshold each time its option is selected. An entry that
        ///     holds its first roll is one whose threshold is meant to differ between characters, not between one character's
        ///     selections. A fixed entry has nothing to reroll, so the flag has no effect on one and a configuration that sets it
        ///     there is refused.
        /// </remarks>
        bool GetRerollOnSelect() const;

        // Internal to the library.
        void SetRerollOnSelect(bool value);

        /// <summary>True if this entry rolls its Threshold rather than holding the value it was given.</summary>
        bool IsRandomized() const;

        // Internal to the library.
        /// <summary>Rolls a new Threshold between ThresholdMin and ThresholdMax. Does nothing unless IsRandomized.</summary>
        void RollThreshold(Services::Random::IRandomSource& randomSource);

    private:
        // Backing fields of the auto-properties above.
        float _thresholdMin;
        float _thresholdMax;
        WeightValues _weights;
        float _threshold;
        bool _rerollOnSelect = true;
    };
}

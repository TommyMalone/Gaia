#pragma once

#include <limits>
#include <string>

namespace Gaia::Core::WeightFunctions
{
    /// <summary>
    ///     What a <see cref="Considerations.ConsiderationBase" /> reports about the <see cref="Options.OptionBase" /> it
    ///     belongs to.
    /// </summary>
    /// <seealso>"Modular AI", Section 8.6.2.1</seealso>
    // Port: IEquatable<WeightValues>, which C++ has no interface for. Equals(WeightValues) and the operators are ported.
    class WeightValues
    {
    public:
        /// <summary>How much this consideration wants its option chosen.</summary>
        /// <remarks>
        ///     Summed with the option's other addends, and the total is then scaled by the total multiplier to give the
        ///     option's weight. The identity is 0.
        /// </remarks>
        float GetAddend() const;

        /// <summary>How much of what the addends asked for this consideration will allow.</summary>
        /// <remarks>
        ///     Multiplied with the option's other multipliers. A value of 0 vetoes the option outright however large its
        ///     addends are, and a value in between weakens it without vetoing it. The identity is 1. A value below 0 has no
        ///     meaning, since two of them would multiply to a positive weight, so TryRead refuses one.
        /// </remarks>
        float GetMultiplier() const;

        /// <summary>The category this consideration puts its option in.</summary>
        /// <remarks>
        ///     An option takes the highest rank any of its considerations reported. A
        ///     <see cref="Reasoners.DualUtilityReasoner" /> then keeps only the options sharing the highest rank it found among
        ///     those whose weight is above 0 and decides between those on weight alone, so rank settles which options are eligible
        ///     rather than scoring them. A <see cref="Reasoners.RuleBasedReasoner" /> or <see cref="Reasoners.SequenceReasoner" />
        ///     never reads rank. The identity is <see cref="NoRank" />.
        /// </remarks>
        float GetRank() const;

        // Port only: WeightValues(), the default every C# struct has without declaring one, with all three values 0.
        WeightValues();

        /// <summary>Creates weight values from an addend, a multiplier and a rank.</summary>
        constexpr WeightValues(float addend, float multiplier, float rank);

        /// <summary>
        ///     The rank of a consideration or an option that has none. It is float.MinValue, beneath every rank a designer or
        ///     a game would write.
        /// </summary>
        static constexpr float NoRank = (std::numeric_limits<float>::lowest)();

        /// <summary>Contributes nothing, being the identity value for all three.</summary>
        static const WeightValues Neutral;

        /// <summary>Vetoes the option, whatever the rest of its considerations report.</summary>
        static const WeightValues Vetoed;

        // Not in the pilot: AddendAttribute, a description for loading from a file.

        // Not in the pilot: MultiplierAttribute, a description for loading from a file.

        // Not in the pilot: RankAttribute, a description for loading from a file.

        // Not in the pilot: VetoAttribute, a description for loading from a file.

        // Not in the pilot: Attributes, a description for loading from a file.

        // Not in the pilot: Description, a description for loading from a file.

        // Not in the pilot: DescribeAttributes, a description for loading from a file.

        // Not in the pilot: Number, which prints a default for a description for loading from a file.

        // Not in the pilot: TryRead(SpecificationNode, out WeightValues), which reads values from a file.

        // Not in the pilot: TryRead(SpecificationNode, WeightValues, out WeightValues), which reads values from a file.

        bool Equals(WeightValues other) const;

        // Port: Equals(object), C++ has no common object type to compare against, so only Equals(WeightValues) is ported.

        int GetHashCode() const;

        friend bool operator==(WeightValues left, WeightValues right);

        friend bool operator!=(WeightValues left, WeightValues right);

        std::string ToString() const;

    private:
        // Backing fields of the auto-properties above.
        float _addend;
        float _multiplier;
        float _rank;
    };

    // Port only: the constructor is constexpr and defined here, so a named value such as Neutral is set before
    // any code runs, as a C# static readonly field is set before its first use.
    constexpr WeightValues::WeightValues(float addend, float multiplier, float rank)
    {
        _addend = addend;
        _multiplier = multiplier;
        _rank = rank;
    }
}

#pragma once

#include <limits>
#include <string>
#include <vector>

#include "Factories/AttributeDescription.h"
#include "Factories/ComponentDescription.h"

namespace Gaia::Core::Specifications
{
    class SpecificationNode;
}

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
    private:
        // Port only: StaticFields, the static readonly fields of the C# struct that cannot be constexpr, made once in the
        // C# order the first time one is read.
        struct StaticFields;

        // Port only: the shared StaticFields.
        static const StaticFields& GetStaticFields();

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

    private:
        static const Factories::AttributeDescription& AddendAttribute();

        static const Factories::AttributeDescription& MultiplierAttribute();

        static const Factories::AttributeDescription& RankAttribute();

        static const Factories::AttributeDescription& VetoAttribute();

    public:
        // Internal to the library.
        /// <summary>
        ///     Describes the four attributes TryRead reads over <see cref="Neutral" />, for a description whose element reads
        ///     them.
        /// </summary>
        /// <remarks>
        ///     The factory refuses any attribute an element's description does not name, so an attribute TryRead reads is
        ///     listed here and in DescribeAttributes, or every element that carries it is refused before TryRead runs.
        /// </remarks>
        static const std::vector<Factories::AttributeDescription>& Attributes();

        // Internal to the library.
        /// <summary>Describes an element that is one set of weight values and nothing else.</summary>
        static const Factories::ComponentDescription& Description();

        // Internal to the library.
        /// <summary>
        ///     Describes the four attributes TryRead reads over the given defaults, for an element whose identity is not
        ///     Neutral.
        /// </summary>
        /// <remarks>A rank of <see cref="NoRank" /> is no text a designer would write, so it is described as having no default.</remarks>
        static std::vector<Factories::AttributeDescription> DescribeAttributes(WeightValues defaults);

    private:
        /// <summary>Prints a default invariantly, so a decimal mark is always a point.</summary>
        static std::string Number(float value);

    public:
        // Internal to the library.
        /// <summary>Reads the optional Addend, Multiplier, Rank and Veto attributes of an element as one set of weight values.</summary>
        /// <remarks>
        ///     An absent attribute keeps its identity value, so an element saying nothing reads as <see cref="Neutral" />. A
        ///     veto is written Veto="true", in any casing, and a Veto beside a Multiplier is refused whatever either says, since
        ///     both name the multiplier.
        /// </remarks>
        /// <seealso>"Modular AI", Section 8.6.2.1, Listing 8.9</seealso>
        static bool TryRead(const Specifications::SpecificationNode& node, WeightValues& values);

        // Internal to the library.
        /// <summary>Reads the same attributes over the given defaults, for an element whose identity is not Neutral.</summary>
        static bool TryRead(const Specifications::SpecificationNode& node, WeightValues defaults, WeightValues& values);

        bool Equals(WeightValues other) const;

        // Not in C++: Equals(object), C++ has no common object type to compare against, so only Equals(WeightValues) is
        // ported.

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

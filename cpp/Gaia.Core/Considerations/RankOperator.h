#pragma once

#include <array>
#include <string_view>

#include "Porting/EnumerationEntry.h"

namespace Gaia::Core::Considerations
{
    /// <summary>
    ///     How the ranks of the considerations a <see cref="GroupConsideration" /> holds combine, read from the group's
    ///     RankOperator attribute.
    /// </summary>
    /// <remarks>
    ///     A consideration that reports no rank, <see cref="WeightFunctions.WeightValues.NoRank" />, is left out, and a
    ///     group none of whose considerations reports one reports no rank. Under Or the ranks read are those of the
    ///     considerations Or counts.
    /// </remarks>
    /// <seealso>"Modular AI", Section 8.6.2.4</seealso>
    enum class RankOperator
    {
        /// <summary>
        ///     The highest rank. A group with no RankOperator combines this way, as an option combines its own
        ///     considerations.
        /// </summary>
        Max,

        /// <summary>The lowest rank.</summary>
        Min,

        /// <summary>The ranks added together.</summary>
        Sum,
    };

    // Port only: RankOperatorNames, every value of RankOperator with the name C# gives it, in declaration order. The
    // one place a new value is added, read by ToString and by EnumerationTable.
    inline constexpr std::array<Porting::EnumerationEntry<RankOperator>, 3> RankOperatorNames{{
        {RankOperator::Max, "Max"},
        {RankOperator::Min, "Min"},
        {RankOperator::Sum, "Sum"},
    }};

    // Port only: DescribeEnumeration(RankOperator), what C# reflection tells about the enum, found by
    // argument-dependent lookup where EnumerationTable reads it.
    constexpr Porting::EnumerationDefinition<RankOperator, 3> DescribeEnumeration(RankOperator)
    {
        return {"RankOperator", false, RankOperatorNames};
    }

    // Port only: ToString(RankOperator), the name C# prints for an enum value.
    std::string_view ToString(RankOperator value);
}

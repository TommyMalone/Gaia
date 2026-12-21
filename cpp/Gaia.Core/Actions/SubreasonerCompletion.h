#pragma once

#include <array>
#include <string_view>

#include "Porting/EnumerationEntry.h"

namespace Gaia::Core::Actions
{
    /// <summary>The rule for when a <see cref="SubreasonerAction" /> reports done, read from the action's DoneWhen attribute.</summary>
    /// <remarks>Under every rule the action is done once its reasoner's <see cref="Reasoners.ReasonerBase.IsDone" /> is true.</remarks>
    enum class SubreasonerCompletion
    {
        /// <summary>
        ///     Done once the option the reasoner selected is done. A SequenceReasoner's selection counts as done only once
        ///     the sequence has run off its last step, since its steps follow one another rather than being chosen.
        /// </summary>
        SelectedOptionDone,

        /// <summary>
        ///     Done once the reasoner has selected nothing for <see cref="SubreasonerAction.GetNothingEligibleCycleLimit" />
        ///     consecutive cycles, as it does while every option is vetoed or scores nothing.
        /// </summary>
        NothingEligible,

        /// <summary>
        ///     Done only when the reasoner reports IsDone, which a <see cref="Reasoners.RuleBasedReasoner" /> or
        ///     <see cref="Reasoners.DualUtilityReasoner" /> never does.
        /// </summary>
        ReasonerDone,
    };

    // Port only: SubreasonerCompletionNames, every value of SubreasonerCompletion with the name C# gives it, in
    // declaration order. The one place a new value is added, read by ToString and by EnumerationTable.
    inline constexpr std::array<Porting::EnumerationEntry<SubreasonerCompletion>, 3> SubreasonerCompletionNames{{
        {SubreasonerCompletion::SelectedOptionDone, "SelectedOptionDone"},
        {SubreasonerCompletion::NothingEligible, "NothingEligible"},
        {SubreasonerCompletion::ReasonerDone, "ReasonerDone"},
    }};

    // Port only: DescribeEnumeration(SubreasonerCompletion), what C# reflection tells about the enum, found by
    // argument-dependent lookup where EnumerationTable reads it.
    constexpr Porting::EnumerationDefinition<SubreasonerCompletion, 3> DescribeEnumeration(SubreasonerCompletion)
    {
        return {"SubreasonerCompletion", false, SubreasonerCompletionNames};
    }

    // Port only: ToString(SubreasonerCompletion), the name C# prints for an enum value.
    std::string_view ToString(SubreasonerCompletion value);
}

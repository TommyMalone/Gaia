#pragma once

#include "Strings/AiString.h"

namespace Gaia::Core::Services::Diagnostics
{
    /// <summary>What one option scored in one recorded cycle.</summary>
    /// <remarks>
    ///     An option the reasoner screened out still shows what it weighed, and its PassedScreening says screening is why
    ///     it was not selected.
    /// </remarks>
    class DecisionRecord final
    {
    public:
        // Port only: DecisionRecord(), the default every C# struct has without declaring one, which a history's storage
        // starts as.
        DecisionRecord();

        // Internal to the library.
        /// <summary>
        ///     Records what one option reported in a cycle. <see cref="ReasonerMonitor.OnCycle" /> constructs one for each
        ///     option and hands it to the history.
        /// </summary>
        DecisionRecord(Strings::AiString optionName, float rank, float weight, bool passedScreening);

        /// <summary>The option's name, as its reasoner reports it.</summary>
        Strings::AiString GetOptionName() const;

        /// <summary>The highest rank the option's considerations reported this cycle.</summary>
        float GetRank() const;

        /// <summary>
        ///     What the option's considerations came to this cycle, their addends' sum scaled by their multipliers' product,
        ///     before screening.
        /// </summary>
        float GetWeight() const;

        /// <summary>
        ///     False if Rank fell below the option's <see cref="Options.OptionBase.GetScreeningRank" /> or Weight below its
        ///     <see cref="Options.OptionBase.GetScreeningWeight" />, so its reasoner counted it as weighing 0 when it selected. Only
        ///     a DualUtilityReasoner sets the thresholds, so under any other reasoner it is false only for an option whose weight
        ///     came out below 0.
        /// </summary>
        bool PassedScreening() const;

    private:
        // Backing fields of the auto-properties above.
        Strings::AiString _optionName;
        float _rank = 0.0f;
        float _weight = 0.0f;
        bool _passedScreening = false;
    };
}

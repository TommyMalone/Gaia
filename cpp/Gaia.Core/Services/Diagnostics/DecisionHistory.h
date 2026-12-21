#pragma once

#include <vector>

#include "Services/Diagnostics/DecisionCycle.h"
#include "Services/Diagnostics/DecisionRecord.h"
#include "Strings/AiString.h"

namespace Gaia::Core::Services::Diagnostics
{
    /// <summary>
    ///     A ring buffer of a reasoner's recent decisions, one entry per cycle holding what its options scored, the roll,
    ///     and the option selected.
    /// </summary>
    /// <remarks>
    ///     <para>
    ///         The history answers the tuning question the log cannot, what rank and weight each option had in a decision
    ///         that already happened. A <see cref="ReasonerMonitor" /> owns one and writes it every cycle, and a host reads it
    ///         through the monitor when something looks wrong.
    ///     </para>
    ///     <para>
    ///         All storage is allocated at construction and written in place, so recording costs no allocation however long
    ///         it runs.
    ///     </para>
    ///     <para>
    ///         That storage is the cost of attaching one. At the default capacities the two arrays cost 56 KiB per history,
    ///         allocated whether or not anything reads them, so a monitor is meant for the brains under investigation rather
    ///         than every brain a host runs. DecisionHistorySpec measures that figure.
    ///     </para>
    /// </remarks>
    class DecisionHistory final
    {
    private:
        std::vector<DecisionCycle> _cycles;
        std::vector<DecisionRecord> _records;

        int _newestCycle = -1;
        int _recordsInOpenCycle = 0;

    public:
        /// <summary>Creates a history holding the given number of cycles of the given number of options each.</summary>
        /// <exception cref="GAIA_ASSERT">cycleCapacity or optionCapacity is below 1.</exception>
        explicit DecisionHistory(int cycleCapacity = 256, int optionCapacity = 8);

        // Port only: the deleted copy, since a history is shared by reference in C#, and the kept move, with which a
        // spec builds its history again.
        DecisionHistory(const DecisionHistory&) = delete;
        DecisionHistory& operator=(const DecisionHistory&) = delete;
        DecisionHistory(DecisionHistory&&) = default;
        DecisionHistory& operator=(DecisionHistory&&) = default;

        /// <summary>How many cycles the ring holds before overwriting its oldest.</summary>
        int GetCycleCapacity() const;

        /// <summary>How many options one cycle can record.</summary>
        int GetOptionCapacity() const;

        /// <summary>How many cycles are currently recorded, from 0 up to CycleCapacity.</summary>
        int GetCycleCount() const;

    private:
        /// <summary>How many cycles are currently recorded, from 0 up to CycleCapacity.</summary>
        void SetCycleCount(int value);

    public:
        /// <summary>
        ///     One recorded cycle, the given number of cycles back from the newest. 0 is the newest cycle and CycleCount - 1
        ///     the oldest, so a history with no cycles recorded refuses every call.
        /// </summary>
        /// <exception cref="GAIA_ASSERT">cyclesBack is below 0, or CycleCount or more.</exception>
        DecisionCycle GetCycleFromNewest(int cyclesBack) const;

        /// <summary>One option's record within the cycle the given number of cycles back from the newest, by position.</summary>
        /// <exception cref="GAIA_ASSERT">
        ///     <see cref="GetCycleFromNewest" /> refuses cyclesBack, or the optionIndex
        ///     is below 0, or the cycle's RecordCount or more.
        /// </exception>
        DecisionRecord GetRecordFromNewest(int cyclesBack, int optionIndex) const;

        // Internal to the library.
        /// <summary>Opens the next cycle, overwriting the oldest once the ring is full. Called by the monitor.</summary>
        void BeginCycle(long long cycleIndex);

        // Internal to the library.
        /// <summary>Records one option into the open cycle. Options past OptionCapacity are not recorded.</summary>
        void Record(const DecisionRecord& record);

        // Internal to the library.
        /// <summary>Closes the open cycle with the roll that decided it and the name of the option selected.</summary>
        void EndCycle(float roll, Strings::AiString selectedName);

    private:
        /// <summary>The ring slot holding the cycle the given number of cycles back from the newest.</summary>
        int CycleSlot(int cyclesBack) const;

        // Backing fields of the auto-properties above.
        int _cycleCapacity = 0;
        int _optionCapacity = 0;
        int _cycleCount = 0;
    };
}

#pragma once

#include "Strings/AiString.h"

namespace Gaia::Core::Services::Diagnostics
{
    /// <summary>
    ///     One recorded cycle's bookkeeping, the roll that decided it, the option selected, and how many options it
    ///     holds.
    /// </summary>
    class DecisionCycle final
    {
    public:
        // Port only: DecisionCycle(), the default every C# struct has without declaring one, which a history's storage
        // starts as.
        DecisionCycle();

        // Internal to the library.
        /// <summary>Records what one cycle decided.</summary>
        DecisionCycle(long long cycleIndex, float roll, Strings::AiString selectedName, int recordCount);

        /// <summary>
        ///     Which cycle this was. A reasoner monitored through its brain records the brain's cycle, so every history in
        ///     the brain counts alike, and a monitor attached by hand counts the cycles it has seen.
        /// </summary>
        long long GetCycleIndex() const;

        /// <summary>
        ///     The roll that decided the cycle, in [0, 1) before the reasoner scaled it by the options' total weight, or 0 on
        ///     a cycle with nothing rolled. A roll that came out 0 reads the same as none.
        /// </summary>
        float GetRoll() const;

        /// <summary>The name of the option selected, or <see cref="AiString.Empty" /> when nothing was selected.</summary>
        Strings::AiString GetSelectedName() const;

        /// <summary>How many option records the cycle holds.</summary>
        int GetRecordCount() const;

    private:
        // Backing fields of the auto-properties above.
        long long _cycleIndex = 0;
        float _roll = 0.0f;
        Strings::AiString _selectedName;
        int _recordCount = 0;
    };
}

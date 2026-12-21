#include "Services/Diagnostics/MonitorSettings.h"

#include <string>

#include "Porting/GaiaAssert.h"
#include "Porting/Invariant.h"

namespace Gaia::Core::Services::Diagnostics
{
    MonitorSettings::MonitorSettings(int cycleCapacity, int optionCapacity, int doneWarningWindow,
                                     int nothingEligibleForSelectionWarningWindow)
    {
        if (cycleCapacity < 1)
        {
            GAIA_ASSERT(cycleCapacity >= 1,
                        "a history holds at least one cycle (Parameter 'cycleCapacity')\nActual value was " +
                            Porting::FormatInvariant(cycleCapacity) + ".");
            // Port only: the safe value once the assert is compiled out, a capacity of 1, which C# never keeps because
            // it throws.
            cycleCapacity = 1;
        }

        if (optionCapacity < 1)
        {
            GAIA_ASSERT(optionCapacity >= 1,
                        "a recorded cycle holds at least one option (Parameter 'optionCapacity')\nActual value was " +
                            Porting::FormatInvariant(optionCapacity) + ".");
            // Port only: the safe value once the assert is compiled out, a capacity of 1, which C# never keeps because
            // it throws.
            optionCapacity = 1;
        }

        RefuseNegative(doneWarningWindow, "doneWarningWindow");
        RefuseNegative(nothingEligibleForSelectionWarningWindow, "nothingEligibleForSelectionWarningWindow");

        _cycleCapacity = cycleCapacity;
        _optionCapacity = optionCapacity;
        _doneWarningWindow = doneWarningWindow;
        _nothingEligibleForSelectionWarningWindow = nothingEligibleForSelectionWarningWindow;
    }

    int MonitorSettings::GetCycleCapacity() const
    {
        return _cycleCapacity;
    }

    int MonitorSettings::GetOptionCapacity() const
    {
        return _optionCapacity;
    }

    int MonitorSettings::GetDoneWarningWindow() const
    {
        return _doneWarningWindow;
    }

    int MonitorSettings::GetNothingEligibleForSelectionWarningWindow() const
    {
        return _nothingEligibleForSelectionWarningWindow;
    }

    void MonitorSettings::RefuseNegative(int value, std::string_view name)
    {
        if (value < 0)
        {
            // Port only: once the assert is compiled out the window is kept, and a monitor reads a window of 0 or less
            // as off.
            GAIA_ASSERT(value >= 0, "a warning window is 0 or a count of cycles (Parameter '" + std::string(name) +
                                        "')\nActual value was " + Porting::FormatInvariant(value) + ".");
        }
    }
}

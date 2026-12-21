#include "Services/Diagnostics/DecisionCycle.h"

namespace Gaia::Core::Services::Diagnostics
{
    using Strings::AiString;

    DecisionCycle::DecisionCycle() = default;

    DecisionCycle::DecisionCycle(long long cycleIndex, float roll, AiString selectedName, int recordCount)
    {
        _cycleIndex = cycleIndex;
        _roll = roll;
        _selectedName = selectedName;
        _recordCount = recordCount;
    }

    long long DecisionCycle::GetCycleIndex() const
    {
        return _cycleIndex;
    }

    float DecisionCycle::GetRoll() const
    {
        return _roll;
    }

    AiString DecisionCycle::GetSelectedName() const
    {
        return _selectedName;
    }

    int DecisionCycle::GetRecordCount() const
    {
        return _recordCount;
    }
}

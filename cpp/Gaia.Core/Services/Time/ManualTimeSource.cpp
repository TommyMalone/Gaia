#include "Services/Time/ManualTimeSource.h"

namespace Gaia::Core::Services::Time
{
    Seconds ManualTimeSource::GetCurrentTime() const
    {
        return _currentTime;
    }

    void ManualTimeSource::SetCurrentTime(Seconds value)
    {
        _currentTime = value;
    }

    void ManualTimeSource::Advance(Seconds delta)
    {
        SetCurrentTime(GetCurrentTime() + delta);
    }
}

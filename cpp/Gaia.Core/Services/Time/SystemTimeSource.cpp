#include "Services/Time/SystemTimeSource.h"

namespace Gaia::Core::Services::Time
{
    Seconds SystemTimeSource::GetCurrentTime() const
    {
        return _currentTime;
    }

    void SystemTimeSource::SetCurrentTime(Seconds value)
    {
        _currentTime = value;
    }

    void SystemTimeSource::Tick()
    {
        SetCurrentTime(Seconds(std::chrono::duration<double>(std::chrono::steady_clock::now() - _stopwatch).count()));
    }
}

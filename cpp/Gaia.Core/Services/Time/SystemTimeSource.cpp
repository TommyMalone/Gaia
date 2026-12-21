#include "Services/Time/SystemTimeSource.h"

#include <chrono>
#include <ratio>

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
        // Port: Stopwatch.Elapsed is a TimeSpan, whole ticks of 100 nanoseconds, and TotalSeconds divides those ticks
        // by ten million, so the steady clock's reading is truncated to ticks first.
        using Ticks = std::chrono::duration<long long, std::ratio<1, 10000000>>;
        auto elapsed = std::chrono::steady_clock::now() - _stopwatch;
        long long elapsedTicks = std::chrono::duration_cast<Ticks>(elapsed).count();

        SetCurrentTime(Seconds(static_cast<double>(elapsedTicks) / 10000000.0));
    }
}

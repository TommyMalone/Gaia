#pragma once

#include <chrono>

#include "Services/Time/ITimeSource.h"

namespace Gaia::Core::Services::Time
{
    /// <summary>
    ///     A clock that reads elapsed wall-clock time from a steady clock started when it is constructed, for a host that
    ///     has no clock of its own to feed in.
    /// </summary>
    class SystemTimeSource final : public ITimeSource
    {
    private:
        std::chrono::steady_clock::time_point _stopwatch = std::chrono::steady_clock::now();

    public:
        /// <inheritdoc />
        Seconds GetCurrentTime() const override;

    private:
        void SetCurrentTime(Seconds value);

    public:
        /// <summary>
        ///     Samples the elapsed time. The host calls it once per tick, before any brain reads the clock, so that
        ///     everything deciding on that tick agrees about what time it is.
        /// </summary>
        void Tick();

    private:
        // Backing field of the auto-property above.
        Seconds _currentTime;
    };
}

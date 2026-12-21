#pragma once

#include "Services/Time/ITimeSource.h"

namespace Gaia::Core::Services::Time
{
    /// <summary>
    ///     A clock that moves only when Advance is called. The host calls Advance once per tick with whatever elapsed
    ///     time the game reports, which keeps the AI on the game's clock rather than the wall clock and makes it stop when the
    ///     game is paused. A test advances it by hand to put a cooldown or a pause where it needs one.
    /// </summary>
    class ManualTimeSource final : public ITimeSource
    {
    public:
        /// <inheritdoc />
        Seconds GetCurrentTime() const override;

    private:
        void SetCurrentTime(Seconds value);

    public:
        /// <summary>Moves the clock forward. The host calls it once per tick, before anything reads the time.</summary>
        /// <param name="delta">The time elapsed since the previous tick.</param>
        void Advance(Seconds delta);

    private:
        // Backing field of the auto-property above.
        Seconds _currentTime;
    };
}

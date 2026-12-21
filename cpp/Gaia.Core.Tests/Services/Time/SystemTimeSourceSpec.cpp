#include <chrono>
#include <thread>

#include <doctest.h>

#include <Services/Time/SystemTimeSource.h>

namespace Gaia::Core::Tests::Services::Time
{
    using namespace Gaia::Core::Services::Time;

    /// <summary>Covers <see cref="SystemTimeSource" />.</summary>
    TEST_SUITE("SystemTimeSourceSpec")
    {
        TEST_CASE("AdvancesWhenTicked")
        {
            // The source's stopwatch starts when the source is made, and its time stands at zero until the first tick, so
            // a tick after a short wait reads a later time than the one before it.
            SystemTimeSource timeSource;
            Seconds beforeTheTick = timeSource.GetCurrentTime();

            std::this_thread::sleep_for(std::chrono::milliseconds(20));
            timeSource.Tick();

            CHECK((timeSource.GetCurrentTime() > beforeTheTick) == true);
        }
    }
}

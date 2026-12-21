#include <doctest.h>

#include <Helpers/AssertRecorder.h>
#include <Helpers/SpecSupport.h>
#include <Services/Diagnostics/MonitorSettings.h>

namespace Gaia::Core::Tests::Services::Diagnostics
{
    using namespace Gaia::Core::Services::Diagnostics;

    /// <summary>Covers <see cref="MonitorSettings" />, the capacities and warning windows it carries and the ones it refuses.</summary>
    TEST_SUITE("MonitorSettingsSpec")
    {
        TEST_CASE("HoldsTheCapacitiesItWasMadeWith")
        {
            MonitorSettings settings(16, 4);

            CHECK(settings.GetCycleCapacity() == 16);
            CHECK(settings.GetOptionCapacity() == 4);
        }

        TEST_CASE("AcceptsCapacitiesOfOne")
        {
            // One cycle of one option is the smallest history there is, and the least a capacity may be.
            MonitorSettings settings(1, 1);

            CHECK(settings.GetCycleCapacity() == 1);
            CHECK(settings.GetOptionCapacity() == 1);
        }

        TEST_CASE("WarnsAboutADoneOptionAndAnEmptySelectionAfterSixtyCyclesByDefault")
        {
            MonitorSettings settings;

            CHECK(settings.GetDoneWarningWindow() == 60);
            CHECK(settings.GetNothingEligibleForSelectionWarningWindow() == 60);
        }

        TEST_CASE("HoldsTheWarningWindowsItWasMadeWith")
        {
            // Port: C++ has no named arguments, so the two capacities before the windows are written at their defaults.
            MonitorSettings settings(256, 8, 30, 0);

            CHECK(settings.GetDoneWarningWindow() == 30);
            CHECK_MESSAGE(settings.GetNothingEligibleForSelectionWarningWindow() == 0, "0 turns a window off");
        }

        TEST_CASE("RefusesACapacityBelowOne")
        {
            CHECK_ASSERTS(MonitorSettings(0, 4));
            CHECK_ASSERTS(MonitorSettings(16, 0));
        }

        TEST_CASE("RefusesANegativeWarningWindow")
        {
            // 0 already means off, so a negative window is a mistake rather than a stronger off.
            // Port: C++ has no named arguments, so the arguments before each window are written at their defaults.
            CHECK_ASSERTS(MonitorSettings(256, 8, -1));
            CHECK_ASSERTS(MonitorSettings(256, 8, 60, -1));
        }
    }
}

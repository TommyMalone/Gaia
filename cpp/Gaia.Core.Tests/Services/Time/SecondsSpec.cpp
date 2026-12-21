#include <doctest.h>

#include <Services/Time/Seconds.h>

namespace Gaia::Core::Tests::Services::Time
{
    using namespace Gaia::Core::Services::Time;

    /// <summary>Covers <see cref="Seconds" />.</summary>
    TEST_SUITE("SecondsSpec")
    {
        TEST_CASE("ReadsBackTheNumberItWasMadeFrom")
        {
            Seconds time(2.5f);

            CHECK(time.GetValue() == 2.5f);
        }

        TEST_CASE("AddsTwoTimesTogether")
        {
            Seconds runTime(3.0f);
            Seconds coolTime(2.0f);
            Seconds totalTime(5.0f);

            CHECK(runTime + coolTime == totalTime);
        }

        TEST_CASE("SubtractsOneTimeFromAnother")
        {
            Seconds laterTime(5.0f);
            Seconds earlierTime(2.0f);
            Seconds betweenTime(3.0f);

            CHECK(laterTime - earlierTime == betweenTime);
        }

        TEST_CASE("ComparesTimesByLength")
        {
            Seconds shorterTime(1.0f);
            Seconds longerTime(2.0f);

            CHECK((shorterTime < longerTime) == true);
            CHECK((longerTime > shorterTime) == true);
            CHECK((shorterTime > longerTime) == false);
        }

        TEST_CASE("IncludesTheBoundaryInItsOrEqualComparisons")
        {
            // An elapsed time exactly equal to a PauseAction's Duration is common when a host advances its clock in fixed
            // steps, so the boundary has to count.
            Seconds time(2.0f);
            Seconds sameTime(2.0f);

            CHECK((time <= sameTime) == true);
            CHECK((time >= sameTime) == true);
        }

        TEST_CASE("OrdersEqualDurationsNeitherBeforeNorAfter")
        {
            Seconds time(2.0f);
            Seconds sameTime(2.0f);

            CHECK((time < sameTime) == false);
            CHECK((time > sameTime) == false);
        }

        TEST_CASE("EqualsAnotherTimeOfTheSameLength")
        {
            Seconds time(2.0f);
            Seconds sameTime(2.0f);
            Seconds differentTime(3.0f);

            CHECK(time.Equals(sameTime) == true);
            CHECK((time == sameTime) == true);
            CHECK((time != differentTime) == true);
            CHECK(time.Equals(differentTime) == false);
        }

        // Skipped: EqualsTheSameLengthWhenBoxed, which covers only Equals(object), and C++ has no common object type to
        // box a value into.

        TEST_CASE("SharesItsHashWithAnEqualTime")
        {
            Seconds time(2.0f);
            Seconds sameTime(2.0f);

            CHECK(time.GetHashCode() == sameTime.GetHashCode());
        }

        TEST_CASE("PrintsItsSecondsWithTheUnit")
        {
            Seconds time(2.5f);

            CHECK(time.ToString() == "2.5s");
        }

        TEST_CASE("StartsFromNoTimeAtAll")
        {
            CHECK(Seconds::Zero.GetValue() == 0.0f);
        }

        TEST_CASE("KeepsAdvancingWhereAFloatWouldStop")
        {
            // Near 145 hours of session, 2^19 seconds, a tick's delta falls below half a float unit of precision, so
            // a float-backed clock rounds the addition away and stands still. The double keeps counting.
            Seconds longSession(524288.0);
            Seconds frameTime(1.0 / 60.0);

            float floatSession = static_cast<float>(longSession.GetValue());
            float floatAdvanced = floatSession + static_cast<float>(frameTime.GetValue());

            Seconds advanced = longSession + frameTime;

            CHECK_MESSAGE(floatAdvanced == floatSession, "a float clock stands still here");
            CHECK(advanced.GetValue() > longSession.GetValue());
        }
    }
}

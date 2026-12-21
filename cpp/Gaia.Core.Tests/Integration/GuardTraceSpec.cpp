// Port only: this file has no C# twin. It is the C++ half of the matching check: it replays every scripted day
// cpp/Reference/GuardTraces wrote from the C# guard, and requires every cycle's line to come out the same. The text
// that is not a number must match exactly; each number must read back as the same value, bit for bit, since the C++
// does not write numbers with .NET's text (Tommy's decision of December 21, 2026).

#include <doctest.h>

#include <Integration/GuardTrace.h>
#include <Porting/Invariant.h>
#include <Services/Time/Seconds.h>

#include <bit>
#include <charconv>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <sstream>
#include <string>
#include <string_view>
#include <system_error>
#include <vector>

namespace Gaia::Core::Tests::Integration
{
    using Gaia::Core::Services::Time::Seconds;

    namespace
    {
        constexpr int SeedCount = 24;
        constexpr int CycleCount = 240;

        /// <summary>The rank retention factors the seeds take in turn, as cpp/Reference/GuardTraces gives them.</summary>
        constexpr float RankRetentionFactors[] = {0.0f, 0.6f, 1.0f};

        /// <summary>Splits a line at every occurrence of the separator.</summary>
        std::vector<std::string> Split(std::string_view text, char separator)
        {
            std::vector<std::string> pieces;
            std::size_t start = 0;

            while (true)
            {
                std::size_t end = text.find(separator, start);
                pieces.emplace_back(text.substr(start, end == std::string_view::npos ? std::string_view::npos : end - start));

                if (end == std::string_view::npos)
                {
                    return pieces;
                }

                start = end + 1;
            }
        }

        /// <summary>The result of replaying one seed's trace.</summary>
        struct Replay
        {
            int LinesRead = 0;
            int LinesMatched = 0;
            bool IsHeaderMatched = false;
            std::string FirstMismatch;
        };

        /// <summary>Splits an option's name:rank:weight at its last two colons, or keeps it whole without them.</summary>
        std::vector<std::string> SplitOption(const std::string& field)
        {
            std::size_t weightMark = field.rfind(':');

            if (weightMark == std::string::npos || weightMark == 0)
            {
                return {field};
            }

            std::size_t rankMark = field.rfind(':', weightMark - 1);

            if (rankMark == std::string::npos)
            {
                return {field};
            }

            return {field.substr(0, rankMark), field.substr(rankMark + 1, weightMark - rankMark - 1),
                    field.substr(weightMark + 1)};
        }

        /// <summary>Reads a whole field as a number, false when any of it is not part of one.</summary>
        template <typename TNumber>
        bool Parse(const std::string& field, TNumber& value)
        {
            const char* last = field.data() + field.size();
            std::from_chars_result result = std::from_chars(field.data(), last, value);

            return result.ec == std::errc() && result.ptr == last;
        }

        /// <summary>
        ///     True when both fields read back as the same number, bit for bit. The C# and the C++ need not write a
        ///     number with the same text, so a number is compared by its value. A number that is not finite is never
        ///     the same, so the line it sits on is reported.
        /// </summary>
        template <typename TNumber, typename TBits>
        bool SameNumber(const std::string& expected, const std::string& actual)
        {
            TNumber expectedValue{};
            TNumber actualValue{};

            return Parse(expected, expectedValue) && Parse(actual, actualValue) && std::isfinite(expectedValue) &&
                   std::bit_cast<TBits>(expectedValue) == std::bit_cast<TBits>(actualValue);
        }

        /// <summary>
        ///     True when two cycle lines agree: the text that is not a number is the same, and every number has the
        ///     same value. The cycle's length is a double; each option's rank and weight are floats.
        /// </summary>
        bool SameLine(const std::string& expected, const std::string& actual)
        {
            std::vector<std::string> expectedFields = Split(expected, '\t');
            std::vector<std::string> actualFields = Split(actual, '\t');

            if (expectedFields.size() != actualFields.size() || expectedFields.size() < 6)
            {
                return false;
            }

            int expectedCycle = 0;
            int actualCycle = 0;

            if (!Parse(expectedFields[0], expectedCycle) || !Parse(actualFields[0], actualCycle) ||
                expectedCycle != actualCycle)
            {
                return false;
            }

            if (!SameNumber<double, std::uint64_t>(expectedFields[1], actualFields[1]))
            {
                return false;
            }

            for (std::size_t index = 2; index < 5; index++)
            {
                if (expectedFields[index] != actualFields[index])
                {
                    return false;
                }
            }

            // Each option is name:rank:weight, so its last two colons mark off its numbers.
            for (std::size_t index = 5; index < expectedFields.size(); index++)
            {
                std::vector<std::string> expectedParts = SplitOption(expectedFields[index]);
                std::vector<std::string> actualParts = SplitOption(actualFields[index]);

                if (expectedParts.size() != 3 || actualParts.size() != 3 || expectedParts[0] != actualParts[0] ||
                    !SameNumber<float, std::uint32_t>(expectedParts[1], actualParts[1]) ||
                    !SameNumber<float, std::uint32_t>(expectedParts[2], actualParts[2]))
                {
                    return false;
                }
            }

            return true;
        }

        /// <summary>Replays the trace of one seed against the C++ guard, line by line.</summary>
        Replay ReplaySeed(int seed)
        {
            Replay replay;

            std::ostringstream path;
            path << GAIA_GOLDEN_DIRECTORY << "/guard_seed_" << (seed < 10 ? "0" : "") << seed << ".txt";
            std::ifstream file(path.str());

            if (!file)
            {
                replay.FirstMismatch = "cannot open " + path.str();
                return replay;
            }

            float rankRetentionFactor = RankRetentionFactors[(seed - 1) % 3];
            GuardTrace trace(seed, rankRetentionFactor);
            std::string expected;
            std::string headerStart = "# Guard trace for seed " + std::to_string(seed) + ", rank retention factor ";
            std::string headerEnd = ", written by cpp/Reference/GuardTraces.";
            bool isFirstLine = true;

            while (std::getline(file, expected))
            {
                // A checkout that turns line ends into CRLF leaves a carriage return on every line read here.
                if (!expected.empty() && expected.back() == '\r')
                {
                    expected.pop_back();
                }

                // The header names the seed and the retention factor the C# ran with, which must be the ones used here.
                if (isFirstLine)
                {
                    isFirstLine = false;

                    // The text around the factor must match, and the factor must read back as the same float.
                    std::string factorText = Porting::FormatInvariant(rankRetentionFactor);
                    std::size_t framing = headerStart.size() + headerEnd.size();
                    bool isHeaderAsExpected =
                        expected.size() > framing && expected.starts_with(headerStart) &&
                        expected.ends_with(headerEnd) &&
                        SameNumber<float, std::uint32_t>(expected.substr(headerStart.size(), expected.size() - framing),
                                                         factorText);

                    replay.IsHeaderMatched = isHeaderAsExpected;

                    if (!isHeaderAsExpected && replay.FirstMismatch.empty())
                    {
                        replay.FirstMismatch = "seed " + std::to_string(seed) + "\nexpected header " + headerStart +
                                               factorText + headerEnd + "\nfound           " + expected;
                    }
                }

                if (expected.empty() || expected[0] == '#')
                {
                    continue;
                }

                replay.LinesRead++;

                // A line holds the cycle, its length, the events, the selection, the calls and at least one option. A
                // line that does not is reported rather than read past its end.
                std::vector<std::string> fields = Split(expected, '\t');
                int cycle = 0;
                double seconds = 0.0;
                bool isWellFormed = fields.size() >= 6 && Parse(fields[0], cycle) && Parse(fields[1], seconds);

                if (!isWellFormed)
                {
                    if (replay.FirstMismatch.empty())
                    {
                        replay.FirstMismatch = "seed " + std::to_string(seed) + "\nmalformed line " + expected;
                    }

                    continue;
                }

                std::vector<std::string> events;
                if (fields[2] != "-")
                {
                    events = Split(fields[2], ',');
                }

                bool eventsKnown = true;
                for (const std::string& guardEvent : events)
                {
                    eventsKnown = trace.Apply(guardEvent) && eventsKnown;
                }

                Seconds delta(seconds);
                trace.Cycle(delta);
                std::string actual = trace.Describe(cycle, delta, events);

                if (eventsKnown && SameLine(expected, actual))
                {
                    replay.LinesMatched++;
                }
                else if (replay.FirstMismatch.empty())
                {
                    replay.FirstMismatch = "seed " + std::to_string(seed) + "\nexpected " + expected + "\nactual   " + actual;
                }
            }

            return replay;
        }
    }

    TEST_SUITE("GuardTraceSpec")
    {
        TEST_CASE("MatchesTheCSharpGuardCycleForCycleForEverySeed")
        {
            int linesMatched = 0;
            std::string firstMismatch;

            for (int seed = 1; seed <= SeedCount; seed++)
            {
                Replay replay = ReplaySeed(seed);

                CHECK_MESSAGE(replay.LinesRead == CycleCount, "seed " << seed << " has a full trace");
                CHECK_MESSAGE(replay.IsHeaderMatched,
                              "seed " << seed << " names its seed and retention factor: " << replay.FirstMismatch);
                linesMatched += replay.LinesMatched;

                if (firstMismatch.empty())
                {
                    firstMismatch = replay.FirstMismatch;
                }
            }

            CHECK_MESSAGE(linesMatched == SeedCount * CycleCount, firstMismatch);
        }
    }
}

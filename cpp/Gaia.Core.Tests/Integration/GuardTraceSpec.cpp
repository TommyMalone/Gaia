// Port only: this file has no C# twin. It is the C++ half of the matching check: it replays every scripted day
// cpp/Reference/GuardTraces wrote from the C# guard, and requires every cycle's line to come out the same.

#include <doctest.h>

#include <Integration/GuardTrace.h>
#include <Porting/Invariant.h>
#include <Services/Time/Seconds.h>

#include <charconv>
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
            std::string FirstMismatch;
        };

        /// <summary>Reads a whole field as a number, false when any of it is not part of one.</summary>
        template <typename TNumber>
        bool Parse(const std::string& field, TNumber& value)
        {
            const char* last = field.data() + field.size();
            std::from_chars_result result = std::from_chars(field.data(), last, value);

            return result.ec == std::errc() && result.ptr == last;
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
            std::string expectedHeader = "# Guard trace for seed " + std::to_string(seed) + ", rank retention factor " +
                                         Porting::FormatInvariant(rankRetentionFactor) +
                                         ", written by cpp/Reference/GuardTraces.";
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

                    if (expected != expectedHeader && replay.FirstMismatch.empty())
                    {
                        replay.FirstMismatch = "seed " + std::to_string(seed) + "\nexpected header " + expectedHeader +
                                               "\nfound           " + expected;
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

                if (eventsKnown && actual == expected)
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

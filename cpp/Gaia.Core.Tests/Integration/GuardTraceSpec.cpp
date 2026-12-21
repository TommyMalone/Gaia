// Port only: this file has no C# twin. It is the C++ half of the matching check: it replays every scripted day
// cpp/Reference/GuardTraces wrote from the C# guard, and requires every cycle's line to come out the same. The text
// that is not a number must match exactly; each number must read back as the same value, bit for bit, since the C++
// does not write numbers with .NET's text (Tommy's decision of December 21, 2026).

#include <doctest.h>

#include <Helpers/TraceComparison.h>
#include <Integration/GuardTrace.h>
#include <Porting/Invariant.h>
#include <Services/Time/Seconds.h>

#include <cstdint>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

namespace Gaia::Core::Tests::Integration
{
    using Gaia::Core::Services::Time::Seconds;
    using Helpers::Parse;
    using Helpers::SameLine;
    using Helpers::SameNumber;
    using Helpers::Split;

    namespace
    {
        constexpr int SeedCount = 24;
        constexpr int CycleCount = 240;

        /// <summary>The rank retention factors the seeds take in turn, as cpp/Reference/GuardTraces gives them.</summary>
        constexpr float RankRetentionFactors[] = {0.0f, 0.6f, 1.0f};

        /// <summary>The result of replaying one seed's trace.</summary>
        struct Replay
        {
            int LinesRead = 0;
            int LinesMatched = 0;
            bool IsHeaderMatched = false;
            std::string FirstMismatch;
        };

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

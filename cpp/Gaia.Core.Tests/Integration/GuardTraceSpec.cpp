// Port only: this file has no C# twin. It is the C++ half of the matching check: it replays every scripted day
// cpp/Reference/GuardTraces wrote from the C# guard, and requires every cycle's line to come out the same.

#include <doctest.h>

#include <Integration/GuardTrace.h>
#include <Services/Time/Seconds.h>

#include <charconv>
#include <fstream>
#include <sstream>
#include <string>
#include <string_view>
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

            GuardTrace trace(seed, RankRetentionFactors[(seed - 1) % 3]);
            std::string expected;

            while (std::getline(file, expected))
            {
                // A checkout that turns line ends into CRLF leaves a carriage return on every line read here.
                if (!expected.empty() && expected.back() == '\r')
                {
                    expected.pop_back();
                }

                if (expected.empty() || expected[0] == '#')
                {
                    continue;
                }

                replay.LinesRead++;

                std::vector<std::string> fields = Split(expected, '\t');
                int cycle = 0;
                double seconds = 0.0;
                std::from_chars(fields[0].data(), fields[0].data() + fields[0].size(), cycle);
                std::from_chars(fields[1].data(), fields[1].data() + fields[1].size(), seconds);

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

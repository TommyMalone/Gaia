// Port only: this file has no C# twin. It is the C++ half of the matching check for the brains loaded from guard.xml and
// sniper.xml: it loads each file in place with the port's own GaiaLoader, replays every scripted day
// cpp/Reference/GuardTraces wrote from the C# brain, and requires every cycle's line, and the text DecisionHistoryWriter
// writes for the whole run, to come out the same. The text that is not a number must match exactly; each number must
// read back as the same value, bit for bit, since the C++ does not write numbers with .NET's text (Tommy's decision of
// December 21, 2026).

#include <doctest.h>

#include <Helpers/IntegrationFiles.h>
#include <Helpers/TraceComparison.h>
#include <Integration/LoadedGuardTrace.h>
#include <Integration/LoadedSniperTrace.h>
#include <Integration/TraceText.h>
#include <Services/Diagnostics/DecisionHistoryWriter.h>
#include <Services/Diagnostics/MonitorSettings.h>
#include <Services/Time/Seconds.h>

#include <fstream>
#include <sstream>
#include <string>
#include <string_view>
#include <type_traits>
#include <vector>

namespace Gaia::Core::Tests::Integration
{
    using Gaia::Core::Services::Diagnostics::DecisionHistoryWriter;
    using Gaia::Core::Services::Diagnostics::MonitorSettings;
    using Gaia::Core::Services::Time::Seconds;
    using Helpers::FieldKind;
    using Helpers::IntegrationFiles;
    using Helpers::Parse;
    using Helpers::SameFields;
    using Helpers::SameHistoryLine;
    using Helpers::SameLine;
    using Helpers::Split;

    namespace
    {
        constexpr int SeedCount = 20;
        constexpr int CycleCount = 200;

        /// <summary>Where a loaded trace's options start: after the cycle, seconds, events, selected, calls and observed.</summary>
        constexpr std::size_t FirstOptionField = 6;

        /// <summary>What the C# tool did differently for each brain, as cpp/Reference/GuardTraces/Program.cs has it.</summary>
        struct BrainRun
        {
            std::string_view BrainFile;
            std::string_view Folder;
            std::string_view FilePrefix;
            int ScriptSeedOffset;
        };

        constexpr BrainRun GuardRun = {"guard.xml", "LoadedGuard", "loaded_guard_seed_", 2000};
        constexpr BrainRun SniperRun = {"sniper.xml", "LoadedSniper", "loaded_sniper_seed_", 3000};

        /// <summary>The result of replaying one seed's trace and comparing its history.</summary>
        struct Replay
        {
            bool IsLoaded = false;
            int LinesRead = 0;
            int LinesMatched = 0;
            int HeaderLinesRead = 0;
            int HeaderLinesMatched = 0;
            bool IsSeedMatched = false;
            int HistoryLinesRead = 0;
            int HistoryLinesWritten = 0;
            int HistoryLinesMatched = 0;
            std::string FirstMismatch;
            std::string FirstHistoryMismatch;
        };

        /// <summary>The path of one seed's golden file, the trace or, with the suffix _history, its history.</summary>
        std::string GoldenPath(const BrainRun& run, int seed, std::string_view suffix)
        {
            std::ostringstream path;
            path << GAIA_GOLDEN_DIRECTORY << "/" << run.Folder << "/" << run.FilePrefix << (seed < 10 ? "0" : "") << seed
                 << suffix << ".txt";
            return path.str();
        }

        /// <summary>Every line of the text, without its line end, as std::getline reads a file.</summary>
        std::vector<std::string> Lines(std::istream& text)
        {
            std::vector<std::string> lines;
            std::string line;

            while (std::getline(text, line))
            {
                // A checkout that turns line ends into CRLF leaves a carriage return on every line read here.
                if (!line.empty() && line.back() == '\r')
                {
                    line.pop_back();
                }

                lines.push_back(line);
            }

            return lines;
        }

        /// <summary>
        ///     True when two header lines agree: each number by value, as an int or a float as the line's key says, and the
        ///     rest as text.
        /// </summary>
        bool SameHeaderLine(const std::string& expected, const std::string& actual)
        {
            std::vector<std::string> fields = Split(expected, '\t');
            std::vector<FieldKind> kinds(fields.size(), FieldKind::Text);
            const std::string& key = fields[0];

            // The seed, the script's seed, the cycle count and the monitor's four settings are ints.
            if (key == "# seed" || key == "# script seed" || key == "# cycles" || key == "# monitor")
            {
                for (std::size_t index = 1; index < fields.size(); index++)
                {
                    kinds[index] = FieldKind::Integer;
                }
            }

            // An actor or a spot is a name and a position; a region a name, a shape and its floats.
            std::size_t firstFloat = key == "# actor" || key == "# spot" ? 2 : key == "# region" ? 3 : fields.size();
            for (std::size_t index = firstFloat; index < fields.size(); index++)
            {
                kinds[index] = FieldKind::Float;
            }

            return SameFields(expected, actual, kinds);
        }

        /// <summary>The header the C++ replay ran with, written as the C# tool writes its own.</summary>
        template <typename TTrace>
        std::string WriteHeader(const BrainRun& run, int seed, const TTrace& trace, const MonitorSettings& settings)
        {
            std::string text;
            TraceText::AppendHeader(text, run.BrainFile, seed, seed + run.ScriptSeedOffset, CycleCount,
                                    TTrace::CharacterName, trace.GetActorPosition(), settings);

            if constexpr (std::is_same_v<TTrace, LoadedSniperTrace>)
            {
                LoadedSniperTrace::AppendSpots(text);
            }

            TraceText::AppendLegend(text);
            return text;
        }

        /// <summary>
        ///     Loads the brain, replays the trace of one seed against it line by line, then compares the text its
        ///     monitor's history gives with the golden history, line by line.
        /// </summary>
        template <typename TTrace>
        Replay ReplaySeed(const BrainRun& run, const std::string& configurationText, int seed)
        {
            Replay replay;
            std::string tracePath = GoldenPath(run, seed, "");
            std::ifstream traceFile(tracePath);

            if (!traceFile)
            {
                replay.FirstMismatch = "cannot open " + tracePath;
                return replay;
            }

            std::vector<std::string> expectedLines = Lines(traceFile);

            // The settings the C# tool watched each brain under, the defaults.
            MonitorSettings settings;
            TTrace trace(configurationText, seed, settings);
            replay.IsLoaded = trace.IsLoaded();

            if (!replay.IsLoaded)
            {
                replay.FirstMismatch = std::string(run.BrainFile) + " did not load cleanly for seed " + std::to_string(seed);
                for (const std::string& entry : trace.GetLogEntries())
                {
                    replay.FirstMismatch += "\n" + entry;
                }

                return replay;
            }

            std::istringstream headerText(WriteHeader(run, seed, trace, settings));
            std::vector<std::string> headerLines = Lines(headerText);

            for (const std::string& expected : expectedLines)
            {
                // The header: every line starting with #, which must be the world and the seed the replay runs with.
                if (expected.empty() || expected[0] == '#')
                {
                    std::size_t index = static_cast<std::size_t>(replay.HeaderLinesRead);
                    replay.HeaderLinesRead++;
                    std::string actual = index < headerLines.size() ? headerLines[index] : std::string();

                    if (expected.starts_with("# seed\t"))
                    {
                        int headerSeed = 0;
                        replay.IsSeedMatched = Parse(expected.substr(7), headerSeed) && headerSeed == seed;
                    }

                    if (!expected.empty() && SameHeaderLine(expected, actual))
                    {
                        replay.HeaderLinesMatched++;
                    }
                    else if (replay.FirstMismatch.empty())
                    {
                        replay.FirstMismatch = "seed " + std::to_string(seed) + "\nexpected header " + expected +
                                               "\nactual header   " + actual;
                    }

                    continue;
                }

                replay.LinesRead++;

                // A line holds the cycle, its length, the events, the selection, the calls, what was observed and at
                // least one option. A line that does not is reported rather than read past its end.
                std::vector<std::string> fields = Split(expected, '\t');
                int cycle = 0;
                double seconds = 0.0;
                bool isWellFormed =
                    fields.size() > FirstOptionField && Parse(fields[0], cycle) && Parse(fields[1], seconds);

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

                // Every event of the line is applied, in the order listed, before the cycle runs, as the C# tool did.
                bool eventsKnown = true;
                for (const std::string& brainEvent : events)
                {
                    eventsKnown = trace.Apply(brainEvent) && eventsKnown;
                }

                Seconds delta(seconds);
                trace.Cycle(delta);
                std::string actual = trace.Describe(cycle, delta, events);

                if (eventsKnown && SameLine(expected, actual, FirstOptionField))
                {
                    replay.LinesMatched++;
                }
                else if (replay.FirstMismatch.empty())
                {
                    replay.FirstMismatch = "seed " + std::to_string(seed) + "\nexpected " + expected + "\nactual   " + actual;
                }
            }

            if (replay.HeaderLinesRead != static_cast<int>(headerLines.size()) && replay.FirstMismatch.empty())
            {
                replay.FirstMismatch = "seed " + std::to_string(seed) + ": the golden header has " +
                                       std::to_string(replay.HeaderLinesRead) + " lines, the replay's " +
                                       std::to_string(headerLines.size());
            }

            // The history the monitor recorded over the whole run, as DecisionHistoryWriter writes it.
            std::string historyPath = GoldenPath(run, seed, "_history");
            std::ifstream historyFile(historyPath);

            if (!historyFile)
            {
                replay.FirstHistoryMismatch = "cannot open " + historyPath;
                return replay;
            }

            std::vector<std::string> expectedHistory = Lines(historyFile);
            std::ostringstream writer;
            DecisionHistoryWriter().Write(trace.GetMonitor(), writer);
            std::istringstream historyText(writer.str());
            std::vector<std::string> actualHistory = Lines(historyText);

            replay.HistoryLinesRead = static_cast<int>(expectedHistory.size());
            replay.HistoryLinesWritten = static_cast<int>(actualHistory.size());

            for (std::size_t index = 0; index < expectedHistory.size() && index < actualHistory.size(); index++)
            {
                if (SameHistoryLine(expectedHistory[index], actualHistory[index]))
                {
                    replay.HistoryLinesMatched++;
                }
                else if (replay.FirstHistoryMismatch.empty())
                {
                    replay.FirstHistoryMismatch = "seed " + std::to_string(seed) + " history line " +
                                                  std::to_string(index + 1) + "\nexpected " + expectedHistory[index] +
                                                  "\nactual   " + actualHistory[index];
                }
            }

            if (replay.HistoryLinesRead != replay.HistoryLinesWritten && replay.FirstHistoryMismatch.empty())
            {
                replay.FirstHistoryMismatch = "seed " + std::to_string(seed) + ": the golden history has " +
                                              std::to_string(replay.HistoryLinesRead) + " lines, the C++ wrote " +
                                              std::to_string(replay.HistoryLinesWritten);
            }

            return replay;
        }

        /// <summary>Replays every seed of the brain and checks its traces.</summary>
        template <typename TTrace>
        void CheckTraces(const BrainRun& run)
        {
            std::string configurationText = IntegrationFiles::ReadAllText(IntegrationFiles::PathOf(run.BrainFile));
            int linesMatched = 0;
            std::string firstMismatch;

            for (int seed = 1; seed <= SeedCount; seed++)
            {
                Replay replay = ReplaySeed<TTrace>(run, configurationText, seed);

                CHECK_MESSAGE(replay.IsLoaded, replay.FirstMismatch);
                CHECK_MESSAGE(replay.LinesRead == CycleCount, "seed " << seed << " has a full trace");
                CHECK_MESSAGE(replay.IsSeedMatched, "seed " << seed << " names its seed in the header");
                CHECK_MESSAGE((replay.HeaderLinesRead > 0 && replay.HeaderLinesMatched == replay.HeaderLinesRead),
                              "seed " << seed << " names the world the replay runs: " << replay.FirstMismatch);
                linesMatched += replay.LinesMatched;

                if (firstMismatch.empty())
                {
                    firstMismatch = replay.FirstMismatch;
                }
            }

            CHECK_MESSAGE(linesMatched == SeedCount * CycleCount, firstMismatch);
        }

        /// <summary>Replays every seed of the brain and checks the history its monitor recorded.</summary>
        template <typename TTrace>
        void CheckHistories(const BrainRun& run)
        {
            std::string configurationText = IntegrationFiles::ReadAllText(IntegrationFiles::PathOf(run.BrainFile));
            std::string firstMismatch;

            for (int seed = 1; seed <= SeedCount; seed++)
            {
                Replay replay = ReplaySeed<TTrace>(run, configurationText, seed);

                CHECK_MESSAGE(replay.IsLoaded, replay.FirstMismatch);
                CHECK_MESSAGE(replay.HistoryLinesRead > 0, "seed " << seed << " has a history: " << replay.FirstHistoryMismatch);
                CHECK_MESSAGE(replay.HistoryLinesWritten == replay.HistoryLinesRead,
                              "seed " << seed << " writes as many history lines: " << replay.FirstHistoryMismatch);
                CHECK_MESSAGE(replay.HistoryLinesMatched == replay.HistoryLinesRead, replay.FirstHistoryMismatch);
            }
        }
    }

    TEST_SUITE("LoadedTraceSpec")
    {
        TEST_CASE("MatchesTheCSharpLoadedGuardCycleForCycleForEverySeed")
        {
            CheckTraces<LoadedGuardTrace>(GuardRun);
        }

        TEST_CASE("WritesTheCSharpLoadedGuardsDecisionHistoryForEverySeed")
        {
            CheckHistories<LoadedGuardTrace>(GuardRun);
        }

        TEST_CASE("MatchesTheCSharpLoadedSniperCycleForCycleForEverySeed")
        {
            CheckTraces<LoadedSniperTrace>(SniperRun);
        }

        TEST_CASE("WritesTheCSharpLoadedSnipersDecisionHistoryForEverySeed")
        {
            CheckHistories<LoadedSniperTrace>(SniperRun);
        }
    }
}

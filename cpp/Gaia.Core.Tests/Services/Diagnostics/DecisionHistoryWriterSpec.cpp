#include <doctest.h>

#include <Actions/ActionBase.h>
#include <Actions/SubreasonerAction.h>
#include <Brains/Brain.h>
#include <Considerations/ConsiderationBase.h>
#include <Helpers/OwnedList.h>
#include <Helpers/RecordAction.h>
#include <Helpers/SpecSupport.h>
#include <Helpers/StubConsideration.h>
#include <Helpers/StubOption.h>
#include <Reasoners/RuleBasedReasoner.h>
#include <Services/Diagnostics/BrainMonitor.h>
#include <Services/Diagnostics/DecisionHistory.h>
#include <Services/Diagnostics/DecisionHistoryWriter.h>
#include <Services/Diagnostics/DecisionRecord.h>
#include <Services/Diagnostics/MonitorSettings.h>
#include <Services/Diagnostics/ReasonerMonitor.h>
#include <Strings/AiString.h>
#include <WeightFunctions/WeightValues.h>

#include <algorithm>
#include <charconv>
#include <initializer_list>
#include <memory>
#include <sstream>
#include <string>
#include <system_error>
#include <vector>

namespace Gaia::Core::Tests::Services::Diagnostics
{
    using namespace Gaia::Core::Services::Diagnostics;
    using Gaia::Core::Actions::ActionBase;
    using Gaia::Core::Actions::SubreasonerAction;
    using Gaia::Core::Brains::Brain;
    using Gaia::Core::Considerations::ConsiderationBase;
    using Gaia::Core::Reasoners::RuleBasedReasoner;
    using Gaia::Core::Strings::AiString;
    using Gaia::Core::WeightFunctions::WeightValues;
    using Helpers::MakeOwnedList;
    using Helpers::RecordAction;
    using Helpers::StubConsideration;
    using Helpers::StubOption;
    using StringList = std::vector<std::string>;

    /// <summary>Covers <see cref="DecisionHistoryWriter" />, the lines it writes and the order it writes them in.</summary>
    /// <remarks>
    ///     Histories are driven through the internal recording surface the monitor uses, so a test says what is in one
    ///     without running a brain. The brain test is the exception and runs one, since the order its reasoners come out in is
    ///     the walk's rather than this writer's.
    /// </remarks>
    class DecisionHistoryWriterSpec
    {
    public:
        DecisionHistoryWriterSpec()
        {
            BuildWriter();
        }

        void BuildWriter()
        {
            _writer = std::make_unique<DecisionHistoryWriter>();
        }

    protected:
        std::unique_ptr<DecisionHistoryWriter> _writer;

        /// <summary>What was written, as lines, without the empty one the final line feed leaves behind.</summary>
        static StringList Lines(const std::ostringstream& text)
        {
            std::string written = text.str();

            while (!written.empty() && written.back() == '\n')
            {
                written.pop_back();
            }

            StringList lines;
            std::size_t start = 0;

            while (true)
            {
                std::size_t end = written.find('\n', start);
                lines.push_back(written.substr(start, end == std::string::npos ? std::string::npos : end - start));

                if (end == std::string::npos)
                {
                    return lines;
                }

                start = end + 1;
            }
        }

        /// <summary>Records one cycle through the surface the monitor uses, so a test states what a history holds.</summary>
        static void RecordCycle(DecisionHistory& history, long long cycleIndex, float roll, AiString selectedName,
                                std::initializer_list<DecisionRecord> records)
        {
            history.BeginCycle(cycleIndex);

            for (const DecisionRecord& record : records)
            {
                history.Record(record);
            }

            history.EndCycle(roll, selectedName);
        }

        // Port only: string.Split('\t'), the fields of one line.
        static StringList Split(const std::string& line, char separator)
        {
            StringList fields;
            std::size_t start = 0;

            while (true)
            {
                std::size_t end = line.find(separator, start);
                fields.push_back(line.substr(start, end == std::string::npos ? std::string::npos : end - start));

                if (end == std::string::npos)
                {
                    return fields;
                }

                start = end + 1;
            }
        }
    };

    TEST_SUITE("DecisionHistoryWriterSpec")
    {
        TEST_CASE_FIXTURE(DecisionHistoryWriterSpec, "WritesEachCycleOldestFirstWithTheOptionsItRecorded")
        {
            DecisionHistory history(4, 2);
            RecordCycle(history, 7, 0.25f, "Patrol",
                        {DecisionRecord("Patrol", 1.0f, 3.0f, true), DecisionRecord("Idle", 0.0f, 1.0f, false)});
            RecordCycle(history, 8, 0.5f, "Idle", {DecisionRecord("Idle", 0.0f, 1.0f, true)});
            std::ostringstream text;

            _writer->Write(history, text);

            CHECK(Lines(text) == StringList{
                                     "# gaia decision history 1",
                                     "# brain\tchannel\tcycles",
                                     "# reasoner\tpath\tcycles\tcycleCapacity\toptionCapacity",
                                     "# cycle\tindex\troll\tselected\trecords",
                                     "# record\toption\trank\tweight\tpassedScreening",
                                     "reasoner\t\t2\t4\t2",
                                     "cycle\t7\t0.25\tPatrol\t2",
                                     "record\tPatrol\t1\t3\ttrue",
                                     "record\tIdle\t0\t1\tfalse",
                                     "cycle\t8\t0.5\tIdle\t1",
                                     "record\tIdle\t0\t1\ttrue",
                                 });
        }

        TEST_CASE_FIXTURE(DecisionHistoryWriterSpec, "WritesNoneForTheRankOfAnOptionWithNoRank")
        {
            DecisionHistory history(4, 1);
            RecordCycle(history, 7, 0.25f, "Idle", {DecisionRecord("Idle", WeightValues::NoRank, 1.0f, false)});
            std::ostringstream text;

            _writer->Write(history, text);

            CHECK_MESSAGE((Lines(text).size() > 7 && Lines(text)[7] == "record\tIdle\tnone\t1\tfalse"),
                          "an option no consideration ranked has no rank to write");
        }

        TEST_CASE_FIXTURE(DecisionHistoryWriterSpec, "WritesALegendAndAReasonerLineForAHistoryThatHasRecordedNothing")
        {
            std::ostringstream text;

            _writer->Write(DecisionHistory(4, 2), text);

            CHECK(Lines(text).size() == 6);
            CHECK_MESSAGE((Lines(text).size() > 5 && Lines(text)[5] == "reasoner\t\t0\t4\t2"),
                          "the capacities are known before a cycle is");
        }

        TEST_CASE_FIXTURE(DecisionHistoryWriterSpec, "WritesEveryReasonerOfABrainUnderALineNamingTheBrain")
        {
            // Port: the log the RecordAction appends to, which the C# makes inline and never reads.
            StringList aimLog;

            auto nested = std::make_unique<RuleBasedReasoner>();
            auto aim = std::make_unique<StubOption>(
                MakeOwnedList<ConsiderationBase>(std::make_unique<StubConsideration>(WeightValues::Neutral)),
                MakeOwnedList<ActionBase>(std::make_unique<RecordAction>("Aim", aimLog, false)));
            aim->SetName("Aim");
            nested->AddOption(std::move(aim));

            auto root = std::make_unique<RuleBasedReasoner>();
            auto snipe = std::make_unique<StubOption>(
                MakeOwnedList<ConsiderationBase>(std::make_unique<StubConsideration>(WeightValues::Neutral)),
                MakeOwnedList<ActionBase>(std::make_unique<SubreasonerAction>(std::move(nested))));
            snipe->SetName("Snipe");
            root->AddOption(std::move(snipe));

            BrainMonitor monitor{MonitorSettings()};
            Brain brain(std::move(root));
            brain.SetLogChannel("Guard");
            brain.SetMonitor(&monitor);
            brain.Enable();
            brain.Update();
            std::ostringstream text;

            _writer->Write(monitor, text);

            StringList lines = Lines(text);

            CHECK((lines.size() > 5 && lines[5] == "brain\tGuard\t1"));
            CHECK_MESSAGE((lines.size() > 6 && lines[6] == "reasoner\t\t1\t256\t8"),
                          "the root reasoner sits under no option");
            CHECK(std::any_of(lines.begin(), lines.end(),
                              [](const std::string& line) { return line == "reasoner\tSnipe\t1\t256\t8"; }));
        }

        TEST_CASE_FIXTURE(DecisionHistoryWriterSpec, "WritesOneReasonersHistoryUnderItsPath")
        {
            // The path is the one a brain monitor gives a reasoner nested under the Snipe option, set here by hand.
            ReasonerMonitor monitor{MonitorSettings(4, 2)};
            monitor.SetPath("Snipe");
            std::ostringstream text;

            _writer->Write(monitor, text);

            CHECK(Lines(text) == StringList{
                                     "# gaia decision history 1",
                                     "# brain\tchannel\tcycles",
                                     "# reasoner\tpath\tcycles\tcycleCapacity\toptionCapacity",
                                     "# cycle\tindex\troll\tselected\trecords",
                                     "# record\toption\trank\tweight\tpassedScreening",
                                     "reasoner\tSnipe\t0\t4\t2",
                                 });
        }

        TEST_CASE_FIXTURE(DecisionHistoryWriterSpec, "WritesAFloatThatReadsBackAsTheSameFloat")
        {
            const float roll = 1.0f / 3.0f;

            DecisionHistory history(1, 1);
            RecordCycle(history, 0, roll, "Patrol", {DecisionRecord("Patrol", roll, roll, true)});
            std::ostringstream text;

            _writer->Write(history, text);
            REQUIRE(Lines(text).size() > 6);
            StringList fields = Split(Lines(text)[6], '\t');
            REQUIRE(fields.size() > 2);

            // Port: float.Parse with the invariant culture is std::from_chars, which reads the same text the same way. A
            // field that is not wholly a number fails the check, as float.Parse throws on it.
            float parsed = 0.0f;
            std::from_chars_result result =
                std::from_chars(fields[2].data(), fields[2].data() + fields[2].size(), parsed);

            CHECK_MESSAGE(
                (result.ec == std::errc() && result.ptr == fields[2].data() + fields[2].size() && parsed == roll),
                "a dump is compared against another run, so the value has to survive the round trip");
        }
    }
}

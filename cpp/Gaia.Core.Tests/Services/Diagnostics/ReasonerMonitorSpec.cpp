#include <doctest.h>

#include <Actions/ActionBase.h>
#include <Considerations/ConsiderationBase.h>
#include <Helpers/OwnedList.h>
#include <Helpers/RecordAction.h>
#include <Helpers/RecordingLogSink.h>
#include <Helpers/SpecSupport.h>
#include <Helpers/StubConsideration.h>
#include <Helpers/StubOption.h>
#include <Reasoners/RuleBasedReasoner.h>
#include <Reasoners/SequenceReasoner.h>
#include <Services/Diagnostics/DecisionHistory.h>
#include <Services/Diagnostics/MonitorSettings.h>
#include <Services/Diagnostics/ReasonerMonitor.h>
#include <WeightFunctions/WeightValues.h>

#include <algorithm>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace Gaia::Core::Tests::Services::Diagnostics
{
    using namespace Gaia::Core::Services::Diagnostics;
    using Gaia::Core::Actions::ActionBase;
    using Gaia::Core::Considerations::ConsiderationBase;
    using Gaia::Core::Reasoners::RuleBasedReasoner;
    using Gaia::Core::Reasoners::SequenceReasoner;
    using Gaia::Core::WeightFunctions::WeightValues;
    using Helpers::MakeOwnedList;
    using Helpers::RecordAction;
    using Helpers::RecordingLogSink;
    using Helpers::StubConsideration;
    using Helpers::StubOption;
    using StringList = std::vector<std::string>;

    /// <summary>
    ///     Covers <see cref="ReasonerMonitor" /> attached by hand to a bare reasoner, the cycles it counts and the two
    ///     shapes it warns about. What a recorded cycle holds is covered where the roll is made, in
    ///     <see cref="Reasoners.DualUtilityReasonerSpec" />, and the brain's cycle in <see cref="BrainMonitorSpec" />.
    /// </summary>
    class ReasonerMonitorSpec
    {
    public:
        ReasonerMonitorSpec()
        {
            BuildReasoner();
        }

        void BuildReasoner()
        {
            _executed = std::make_unique<StringList>();
            _monitor = std::make_unique<ReasonerMonitor>(MonitorSettings());

            auto walkAction = std::make_unique<RecordAction>("Walk", *_executed, false);
            auto walk = std::make_unique<StubOption>(
                MakeOwnedList<ConsiderationBase>(std::make_unique<StubConsideration>(WeightValues::Neutral)),
                MakeOwnedList<ActionBase>(std::move(walkAction)));
            walk->SetName("Walk");

            _reasoner = std::make_unique<RuleBasedReasoner>();
            _reasoner->SetMonitor(_monitor.get());
            _reasoner->AddOption(std::move(walk));
            _reasoner->Enable();
        }

    protected:
        std::unique_ptr<StringList> _executed;
        std::unique_ptr<ReasonerMonitor> _monitor;
        std::unique_ptr<RuleBasedReasoner> _reasoner;

        // Port only: Has.One.Contains, Has.None.Contains and Has.None.StartsWith, the count of entries holding the text.
        static long CountContaining(const RecordingLogSink& logSink, std::string_view text)
        {
            return static_cast<long>(std::count_if(logSink.GetEntries().begin(), logSink.GetEntries().end(),
                                                   [text](const std::string& entry)
                                                   { return entry.find(text) != std::string::npos; }));
        }

        static long CountStartingWith(const RecordingLogSink& logSink, std::string_view text)
        {
            return static_cast<long>(std::count_if(logSink.GetEntries().begin(), logSink.GetEntries().end(),
                                                   [text](const std::string& entry) { return entry.starts_with(text); }));
        }
    };

    TEST_SUITE("ReasonerMonitorSpec")
    {
        TEST_CASE_FIXTURE(ReasonerMonitorSpec, "CountsTheCyclesItHasSeenWhenNoBrainMonitorMadeIt")
        {
            _reasoner->Update();
            _reasoner->Update();
            _reasoner->Update();

            CHECK(_monitor->GetBrainMonitor() == nullptr);
            CHECK(_monitor->GetPath().empty());
            CHECK(_monitor->GetHistory().GetCycleCount() == 3);
            CHECK_MESSAGE(_monitor->GetHistory().GetCycleFromNewest(0).GetCycleIndex() == 3,
                          "the newest cycle is the third seen");
            CHECK_MESSAGE(_monitor->GetHistory().GetCycleFromNewest(2).GetCycleIndex() == 1, "the oldest is the first");
        }

        TEST_CASE_FIXTURE(ReasonerMonitorSpec, "RecordsNothingWhileItsReasonerIsDisabled")
        {
            _reasoner->Disable();

            _reasoner->Update();

            CHECK_MESSAGE(_monitor->GetHistory().GetCycleCount() == 0, "a disabled reasoner runs no cycle to record");
        }

        TEST_CASE_FIXTURE(ReasonerMonitorSpec, "WarnsWhenItsSelectionHasBeenDoneForAWholeWindow")
        {
            // The option's one action is done at Select and nothing vetoes the option afterward, which is the shape
            // MonitorSettings.DoneWarningWindow describes, a finished veto missing.
            RecordingLogSink logSink;
            ReasonerMonitor monitor{MonitorSettings()};
            RuleBasedReasoner reasoner;
            reasoner.SetLogSink(logSink);
            reasoner.SetMonitor(&monitor);

            auto holdingOption = std::make_unique<StubOption>(
                MakeOwnedList<ConsiderationBase>(std::make_unique<StubConsideration>(WeightValues::Neutral)),
                MakeOwnedList<ActionBase>(std::make_unique<RecordAction>(*_executed)));
            holdingOption->SetName("Hold");

            reasoner.AddOption(std::move(holdingOption));
            reasoner.Enable();

            for (int cycle = 0; cycle < 60; cycle++)
            {
                reasoner.Update();
            }

            CHECK_MESSAGE(CountContaining(logSink, "the Hold option has been done for 60 cycles") == 1,
                          "the warning fires once when the count reaches the window");
        }

        TEST_CASE_FIXTURE(ReasonerMonitorSpec, "StartsTheDoneCountOverForEachOptionSelected")
        {
            // Both options are done at Select. Hold is selected for two cycles, then vetoed, so Wait is selected straight
            // after it, done from its first cycle. Four done cycles in a row pass the window of 3, but Wait has been done
            // for only two of them, so nothing is warned of until its third.
            RecordingLogSink logSink;
            // Port: C++ has no named arguments, so the two capacities before the window are written at their defaults.
            ReasonerMonitor monitor{MonitorSettings(256, 8, 3)};
            RuleBasedReasoner reasoner;
            reasoner.SetLogSink(logSink);
            reasoner.SetMonitor(&monitor);

            auto ownedHoldingGate = std::make_unique<StubConsideration>(WeightValues::Neutral);
            StubConsideration& holdingGate = *ownedHoldingGate;
            auto holdingOption =
                std::make_unique<StubOption>(MakeOwnedList<ConsiderationBase>(std::move(ownedHoldingGate)),
                                             MakeOwnedList<ActionBase>(std::make_unique<RecordAction>(*_executed)));
            holdingOption->SetName("Hold");
            auto waitingOption = std::make_unique<StubOption>(
                MakeOwnedList<ConsiderationBase>(std::make_unique<StubConsideration>(WeightValues::Neutral)),
                MakeOwnedList<ActionBase>(std::make_unique<RecordAction>(*_executed)));
            waitingOption->SetName("Wait");

            reasoner.AddOption(std::move(holdingOption));
            reasoner.AddOption(std::move(waitingOption));
            reasoner.Enable();

            reasoner.Update();
            reasoner.Update();
            holdingGate.Veto();
            reasoner.Update();
            reasoner.Update();

            CHECK_MESSAGE(CountContaining(logSink, "has been done for") == 0, "Wait has been done for two cycles");

            reasoner.Update();

            CHECK(CountContaining(logSink, "the Wait option has been done for 3 cycles") == 1);
        }

        TEST_CASE_FIXTURE(ReasonerMonitorSpec, "WarnsWhenNothingHasBeenSelectableForAWholeWindow")
        {
            // Every option vetoed is the standing-still shape, a character doing nothing with nothing reported.
            RecordingLogSink logSink;
            ReasonerMonitor monitor{MonitorSettings()};
            RuleBasedReasoner reasoner;
            reasoner.SetLogSink(logSink);
            reasoner.SetMonitor(&monitor);

            auto blockedOption = std::make_unique<StubOption>(
                MakeOwnedList<ConsiderationBase>(std::make_unique<StubConsideration>(WeightValues::Vetoed)),
                MakeOwnedList<ActionBase>());
            blockedOption->SetName("Blocked");

            reasoner.AddOption(std::move(blockedOption));
            reasoner.Enable();

            for (int cycle = 0; cycle < 60; cycle++)
            {
                reasoner.Update();
            }

            CHECK_MESSAGE(CountContaining(logSink, "nothing has been selectable for 60 cycles") == 1,
                          "the warning fires once when the count reaches the window");
        }

        TEST_CASE_FIXTURE(ReasonerMonitorSpec, "StaysQuietWhileItsSelectionIsRunning")
        {
            auto test = [this](int window)
            {
                BuildReasoner();
                CAPTURE(window);

                // The option's one action never finishes, so the reasoner has a selection that is not done on every cycle, the
                // shape neither warning is for. A window of 1 is reached on the first cycle, so a count wrongly kept there
                // warns at once, and a window of 60 catches a count wrongly kept across cycles.
                RecordingLogSink logSink;
                // Port: C++ has no named arguments, so the two capacities before the windows are written at their defaults.
                ReasonerMonitor monitor{MonitorSettings(256, 8, window, window)};
                RuleBasedReasoner reasoner;
                reasoner.SetLogSink(logSink);
                reasoner.SetMonitor(&monitor);

                auto ownedRunningOption = std::make_unique<StubOption>(
                    MakeOwnedList<ConsiderationBase>(std::make_unique<StubConsideration>(WeightValues::Neutral)),
                    MakeOwnedList<ActionBase>(std::make_unique<RecordAction>("Run", *_executed, false)));
                ownedRunningOption->SetName("Run");
                StubOption& runningOption = *ownedRunningOption;

                reasoner.AddOption(std::move(ownedRunningOption));
                reasoner.Enable();

                for (int cycle = 0; cycle < window; cycle++)
                {
                    reasoner.Update();
                }

                CHECK(reasoner.GetSelectedOption() == &runningOption);
                CHECK(CountStartingWith(logSink, "Warning") == 0);
            };

            test(1);
            test(60);
        }

        TEST_CASE_FIXTURE(ReasonerMonitorSpec, "StaysQuietAboutSelectingNothingOnceASequenceHasRunOffItsEnd")
        {
            // A sequence past its last option selects nothing until its parent ends it. The nothing-selected warning
            // is for a reasoner with work left, so the IsDone guard keeps it quiet here.
            RecordingLogSink logSink;
            // Port: C++ has no named arguments, so the arguments before the window are written at their defaults.
            ReasonerMonitor monitor{MonitorSettings(256, 8, 60, 2)};
            SequenceReasoner sequence;
            sequence.SetLogSink(logSink);
            sequence.SetMonitor(&monitor);

            auto step = std::make_unique<StubOption>(
                MakeOwnedList<ConsiderationBase>(std::make_unique<StubConsideration>(WeightValues::Neutral)),
                MakeOwnedList<ActionBase>(std::make_unique<RecordAction>(*_executed)));
            step->SetName("Step");
            sequence.AddOption(std::move(step));
            sequence.Enable();

            for (int cycle = 0; cycle < 5; cycle++)
            {
                sequence.Update();
            }

            CHECK_MESSAGE(sequence.IsDone() == true, "the sequence ran off its end");
            CHECK_MESSAGE(CountContaining(logSink, "nothing has been selectable") == 0,
                          "a sequence that ran out of work is finished, not standing still");
        }

        TEST_CASE_FIXTURE(ReasonerMonitorSpec, "StaysQuietWhenItsOptionsExactlyFillTheRecord")
        {
            // A record of two options holds both of a reasoner's two options, so none goes unrecorded.
            RecordingLogSink logSink;
            // Port: C++ has no named arguments, so the capacity before the option capacity is written at its default.
            ReasonerMonitor monitor{MonitorSettings(256, 2)};
            RuleBasedReasoner reasoner;
            reasoner.SetLogSink(logSink);
            reasoner.SetMonitor(&monitor);

            auto walk = std::make_unique<StubOption>(
                MakeOwnedList<ConsiderationBase>(std::make_unique<StubConsideration>(WeightValues::Neutral)),
                MakeOwnedList<ActionBase>(std::make_unique<RecordAction>(*_executed)));
            walk->SetName("Walk");
            reasoner.AddOption(std::move(walk));
            auto wait = std::make_unique<StubOption>(
                MakeOwnedList<ConsiderationBase>(std::make_unique<StubConsideration>(WeightValues::Neutral)),
                MakeOwnedList<ActionBase>(std::make_unique<RecordAction>(*_executed)));
            wait->SetName("Wait");
            reasoner.AddOption(std::move(wait));
            reasoner.Enable();

            reasoner.Update();

            CHECK(CountContaining(logSink, "go unrecorded") == 0);
        }

        TEST_CASE_FIXTURE(ReasonerMonitorSpec, "NamesTheNestedReasonerAWarningCameFrom")
        {
            // A brain monitor gives a nested reasoner's monitor the path of options above it, and a root reasoner's an
            // empty one. Each reasoner here has every option vetoed and a window of 1, so each warns on its first cycle.
            RecordingLogSink logSink;
            // Port: C++ has no named arguments, so the arguments before the window are written at their defaults.
            ReasonerMonitor rootMonitor{MonitorSettings(256, 8, 60, 1)};
            RuleBasedReasoner rootReasoner;
            rootReasoner.SetLogSink(logSink);
            rootReasoner.SetLogChannel("Sniper");
            rootReasoner.SetMonitor(&rootMonitor);
            ReasonerMonitor nestedMonitor{MonitorSettings(256, 8, 60, 1)};
            nestedMonitor.SetPath("Snipe/Fire");
            RuleBasedReasoner nestedReasoner;
            nestedReasoner.SetLogSink(logSink);
            nestedReasoner.SetLogChannel("Sniper");
            nestedReasoner.SetMonitor(&nestedMonitor);

            auto rootBlocked = std::make_unique<StubOption>(
                MakeOwnedList<ConsiderationBase>(std::make_unique<StubConsideration>(WeightValues::Vetoed)),
                MakeOwnedList<ActionBase>());
            rootBlocked->SetName("Blocked");
            rootReasoner.AddOption(std::move(rootBlocked));
            auto nestedBlocked = std::make_unique<StubOption>(
                MakeOwnedList<ConsiderationBase>(std::make_unique<StubConsideration>(WeightValues::Vetoed)),
                MakeOwnedList<ActionBase>());
            nestedBlocked->SetName("Blocked");
            nestedReasoner.AddOption(std::move(nestedBlocked));
            rootReasoner.Enable();
            nestedReasoner.Enable();

            rootReasoner.Update();
            nestedReasoner.Update();

            CHECK(logSink.GetEntries() ==
                  StringList{
                      "Warning Sniper nothing has been selectable for 1 cycles, every option is vetoed or scores nothing",
                      "Warning Sniper Snipe/Fire, nothing has been selectable for 1 cycles, every option is vetoed or scores nothing",
                  });
        }
    }
}

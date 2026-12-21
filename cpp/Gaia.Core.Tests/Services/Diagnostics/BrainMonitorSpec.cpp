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
#include <Services/Diagnostics/MonitorSettings.h>
#include <Services/Diagnostics/ReasonerMonitor.h>
#include <WeightFunctions/WeightValues.h>

#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace Gaia::Core::Tests::Services::Diagnostics
{
    using namespace Gaia::Core::Services::Diagnostics;
    using Gaia::Core::Actions::ActionBase;
    using Gaia::Core::Actions::SubreasonerAction;
    using Gaia::Core::Brains::Brain;
    using Gaia::Core::Considerations::ConsiderationBase;
    using Gaia::Core::Reasoners::RuleBasedReasoner;
    using Gaia::Core::WeightFunctions::WeightValues;
    using Helpers::MakeOwnedList;
    using Helpers::RecordAction;
    using Helpers::StubConsideration;
    using Helpers::StubOption;
    using StringList = std::vector<std::string>;

    /// <summary>
    ///     Covers <see cref="BrainMonitor" />, the walk that monitors a whole tree and the brain cycle that lines the
    ///     histories up.
    /// </summary>
    /// <remarks>
    ///     The fixture is a root reasoner whose one option, Snipe, holds a subreasoner action over a nested reasoner
    ///     whose one option is Aim. Aim is always eligible, and Snipe's one consideration is held by the fixture so a test can
    ///     veto it for a cycle, which is the one way to keep the nested reasoner off a cycle the root runs.
    /// </remarks>
    class BrainMonitorSpec
    {
    public:
        BrainMonitorSpec()
        {
            BuildBrain();
        }

        void BuildBrain()
        {
            _executed = std::make_unique<StringList>();

            auto aimAction = std::make_unique<RecordAction>("Aim", *_executed, false);
            auto aim = std::make_unique<StubOption>(
                MakeOwnedList<ConsiderationBase>(std::make_unique<StubConsideration>(WeightValues::Neutral)),
                MakeOwnedList<ActionBase>(std::move(aimAction)));
            aim->SetName("Aim");
            auto nestedReasoner = std::make_unique<RuleBasedReasoner>();
            _nestedReasoner = nestedReasoner.get();
            _nestedReasoner->AddOption(std::move(aim));

            auto snipeStep = std::make_unique<SubreasonerAction>(std::move(nestedReasoner));
            auto snipeGate = std::make_unique<StubConsideration>(WeightValues::Neutral);
            _snipeGate = snipeGate.get();
            auto snipe = std::make_unique<StubOption>(MakeOwnedList<ConsiderationBase>(std::move(snipeGate)),
                                                      MakeOwnedList<ActionBase>(std::move(snipeStep)));
            snipe->SetName("Snipe");
            auto rootReasoner = std::make_unique<RuleBasedReasoner>();
            _rootReasoner = rootReasoner.get();
            _rootReasoner->AddOption(std::move(snipe));

            _brain = std::make_unique<Brain>(std::move(rootReasoner));
        }

    protected:
        std::unique_ptr<StringList> _executed;

        // Port: the brain owns the tree, and the fixture keeps a pointer to each part it reads.
        RuleBasedReasoner* _nestedReasoner = nullptr;
        RuleBasedReasoner* _rootReasoner = nullptr;
        StubConsideration* _snipeGate = nullptr;
        // Port only: the monitor a test attaches, which the game owns and keeps alive longer than the brain, so it is
        // declared before the brain and freed after it.
        std::optional<BrainMonitor> _monitor;
        std::unique_ptr<Brain> _brain;
    };

    TEST_SUITE("BrainMonitorSpec")
    {
        TEST_CASE_FIXTURE(BrainMonitorSpec, "MonitorsEveryReasonerInTheTreeInTreeOrder")
        {
            // Port: the game owns the monitor it attaches, here held in the fixture and named by a local, so it
            // outlives the brain.
            BrainMonitor& monitor = _monitor.emplace(MonitorSettings());

            _brain->SetMonitor(&monitor);

            CHECK(monitor.GetReasonerMonitors().size() == 2);
            CHECK((monitor.GetReasonerMonitors().size() > 0 &&
                   monitor.GetReasonerMonitors()[0] == _rootReasoner->GetMonitor()));
            CHECK_MESSAGE(
                (monitor.GetReasonerMonitors().size() > 0 && monitor.GetReasonerMonitors()[0]->GetPath().empty()),
                "the root reasoner sits under no option");
            CHECK((monitor.GetReasonerMonitors().size() > 1 &&
                   monitor.GetReasonerMonitors()[1] == _nestedReasoner->GetMonitor()));
            CHECK((monitor.GetReasonerMonitors().size() > 1 && monitor.GetReasonerMonitors()[1]->GetPath() == "Snipe"));
            CHECK((monitor.GetReasonerMonitors().size() > 1 &&
                   monitor.GetReasonerMonitors()[1]->GetBrainMonitor() == &monitor));
        }

        TEST_CASE_FIXTURE(BrainMonitorSpec, "StampsEveryHistoryWithTheBrainsCycle")
        {
            // Port: the game owns the monitor it attaches, here held in the fixture and named by a local, so it
            // outlives the brain.
            BrainMonitor& monitor = _monitor.emplace(MonitorSettings());
            _brain->SetMonitor(&monitor);
            _brain->Enable();

            // Snipe sits out the first cycle, so the nested reasoner runs on two of the brain's three cycles and its
            // own count cannot pass for the brain's.
            _snipeGate->Veto();
            _brain->Update();
            _snipeGate->Pass();
            _brain->Update();
            _brain->Update();

            REQUIRE(monitor.GetReasonerMonitors().size() > 1);
            DecisionHistory& root = monitor.GetReasonerMonitors()[0]->GetHistory();
            DecisionHistory& nested = monitor.GetReasonerMonitors()[1]->GetHistory();

            CHECK(monitor.GetCycleIndex() == 3);
            CHECK(root.GetCycleFromNewest(0).GetCycleIndex() == 3);
            CHECK_MESSAGE(nested.GetCycleCount() == 2, "the nested reasoner ran on two cycles");
            CHECK_MESSAGE(nested.GetCycleFromNewest(0).GetCycleIndex() == 3,
                          "the nested reasoner records the brain's cycle rather than a count of its own");
            CHECK(nested.GetCycleFromNewest(0).GetSelectedName().GetText() == "Aim");
        }

        TEST_CASE_FIXTURE(BrainMonitorSpec, "KeepsTheMonitorsAlreadyInPlaceWhenTheBrainIsEnabledAgain")
        {
            // Port: the game owns the monitor it attaches, here held in the fixture and named by a local, so it
            // outlives the brain.
            BrainMonitor& monitor = _monitor.emplace(MonitorSettings());
            _brain->SetMonitor(&monitor);
            _brain->Enable();
            _brain->Update();

            REQUIRE(monitor.GetReasonerMonitors().size() > 1);
            ReasonerMonitor* rootMonitor = monitor.GetReasonerMonitors()[0];
            ReasonerMonitor* nestedMonitor = monitor.GetReasonerMonitors()[1];

            _brain->Disable();
            _brain->Enable();

            CHECK_MESSAGE((monitor.GetReasonerMonitors().size() > 0 && monitor.GetReasonerMonitors()[0] == rootMonitor),
                          "the walk at Enable keeps what is recorded");
            CHECK((monitor.GetReasonerMonitors().size() > 1 && monitor.GetReasonerMonitors()[1] == nestedMonitor));
            CHECK(rootMonitor->GetHistory().GetCycleCount() == 1);
        }

        TEST_CASE_FIXTURE(BrainMonitorSpec, "MonitorsAReasonerAddedAfterItWasAttached")
        {
            // Port: the game owns the monitor it attaches, here held in the fixture and named by a local, so it
            // outlives the brain.
            BrainMonitor& monitor = _monitor.emplace(MonitorSettings());
            _brain->SetMonitor(&monitor);

            auto ownedLateReasoner = std::make_unique<RuleBasedReasoner>();
            RuleBasedReasoner& lateReasoner = *ownedLateReasoner;
            auto fire = std::make_unique<StubOption>(
                MakeOwnedList<ConsiderationBase>(std::make_unique<StubConsideration>(WeightValues::Neutral)),
                MakeOwnedList<ActionBase>(std::make_unique<SubreasonerAction>(std::move(ownedLateReasoner))));
            fire->SetName("Fire");
            _nestedReasoner->AddOption(std::move(fire));

            _brain->Enable();

            CHECK_MESSAGE(monitor.GetReasonerMonitors().size() == 3, "Enable walks the tree again");
            CHECK((monitor.GetReasonerMonitors().size() > 2 &&
                   monitor.GetReasonerMonitors()[2] == lateReasoner.GetMonitor()));
            CHECK((monitor.GetReasonerMonitors().size() > 2 &&
                   monitor.GetReasonerMonitors()[2]->GetPath() == "Snipe/Fire"));
        }
    }
}

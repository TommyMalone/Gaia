#include <doctest.h>

#include <Actions/ActionBase.h>
#include <Brains/Brain.h>
#include <Considerations/ConsiderationBase.h>
#include <Factories/AiCreationData.h>
#include <Options/ConsiderationAndActionOption.h>
#include <Reasoners/DualUtilityReasoner.h>
#include <Reasoners/RuleBasedReasoner.h>
#include <Services/Diagnostics/BrainMonitor.h>
#include <Services/Diagnostics/DecisionHistory.h>
#include <Services/Diagnostics/MonitorSettings.h>
#include <Services/Diagnostics/ReasonerMonitor.h>
#include <Services/Random/IRandomSource.h>
#include <Services/Random/Xoshiro128RandomSource.h>
#include <WeightFunctions/WeightValues.h>

#include <algorithm>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "HostRecordAction.h"
#include "ListLogSink.h"

namespace Gaia::Core::HostSpecs
{
    using Gaia::Core::Brains::Brain;
    using Gaia::Core::Considerations::ConsiderationBase;
    using Gaia::Core::Factories::AiCreationData;
    using Gaia::Core::Options::ConsiderationAndActionOption;
    using Gaia::Core::Reasoners::DualUtilityReasoner;
    using Gaia::Core::Reasoners::RuleBasedReasoner;
    using Gaia::Core::Services::Diagnostics::BrainMonitor;
    using Gaia::Core::Services::Diagnostics::DecisionHistory;
    using Gaia::Core::Services::Diagnostics::MonitorSettings;
    using Gaia::Core::Services::Random::IRandomSource;
    using Gaia::Core::Services::Random::Xoshiro128RandomSource;
    using Gaia::Core::WeightFunctions::WeightValues;

    /// <summary>
    ///     Proves a host can assemble a running brain in code using only the public surface. Brains, reasoners and
    ///     options have public constructors, while the shipped considerations, actions and weight functions are made by
    ///     loading rather than constructed in game code.
    /// </summary>
    /// <remarks>
    ///     The host wires the sink, the channel and a DualUtilityReasoner's random source through the same public setters
    ///     loading uses. The consideration and the actions the host adds are game-defined subclasses of
    ///     <see cref="ConsiderationBase" /> and <see cref="ActionBase" />.
    /// </remarks>
    class HandAssembledBrainHostSpec
    {
    public:
        HandAssembledBrainHostSpec()
        {
            AssembleBrain();
        }

        void AssembleBrain()
        {
            _selections = std::make_unique<std::vector<std::string>>();
            _logSink = std::make_unique<ListLogSink>();
            // Port: the option owns the consideration, and the fixture keeps a pointer to it.
            std::unique_ptr<HostGateConsideration> ownedPatrolGate = std::make_unique<HostGateConsideration>();
            _patrolGate = ownedPatrolGate.get();

            // Port: each object initializer is the constructor followed by the same setters in the same order, and each
            // option, action and reasoner is handed to its owner with std::move.
            std::unique_ptr<ConsiderationAndActionOption> patrol = std::make_unique<ConsiderationAndActionOption>("Patrol");
            patrol->AddConsideration(std::move(ownedPatrolGate));
            std::unique_ptr<HostRecordAction> walk = std::make_unique<HostRecordAction>("Walk", *_selections);
            walk->SetLogSink(*_logSink);
            walk->SetLogChannel("Assembled");
            patrol->AddAction(std::move(walk));

            std::unique_ptr<ConsiderationAndActionOption> idle = std::make_unique<ConsiderationAndActionOption>("Idle");
            std::unique_ptr<HostRecordAction> stand = std::make_unique<HostRecordAction>("Stand", *_selections);
            stand->SetLogSink(*_logSink);
            stand->SetLogChannel("Assembled");
            idle->AddAction(std::move(stand));

            std::unique_ptr<RuleBasedReasoner> reasoner = std::make_unique<RuleBasedReasoner>();
            reasoner->SetLogSink(*_logSink);
            reasoner->SetLogChannel("Assembled");
            reasoner->AddOption(std::move(patrol));
            reasoner->AddOption(std::move(idle));

            _brain = std::make_unique<Brain>(std::move(reasoner));
            _brain->SetLogSink(*_logSink);
            _brain->SetLogChannel("Assembled");
        }

    protected:
        /// <summary>A game-defined consideration, vetoing its option whenever the game turns Allow off.</summary>
        class HostGateConsideration final : public ConsiderationBase
        {
        public:
            /// <summary>True while the option is allowed to run.</summary>
            bool GetAllow() const
            {
                return _allow;
            }

            /// <summary>True while the option is allowed to run.</summary>
            void SetAllow(bool value)
            {
                _allow = value;
            }

        protected:
            /// <summary>Reports failure, since this consideration is assembled rather than loaded.</summary>
            bool OnInit([[maybe_unused]] AiCreationData& creationData) override
            {
                return false;
            }

        public:
            /// <summary>Reports neutral while allowed and a veto while not.</summary>
            void Calculate() override
            {
                SetWeights(GetAllow() ? WeightValues::Neutral : WeightValues::Vetoed);
            }

            // Port only: GetTypeName, the C# type name, which a message that prints GetType().Name prints.
            std::string_view GetTypeName() const override
            {
                return "HostGateConsideration";
            }

        private:
            // Backing field of the auto-property above.
            bool _allow = true;
        };

        std::unique_ptr<std::vector<std::string>> _selections;
        std::unique_ptr<ListLogSink> _logSink;
        // Port: the option owns the consideration, and the fixture keeps a pointer to read and set it.
        HostGateConsideration* _patrolGate = nullptr;
        // Port only: the monitor a test attaches, which the game owns and keeps alive longer than the brain, so it is
        // declared before the brain and freed after it.
        std::optional<BrainMonitor> _monitor;
        std::unique_ptr<Brain> _brain;
    };

    TEST_SUITE("HandAssembledBrainHostSpec")
    {
        TEST_CASE_FIXTURE(HandAssembledBrainHostSpec, "RunsTheAssembledBrain")
        {
            _brain->Enable();
            _brain->Update();

            CHECK_MESSAGE((*_selections == std::vector<std::string>{"Walk"}),
                          "a rule-based reasoner selects the first valid option");
        }

        TEST_CASE_FIXTURE(HandAssembledBrainHostSpec, "WatchesTheAssembledBrainThroughAMonitorTheHostAttaches")
        {
            // Port: the game owns the monitor it attaches, here held in the fixture and named by a local, so it outlives the
            // brain.
            BrainMonitor& monitor = _monitor.emplace(MonitorSettings());
            _brain->SetMonitor(&monitor);
            _brain->Enable();

            _brain->Update();

            REQUIRE(monitor.GetReasonerMonitors().size() > 0);
            DecisionHistory& history = monitor.GetReasonerMonitors()[0]->GetHistory();

            CHECK(history.GetCycleCount() == 1);
            CHECK(history.GetCycleFromNewest(0).GetSelectedName().GetText() == "Patrol");
            CHECK(history.GetRecordFromNewest(0, 0).GetOptionName().GetText() == "Patrol");
            CHECK(history.GetRecordFromNewest(0, 1).GetOptionName().GetText() == "Idle");
        }

        TEST_CASE_FIXTURE(HandAssembledBrainHostSpec, "SwitchesWhenAGameConsiderationVetoes")
        {
            _brain->Enable();
            _brain->Update();

            _patrolGate->SetAllow(false);

            _brain->Update();

            CHECK((*_selections == std::vector<std::string>{"Walk", "Stand"}));
        }

        TEST_CASE_FIXTURE(HandAssembledBrainHostSpec, "ReportsThroughTheSinkTheHostWired")
        {
            _brain->Enable();
            _brain->Update();

            // Port: Has.Some.Contains is a search of the entries for one holding the text, here and below.
            const std::vector<std::string>& entries = _logSink->GetEntries();

            CHECK_MESSAGE(std::any_of(entries.begin(), entries.end(),
                                      [](const std::string& entry)
                                      { return entry.find("selected Patrol") != std::string::npos; }),
                          "a hand-assembled brain reports where the host says");
            CHECK_MESSAGE(std::any_of(entries.begin(), entries.end(),
                                      [](const std::string& entry)
                                      { return entry.find("Walk started") != std::string::npos; }),
                          "the actions the host assembled report through the same sink");
        }

        TEST_CASE_FIXTURE(HandAssembledBrainHostSpec, "SeedsAHandAssembledRollingReasoner")
        {
            Xoshiro128RandomSource seededSource(7);

            DualUtilityReasoner rollingReasoner;
            rollingReasoner.SetRandomSource(seededSource);

            CHECK_MESSAGE(&rollingReasoner.GetRandomSource() == static_cast<IRandomSource*>(&seededSource),
                          "the reasoner rolls from the source the host chose, which is what makes an assembled brain reproducible");
        }
    }
}

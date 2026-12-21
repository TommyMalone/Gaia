#include <doctest.h>

#include <Actions/ActionBase.h>
#include <Blackboards/BrainBlackboard.h>
#include <Brains/Brain.h>
#include <Considerations/ConsiderationBase.h>
#include <Considerations/EntityExistsConsideration.h>
#include <Considerations/ExecutionHistoryConsideration.h>
#include <Considerations/FloatVariableConsideration.h>
#include <Considerations/TuningConsideration.h>
#include <Entities/Actor.h>
#include <Entities/EntityBase.h>
#include <Helpers/OwnedList.h>
#include <Helpers/RecordAction.h>
#include <Helpers/RecordActionFactory.h>
#include <Helpers/RecordingLogSink.h>
#include <Helpers/SpecSupport.h>
#include <Helpers/StubEntity.h>
#include <Helpers/StubOption.h>
#include <Reasoners/DualUtilityReasoner.h>
#include <Services/Random/FixedRandomSource.h>
#include <Services/Time/ManualTimeSource.h>
#include <Services/Time/Seconds.h>
#include <WeightFunctions/BooleanWeightFunction.h>
#include <WeightFunctions/ConstantWeightFunction.h>
#include <WeightFunctions/FloatSequenceEntry.h>
#include <WeightFunctions/FloatSequenceWeightFunction.h>
#include <WeightFunctions/WeightValues.h>

#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace Gaia::Core::Tests::Integration
{
    using Gaia::Core::Actions::ActionBase;
    using Gaia::Core::Brains::Brain;
    using Gaia::Core::Considerations::ConsiderationBase;
    using Gaia::Core::Considerations::EntityExistsConsideration;
    using Gaia::Core::Considerations::ExecutionHistoryConsideration;
    using Gaia::Core::Considerations::FloatVariableConsideration;
    using Gaia::Core::Considerations::TuningConsideration;
    using Gaia::Core::Entities::Actor;
    using Gaia::Core::Entities::EntityBase;
    using Gaia::Core::Reasoners::DualUtilityReasoner;
    using Gaia::Core::Services::Random::FixedRandomSource;
    using Gaia::Core::Services::Time::ManualTimeSource;
    using Gaia::Core::Services::Time::Seconds;
    using Gaia::Core::WeightFunctions::BooleanWeightFunction;
    using Gaia::Core::WeightFunctions::ConstantWeightFunction;
    using Gaia::Core::WeightFunctions::FloatSequenceEntry;
    using Gaia::Core::WeightFunctions::FloatSequenceWeightFunction;
    using Gaia::Core::WeightFunctions::WeightValues;
    using Helpers::MakeOwnedList;
    using Helpers::RecordAction;
    using Helpers::RecordActionFactory;
    using Helpers::RecordingLogSink;
    using Helpers::StubEntity;
    using Helpers::StubOption;
    using StringList = std::vector<std::string>;

    /// <summary>
    ///     Covers a guard whose <see cref="DualUtilityReasoner" /> uses
    ///     <see cref="ExecutionHistoryConsideration.RankRetentionFactor" /> to see an investigation through.
    /// </summary>
    /// <remarks>
    ///     <para>
    ///         The guard fights at rank 10 when a threat exists, investigates a noise or answers an alarm, each at rank 5
    ///         while it is recent, and patrols at rank 0 otherwise. The reason to investigate fades a few seconds after the
    ///         noise, so without retention the guard turns back halfway to it. Retaining part of the rank keeps the walk
    ///         going, while still letting an alarm of the same rank, or a threat of a higher one, interrupt. Retaining all of
    ///         it keeps the walk at the full rank 5, which an alarm can tie but can no longer outrank.
    ///     </para>
    ///     <para>
    ///         The spec stands in for the game's sensors, writing how long ago the noise and the alarm happened onto the
    ///         <see cref="BrainBlackboard" /> before each cycle. The investigate action reports
    ///         <see cref="RecordAction.IsDone" /> when the spec calls <see cref="RecordAction.SetDone" />.
    ///     </para>
    /// </remarks>
    /// <seealso>
    ///     Kevin Dill, Eugene Ray Pursel, Pat Garrity and Gino Fragomeni, "Design Patterns for the Configuration of
    ///     Utility-Based AI", I/ITSEC, 2012
    /// </seealso>
    class GuardSpec
    {
    public:
        GuardSpec()
        {
            BuildGuard();
        }

        void BuildGuard()
        {
            _timeSource = std::make_unique<ManualTimeSource>();
            _executed = std::make_unique<StringList>();
            _logSink = std::make_unique<RecordingLogSink>();
            _threats = std::make_unique<std::vector<EntityBase*>>();

            _noiseHeardTime = std::nullopt;
            _alarmHeardTime = std::nullopt;

            _brain = std::make_unique<Brain>();
            _brain->SetLogSink(*_logSink);
            _brain->SetLogChannel(CharacterName);
            _brain->GetBlackboard().SetEntityList("Threats", *_threats);

            _guard = std::make_unique<Actor>();
            _guard->SetName(CharacterName);
            _guard->SetBrain(_brain.get());

            _recordActionFactory = std::make_unique<RecordActionFactory>(*_executed, *_logSink, CharacterName);

            _ownedInvestigateAction = _recordActionFactory->Build("Investigate", false);
            _investigateAction = _ownedInvestigateAction.get();

            _ownedInvestigateHistory = std::make_unique<ExecutionHistoryConsideration>();
            _ownedInvestigateHistory->SetTimeSource(*_timeSource);
            _ownedInvestigateHistory->SetFinishedWeightFunction(VetoWhenFinished());
            _investigateHistory = _ownedInvestigateHistory.get();

            _zeroRoll = std::make_unique<FixedRandomSource>(0.0f);

            auto reasoner = std::make_unique<DualUtilityReasoner>();
            reasoner->SetRandomSource(*_zeroRoll);
            reasoner->SetLogSink(*_logSink);
            reasoner->SetLogChannel(CharacterName);
            reasoner->AddOption(BuildFightOption());
            reasoner->AddOption(BuildInvestigateOption());
            reasoner->AddOption(BuildAlarmOption());
            reasoner->AddOption(BuildPatrolOption());
            _reasoner = reasoner.get();

            _brain->SetRootReasoner(std::move(reasoner));
            _brain->Enable();
        }

    protected:
        static constexpr std::string_view CharacterName = "Guard";

        static inline const Seconds OneCycleTime = Seconds(1.0f);
        static inline const Seconds StaysRecentTime = Seconds(3.0f);

        std::unique_ptr<ManualTimeSource> _timeSource;
        std::unique_ptr<StringList> _executed;
        std::unique_ptr<RecordingLogSink> _logSink;
        std::unique_ptr<RecordActionFactory> _recordActionFactory;
        std::unique_ptr<std::vector<EntityBase*>> _threats;

        /// <summary>When the noise happened, or null while none has.</summary>
        std::optional<Seconds> _noiseHeardTime;

        /// <summary>When the alarm happened, or null while none has.</summary>
        std::optional<Seconds> _alarmHeardTime;

        // Port: the random source the reasoner refers to, which the fixture owns. It is declared before the brain, so it
        // outlives it.
        std::unique_ptr<FixedRandomSource> _zeroRoll;

        // Port only: the threats a test makes appear, which the game would own and keep alive longer than the brain whose
        // blackboard names them, so the fixture owns them, declared before the brain.
        std::vector<std::unique_ptr<StubEntity>> _ownedThreats;

        std::unique_ptr<Brain> _brain;
        std::unique_ptr<Actor> _guard;

        // Port: the investigate option owns its action and its history once BuildInvestigateOption hands them over, and
        // the fixture keeps a pointer to each to drive and read them. The owning pointers hold them until then.
        std::unique_ptr<RecordAction> _ownedInvestigateAction;
        RecordAction* _investigateAction = nullptr;
        std::unique_ptr<ExecutionHistoryConsideration> _ownedInvestigateHistory;
        ExecutionHistoryConsideration* _investigateHistory = nullptr;

        // Port: the brain owns its reasoner, and the fixture keeps a pointer to read it.
        DualUtilityReasoner* _reasoner = nullptr;

        std::unique_ptr<StubOption> BuildFightOption()
        {
            WeightValues rankTen(0.0f, 1.0f, 10.0f);
            auto rankTenWhenFound = std::make_unique<BooleanWeightFunction>(rankTen, WeightValues::Vetoed);

            auto threatExists = std::make_unique<EntityExistsConsideration>();
            threatExists->SetDataStore(&_brain->GetBlackboard());
            threatExists->SetVariableName("Threats");
            threatExists->SetWeightFunction(std::move(rankTenWhenFound));

            std::unique_ptr<RecordAction> fight = _recordActionFactory->Build("Fight", false);

            auto option = std::make_unique<StubOption>(MakeOwnedList<ConsiderationBase>(std::move(threatExists)),
                                                       MakeOwnedList<ActionBase>(std::move(fight)));
            option->SetName("Fight");
            return option;
        }

        std::unique_ptr<StubOption> BuildInvestigateOption()
        {
            std::unique_ptr<FloatVariableConsideration> noiseIsRecent = RecentEvent("SecondsSinceNoise");

            auto option = std::make_unique<StubOption>(
                MakeOwnedList<ConsiderationBase>(std::move(noiseIsRecent), std::move(_ownedInvestigateHistory)),
                MakeOwnedList<ActionBase>(std::move(_ownedInvestigateAction)));
            option->SetName("Investigate");
            return option;
        }

        std::unique_ptr<StubOption> BuildAlarmOption()
        {
            std::unique_ptr<FloatVariableConsideration> alarmIsRecent = RecentEvent("SecondsSinceAlarm");
            std::unique_ptr<RecordAction> alarm = _recordActionFactory->Build("Alarm", false);

            auto option = std::make_unique<StubOption>(MakeOwnedList<ConsiderationBase>(std::move(alarmIsRecent)),
                                                       MakeOwnedList<ActionBase>(std::move(alarm)));
            option->SetName("Alarm");
            return option;
        }

        std::unique_ptr<StubOption> BuildPatrolOption()
        {
            WeightValues rankZero(1.0f, 1.0f, 0.0f);
            auto alwaysRankZero = std::make_unique<TuningConsideration>(rankZero);
            std::unique_ptr<RecordAction> patrol = _recordActionFactory->Build("Patrol", false);

            auto option = std::make_unique<StubOption>(MakeOwnedList<ConsiderationBase>(std::move(alwaysRankZero)),
                                                       MakeOwnedList<ActionBase>(std::move(patrol)));
            option->SetName("Patrol");
            return option;
        }

        /// <summary>Rank 5 while the named event happened recently, nothing once it has faded, and vetoed if it never happened.</summary>
        std::unique_ptr<FloatVariableConsideration> RecentEvent(std::string_view secondsSinceVariable)
        {
            WeightValues rankFive(0.0f, 1.0f, 5.0f);
            auto recentOnly = std::make_unique<FloatSequenceWeightFunction>(WeightValues::Neutral);
            auto recent =
                std::make_unique<FloatSequenceEntry>(static_cast<float>(StaysRecentTime.GetValue()), rankFive);
            recentOnly->AddEntry(std::move(recent));

            auto consideration = std::make_unique<FloatVariableConsideration>();
            consideration->SetDataStore(&_brain->GetBlackboard());
            consideration->SetVariableName(secondsSinceVariable);
            consideration->SetWeightFunction(std::move(recentOnly));
            consideration->SetMissingVariableWeights(WeightValues::Vetoed);
            return consideration;
        }

        static std::unique_ptr<ConstantWeightFunction> VetoWhenFinished()
        {
            auto weightFunction = std::make_unique<ConstantWeightFunction>();
            weightFunction->SetWeights(WeightValues::Vetoed);
            return weightFunction;
        }

        void HearNoise()
        {
            _noiseHeardTime = _timeSource->GetCurrentTime();
        }

        void HearAlarm()
        {
            _alarmHeardTime = _timeSource->GetCurrentTime();
        }

        /// <summary>Runs a cycle one second on from the previous one.</summary>
        void Cycle()
        {
            Cycle(OneCycleTime);
        }

        /// <summary>Advances the clock, writes how long ago each event happened as a sensor would, and runs one cycle.</summary>
        void Cycle(Seconds delta)
        {
            _timeSource->Advance(delta);

            Sense("SecondsSinceNoise", _noiseHeardTime);
            Sense("SecondsSinceAlarm", _alarmHeardTime);

            _guard->Update();
        }

        /// <summary>Writes how long ago the event happened onto the blackboard, or nothing if it never happened.</summary>
        void Sense(std::string_view secondsSinceVariable, std::optional<Seconds> heardTime)
        {
            if (heardTime.has_value())
            {
                Seconds timeSince = _timeSource->GetCurrentTime() - heardTime.value();
                _brain->GetBlackboard().SetFloat(secondsSinceVariable, static_cast<float>(timeSince.GetValue()));
            }
        }
    };

    TEST_SUITE("GuardSpec")
    {
        TEST_CASE_FIXTURE(GuardSpec, "PatrolsWhenNothingHasHappened")
        {
            Cycle();

            CHECK(*_executed == StringList{"Patrol.Select", "Patrol.Update"});
        }

        TEST_CASE_FIXTURE(GuardSpec, "WalksTowardANoiseItHasJustHeard")
        {
            HearNoise();

            Cycle();

            CHECK(*_executed == StringList{"Investigate.Select", "Investigate.Update"});
        }

        TEST_CASE_FIXTURE(GuardSpec, "TurnsBackWhenTheNoiseFadesWithNoRankRetained")
        {
            // The reason to investigate is gone before the guard gets there, and nothing holds the option in its tier.
            HearNoise();
            Cycle();

            Cycle(StaysRecentTime + OneCycleTime);

            CHECK(*_executed == StringList{
                                    // @formatter:off
                                    "Investigate.Select", "Investigate.Update",
                                    "Investigate.Deselect", "Patrol.Select", "Patrol.Update",
                                    // @formatter:on
                                });
        }

        TEST_CASE_FIXTURE(GuardSpec, "KeepsWalkingAfterTheNoiseFadesWithSomeRankRetained")
        {
            // The Inertia pattern. Six tenths of rank 5 is 3, which still beats patrolling at 0.
            _investigateHistory->SetRankRetentionFactor(0.6f);

            HearNoise();
            Cycle();

            Cycle(StaysRecentTime + OneCycleTime);

            CHECK(*_executed == StringList{
                                    // @formatter:off
                                    "Investigate.Select", "Investigate.Update",
                                    "Investigate.Update",
                                    // @formatter:on
                                });
        }

        TEST_CASE_FIXTURE(GuardSpec, "GoesBackToPatrollingOnceItArrives")
        {
            // Arriving sets the action done, the FinishedWeightFunction veto ends the option, and with the noise long
            // faded there is nothing left to investigate.
            _investigateHistory->SetRankRetentionFactor(0.6f);

            HearNoise();
            Cycle();

            Cycle(StaysRecentTime + OneCycleTime);

            _investigateAction->SetDone(true);
            Cycle();

            CHECK(*_executed == StringList{
                                    // @formatter:off
                                    "Investigate.Select", "Investigate.Update",
                                    "Investigate.Update",
                                    "Investigate.Deselect", "Patrol.Select", "Patrol.Update",
                                    // @formatter:on
                                });
        }

        TEST_CASE_FIXTURE(GuardSpec, "StillDropsTheWalkForAnAlarmWithSomeRankRetained")
        {
            // An alarm is a fresh reason at rank 5, which beats the 3 the walk retained.
            _investigateHistory->SetRankRetentionFactor(0.6f);

            HearNoise();
            Cycle();

            Cycle(StaysRecentTime + OneCycleTime);

            HearAlarm();
            Cycle();

            CHECK(*_executed == StringList{
                                    // @formatter:off
                                    "Investigate.Select", "Investigate.Update",
                                    "Investigate.Update",
                                    "Investigate.Deselect", "Alarm.Select", "Alarm.Update",
                                    // @formatter:on
                                });
        }

        TEST_CASE_FIXTURE(GuardSpec, "IgnoresAnAlarmWithAllOfItsRankRetained")
        {
            // The Commit pattern. The walk keeps the whole rank 5, so a fresh alarm only ties it. The reasoner settles a
            // tie with its weighted random pick, and the fixture pins that roll at 0, which always lands on the first
            // option still eligible. That is the walk, added before the alarm.
            _investigateHistory->SetRankRetentionFactor(1.0f);

            HearNoise();
            Cycle();

            Cycle(StaysRecentTime + OneCycleTime);

            HearAlarm();
            Cycle();

            CHECK(*_executed == StringList{
                                    // @formatter:off
                                    "Investigate.Select", "Investigate.Update",
                                    "Investigate.Update",
                                    "Investigate.Update",
                                    // @formatter:on
                                });
        }

        TEST_CASE_FIXTURE(GuardSpec, "DropsTheWalkForAThreatWithAllOfItsRankRetained")
        {
            // Rank 10 sits above anything retention can keep.
            _investigateHistory->SetRankRetentionFactor(1.0f);

            HearNoise();
            Cycle();

            // Port: the fixture owns the intruder, and the list names it.
            StubEntity& intruder = *_ownedThreats.emplace_back(std::make_unique<StubEntity>("Intruder"));
            _threats->push_back(&intruder);
            Cycle();

            CHECK(*_executed == StringList{
                                    // @formatter:off
                                    "Investigate.Select", "Investigate.Update",
                                    "Investigate.Deselect", "Fight.Select", "Fight.Update",
                                    // @formatter:on
                                });
        }

        TEST_CASE_FIXTURE(GuardSpec, "ReportsEveryDecisionToItsLogSink")
        {
            // The same walk and turn back that TurnsBackWhenTheNoiseFadesWithNoRankRetained covers, read from the sink
            // instead of the executed list. The reasoner names the option it is changing to, and the option's own action
            // reports underneath it, so a reader sees both the decision and its consequence.
            HearNoise();
            Cycle();

            Cycle(StaysRecentTime + OneCycleTime);

            CHECK(_logSink->GetEntries() == StringList{
                                                // @formatter:off
                                                "Message Guard brain enabled",
                                                "Message Guard selected Investigate", "Message Guard Investigate started",
                                                "Message Guard deselected Investigate", "Message Guard Investigate stopped",
                                                "Message Guard selected Patrol", "Message Guard Patrol started",
                                                // @formatter:on
                                            });
        }
    }
}

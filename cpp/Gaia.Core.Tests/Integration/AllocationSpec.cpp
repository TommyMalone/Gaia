#include <doctest.h>

#include <Actions/ActionBase.h>
#include <Actions/PauseAction.h>
#include <Brains/Brain.h>
#include <Considerations/BooleanOperator.h>
#include <Considerations/ConsiderationBase.h>
#include <Considerations/EntityExistsConsideration.h>
#include <Considerations/ExecutionHistoryConsideration.h>
#include <Considerations/FloatVariableConsideration.h>
#include <Considerations/GroupConsideration.h>
#include <Considerations/RankOperator.h>
#include <Considerations/TuningConsideration.h>
#include <DataStores/DataStoreBase.h>
#include <DataStores/DataStoreEntryEnumerator.h>
#include <Entities/Actor.h>
#include <Entities/Contact.h>
#include <Entities/EntityBase.h>
#include <Helpers/AllocationCounter.h>
#include <Helpers/CountingAction.h>
#include <Helpers/OwnedList.h>
#include <Helpers/RecordingGroupConsideration.h>
#include <Helpers/RecordingLogSink.h>
#include <Helpers/SpecSupport.h>
#include <Helpers/StubConsideration.h>
#include <Helpers/StubDataStore.h>
#include <Helpers/StubEntity.h>
#include <Helpers/StubOption.h>
#include <Porting/Invariant.h>
#include <Reasoners/DualUtilityReasoner.h>
#include <Reasoners/ReasonerBase.h>
#include <Regions/ConvexHullRegion.h>
#include <Regions/RegionBase.h>
#include <Regions/SectorRegion.h>
#include <Services/Diagnostics/BrainMonitor.h>
#include <Services/Diagnostics/MonitorSettings.h>
#include <Services/Log/NullLogSink.h>
#include <Services/Random/FixedRandomSource.h>
#include <Services/Random/Xoshiro128RandomSource.h>
#include <Services/Time/ManualTimeSource.h>
#include <Services/Time/Seconds.h>
#include <Spatial/Plane.h>
#include <Spatial/Vector3.h>
#include <Targets/ByNameTarget.h>
#include <WeightFunctions/BooleanWeightFunction.h>
#include <WeightFunctions/ConstantWeightFunction.h>
#include <WeightFunctions/FloatSequenceEntry.h>
#include <WeightFunctions/FloatSequenceWeightFunction.h>
#include <WeightFunctions/WeightValues.h>

#include <cstddef>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace Gaia::Core::Tests::Integration
{
    using Gaia::Core::Actions::ActionBase;
    using Gaia::Core::Actions::PauseAction;
    using Gaia::Core::Brains::Brain;
    using Gaia::Core::Considerations::BooleanOperator;
    using Gaia::Core::Considerations::ConsiderationBase;
    using Gaia::Core::Considerations::EntityExistsConsideration;
    using Gaia::Core::Considerations::ExecutionHistoryConsideration;
    using Gaia::Core::Considerations::FloatVariableConsideration;
    using Gaia::Core::Considerations::GroupConsideration;
    using Gaia::Core::Considerations::RankOperator;
    using Gaia::Core::Considerations::TuningConsideration;
    using Gaia::Core::DataStores::DataStoreBase;
    using Gaia::Core::DataStores::DataStoreEntryEnumerator;
    using Gaia::Core::Entities::Actor;
    using Gaia::Core::Entities::Contact;
    using Gaia::Core::Entities::EntityBase;
    using Gaia::Core::Reasoners::DualUtilityReasoner;
    using Gaia::Core::Reasoners::ReasonerBase;
    using Gaia::Core::Regions::ConvexHullRegion;
    using Gaia::Core::Regions::RegionBase;
    using Gaia::Core::Regions::SectorRegion;
    using Gaia::Core::Services::Diagnostics::BrainMonitor;
    using Gaia::Core::Services::Diagnostics::MonitorSettings;
    using Gaia::Core::Services::Log::NullLogSink;
    using Gaia::Core::Services::Random::FixedRandomSource;
    using Gaia::Core::Services::Random::Xoshiro128RandomSource;
    using Gaia::Core::Services::Time::ManualTimeSource;
    using Gaia::Core::Services::Time::Seconds;
    using Gaia::Core::Spatial::Plane;
    using Gaia::Core::Spatial::Vector3;
    using Gaia::Core::Targets::ByNameTarget;
    using Gaia::Core::WeightFunctions::BooleanWeightFunction;
    using Gaia::Core::WeightFunctions::ConstantWeightFunction;
    using Gaia::Core::WeightFunctions::FloatSequenceEntry;
    using Gaia::Core::WeightFunctions::FloatSequenceWeightFunction;
    using Gaia::Core::WeightFunctions::WeightValues;
    using Helpers::AllocationCounter;
    using Helpers::CountingAction;
    using Helpers::MakeOwnedList;
    using Helpers::RecordingGroupConsideration;
    using Helpers::RecordingLogSink;
    using Helpers::StubConsideration;
    using Helpers::StubDataStore;
    using Helpers::StubEntity;
    using Helpers::StubOption;

    /// <summary>
    ///     Proves a steady-state decision cycle allocates nothing, which is what keeps hundreds of agents from producing
    ///     collector work every cycle. A walk of a data store's entries and a region's two answers are held to the same
    ///     standard.
    /// </summary>
    /// <remarks>
    ///     <para>
    ///         A steady-state cycle selects the option the cycle before it selected, and a transition cycle selects a
    ///         different one. The fixture is a brain over a <see cref="DualUtilityReasoner" /> with a monitor attached, its
    ///         options scored by stub considerations with fixed weights, so the measured window covers the brain's cycle,
    ///         evaluation, screening, the roll and the monitor's recording. The steady-state case's selected option also
    ///         carries an execution history consideration whose while-running weight function is constant, so that
    ///         consideration's clock read and function call are inside the window. The steady-state case holds no actions,
    ///         since the suite's <see cref="RecordAction" /> builds a string for every lifecycle call it records. The
    ///         transition case carries a shipped PauseAction, so an action's Select, Update and Deselect are inside its
    ///         window.
    ///     </para>
    ///     <para>
    ///         A warm-up runs first so tiered compilation and any lazy framework work happen outside the measured window. It
    ///         also outlasts <see cref="MonitorSettings.DoneWarningWindow" />, since the steady-state case's selected option
    ///         holds no actions and so is done from its first cycle, and the monitor builds that warning once for the
    ///         reasoner's default sink. The measurement is thread-local allocated bytes across a thousand cycles.
    ///     </para>
    ///     <para>
    ///         The transition case exists because a DualUtilityReasoner rolls every cycle, so a change of selection is
    ///         routine across the brains a host runs rather than an exception. The transition path builds its selection and
    ///         action log lines only when the sink is enabled at Message severity. The case therefore runs under a sink that
    ///         filters Message out, and asserts nothing about the shipped <see cref="TraceLogSink" />, which is enabled at
    ///         every severity and builds those lines on every transition.
    ///     </para>
    ///     <para>
    ///         The store case walks a store holding four entries of four kinds. A walk of a data store is not part of a
    ///         decision cycle, and it is held to the same standard because a debug reader walking every store a host keeps
    ///         would otherwise allocate once per walk. It runs the same warm-up and the same thousand measured passes, and
    ///         counts the entries the measured passes read, so a walk that reads nothing cannot pass as one that allocates
    ///         nothing.
    ///     </para>
    ///     <para>
    ///         The region case asks a hull that follows a ByName target whether a position is inside it and for a random
    ///         position, a thousand times after the same warm-up. A sample guesses until one lands behind every plane, so the
    ///         measured passes run the target's walk of its list, the composition, the rejection loop, the walk of the planes
    ///         and the read of the cached bounds. The case counts the answers that land inside, so a region that answers
    ///         nothing cannot pass as one that allocates nothing.
    ///     </para>
    ///     <para>
    ///         The group case calculates a group whose rule reads what it holds by index, a thousand times after the same
    ///         warm-up, and counts what the rule read, so a rule that read nothing cannot pass as one that allocates nothing.
    ///         The case of groups under Or and Not runs the steady-state brain over two shipped groups, one under Or with Sum
    ///         and one under Not with Min. It reads what each reported, so the walk of what a group holds is inside the
    ///         window.
    ///     </para>
    /// </remarks>
    // Port: the C++ counts the bytes asked of the replaced global operator new rather than bytes the collector sees, and
    // there is no tiered compilation to warm, though the warm-up still runs so any lazily made table is made outside the
    // window. RunsASteadyGuardCycleWithoutAllocating, at the end, has no C# twin.
    class AllocationSpec
    {
    public:
        AllocationSpec()
        {
            BuildClock();
        }

        void BuildClock()
        {
            _timeSource = std::make_unique<ManualTimeSource>();
        }

    protected:
        static constexpr int MeasuredCycles = 1000;
        static constexpr int WarmUpCycles = 2000;

        static inline const WeightValues HeavyWeight = WeightValues(3.0f, 1.0f, 0.0f);
        static inline const Seconds OneCycleTime = Seconds(1.0f);

        std::unique_ptr<ManualTimeSource> _timeSource;

        // Port only: the monitors BuildMonitoredBrain attaches, which the C# makes inline. The game owns a brain's monitor
        // and keeps it alive longer than the brain, so the fixture holds each one past the test's brains.
        std::vector<std::unique_ptr<BrainMonitor>> _brainMonitors;

        /// <summary>Wraps the reasoner in a monitored, enabled brain, the configuration whose cycle the fixture measures.</summary>
        // Port: not static, since the fixture keeps the monitor it makes.
        std::unique_ptr<Brain> BuildMonitoredBrain(std::unique_ptr<ReasonerBase> reasoner)
        {
            auto brain = std::make_unique<Brain>(std::move(reasoner));
            brain->SetMonitor(_brainMonitors.emplace_back(std::make_unique<BrainMonitor>(MonitorSettings())).get());
            brain->Enable();
            return brain;
        }

        /// <summary>Runs the warm-up, then measures the thread-local bytes a thousand further walks of a store allocate.</summary>
        /// <param name="store">The store to walk.</param>
        /// <param name="entriesRead">How many entries the measured walks read.</param>
        static long long MeasureEntryWalks(DataStoreBase& store, int& entriesRead)
        {
            entriesRead = 0;

            for (int pass = 0; pass < WarmUpCycles; pass++)
            {
                for (DataStoreEntryEnumerator walk = store.GetEntries(); walk.MoveNext();)
                {
                    entriesRead++;
                }
            }

            std::size_t bytesBefore = AllocationCounter::GetAllocatedBytes();

            entriesRead = 0;

            for (int pass = 0; pass < MeasuredCycles; pass++)
            {
                for (DataStoreEntryEnumerator walk = store.GetEntries(); walk.MoveNext();)
                {
                    entriesRead++;
                }
            }

            return static_cast<long long>(AllocationCounter::GetAllocatedBytes() - bytesBefore);
        }

        /// <summary>
        ///     Runs the warm-up, then measures the thread-local bytes a thousand further passes allocate, each asking the
        ///     region whether a position is inside it and for a random position.
        /// </summary>
        /// <param name="region">The region to ask.</param>
        /// <param name="position">The position every pass asks about.</param>
        /// <param name="answersInside">How many measured answers held the position or found a sample.</param>
        static long long MeasureRegionQueries(RegionBase& region, Vector3 position, int& answersInside)
        {
            // Port only: the local the C# discards as out _.
            Vector3 sample;

            for (int pass = 0; pass < WarmUpCycles; pass++)
            {
                region.IsInRegion(position);
                region.TryGetRandomPosition(sample);
            }

            std::size_t bytesBefore = AllocationCounter::GetAllocatedBytes();

            answersInside = 0;

            for (int pass = 0; pass < MeasuredCycles; pass++)
            {
                if (region.IsInRegion(position))
                {
                    answersInside++;
                }

                if (region.TryGetRandomPosition(sample))
                {
                    answersInside++;
                }
            }

            return static_cast<long long>(AllocationCounter::GetAllocatedBytes() - bytesBefore);
        }

        /// <summary>Runs the warm-up, then measures the thread-local bytes a thousand further calculations of a group allocate.</summary>
        /// <param name="group">The group to calculate.</param>
        /// <param name="addendsRead">The sum of the addends its rule read in the measured calculations.</param>
        static long long MeasureGroupCalculations(RecordingGroupConsideration& group, float& addendsRead)
        {
            for (int pass = 0; pass < WarmUpCycles; pass++)
            {
                group.Calculate();
            }

            float sumBefore = group.GetAddendSum();
            std::size_t bytesBefore = AllocationCounter::GetAllocatedBytes();

            for (int pass = 0; pass < MeasuredCycles; pass++)
            {
                group.Calculate();
            }

            long long allocatedBytes = static_cast<long long>(AllocationCounter::GetAllocatedBytes() - bytesBefore);

            addendsRead = group.GetAddendSum() - sumBefore;
            return allocatedBytes;
        }

        /// <summary>Runs the warm-up, then measures the thread-local bytes a thousand further cycles allocate.</summary>
        long long MeasureCycles(Brain& brain)
        {
            for (int cycle = 0; cycle < WarmUpCycles; cycle++)
            {
                _timeSource->Advance(OneCycleTime);
                brain.Update();
            }

            std::size_t bytesBefore = AllocationCounter::GetAllocatedBytes();

            for (int cycle = 0; cycle < MeasuredCycles; cycle++)
            {
                _timeSource->Advance(OneCycleTime);
                brain.Update();
            }

            return static_cast<long long>(AllocationCounter::GetAllocatedBytes() - bytesBefore);
        }

        // Port only, from here to the end of the fixture, for RunsASteadyGuardCycleWithoutAllocating. The guard GuardSpec
        // builds, with counting actions in place of recording ones, since a RecordAction builds a string on every
        // lifecycle call.

        /// <summary>A guard, built as GuardSpec builds it, whose actions count rather than record.</summary>
        struct CountingGuard
        {
            std::vector<EntityBase*> Threats;
            std::optional<Seconds> NoiseHeardTime;
            Xoshiro128RandomSource RandomSource = Xoshiro128RandomSource(7);
            Brain GuardBrain;
            Actor Guard;
            CountingAction* Fight = nullptr;
            CountingAction* Investigate = nullptr;
            CountingAction* Patrol = nullptr;
            ExecutionHistoryConsideration* InvestigateHistory = nullptr;
        };

        /// <summary>Rank 5 while the named event happened recently, as GuardSpec's RecentEvent builds it.</summary>
        static std::unique_ptr<FloatVariableConsideration> RecentEvent(Brain& brain, std::string_view variable)
        {
            WeightValues rankFive(0.0f, 1.0f, 5.0f);
            auto recentOnly = std::make_unique<FloatSequenceWeightFunction>(WeightValues::Neutral);
            recentOnly->AddEntry(std::make_unique<FloatSequenceEntry>(3.0f, rankFive));

            auto consideration = std::make_unique<FloatVariableConsideration>();
            consideration->SetDataStore(&brain.GetBlackboard());
            consideration->SetVariableName(variable);
            consideration->SetWeightFunction(std::move(recentOnly));
            consideration->SetMissingVariableWeights(WeightValues::Vetoed);
            return consideration;
        }

        /// <summary>Builds the guard GuardSpec builds, over the given sink, with counting actions.</summary>
        std::unique_ptr<CountingGuard> BuildCountingGuard(RecordingLogSink& logSink)
        {
            auto guard = std::make_unique<CountingGuard>();
            guard->GuardBrain.SetLogSink(logSink);
            guard->GuardBrain.SetLogChannel("Guard");
            guard->GuardBrain.GetBlackboard().SetEntityList("Threats", guard->Threats);
            guard->Guard.SetName("Guard");
            guard->Guard.SetBrain(&guard->GuardBrain);

            auto threatExists = std::make_unique<EntityExistsConsideration>();
            threatExists->SetDataStore(&guard->GuardBrain.GetBlackboard());
            threatExists->SetVariableName("Threats");
            threatExists->SetWeightFunction(
                std::make_unique<BooleanWeightFunction>(WeightValues(0.0f, 1.0f, 10.0f), WeightValues::Vetoed));
            auto fight = std::make_unique<CountingAction>();
            guard->Fight = fight.get();
            auto fightOption = std::make_unique<StubOption>(MakeOwnedList<ConsiderationBase>(std::move(threatExists)),
                                                            MakeOwnedList<ActionBase>(std::move(fight)));
            fightOption->SetName("Fight");

            auto investigateHistory = std::make_unique<ExecutionHistoryConsideration>();
            investigateHistory->SetTimeSource(*_timeSource);
            auto vetoWhenFinished = std::make_unique<ConstantWeightFunction>();
            vetoWhenFinished->SetWeights(WeightValues::Vetoed);
            investigateHistory->SetFinishedWeightFunction(std::move(vetoWhenFinished));
            guard->InvestigateHistory = investigateHistory.get();
            auto investigate = std::make_unique<CountingAction>();
            guard->Investigate = investigate.get();
            auto investigateOption = std::make_unique<StubOption>(
                MakeOwnedList<ConsiderationBase>(RecentEvent(guard->GuardBrain, "SecondsSinceNoise"),
                                                 std::move(investigateHistory)),
                MakeOwnedList<ActionBase>(std::move(investigate)));
            investigateOption->SetName("Investigate");

            auto alarmOption =
                std::make_unique<StubOption>(MakeOwnedList<ConsiderationBase>(RecentEvent(guard->GuardBrain, "SecondsSinceAlarm")),
                                             MakeOwnedList<ActionBase>(std::make_unique<CountingAction>()));
            alarmOption->SetName("Alarm");

            auto patrol = std::make_unique<CountingAction>();
            guard->Patrol = patrol.get();
            auto patrolOption = std::make_unique<StubOption>(
                MakeOwnedList<ConsiderationBase>(std::make_unique<TuningConsideration>(WeightValues(1.0f, 1.0f, 0.0f))),
                MakeOwnedList<ActionBase>(std::move(patrol)));
            patrolOption->SetName("Patrol");

            auto reasoner = std::make_unique<DualUtilityReasoner>();
            reasoner->SetRandomSource(guard->RandomSource);
            reasoner->SetLogSink(logSink);
            reasoner->SetLogChannel("Guard");
            reasoner->AddOption(std::move(fightOption));
            reasoner->AddOption(std::move(investigateOption));
            reasoner->AddOption(std::move(alarmOption));
            reasoner->AddOption(std::move(patrolOption));

            guard->GuardBrain.SetRootReasoner(std::move(reasoner));
            guard->GuardBrain.Enable();
            return guard;
        }

        /// <summary>Advances the clock, writes the time since the noise as GuardSpec's Sense does, and runs one cycle.</summary>
        void CycleGuard(CountingGuard& guard)
        {
            _timeSource->Advance(OneCycleTime);

            if (guard.NoiseHeardTime.has_value())
            {
                Seconds timeSince = _timeSource->GetCurrentTime() - guard.NoiseHeardTime.value();
                guard.GuardBrain.GetBlackboard().SetFloat("SecondsSinceNoise", static_cast<float>(timeSince.GetValue()));
            }

            guard.Guard.Update();
        }

        /// <summary>Runs the warm-up, then counts the calls to operator new a thousand further guard cycles make.</summary>
        std::size_t MeasureGuardCycles(CountingGuard& guard)
        {
            for (int cycle = 0; cycle < WarmUpCycles; cycle++)
            {
                CycleGuard(guard);
            }

            std::size_t allocationsBefore = AllocationCounter::GetAllocationCount();

            for (int cycle = 0; cycle < MeasuredCycles; cycle++)
            {
                CycleGuard(guard);
            }

            return AllocationCounter::GetAllocationCount() - allocationsBefore;
        }
    };

    TEST_SUITE("AllocationSpec")
    {
        TEST_CASE_FIXTURE(AllocationSpec, "RunsASteadyStateCycleWithoutAllocating")
        {
            WeightValues lightWeight(1.0f, 1.0f, 0.0f);

            auto firstScore = std::make_unique<StubConsideration>(HeavyWeight);
            auto secondScore = std::make_unique<StubConsideration>(lightWeight);

            auto neutralWhileRunning = std::make_unique<ConstantWeightFunction>();
            neutralWhileRunning->SetWeights(WeightValues::Neutral);
            auto whileRunning = std::make_unique<ExecutionHistoryConsideration>();
            whileRunning->SetTimeSource(*_timeSource);
            whileRunning->SetWhileRunningWeightFunction(std::move(neutralWhileRunning));

            auto firstOption = std::make_unique<StubOption>(
                MakeOwnedList<ConsiderationBase>(std::move(firstScore), std::move(whileRunning)),
                MakeOwnedList<ActionBase>());
            firstOption->SetName("First");
            auto secondOption = std::make_unique<StubOption>(MakeOwnedList<ConsiderationBase>(std::move(secondScore)),
                                                             MakeOwnedList<ActionBase>());
            secondOption->SetName("Second");

            FixedRandomSource zeroRoll(0.0f);
            auto reasoner = std::make_unique<DualUtilityReasoner>();
            reasoner->SetRandomSource(zeroRoll);
            reasoner->AddOption(std::move(firstOption));
            reasoner->AddOption(std::move(secondOption));

            std::unique_ptr<Brain> brain = BuildMonitoredBrain(std::move(reasoner));
            long long allocatedBytes = MeasureCycles(*brain);

            CHECK_MESSAGE(allocatedBytes == 0, "a warm decision cycle must not feed the collector");
        }

        TEST_CASE_FIXTURE(AllocationSpec, "RunsTransitioningCyclesWithoutAllocatingUnderAFilteringSink")
        {
            WeightValues comparableWeight(2.0f, 1.0f, 0.0f);

            NullLogSink filteringSink;
            auto pauseAction = std::make_unique<PauseAction>(Seconds::Zero);
            pauseAction->SetTimeSource(*_timeSource);
            pauseAction->SetLogSink(filteringSink);

            auto firstOption =
                std::make_unique<StubOption>(MakeOwnedList<ConsiderationBase>(std::make_unique<StubConsideration>(HeavyWeight)),
                                             MakeOwnedList<ActionBase>(std::move(pauseAction)));
            firstOption->SetName("First");
            auto secondOption = std::make_unique<StubOption>(
                MakeOwnedList<ConsiderationBase>(std::make_unique<StubConsideration>(comparableWeight)),
                MakeOwnedList<ActionBase>());
            secondOption->SetName("Second");

            Xoshiro128RandomSource seededRoll(7);
            auto reasoner = std::make_unique<DualUtilityReasoner>();
            reasoner->SetRandomSource(seededRoll);
            reasoner->SetLogSink(filteringSink);
            reasoner->AddOption(std::move(firstOption));
            reasoner->AddOption(std::move(secondOption));

            std::unique_ptr<Brain> brain = BuildMonitoredBrain(std::move(reasoner));
            long long allocatedBytes = MeasureCycles(*brain);

            CHECK_MESSAGE(allocatedBytes == 0, "a transitioning cycle with a filtering sink must not feed the collector");
        }

        TEST_CASE_FIXTURE(AllocationSpec, "WalksAWarmStoresEntriesWithoutAllocating")
        {
            const int entriesHeld = 4;

            StubDataStore store;
            store.SetBool("IsUnderFire", false);
            store.SetFloat("Health", 0.5f);
            store.SetInt("AmmoCount", 7);
            store.SetString("Side", "Enemy");

            int entriesRead = 0;
            long long allocatedBytes = MeasureEntryWalks(store, entriesRead);

            CHECK_MESSAGE(entriesRead == entriesHeld * MeasuredCycles, "every measured walk reads every entry");
            CHECK_MESSAGE(allocatedBytes == 0,
                          ("walking " + std::to_string(entriesRead) + " entries must not feed the collector"));
        }

        TEST_CASE_FIXTURE(AllocationSpec, "AsksARegionThatFollowsATargetWithoutAllocating")
        {
            const int answersPerPass = 2;

            Vector3 lookoutPosition(50.0f, 0.0f, 50.0f);

            Contact lookout;
            lookout.SetName("Lookout");
            lookout.SetPosition(lookoutPosition);

            StubDataStore store;
            // Port only: the list the C# makes inline, named here since the store refers to it.
            std::vector<EntityBase*> contacts = {&lookout};
            store.SetEntityList("Contacts", contacts);

            auto lookoutTarget = std::make_unique<ByNameTarget>();
            lookoutTarget->SetDataStore(&store);
            lookoutTarget->SetListName("Contacts");
            lookoutTarget->SetEntityName("Lookout");

            // A cube 2 on a side around the hull's own origin, which the target carries to the lookout.
            Vector3 towardNegativeX(-1.0f, 0.0f, 0.0f);
            Vector3 towardPositiveX(1.0f, 0.0f, 0.0f);
            Vector3 towardNegativeY(0.0f, -1.0f, 0.0f);
            Vector3 towardPositiveY(0.0f, 1.0f, 0.0f);
            Vector3 towardNegativeZ(0.0f, 0.0f, -1.0f);
            Vector3 towardPositiveZ(0.0f, 0.0f, 1.0f);

            Plane leftWall(towardNegativeX, 1.0f);
            Plane rightWall(towardPositiveX, 1.0f);
            Plane floor(towardNegativeY, 1.0f);
            Plane ceiling(towardPositiveY, 1.0f);
            Plane nearWall(towardNegativeZ, 1.0f);
            Plane farWall(towardPositiveZ, 1.0f);

            Xoshiro128RandomSource seededRoll(7);
            ConvexHullRegion hull;
            hull.SetOriginTarget(std::move(lookoutTarget));
            hull.SetRandomSource(seededRoll);
            hull.AddPlane(leftWall);
            hull.AddPlane(rightWall);
            hull.AddPlane(floor);
            hull.AddPlane(ceiling);
            hull.AddPlane(nearWall);
            hull.AddPlane(farWall);

            int answersInside = 0;
            long long allocatedBytes = MeasureRegionQueries(hull, lookoutPosition, answersInside);

            CHECK_MESSAGE(answersInside == answersPerPass * MeasuredCycles,
                          "every measured pass holds the lookout's position and finds a sample");
            CHECK_MESSAGE(allocatedBytes == 0,
                          ("answering " + std::to_string(answersInside) +
                           " questions of a following region must not feed the collector"));
        }

        TEST_CASE_FIXTURE(AllocationSpec, "AsksASectorThatFollowsATargetWithoutAllocating")
        {
            const int answersPerPass = 2;

            Vector3 lookoutPosition(50.0f, 0.0f, 50.0f);

            Contact lookout;
            lookout.SetName("Lookout");
            lookout.SetPosition(lookoutPosition);

            StubDataStore store;
            // Port only: the list the C# makes inline, named here since the store refers to it.
            std::vector<EntityBase*> contacts = {&lookout};
            store.SetEntityList("Contacts", contacts);

            auto lookoutTarget = std::make_unique<ByNameTarget>();
            lookoutTarget->SetDataStore(&store);
            lookoutTarget->SetListName("Contacts");
            lookoutTarget->SetEntityName("Lookout");

            Xoshiro128RandomSource seededRoll(7);
            // The target carries the sector's Origin, where its two straight sides meet, to the lookout.
            SectorRegion fieldOfView;
            fieldOfView.SetAngle(60.0f);
            fieldOfView.SetRange(20.0f);
            fieldOfView.SetHalfHeight(1.5f);
            fieldOfView.SetOriginTarget(std::move(lookoutTarget));
            fieldOfView.SetRandomSource(seededRoll);

            int answersInside = 0;
            long long allocatedBytes = MeasureRegionQueries(fieldOfView, lookoutPosition, answersInside);

            CHECK_MESSAGE(answersInside == answersPerPass * MeasuredCycles,
                          "every measured pass holds the lookout's position and finds a sample");
            CHECK_MESSAGE(allocatedBytes == 0,
                          ("answering " + std::to_string(answersInside) +
                           " questions of a following sector must not feed the collector"));
        }

        TEST_CASE_FIXTURE(AllocationSpec, "CombinesAGroupWithoutAllocating")
        {
            const float addendsPerCalculation = 3.0f;

            auto first = std::make_unique<StubConsideration>(WeightValues(1.0f, 1.0f, 0.0f));
            auto second = std::make_unique<StubConsideration>(WeightValues(2.0f, 1.0f, 0.0f));
            RecordingGroupConsideration group(MakeOwnedList<ConsiderationBase>(std::move(first), std::move(second)));

            float addendsRead = 0.0f;
            long long allocatedBytes = MeasureGroupCalculations(group, addendsRead);

            CHECK_MESSAGE(addendsRead == addendsPerCalculation * MeasuredCycles,
                          "every measured calculation reads both addends by index");
            CHECK_MESSAGE(allocatedBytes == 0,
                          ("combining a group whose rule read " + Gaia::Core::Porting::FormatInvariant(addendsRead) +
                           " in addends must not feed the collector"));
        }

        TEST_CASE_FIXTURE(AllocationSpec, "RunsACycleOfGroupsUnderOrAndNotWithoutAllocating")
        {
            auto enemyVisible = std::make_unique<StubConsideration>(WeightValues(3.0f, 1.0f, 1.0f));
            auto heardShot = std::make_unique<StubConsideration>(WeightValues(2.0f, 1.0f, 2.0f));
            auto tookDamage = std::make_unique<StubConsideration>(WeightValues(4.0f, 0.0f, 9.0f));
            auto ownedAnyThreat = std::make_unique<GroupConsideration>(
                MakeOwnedList<ConsiderationBase>(std::move(enemyVisible), std::move(heardShot), std::move(tookDamage)));
            ownedAnyThreat->SetBooleanOperator(BooleanOperator::Or);
            ownedAnyThreat->SetRankOperator(RankOperator::Sum);
            GroupConsideration* anyThreat = ownedAnyThreat.get();

            auto ownedCalm = std::make_unique<GroupConsideration>(
                MakeOwnedList<ConsiderationBase>(std::make_unique<StubConsideration>(WeightValues::Vetoed)));
            ownedCalm->SetBooleanOperator(BooleanOperator::Not);
            ownedCalm->SetRankOperator(RankOperator::Min);
            GroupConsideration* calm = ownedCalm.get();

            auto threatened = std::make_unique<StubOption>(MakeOwnedList<ConsiderationBase>(std::move(ownedAnyThreat)),
                                                           MakeOwnedList<ActionBase>());
            threatened->SetName("Threatened");
            auto resting = std::make_unique<StubOption>(MakeOwnedList<ConsiderationBase>(std::move(ownedCalm)),
                                                        MakeOwnedList<ActionBase>());
            resting->SetName("Resting");

            FixedRandomSource zeroRoll(0.0f);
            auto reasoner = std::make_unique<DualUtilityReasoner>();
            reasoner->SetRandomSource(zeroRoll);
            reasoner->AddOption(std::move(threatened));
            reasoner->AddOption(std::move(resting));

            std::unique_ptr<Brain> brain = BuildMonitoredBrain(std::move(reasoner));
            long long allocatedBytes = MeasureCycles(*brain);

            CHECK_MESSAGE(anyThreat->GetWeights() == WeightValues(5.0f, 1.0f, 3.0f),
                          "the Or group combined the two threats that allow, its ranks summed");
            CHECK_MESSAGE(calm->GetWeights().GetMultiplier() == 1.0f, "the Not group turned its vetoing consideration");
            CHECK_MESSAGE(allocatedBytes == 0,
                          "a warm cycle of groups under Or with Sum and Not with Min must not feed the collector");
        }

        // Port only: no C# twin. The guard GuardSpec builds, held in each of its steady states, patrolling, walking to a
        // noise long after it faded with all of its rank retained, and fighting, makes no call to operator new across a
        // thousand cycles of each. Each window covers every consideration the guard holds, the execution history, the
        // screening, the roll and the selected action's update. The walking and fighting windows also cover the
        // sensor's blackboard write and the float sequence; the patrol window, with no noise heard, covers the
        // missing-variable path instead.
        TEST_CASE_FIXTURE(AllocationSpec, "RunsASteadyGuardCycleWithoutAllocating")
        {
            RecordingLogSink logSink;
            std::unique_ptr<CountingGuard> guard = BuildCountingGuard(logSink);
            guard->InvestigateHistory->SetRankRetentionFactor(1.0f);

            std::size_t patrolAllocations = MeasureGuardCycles(*guard);
            int patrolUpdates = guard->Patrol->GetUpdateCount();

            guard->NoiseHeardTime = _timeSource->GetCurrentTime();
            std::size_t investigateAllocations = MeasureGuardCycles(*guard);
            int investigateUpdates = guard->Investigate->GetUpdateCount();

            StubEntity intruder("Intruder");
            guard->Threats.push_back(&intruder);
            std::size_t fightAllocations = MeasureGuardCycles(*guard);
            int fightUpdates = guard->Fight->GetUpdateCount();

            CHECK_MESSAGE(patrolUpdates == WarmUpCycles + MeasuredCycles, "the guard patrolled every cycle");
            CHECK_MESSAGE(investigateUpdates == WarmUpCycles + MeasuredCycles, "the guard kept walking every cycle");
            CHECK_MESSAGE(fightUpdates == WarmUpCycles + MeasuredCycles, "the guard fought every cycle");
            CHECK_MESSAGE(patrolAllocations == 0, "a patrolling guard's cycle must not allocate");
            CHECK_MESSAGE(investigateAllocations == 0, "a walking guard's cycle must not allocate");
            CHECK_MESSAGE(fightAllocations == 0, "a fighting guard's cycle must not allocate");
        }
    }
}

#include <doctest.h>

#include <Brains/Brain.h>
#include <Factories/FactorySet.h>
#include <Factories/GaiaLoader.h>
#include <Helpers/RecordingLogSink.h>
#include <Porting/Invariant.h>
#include <Porting/Numbers.h>
#include <Services/Diagnostics/BrainMonitor.h>
#include <Services/Diagnostics/DecisionCycle.h>
#include <Services/Diagnostics/DecisionHistory.h>
#include <Services/Diagnostics/DecisionRecord.h>
#include <Services/Diagnostics/MonitorSettings.h>
#include <Services/Diagnostics/ReasonerMonitor.h>
#include <Services/Log/ILogSink.h>
#include <Services/Random/Xoshiro128RandomSource.h>
#include <Services/Time/ManualTimeSource.h>
#include <Services/Time/Seconds.h>
#include <Specifications/SpecificationNode.h>
#include <Strings/AiStringTable.h>

#include <memory>
#include <string>
#include <string_view>
#include <tuple>
#include <vector>

namespace Gaia::Core::Tests::Integration
{
    using Gaia::Core::Brains::Brain;
    using Gaia::Core::Factories::FactorySet;
    using Gaia::Core::Factories::GaiaLoader;
    using Gaia::Core::Services::Diagnostics::BrainMonitor;
    using Gaia::Core::Services::Diagnostics::DecisionCycle;
    using Gaia::Core::Services::Diagnostics::DecisionHistory;
    using Gaia::Core::Services::Diagnostics::DecisionRecord;
    using Gaia::Core::Services::Diagnostics::MonitorSettings;
    using Gaia::Core::Services::Diagnostics::ReasonerMonitor;
    using Gaia::Core::Services::Log::ILogSink;
    using Gaia::Core::Services::Random::Xoshiro128RandomSource;
    using Gaia::Core::Services::Time::ManualTimeSource;
    using Gaia::Core::Services::Time::Seconds;
    using Gaia::Core::Specifications::SpecificationNode;
    using Gaia::Core::Strings::AiStringTable;
    using Helpers::RecordingLogSink;

    /// <summary>
    ///     Covers the reproducibility contract end to end. The same seed, the same clock, the same configuration and the
    ///     same load order produce the same recorded decisions, cycle for cycle, at every level of the tree.
    /// </summary>
    /// <remarks>
    ///     <para>
    ///         Every run gets a loader, a seeded source, a manual clock and monitor settings of its own, and the runs that
    ///         should match are compared monitor for monitor through <see cref="BrainMonitor.GetReasonerMonitors" />. With
    ///         monitor settings, the loader attaches a brain monitor to each brain it loads, and that monitor gives every
    ///         reasoner in the tree a monitor of its own, so the nested reasoner's rolls are compared too, where a monitor set
    ///         by hand on the root reasoner would record the root's rolls alone.
    ///     </para>
    ///     <para>
    ///         The brain rolls every cycle, a dual utility reasoner choosing by weight between two tuned options, and the
    ///         lighter of them runs a nested dual utility reasoner of its own. Both draw from the one stream the load derived
    ///         for the brain, interleaved, so a draw that one run makes and the other does not offsets every later roll in
    ///         that run and separates the histories within a few cycles. A change to the generator itself alters every run
    ///         alike, and <see cref="Services.Random.Xoshiro128RandomSourceSpec" /> catches that instead.
    ///     </para>
    /// </remarks>
    class DeterminismSpec
    {
    public:
        // Port only: the destructor, which points the string table back at the sink it held before the fixture, since
        // every loader a run makes points it at a sink the fixture frees. In C# the collector keeps that sink alive.
        ~DeterminismSpec()
        {
            AiStringTable::SetLogSink(_standingStringTableSink);
        }

    protected:
        static constexpr int Cycles = 100;

        static constexpr int SharedSeed = 99;

        static inline const Seconds CycleTime = Seconds(1.0f / 60.0f);

        static constexpr std::string_view Snippet =
            "<Brain>\n"
            "    <Reasoner Type=\"DualUtility\">\n"
            "        <Option Type=\"ConsiderationAndAction\" Name=\"Graze\">\n"
            "            <Consideration Type=\"Tuning\" Addend=\"3\"/>\n"
            "        </Option>\n"
            "        <Option Type=\"ConsiderationAndAction\" Name=\"Wander\">\n"
            "            <Consideration Type=\"Tuning\" Addend=\"1\"/>\n"
            "            <Action Type=\"Subreasoner\" Name=\"PickADirection\">\n"
            "                <Reasoner Type=\"DualUtility\">\n"
            "                    <Option Type=\"ConsiderationAndAction\" Name=\"Left\">\n"
            "                        <Consideration Type=\"Tuning\" Addend=\"1\"/>\n"
            "                    </Option>\n"
            "                    <Option Type=\"ConsiderationAndAction\" Name=\"Right\">\n"
            "                        <Consideration Type=\"Tuning\" Addend=\"1\"/>\n"
            "                    </Option>\n"
            "                </Reasoner>\n"
            "            </Action>\n"
            "        </Option>\n"
            "    </Reasoner>\n"
            "</Brain>";

        // Port only: what each run makes that its brain reads, and the brains themselves, kept until the fixture ends. A
        // brain owns the monitor a run hands back, so the brain must outlive the test's reads of it, and it reads its clock
        // and its sink while it lives. In C# the collector keeps all of them alive. The brains are declared after the clocks
        // and the sinks, so they are freed before them.
        std::vector<std::unique_ptr<ManualTimeSource>> _timeSources;
        std::vector<std::unique_ptr<RecordingLogSink>> _logSinks;
        std::vector<std::unique_ptr<Brain>> _brains;

        // Port only: the sink the string table held before the fixture, which the destructor puts back.
        ILogSink& _standingStringTableSink = AiStringTable::GetLogSink();

        /// <summary>Asserts the two runs recorded the same decisions, reasoner for reasoner and cycle for cycle.</summary>
        /// <remarks>
        ///     The structural counts are asserted before the contents, so a run that built a different tree or recorded a
        ///     different number of cycles says so rather than failing somewhere inside a comparison.
        /// </remarks>
        static void AssertRunsMatch(const BrainMonitor& first, const BrainMonitor& second)
        {
            // Port: an assert outside Assert.Multiple, which ends the C# test when it fails, is a REQUIRE where what
            // follows would read past the second list.
            REQUIRE_MESSAGE(first.GetReasonerMonitors().size() == second.GetReasonerMonitors().size(),
                            "the two runs built different trees");

            for (int index = 0; index < static_cast<int>(first.GetReasonerMonitors().size()); index++)
            {
                ReasonerMonitor& firstMonitor = *first.GetReasonerMonitors()[static_cast<std::size_t>(index)];
                ReasonerMonitor& secondMonitor = *second.GetReasonerMonitors()[static_cast<std::size_t>(index)];
                DecisionHistory& firstHistory = firstMonitor.GetHistory();
                DecisionHistory& secondHistory = secondMonitor.GetHistory();
                std::string where = firstMonitor.GetPath().length() == 0 ? "the root reasoner" : firstMonitor.GetPath();

                CHECK_MESSAGE(firstHistory.GetCycleCount() == secondHistory.GetCycleCount(),
                              (where + " recorded a different number of cycles"));

                for (int cyclesBack = 0; cyclesBack < firstHistory.GetCycleCount(); cyclesBack++)
                {
                    DecisionCycle firstCycle = firstHistory.GetCycleFromNewest(cyclesBack);
                    DecisionCycle secondCycle = secondHistory.GetCycleFromNewest(cyclesBack);

                    CHECK(firstCycle.GetCycleIndex() == secondCycle.GetCycleIndex());
                    CHECK_MESSAGE(firstCycle.GetRoll() == secondCycle.GetRoll(),
                                  (where + " rolls diverged at cyclesBack " + Porting::FormatInvariant(cyclesBack)));
                    CHECK_MESSAGE(firstCycle.GetSelectedName() == secondCycle.GetSelectedName(),
                                  (where + " selections diverged at cyclesBack " + Porting::FormatInvariant(cyclesBack)));
                    CHECK(firstCycle.GetRecordCount() == secondCycle.GetRecordCount());

                    for (int optionIndex = 0; optionIndex < firstCycle.GetRecordCount(); optionIndex++)
                    {
                        DecisionRecord firstRecord = firstHistory.GetRecordFromNewest(cyclesBack, optionIndex);
                        DecisionRecord secondRecord = secondHistory.GetRecordFromNewest(cyclesBack, optionIndex);

                        CHECK(firstRecord.GetOptionName() == secondRecord.GetOptionName());
                        CHECK(firstRecord.GetRank() == secondRecord.GetRank());
                        CHECK(firstRecord.GetWeight() == secondRecord.GetWeight());
                        CHECK(firstRecord.PassedScreening() == secondRecord.PassedScreening());
                    }
                }
            }
        }

        /// <summary>
        ///     Loads the snippet through a new loader, clock, seeded source and sink, runs the fixed cycle count, and hands
        ///     back the brain's monitor.
        /// </summary>
        // Port: not static, since the clock, the sink and the brain go into the fixture's members, and the monitor is
        // handed back by reference to the one the brain owns.
        BrainMonitor& RunOnce()
        {
            ManualTimeSource& timeSource = *_timeSources.emplace_back(std::make_unique<ManualTimeSource>());
            Xoshiro128RandomSource randomSource(SharedSeed);
            RecordingLogSink& logSink = *_logSinks.emplace_back(std::make_unique<RecordingLogSink>());

            // Port: the factory set the C# makes inline is a named local, since the loader holds it by address.
            FactorySet factories;
            GaiaLoader loader(factories, timeSource, &randomSource, &logSink);
            loader.SetDiagnostics(MonitorSettings());

            // Port only: the local the C# declares inside the call as out Brain? brain.
            std::unique_ptr<Brain> brain;
            loader.TryLoadBrain(Snippet, "determinism.xml", brain);

            REQUIRE(brain != nullptr);
            brain->Enable();

            for (int cycle = 0; cycle < Cycles; cycle++)
            {
                timeSource.Advance(CycleTime);
                brain->Update();
            }

            REQUIRE(brain->GetMonitor() != nullptr);
            BrainMonitor& monitor = *brain->GetMonitor();
            _brains.push_back(std::move(brain));
            return monitor;
        }

        /// <summary>Loads two brains from one parsed tree and one master seed, runs both, and hands back their monitors.</summary>
        /// <remarks>
        ///     Neither brain is loaded for an actor, so neither takes a name-derived seed. Each is seeded from the master's
        ///     next value instead, which makes its stream a function of the master seed and its place in the load order. Loading
        ///     the pair again in that order reproduces both brains, and the second load leaves the first brain's rolls untouched,
        ///     because each brain runs on a source of its own seeded from the master rather than drawing from the master itself.
        /// </remarks>
        // Port: not static, as RunOnce is not, and the pair is a tuple of references to the monitors the brains own.
        std::tuple<BrainMonitor&, BrainMonitor&> RunFleetOnce()
        {
            ManualTimeSource& timeSource = *_timeSources.emplace_back(std::make_unique<ManualTimeSource>());
            Xoshiro128RandomSource masterStream(SharedSeed);
            RecordingLogSink& logSink = *_logSinks.emplace_back(std::make_unique<RecordingLogSink>());

            // Port: the factory set the C# makes inline is a named local, since the loader holds it by address.
            FactorySet factories;
            GaiaLoader loader(factories, timeSource, &masterStream, &logSink);
            loader.SetDiagnostics(MonitorSettings());

            // Port only: the local the C# declares inside the call as out SpecificationNode? root.
            std::shared_ptr<SpecificationNode> root;
            loader.TryParse(Snippet, "determinism.xml", root);

            REQUIRE(root != nullptr);
            // Port only: the local the C# declares inside the call as out Brain? firstBrain.
            std::unique_ptr<Brain> firstBrain;
            loader.TryLoadBrain(*root, firstBrain);
            // Port only: the local the C# declares inside the call as out Brain? secondBrain.
            std::unique_ptr<Brain> secondBrain;
            loader.TryLoadBrain(*root, secondBrain);

            REQUIRE(firstBrain != nullptr);
            firstBrain->Enable();
            REQUIRE(secondBrain != nullptr);
            secondBrain->Enable();

            for (int cycle = 0; cycle < Cycles; cycle++)
            {
                timeSource.Advance(CycleTime);
                firstBrain->Update();
                secondBrain->Update();
            }

            REQUIRE(firstBrain->GetMonitor() != nullptr);
            REQUIRE(secondBrain->GetMonitor() != nullptr);
            std::tuple<BrainMonitor&, BrainMonitor&> monitors(*firstBrain->GetMonitor(), *secondBrain->GetMonitor());
            _brains.push_back(std::move(firstBrain));
            _brains.push_back(std::move(secondBrain));
            return monitors;
        }
    };

    TEST_SUITE("DeterminismSpec")
    {
        TEST_CASE_FIXTURE(DeterminismSpec, "RecordsTheSameDecisionsForTheSameSeedClockAndConfiguration")
        {
            BrainMonitor& firstRun = RunOnce();
            BrainMonitor& secondRun = RunOnce();

            // The nested reasoner runs only on the cycles its option is selected, so the fixture states what it covers
            // rather than leaving a silent pass when the nested history is empty.
            // Port: an assert outside Assert.Multiple, which ends the C# test when it fails, is a REQUIRE where what
            // follows reads the list it counts.
            REQUIRE_MESSAGE(firstRun.GetReasonerMonitors().size() == 2, "the walk reached the nested reasoner");
            CHECK(firstRun.GetReasonerMonitors()[1]->GetPath() == "Wander");
            CHECK_MESSAGE(firstRun.GetReasonerMonitors()[1]->GetHistory().GetCycleCount() > 0,
                          "the nested reasoner ran, so its rolls are under test");

            AssertRunsMatch(firstRun, secondRun);
        }

        TEST_CASE_FIXTURE(DeterminismSpec, "ReproducesAWholeFleetAndKeepsItsBrainsApart")
        {
            auto [firstRunA, firstRunB] = RunFleetOnce();
            auto [secondRunA, secondRunB] = RunFleetOnce();
            BrainMonitor& aloneA = RunOnce();

            DecisionHistory& firstA = firstRunA.GetReasonerMonitors()[0]->GetHistory();
            DecisionHistory& firstB = firstRunB.GetReasonerMonitors()[0]->GetHistory();
            DecisionHistory& alone = aloneA.GetReasonerMonitors()[0]->GetHistory();

            bool brainsDiverge = false;

            for (int cyclesBack = 0; cyclesBack < firstA.GetCycleCount() && !brainsDiverge; cyclesBack++)
            {
                brainsDiverge = !Porting::Equals(firstA.GetCycleFromNewest(cyclesBack).GetRoll(),
                                                 firstB.GetCycleFromNewest(cyclesBack).GetRoll());
            }

            AssertRunsMatch(firstRunA, secondRunA);
            AssertRunsMatch(firstRunB, secondRunB);

            for (int cyclesBack = 0; cyclesBack < firstA.GetCycleCount(); cyclesBack++)
            {
                // Two brains drawing in turn from one shared stream would differ from each other too, so the divergence
                // asserted below does not show that the first brain has a stream of its own. The comparison with the
                // run without a second brain does, since a stream shared with the second brain would change the first
                // brain's rolls.
                CHECK_MESSAGE(firstA.GetCycleFromNewest(cyclesBack).GetRoll() ==
                                  alone.GetCycleFromNewest(cyclesBack).GetRoll(),
                              ("loading a second brain changed the first brain's rolls at cyclesBack " +
                               Porting::FormatInvariant(cyclesBack)));
            }

            CHECK_MESSAGE(brainsDiverge == true, "two brains from one loader do not roll alike");
        }
    }
}

#include <doctest.h>

#include <Actions/ActionBase.h>
#include <Considerations/ConsiderationBase.h>
#include <Considerations/ExecutionHistoryConsideration.h>
#include <Considerations/TuningConsideration.h>
#include <Factories/AiCreationData.h>
#include <Helpers/LoadingSpecHelpers.h>
#include <Helpers/OwnedList.h>
#include <Helpers/RecordAction.h>
#include <Helpers/RecordingLogSink.h>
#include <Helpers/SpecSupport.h>
#include <Helpers/StubConsideration.h>
#include <Helpers/StubOption.h>
#include <Options/OptionBase.h>
#include <Reasoners/DualUtilityReasoner.h>
#include <Services/Random/FixedRandomSource.h>
#include <Services/Random/Xoshiro128RandomSource.h>
#include <Services/Diagnostics/DecisionCycle.h>
#include <Services/Diagnostics/DecisionHistory.h>
#include <Services/Diagnostics/DecisionRecord.h>
#include <Services/Diagnostics/MonitorSettings.h>
#include <Services/Diagnostics/ReasonerMonitor.h>
#include <Services/Time/ManualTimeSource.h>
#include <Strings/AiString.h>

#include <algorithm>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace Gaia::Core::Tests::Reasoners
{
    using namespace Gaia::Core::Reasoners;
    using Gaia::Core::Actions::ActionBase;
    using Gaia::Core::Considerations::ConsiderationBase;
    using Gaia::Core::Considerations::ExecutionHistoryConsideration;
    using Gaia::Core::Considerations::TuningConsideration;
    using Gaia::Core::Factories::AiCreationData;
    using Gaia::Core::Options::OptionBase;
    using Gaia::Core::Services::Diagnostics::DecisionCycle;
    using Gaia::Core::Services::Diagnostics::DecisionHistory;
    using Gaia::Core::Services::Diagnostics::DecisionRecord;
    using Gaia::Core::Services::Diagnostics::MonitorSettings;
    using Gaia::Core::Services::Diagnostics::ReasonerMonitor;
    using Gaia::Core::Services::Random::FixedRandomSource;
    using Gaia::Core::Services::Random::Xoshiro128RandomSource;
    using Gaia::Core::Services::Time::ManualTimeSource;
    using Gaia::Core::Strings::AiString;
    using Gaia::Core::WeightFunctions::WeightValues;
    using Helpers::GetPointers;
    using Helpers::LoadingSpecHelpers;
    using Helpers::MakeOwnedList;
    using Helpers::RecordAction;
    using Helpers::RecordingLogSink;
    using Helpers::StubConsideration;
    using Helpers::StubOption;
    using StringList = std::vector<std::string>;

    /// <summary>
    ///     Covers <see cref="DualUtilityReasoner" />'s four selection steps, which discard options with no weight, keep
    ///     only the highest rank tier, discard survivors that fall too far below the best weight, then choose among what is
    ///     left at random in proportion to weight.
    /// </summary>
    /// <remarks>
    ///     Each option's numbers come from a <see cref="StubConsideration" /> set by hand, and the random source is
    ///     fixed, so each test whose comment opens with a step number pins down that one step.
    ///     SelectsInProportionToWeightOverManyCycles instead draws its rolls from a seeded source and checks the share of many
    ///     cycles in which the heavier option is selected.
    /// </remarks>
    class DualUtilityReasonerSpec
    {
    public:
        DualUtilityReasonerSpec()
        {
            BuildReasoner();
        }

        void BuildReasoner()
        {
            _logSink = std::make_unique<RecordingLogSink>();
            _executed = std::make_unique<StringList>();

            _dualUtilityReasoner = std::make_unique<DualUtilityReasoner>();
            _dualUtilityReasoner->SetLogSink(*_logSink);
            _dualUtilityReasoner->Enable();

            // A roll of 0 always lands on the first surviving option. A test whose answer has to change when the step it
            // covers is skipped sets its own roll instead.
            _zeroRoll = std::make_unique<FixedRandomSource>(0.0f);
            _dualUtilityReasoner->SetRandomSource(*_zeroRoll);

            // A neutral TuningConsideration contributes nothing, but its presence stops EnsureTuningConsideration from
            // adding the default one with an addend of 1. That keeps each option's weight exactly what its
            // StubConsideration reports. An option owns its considerations, so each option holds a neutral tuning of
            // its own.
            auto firstNeutralTuning = std::make_unique<TuningConsideration>(WeightValues::Neutral);
            auto secondNeutralTuning = std::make_unique<TuningConsideration>(WeightValues::Neutral);

            auto firstConsideration = std::make_unique<StubConsideration>(WeightValues::Neutral);
            auto secondConsideration = std::make_unique<StubConsideration>(WeightValues::Neutral);
            _firstConsideration = firstConsideration.get();
            _secondConsideration = secondConsideration.get();

            auto firstRecordAction = std::make_unique<RecordAction>("First", *_executed, false);
            auto secondRecordAction = std::make_unique<RecordAction>("Second", *_executed, false);

            auto firstOption = std::make_unique<StubOption>(
                MakeOwnedList<ConsiderationBase>(std::move(firstConsideration), std::move(firstNeutralTuning)),
                MakeOwnedList<ActionBase>(std::move(firstRecordAction)));
            firstOption->SetName("First");
            auto secondOption = std::make_unique<StubOption>(
                MakeOwnedList<ConsiderationBase>(std::move(secondConsideration), std::move(secondNeutralTuning)),
                MakeOwnedList<ActionBase>(std::move(secondRecordAction)));
            secondOption->SetName("Second");
            _firstOption = firstOption.get();
            _secondOption = secondOption.get();

            _dualUtilityReasoner->AddOption(std::move(firstOption));
            _dualUtilityReasoner->AddOption(std::move(secondOption));

            _vetoedWithALargeAddend = WeightValues(50.0f, 0.0f, WeightValues::NoRank);

            _heavyWeight = WeightValues(3.0f, 1.0f, WeightValues::NoRank);
            _lightWeight = WeightValues(1.0f, 1.0f, WeightValues::NoRank);

            _highRankButLight = WeightValues(1.0f, 1.0f, 1.0f);
            _lowRankButHeavy = WeightValues(100.0f, 1.0f, 0.0f);
        }

    protected:
        std::unique_ptr<RecordingLogSink> _logSink;

        std::unique_ptr<StringList> _executed;

        // Port: the random source the fixture sets, which the reasoner only refers to.
        std::unique_ptr<FixedRandomSource> _zeroRoll;

        // Port only: the monitor and the roll the monitor tests attach to the fixture's reasoner, which the C# makes in a
        // local or inline. They are declared before the reasoner, so they outlive it.
        std::unique_ptr<ReasonerMonitor> _monitor;
        std::unique_ptr<FixedRandomSource> _threeQuartersRoll;

        std::unique_ptr<DualUtilityReasoner> _dualUtilityReasoner;

        // Port: the reasoner owns its options and they own their considerations, and the fixture keeps a pointer to
        // each to read it.
        StubConsideration* _firstConsideration = nullptr;
        StubConsideration* _secondConsideration = nullptr;

        StubOption* _firstOption = nullptr;
        StubOption* _secondOption = nullptr;

        WeightValues _vetoedWithALargeAddend;

        WeightValues _heavyWeight;
        WeightValues _lightWeight;

        WeightValues _highRankButLight;
        WeightValues _lowRankButHeavy;

        // Port only: Has.One.Contains, the count of entries holding the text.
        static long CountContaining(const RecordingLogSink& logSink, std::string_view text)
        {
            return static_cast<long>(std::count_if(logSink.GetEntries().begin(), logSink.GetEntries().end(),
                                                   [text](const std::string& entry)
                                                   { return entry.find(text) != std::string::npos; }));
        }

        /// <summary>
        ///     Runs two cycles of a reasoner whose First option is selected at rank 10 on the first and loses that rank
        ///     before the second, keeping only the given <see cref="ExecutionHistoryConsideration.RankRetentionFactor" /> of it
        ///     through its <see cref="ExecutionHistoryConsideration" />.
        /// </summary>
        void RunInertiaCycles(float rankRetentionFactor)
        {
            WeightValues rankTen(1.0f, 1.0f, 10.0f);
            WeightValues rankFive(1.0f, 1.0f, 5.0f);

            auto firstRank = std::make_unique<StubConsideration>(rankTen);
            auto secondRank = std::make_unique<StubConsideration>(rankFive);
            StubConsideration* firstRankRead = firstRank.get();

            ManualTimeSource timeSource;
            auto inertia = std::make_unique<ExecutionHistoryConsideration>();
            inertia->SetTimeSource(timeSource);
            inertia->SetRankRetentionFactor(rankRetentionFactor);

            auto firstAction = std::make_unique<RecordAction>("First", *_executed, false);
            auto secondAction = std::make_unique<RecordAction>("Second", *_executed, false);

            auto firstOption = std::make_unique<StubOption>(
                MakeOwnedList<ConsiderationBase>(std::move(firstRank), std::move(inertia)),
                MakeOwnedList<ActionBase>(std::move(firstAction)));
            auto secondOption = std::make_unique<StubOption>(MakeOwnedList<ConsiderationBase>(std::move(secondRank)),
                                                             MakeOwnedList<ActionBase>(std::move(secondAction)));

            FixedRandomSource zeroRoll(0.0f);
            DualUtilityReasoner reasoner;
            reasoner.SetRandomSource(zeroRoll);
            reasoner.AddOption(std::move(firstOption));
            reasoner.AddOption(std::move(secondOption));
            reasoner.Enable();

            reasoner.Update();

            firstRankRead->Set(WeightValues::Neutral);

            reasoner.Update();
        }
    };

    TEST_SUITE("DualUtilityReasonerSpec")
    {
        TEST_CASE_FIXTURE(DualUtilityReasonerSpec, "ReportsTheOptionsItChoosesAmongInTheOrderTheyWereAdded")
        {
            CHECK(GetPointers(_dualUtilityReasoner->GetOptions()) ==
                  std::vector<OptionBase*>{_firstOption, _secondOption});
        }

        TEST_CASE_FIXTURE(DualUtilityReasonerSpec, "SkipsOptionsThatAreVetoed")
        {
            // Step 1. A multiplier of 0 zeroes the weight no matter how large the addend is.
            _firstConsideration->Set(_vetoedWithALargeAddend);
            _secondConsideration->Set(_lightWeight);

            _dualUtilityReasoner->Update();

            CHECK(*_executed == StringList{"Second.Select", "Second.Update"});
        }

        TEST_CASE_FIXTURE(DualUtilityReasonerSpec, "SelectsNothingWhenEveryOptionIsVetoed")
        {
            _firstConsideration->Set(_vetoedWithALargeAddend);
            _secondConsideration->Set(_vetoedWithALargeAddend);

            _dualUtilityReasoner->Update();

            CHECK(_executed->empty());
            CHECK(_dualUtilityReasoner->GetSelectedOption() == nullptr);
            CHECK_MESSAGE(_dualUtilityReasoner->IsDone() == false,
                          "nothing eligible is not completion, since a scoring reasoner never runs out of work");
        }

        TEST_CASE_FIXTURE(DualUtilityReasonerSpec, "RollsNothingWhenEveryOptionIsVetoed")
        {
            // A seeded brain replays its run only while every cycle takes the same rolls. A source that took nothing rolls
            // next what an untouched source of the same seed rolls first.
            const int seed = 42;

            _firstConsideration->Set(_vetoedWithALargeAddend);
            _secondConsideration->Set(_vetoedWithALargeAddend);

            Xoshiro128RandomSource randomSource(seed);
            Xoshiro128RandomSource untouchedSource(seed);
            _dualUtilityReasoner->SetRandomSource(randomSource);

            _dualUtilityReasoner->Update();

            CHECK(randomSource.NextFloat() == untouchedSource.NextFloat());
            CHECK(_dualUtilityReasoner->GetLastDecisionRoll() == 0.0f);
        }

        TEST_CASE_FIXTURE(DualUtilityReasonerSpec, "IgnoresLowerRanksNoMatterHowMuchTheyWeigh")
        {
            // Step 2. Rank is a hard tier boundary, so the option weighing a hundred times more never gets considered.
            // The 0.5 roll is chosen so that the answer changes if this step is skipped. With rank elimination the total
            // weight is First's 1 and any roll selects First. Without it the total is 101, and a roll of 0.5 lands at
            // 50.5, inside Second's share.
            _firstConsideration->Set(_highRankButLight);
            _secondConsideration->Set(_lowRankButHeavy);

            FixedRandomSource middleRoll(0.5f);
            _dualUtilityReasoner->SetRandomSource(middleRoll);

            _dualUtilityReasoner->Update();

            CHECK(*_executed == StringList{"First.Select", "First.Update"});
        }

        TEST_CASE_FIXTURE(DualUtilityReasonerSpec, "DiscardsSurvivorsFarBelowTheBestWeight")
        {
            // Step 3. The 0.95 roll is chosen so that the answer changes if this step is skipped. With a
            // WeightScreeningFactor of 0.5, the threshold is 3 * 0.5 = 1.5, Second's weight of 1 is dropped, and the
            // total falls to 3. A roll of 0.95 lands at 2.85, inside First's share. Without
            // screening, Second survives, the total is 4, and the same roll lands at 3.8, which is Second's. A roll of 0
            // would take First either way and so would pass even if screening were deleted outright.
            _firstConsideration->Set(_heavyWeight);
            _secondConsideration->Set(_lightWeight);

            FixedRandomSource highRoll(0.95f);
            _dualUtilityReasoner->SetRandomSource(highRoll);
            _dualUtilityReasoner->SetWeightScreeningFactor(0.5f);

            _dualUtilityReasoner->Update();

            CHECK(*_executed == StringList{"First.Select", "First.Update"});
        }

        TEST_CASE_FIXTURE(DualUtilityReasonerSpec, "ChoosesOnlyAmongTheHeaviestOptionsWithAScreeningFactorOfOne")
        {
            // A factor of 1 puts the threshold at the best weight itself, so the heaviest option survives by meeting it
            // exactly. Second is the heavier, and without screening a roll of 0 would land on First.
            _firstConsideration->Set(_lightWeight);
            _secondConsideration->Set(_heavyWeight);

            _dualUtilityReasoner->SetWeightScreeningFactor(1.0f);

            _dualUtilityReasoner->Update();

            CHECK_MESSAGE(_dualUtilityReasoner->GetSelectedOption() == _secondOption, "a roll of 0");

            FixedRandomSource highRoll(0.99f);
            _dualUtilityReasoner->SetRandomSource(highRoll);

            _dualUtilityReasoner->Update();

            CHECK_MESSAGE(_dualUtilityReasoner->GetSelectedOption() == _secondOption, "a roll of 0.99");
        }

        TEST_CASE_FIXTURE(DualUtilityReasonerSpec, "LandsOnTheHeavierOptionForALowRoll")
        {
            // Step 4. Weights of 3 and 1 give a total of 4. A roll of 0 falls inside First's share of [0, 3).
            _firstConsideration->Set(_heavyWeight);
            _secondConsideration->Set(_lightWeight);

            _dualUtilityReasoner->Update();

            CHECK(*_executed == StringList{"First.Select", "First.Update"});
        }

        TEST_CASE_FIXTURE(DualUtilityReasonerSpec, "LandsOnTheLighterOptionForAHighRoll")
        {
            // Step 4 again. The same two options, so First owns the roll range [0, 3) and Second owns [3, 4). A roll of
            // 0.9 lands at 3.6, inside Second's share. A roll landing on either side of the boundary at 3 is what shows
            // selection walks the accumulated weights rather than taking the first candidate every time.
            _firstConsideration->Set(_heavyWeight);
            _secondConsideration->Set(_lightWeight);

            FixedRandomSource highRoll(0.9f);
            _dualUtilityReasoner->SetRandomSource(highRoll);

            _dualUtilityReasoner->Update();

            CHECK(*_executed == StringList{"Second.Select", "Second.Update"});
        }

        TEST_CASE_FIXTURE(DualUtilityReasonerSpec, "GivesARollOnABoundaryBetweenTwoOptionsToTheLaterOne")
        {
            // Two weights of 1 give First the roll range [0, 1) and Second [1, 2), and a roll of 0.5 lands at 1 exactly.
            // Which option a roll on a boundary goes to decides what a seeded brain replays.
            _firstConsideration->Set(_lightWeight);
            _secondConsideration->Set(_lightWeight);

            FixedRandomSource middleRoll(0.5f);
            _dualUtilityReasoner->SetRandomSource(middleRoll);

            _dualUtilityReasoner->Update();

            CHECK(*_executed == StringList{"Second.Select", "Second.Update"});
        }

        TEST_CASE_FIXTURE(DualUtilityReasonerSpec, "KeepsTheSameOptionSelectedAcrossCycles")
        {
            // Selection is re-run every cycle. With nothing changing and a fixed roll the same option is selected again, so
            // it is updated a second time rather than torn down and restarted.
            _firstConsideration->Set(_heavyWeight);
            _secondConsideration->Set(_lightWeight);

            _dualUtilityReasoner->Update();

            _dualUtilityReasoner->Update();

            CHECK(*_executed == StringList{
                                    // @formatter:off
                                    "First.Select", "First.Update",
                                    "First.Update",
                                    // @formatter:on
                                });
        }

        TEST_CASE_FIXTURE(DualUtilityReasonerSpec, "StaysWithARunningOptionThatKeepsEnoughOfItsRank")
        {
            // The Inertia pattern, cited on ExecutionHistoryConsideration. First won at rank 10 and
            // keeps six tenths of it while running, so when its own rank falls away it still sits above Second's 5.
            RunInertiaCycles(0.6f);

            CHECK(*_executed == StringList{
                                    // @formatter:off
                                    "First.Select", "First.Update",
                                    "First.Update",
                                    // @formatter:on
                                });
        }

        TEST_CASE_FIXTURE(DualUtilityReasonerSpec, "GivesUpARunningOptionThatKeepsTooLittleOfItsRank")
        {
            // Four tenths of 10 is 4, which no longer holds off Second's 5.
            RunInertiaCycles(0.4f);

            CHECK(*_executed == StringList{
                                    // @formatter:off
                                    "First.Select", "First.Update",
                                    "First.Deselect", "Second.Select", "Second.Update",
                                    // @formatter:on
                                });
        }

        TEST_CASE_FIXTURE(DualUtilityReasonerSpec, "SelectsInProportionToWeightOverManyCycles")
        {
            // Weights of 3 and 1 make First the selection in three cycles out of four. The seed rolls the same sequence on
            // every run and ten thousand cycles settle the share, which is what allows a band this narrow. A selection that
            // ignored weight would fail here. Always taking the heaviest option gives a share of 1, and choosing evenly
            // among the survivors gives 0.5.
            const int cycleCount = 10000;

            _firstConsideration->Set(_heavyWeight);
            _secondConsideration->Set(_lightWeight);

            Xoshiro128RandomSource seededSource(42);
            _dualUtilityReasoner->SetRandomSource(seededSource);

            int firstSelections = 0;

            for (int cycle = 0; cycle < cycleCount; cycle++)
            {
                _dualUtilityReasoner->Update();

                if (_dualUtilityReasoner->GetSelectedOption() == _firstOption)
                {
                    firstSelections++;
                }
            }

            double firstShare = static_cast<double>(firstSelections) / cycleCount;

            CHECK((firstShare >= 0.73 && firstShare <= 0.77));
        }

        TEST_CASE_FIXTURE(DualUtilityReasonerSpec, "RecordsEachCyclesDecisionWhenAMonitorIsAttached")
        {
            // Port: the monitor is held in the fixture, which keeps it alive longer than the reasoner.
            _monitor = std::make_unique<ReasonerMonitor>(MonitorSettings());
            ReasonerMonitor& monitor = *_monitor;
            _dualUtilityReasoner->SetMonitor(&monitor);
            DecisionHistory& history = monitor.GetHistory();

            _firstConsideration->Set(_heavyWeight);
            _secondConsideration->Set(_vetoedWithALargeAddend);
            _threeQuartersRoll = std::make_unique<FixedRandomSource>(0.75f);
            _dualUtilityReasoner->SetRandomSource(*_threeQuartersRoll);

            _dualUtilityReasoner->Update();

            DecisionCycle cycle = history.GetCycleFromNewest(0);
            DecisionRecord first = history.GetRecordFromNewest(0, 0);
            DecisionRecord second = history.GetRecordFromNewest(0, 1);

            AiString firstName = "First";
            AiString secondName = "Second";

            CHECK(history.GetCycleCount() == 1);
            CHECK(cycle.GetSelectedName() == firstName);
            CHECK(cycle.GetRecordCount() == 2);
            CHECK_MESSAGE(cycle.GetRoll() == 0.75f, "the roll that decided the cycle is recorded, not the reset value");
            CHECK(first.GetOptionName() == firstName);
            CHECK(first.GetWeight() == 3.0f);
            CHECK(first.PassedScreening() == true);
            CHECK(second.GetOptionName() == secondName);
            CHECK_MESSAGE(second.GetWeight() == 0.0f, "a veto zeroes the weight before screening ever looks");
        }

        TEST_CASE_FIXTURE(DualUtilityReasonerSpec, "WarnsOnceWhenItHoldsMoreOptionsThanItsMonitorRecords")
        {
            // The fixture's two options and seven more put the reasoner one past a history's capacity of eight. A
            // filler option needs no considerations of its own, since StubOption gives it the default tuning.
            for (int filler = 1; filler <= 7; filler++)
            {
                auto fillerOption = std::make_unique<StubOption>(MakeOwnedList<ConsiderationBase>(),
                                                                 MakeOwnedList<ActionBase>());
                fillerOption->SetName("Filler" + std::to_string(filler));
                _dualUtilityReasoner->AddOption(std::move(fillerOption));
            }

            _monitor = std::make_unique<ReasonerMonitor>(MonitorSettings());
            _dualUtilityReasoner->SetMonitor(_monitor.get());

            _dualUtilityReasoner->Update();
            _dualUtilityReasoner->Update();

            CHECK_MESSAGE(CountContaining(*_logSink, "the decision history records 8 of 9 options") == 1,
                          "a second cycle with the same options does not repeat the warning");
        }

        TEST_CASE_FIXTURE(DualUtilityReasonerSpec, "RefusesAScreeningFactorOutsideZeroToOne")
        {
            const std::string_view snippet = "<Reasoner Type=\"DualUtility\" WeightScreeningFactor=\"1.5\"/>";
            // Port: the parsed snippet holds the root and the factories the creation data points at, here and below.
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;

            DualUtilityReasoner loaded;

            CHECK(loaded.Init(creationData) == false);
            CHECK(_logSink->GetEntries() ==
                  StringList{
                      "Error guard.xml Line 1, the Reasoner element's WeightScreeningFactor is not between 0 and 1, it reads \"1.5\"",
                  });
        }

        TEST_CASE_FIXTURE(DualUtilityReasonerSpec, "RefusesAScreeningFactorThatIsNotANumber")
        {
            const std::string_view snippet = "<Reasoner Type=\"DualUtility\" WeightScreeningFactor=\"most\"/>";
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;

            DualUtilityReasoner loaded;

            CHECK(loaded.Init(creationData) == false);
            CHECK(_logSink->GetEntries() ==
                  StringList{
                      "Error guard.xml Line 1, the Reasoner element's WeightScreeningFactor is not a number, it reads \"most\"",
                  });
        }

        TEST_CASE_FIXTURE(DualUtilityReasonerSpec, "LoadsItsScreeningFactorAndRandomSource")
        {
            const std::string_view snippet = "<Reasoner Type=\"DualUtility\" WeightScreeningFactor=\"0.6\"/>";
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;

            FixedRandomSource randomSource(0.5f);
            creationData.SetRandomSource(randomSource);

            DualUtilityReasoner loaded;

            CHECK(loaded.Init(creationData) == true);
            CHECK(loaded.GetWeightScreeningFactor() == 0.6f);
            CHECK(&loaded.GetRandomSource() == &randomSource);
            CHECK(_logSink->GetEntries().empty());
        }

        TEST_CASE_FIXTURE(DualUtilityReasonerSpec, "LoadsAScreeningFactorOfZeroAndOfOne")
        {
            // The two ends of the range loading accepts. 0 screens out nothing, and 1 keeps the best weight alone.
            const std::string_view noScreeningSnippet = "<Reasoner Type=\"DualUtility\" WeightScreeningFactor=\"0\"/>";
            const std::string_view bestAloneSnippet = "<Reasoner Type=\"DualUtility\" WeightScreeningFactor=\"1\"/>";
            LoadingSpecHelpers::LoadedSnippet noScreeningParsed =
                LoadingSpecHelpers::ParseForLoad(noScreeningSnippet, *_logSink);
            LoadingSpecHelpers::LoadedSnippet bestAloneParsed = LoadingSpecHelpers::ParseForLoad(bestAloneSnippet, *_logSink);
            AiCreationData& noScreeningData = noScreeningParsed.CreationData;
            AiCreationData& bestAloneData = bestAloneParsed.CreationData;

            DualUtilityReasoner screensNothing;
            DualUtilityReasoner keepsTheBestAlone;

            CHECK(screensNothing.Init(noScreeningData) == true);
            CHECK(screensNothing.GetWeightScreeningFactor() == 0.0f);
            CHECK(keepsTheBestAlone.Init(bestAloneData) == true);
            CHECK(keepsTheBestAlone.GetWeightScreeningFactor() == 1.0f);
            CHECK(_logSink->GetEntries().empty());
        }
    }
}

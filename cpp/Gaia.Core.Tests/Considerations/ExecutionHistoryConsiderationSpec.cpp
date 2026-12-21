#include <doctest.h>

#include <Actions/ActionBase.h>
#include <Considerations/ConsiderationBase.h>
#include <Considerations/ExecutionHistoryConsideration.h>
#include <Factories/AiCreationData.h>
#include <Factories/FactorySet.h>
#include <Helpers/LoadingSpecHelpers.h>
#include <Helpers/OwnedList.h>
#include <Helpers/RecordAction.h>
#include <Helpers/RecordingLogSink.h>
#include <Helpers/RecordingWeightFunction.h>
#include <Helpers/SpecSupport.h>
#include <Helpers/StubConsideration.h>
#include <Helpers/StubOption.h>
#include <Services/Time/ManualTimeSource.h>
#include <Services/Time/Seconds.h>

#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace Gaia::Core::Tests::Considerations
{
    using namespace Gaia::Core::Considerations;
    using Gaia::Core::Actions::ActionBase;
    using Gaia::Core::Factories::AiCreationData;
    using Gaia::Core::Services::Time::ManualTimeSource;
    using Gaia::Core::Services::Time::Seconds;
    using Gaia::Core::WeightFunctions::WeightValues;
    using Helpers::LoadingSpecHelpers;
    using Helpers::MakeOwnedList;
    using Helpers::RecordAction;
    using Helpers::RecordingLogSink;
    using Helpers::RecordingWeightFunction;
    using Helpers::StringList;
    using Helpers::StubConsideration;
    using Helpers::StubOption;

    /// <summary>
    ///     Covers which of <see cref="ExecutionHistoryConsideration" />'s four weight functions answers in each state,
    ///     and the configuration patterns built from them.
    /// </summary>
    /// <remarks>
    ///     <para>
    ///         Each case has a weight function of its own, so the spec asserts which one answered rather than inferring it
    ///         from the values. The clock is a <see cref="ManualTimeSource" />, so every elapsed time is exact.
    ///     </para>
    ///     <para>
    ///         The cited paper names the configurations these functions build, Is Done, Commit, Inertia, Cooldown and Do
    ///         Once. Each is named in a comment on a test that shows it, Cooldown and Do Once on
    ///         HandsTheTimeSinceDeselectionToTheSinceLastRunFunction, the first of the three tests that assert the time since
    ///         deselection the SinceLastRunWeightFunction received.
    ///     </para>
    /// </remarks>
    /// <seealso>
    ///     Kevin Dill, Eugene Ray Pursel, Pat Garrity and Gino Fragomeni, "Design Patterns for the Configuration of
    ///     Utility-Based AI", I/ITSEC, 2012
    /// </seealso>
    class ExecutionHistoryConsiderationSpec
    {
    public:
        ExecutionHistoryConsiderationSpec()
        {
            BuildConsideration();
        }

        void BuildConsideration()
        {
            _timeSource = std::make_unique<ManualTimeSource>();
            _logSink = std::make_unique<RecordingLogSink>();

            _whileRunningWeights = WeightValues(1.0f, 1.0f, WeightValues::NoRank);
            _finishedWeights = WeightValues(2.0f, 1.0f, WeightValues::NoRank);
            _neverRunWeights = WeightValues(3.0f, 1.0f, WeightValues::NoRank);
            _sinceLastRunWeights = WeightValues(4.0f, 1.0f, WeightValues::NoRank);

            auto whileRunningWeightFunction = std::make_unique<RecordingWeightFunction>();
            whileRunningWeightFunction->SetResult(_whileRunningWeights);
            auto finishedWeightFunction = std::make_unique<RecordingWeightFunction>();
            finishedWeightFunction->SetResult(_finishedWeights);
            auto neverRunWeightFunction = std::make_unique<RecordingWeightFunction>();
            neverRunWeightFunction->SetResult(_neverRunWeights);
            auto sinceLastRunWeightFunction = std::make_unique<RecordingWeightFunction>();
            sinceLastRunWeightFunction->SetResult(_sinceLastRunWeights);

            _whileRunningWeightFunction = whileRunningWeightFunction.get();
            _finishedWeightFunction = finishedWeightFunction.get();
            _neverRunWeightFunction = neverRunWeightFunction.get();
            _sinceLastRunWeightFunction = sinceLastRunWeightFunction.get();

            auto consideration = std::make_unique<ExecutionHistoryConsideration>();
            consideration->SetTimeSource(*_timeSource);
            consideration->SetWhileRunningWeightFunction(std::move(whileRunningWeightFunction));
            consideration->SetFinishedWeightFunction(std::move(finishedWeightFunction));
            consideration->SetNeverRunWeightFunction(std::move(neverRunWeightFunction));
            consideration->SetSinceLastRunWeightFunction(std::move(sinceLastRunWeightFunction));
            _consideration = consideration.get();

            // The option the consideration belongs to, whose one action is still running until a test says otherwise.
            // A second consideration gives the option a rank, so there is something for RankRetentionFactor to keep.
            _optionRank = 10.0f;
            WeightValues rankWeights(0.0f, 1.0f, _optionRank);
            auto rankConsideration = std::make_unique<StubConsideration>(rankWeights);
            _rankConsideration = rankConsideration.get();

            _executed = std::make_unique<std::vector<std::string>>();
            auto action = std::make_unique<RecordAction>("Action", *_executed, false);
            _action = action.get();
            _option = std::make_unique<StubOption>(
                MakeOwnedList<ConsiderationBase>(std::move(consideration), std::move(rankConsideration)),
                MakeOwnedList<ActionBase>(std::move(action)));
        }

    protected:
        static inline const Seconds RunningTime = Seconds(5.0f);
        static inline const Seconds CooldownTime = Seconds(3.0f);

        std::unique_ptr<ManualTimeSource> _timeSource;
        std::unique_ptr<RecordingLogSink> _logSink;

        WeightValues _whileRunningWeights;
        WeightValues _finishedWeights;
        WeightValues _neverRunWeights;
        WeightValues _sinceLastRunWeights;

        // Port: the consideration owns its weight functions, the option owns the consideration and the action, and the
        // fixture keeps a pointer to each to read it.
        RecordingWeightFunction* _whileRunningWeightFunction = nullptr;
        RecordingWeightFunction* _finishedWeightFunction = nullptr;
        RecordingWeightFunction* _neverRunWeightFunction = nullptr;
        RecordingWeightFunction* _sinceLastRunWeightFunction = nullptr;

        ExecutionHistoryConsideration* _consideration = nullptr;

        float _optionRank = 0.0f;
        StubConsideration* _rankConsideration = nullptr;

        std::unique_ptr<std::vector<std::string>> _executed;
        RecordAction* _action = nullptr;
        std::unique_ptr<StubOption> _option;

        /// <summary>
        ///     Calculates the option before selecting it, the order a reasoner's update follows, so that the rank it is
        ///     selected at is the one its considerations report.
        /// </summary>
        void SelectTheOption()
        {
            _option->Calculate();
            _option->Select();
        }
    };

    TEST_SUITE("ExecutionHistoryConsiderationSpec")
    {
        TEST_CASE_FIXTURE(ExecutionHistoryConsiderationSpec, "ReportsTheFinishedValuesOnceItsOptionsActionsAreDone")
        {
            // The Is Done pattern. A FinishedWeightFunction that vetoes is how an option ends itself under a
            // RuleBasedReasoner or a DualUtilityReasoner, since neither reads an option's IsDone.
            SelectTheOption();
            _action->SetDone(true);

            _timeSource->Advance(RunningTime);

            _consideration->Calculate();

            CHECK(_consideration->GetWeights() == _finishedWeights);
            CHECK(_finishedWeightFunction->GetLastFloat() == RunningTime.GetValue());
            CHECK(_whileRunningWeightFunction->GetCalculationCount() == 0);
        }

        TEST_CASE_FIXTURE(ExecutionHistoryConsiderationSpec, "ReportsTheWhileRunningValuesUntilTheActionsAreDone")
        {
            SelectTheOption();

            _consideration->Calculate();

            CHECK(_consideration->GetWeights() == _whileRunningWeights);

            _action->SetDone(true);

            _consideration->Calculate();

            CHECK(_consideration->GetWeights() == _finishedWeights);
        }

        TEST_CASE_FIXTURE(ExecutionHistoryConsiderationSpec, "KeepsReportingTheWhileRunningValuesWithNoFinishedFunction")
        {
            // An option with no FinishedWeightFunction keeps running after its actions are done.
            _consideration->SetFinishedWeightFunction(nullptr);

            SelectTheOption();
            _action->SetDone(true);

            _consideration->Calculate();

            CHECK(_consideration->GetWeights() == _whileRunningWeights);
        }

        TEST_CASE_FIXTURE(ExecutionHistoryConsiderationSpec, "RecordsTheRankItsOptionWasSelectedAt")
        {
            SelectTheOption();

            CHECK(_consideration->GetRankWhenLastSelected() == _optionRank);
        }

        TEST_CASE_FIXTURE(ExecutionHistoryConsiderationSpec, "KeepsNoneOfTheSelectedRankByDefault")
        {
            SelectTheOption();

            _consideration->Calculate();

            CHECK(_consideration->GetWeights() == _whileRunningWeights);
        }

        TEST_CASE_FIXTURE(ExecutionHistoryConsiderationSpec, "KeepsAPortionOfTheSelectedRankWhileRunning")
        {
            // The Inertia pattern. Half the rank holds off near equals but not something far more important.
            _consideration->SetRankRetentionFactor(0.5f);

            SelectTheOption();

            _consideration->Calculate();

            CHECK(_consideration->GetWeights().GetRank() == 5.0f);
            CHECK(_consideration->GetWeights().GetAddend() == _whileRunningWeights.GetAddend());
            CHECK(_consideration->GetWeights().GetMultiplier() == _whileRunningWeights.GetMultiplier());
        }

        TEST_CASE_FIXTURE(ExecutionHistoryConsiderationSpec, "KeepsTheWholeSelectedRankWhileRunning")
        {
            // The Commit pattern. The option keeps the whole rank it was selected at while it runs, so under a
            // DualUtilityReasoner no option of a lower rank can take its place while it stays eligible.
            _consideration->SetRankRetentionFactor(1.0f);

            SelectTheOption();

            _consideration->Calculate();

            CHECK(_consideration->GetWeights().GetRank() == _optionRank);
        }

        TEST_CASE_FIXTURE(ExecutionHistoryConsiderationSpec, "LeavesAHigherRankFromTheWhileRunningFunctionAlone")
        {
            WeightValues higherRank(1.0f, 1.0f, 20.0f);
            _whileRunningWeightFunction->SetResult(higherRank);
            _consideration->SetRankRetentionFactor(0.5f);

            SelectTheOption();

            _consideration->Calculate();

            CHECK(_consideration->GetWeights().GetRank() == 20.0f);
        }

        TEST_CASE_FIXTURE(ExecutionHistoryConsiderationSpec, "RetainsNothingFromAnOptionWithNoRank")
        {
            // A portion of a rank at or below zero would be higher than the rank itself, so nothing is kept.
            _rankConsideration->Set(WeightValues::Neutral);
            _consideration->SetRankRetentionFactor(1.0f);

            SelectTheOption();

            _consideration->Calculate();

            CHECK(_consideration->GetWeights() == _whileRunningWeights);
        }

        TEST_CASE_FIXTURE(ExecutionHistoryConsiderationSpec, "RetainsNothingFromAnOptionSelectedAtRankZero")
        {
            // Rank 0 is the rank guard.xml gives Patrol. The WhileRunning function reports no rank, WeightValues.NoRank, so
            // even a kept rank of 0 would raise it. Only a rank above 0 is kept.
            WeightValues rankZero(0.0f, 1.0f, 0.0f);
            _rankConsideration->Set(rankZero);
            _consideration->SetRankRetentionFactor(1.0f);

            SelectTheOption();

            _consideration->Calculate();

            CHECK(_consideration->GetWeights() == _whileRunningWeights);
        }

        TEST_CASE_FIXTURE(ExecutionHistoryConsiderationSpec, "StopsRetainingRankOnceTheActionsAreFinished")
        {
            // With a FinishedWeightFunction configured, retention applies only while the option's IsDone is false. Once
            // IsDone is true, that function alone decides.
            _consideration->SetRankRetentionFactor(1.0f);

            SelectTheOption();
            _action->SetDone(true);

            _consideration->Calculate();

            CHECK(_consideration->GetWeights() == _finishedWeights);
        }

        TEST_CASE_FIXTURE(ExecutionHistoryConsiderationSpec, "ReportsTheNeverRunValuesBeforeItsOptionHasRun")
        {
            _consideration->Calculate();

            CHECK(_consideration->GetWeights() == _neverRunWeights);
        }

        TEST_CASE_FIXTURE(ExecutionHistoryConsiderationSpec, "ReportsTheWhileRunningValuesWhileItsOptionIsSelected")
        {
            _consideration->Select();

            _timeSource->Advance(RunningTime);

            _consideration->Calculate();

            CHECK(_consideration->GetWeights() == _whileRunningWeights);
        }

        TEST_CASE_FIXTURE(ExecutionHistoryConsiderationSpec, "HandsTheTimeSinceSelectionToTheWhileRunningFunction")
        {
            _consideration->Select();

            _timeSource->Advance(RunningTime);

            _consideration->Calculate();

            CHECK(_whileRunningWeightFunction->GetLastFloat() == RunningTime.GetValue());
        }

        TEST_CASE_FIXTURE(ExecutionHistoryConsiderationSpec, "IgnoresTimeThatPassedBeforeItsOptionWasSelected")
        {
            // An option selected at 0 makes the time since selection equal to the clock's reading, so here the clock runs
            // before the selection.
            Seconds timeBeforeSelection(100.0f);
            _timeSource->Advance(timeBeforeSelection);

            _consideration->Select();

            _timeSource->Advance(RunningTime);

            _consideration->Calculate();

            _action->SetDone(true);
            _consideration->Calculate();

            CHECK(_whileRunningWeightFunction->GetLastFloat() == RunningTime.GetValue());
            CHECK(_finishedWeightFunction->GetLastFloat() == RunningTime.GetValue());
        }

        TEST_CASE_FIXTURE(ExecutionHistoryConsiderationSpec, "ReportsTheSinceLastRunValuesAfterItsOptionHasRun")
        {
            _consideration->Select();

            _timeSource->Advance(RunningTime);

            _consideration->Deselect();

            _timeSource->Advance(CooldownTime);

            _consideration->Calculate();

            CHECK(_consideration->GetWeights() == _sinceLastRunWeights);
        }

        TEST_CASE_FIXTURE(ExecutionHistoryConsiderationSpec, "HandsTheTimeSinceDeselectionToTheSinceLastRunFunction")
        {
            // The Cooldown pattern's clock. A SinceLastRunWeightFunction that vetoes for a period is Cooldown, and one
            // that vetoes forever is Do Once. Either way the time runs from when the option stopped rather than from when
            // it started.
            _consideration->Select();

            _timeSource->Advance(RunningTime);

            _consideration->Deselect();

            _timeSource->Advance(CooldownTime);

            _consideration->Calculate();

            CHECK(_sinceLastRunWeightFunction->GetLastFloat() == CooldownTime.GetValue());
        }

        TEST_CASE_FIXTURE(ExecutionHistoryConsiderationSpec, "ReportsAGrowingElapsedTimeAcrossCycles")
        {
            _consideration->Select();
            _consideration->Deselect();

            Seconds firstCycleTime(3.0f);
            _timeSource->Advance(firstCycleTime);

            _consideration->Calculate();

            CHECK(_sinceLastRunWeightFunction->GetLastFloat() == 3.0f);

            Seconds secondCycleTime(4.0f);
            _timeSource->Advance(secondCycleTime);

            _consideration->Calculate();

            CHECK(_sinceLastRunWeightFunction->GetLastFloat() == 7.0f);
        }

        TEST_CASE_FIXTURE(ExecutionHistoryConsiderationSpec, "ConsultsOnlyTheFunctionForItsCurrentState")
        {
            _consideration->Select();

            _consideration->Calculate();

            CHECK(_whileRunningWeightFunction->GetCalculationCount() == 1);
            CHECK(_neverRunWeightFunction->GetCalculationCount() == 0);
            CHECK(_sinceLastRunWeightFunction->GetCalculationCount() == 0);
        }

        TEST_CASE_FIXTURE(ExecutionHistoryConsiderationSpec, "StartsItsHistoryOverWhenSelectedAgain")
        {
            _consideration->Select();
            _consideration->Deselect();

            Seconds longIdleTime(100.0f);
            _timeSource->Advance(longIdleTime);

            _consideration->Select();

            Seconds secondRunTime(2.0f);
            _timeSource->Advance(secondRunTime);

            _consideration->Deselect();

            Seconds sinceSecondRunTime(1.0f);
            _timeSource->Advance(sinceSecondRunTime);

            _consideration->Calculate();

            // The cooldown counts from the most recent run, not the first one.
            CHECK(_sinceLastRunWeightFunction->GetLastFloat() == sinceSecondRunTime.GetValue());
        }

        TEST_CASE_FIXTURE(ExecutionHistoryConsiderationSpec, "PassesSelectionAlongToEveryWeightFunction")
        {
            // A FloatSequenceWeightFunction with a randomized entry rolls a fresh threshold in its OnSelect, and any of the
            // four can be one, so selection reaches all of them.
            _consideration->Select();
            _consideration->Deselect();

            CHECK(_whileRunningWeightFunction->GetSelectCount() == 1);
            CHECK(_finishedWeightFunction->GetSelectCount() == 1);
            CHECK(_neverRunWeightFunction->GetSelectCount() == 1);
            CHECK(_sinceLastRunWeightFunction->GetSelectCount() == 1);

            CHECK(_whileRunningWeightFunction->GetDeselectCount() == 1);
            CHECK(_finishedWeightFunction->GetDeselectCount() == 1);
            CHECK(_neverRunWeightFunction->GetDeselectCount() == 1);
            CHECK(_sinceLastRunWeightFunction->GetDeselectCount() == 1);
        }

        TEST_CASE_FIXTURE(ExecutionHistoryConsiderationSpec, "ReportsNeutralValuesForAStateWithNoWeightFunction")
        {
            ExecutionHistoryConsideration consideration;
            consideration.SetTimeSource(*_timeSource);

            consideration.Calculate();

            CHECK(consideration.GetWeights() == WeightValues::Neutral);
        }

        TEST_CASE_FIXTURE(ExecutionHistoryConsiderationSpec, "RefusesARetentionFactorOutsideZeroToOne")
        {
            // A factor above 1 would keep a rank the option never held, and a negative one could only mean what 0 already
            // means, so the attribute is held to 0 to 1.
            constexpr std::string_view snippet = "<Consideration Type=\"ExecutionHistory\" RankRetentionFactor=\"-0.5\"/>";
            // Port: parsed holds the root and the factory set the creation data points at.
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;

            ExecutionHistoryConsideration loaded;

            CHECK(loaded.Init(creationData) == false);
            CHECK(_logSink->GetEntries() ==
                  StringList{
                      "Error guard.xml Line 1, the Consideration element's RankRetentionFactor is not between 0 and 1, it reads \"-0.5\"",
                  });
        }

        TEST_CASE_FIXTURE(ExecutionHistoryConsiderationSpec, "LoadsARetentionFactorOfZeroAndOfOne")
        {
            // The two ends of the range loading accepts. 0 keeps none of the rank, and 1 keeps all of it, which is the
            // Commit pattern.
            constexpr std::string_view noneKeptSnippet = "<Consideration Type=\"ExecutionHistory\" RankRetentionFactor=\"0\"/>";
            constexpr std::string_view allKeptSnippet = "<Consideration Type=\"ExecutionHistory\" RankRetentionFactor=\"1\"/>";
            // Port: each parsed snippet holds the root and the factory set its creation data points at.
            LoadingSpecHelpers::LoadedSnippet noneKeptParsed = LoadingSpecHelpers::ParseForLoad(noneKeptSnippet, *_logSink);
            LoadingSpecHelpers::LoadedSnippet allKeptParsed = LoadingSpecHelpers::ParseForLoad(allKeptSnippet, *_logSink);
            AiCreationData& noneKeptData = noneKeptParsed.CreationData;
            AiCreationData& allKeptData = allKeptParsed.CreationData;

            ExecutionHistoryConsideration keepsNone;
            ExecutionHistoryConsideration keepsAll;

            CHECK(keepsNone.Init(noneKeptData) == true);
            CHECK(keepsNone.GetRankRetentionFactor() == 0.0f);
            CHECK(keepsAll.Init(allKeptData) == true);
            CHECK(keepsAll.GetRankRetentionFactor() == 1.0f);
            CHECK(_logSink->GetEntries().empty());
        }

        TEST_CASE_FIXTURE(ExecutionHistoryConsiderationSpec, "LoadsItsRoleWeightFunctionsAndRetention")
        {
            constexpr std::string_view snippet = "<Consideration Type=\"ExecutionHistory\" RankRetentionFactor=\"0.5\">\n"
                                                 "    <WhileRunning Type=\"Constant\" Addend=\"1\"/>\n"
                                                 "    <Finished Type=\"Constant\" Multiplier=\"0\"/>\n"
                                                 "    <NeverRun Type=\"Constant\" Addend=\"2\"/>\n"
                                                 "    <SinceLastRun Type=\"FloatSequence\">\n"
                                                 "        <Entry Threshold=\"5\" Multiplier=\"0\"/>\n"
                                                 "    </SinceLastRun>\n"
                                                 "</Consideration>";
            // Port: parsed holds the root and the factory set the creation data points at.
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;

            ExecutionHistoryConsideration loaded;

            CHECK(loaded.Init(creationData) == true);
            CHECK(loaded.GetRankRetentionFactor() == 0.5f);
            // Port: Is.InstanceOf is the type name, since the port has no RTTI, and a null is no instance, as in NUnit.
            CHECK((loaded.GetWhileRunningWeightFunction() != nullptr && loaded.GetWhileRunningWeightFunction()->GetTypeName() == "ConstantWeightFunction"));
            CHECK((loaded.GetFinishedWeightFunction() != nullptr && loaded.GetFinishedWeightFunction()->GetTypeName() == "ConstantWeightFunction"));
            CHECK((loaded.GetNeverRunWeightFunction() != nullptr && loaded.GetNeverRunWeightFunction()->GetTypeName() == "ConstantWeightFunction"));
            CHECK((loaded.GetSinceLastRunWeightFunction() != nullptr && loaded.GetSinceLastRunWeightFunction()->GetTypeName() == "FloatSequenceWeightFunction"));
            CHECK(_logSink->GetEntries().empty());
        }

        TEST_CASE_FIXTURE(ExecutionHistoryConsiderationSpec, "RefusesARoleFunctionThatCannotConvertAnElapsedTime")
        {
            // Every role converts the elapsed seconds it is given, and a Boolean function converts no float at all.
            constexpr std::string_view snippet = "<Consideration Type=\"ExecutionHistory\">\n"
                                                 "    <Finished Type=\"Boolean\"/>\n"
                                                 "</Consideration>";
            // Port: parsed holds the root and the factory set the creation data points at.
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;

            ExecutionHistoryConsideration loaded;

            CHECK(loaded.Init(creationData) == false);
            CHECK(_logSink->GetEntries() ==
                  StringList{
                      "Error guard.xml Line 2, the Finished element's type Boolean does not convert a float",
                  });
        }

        TEST_CASE_FIXTURE(ExecutionHistoryConsiderationSpec, "RefusesARoleFunctionThatFailsToLoad")
        {
            // Each role holds a Constant whose Addend does not read, so the function fails its own load and the
            // consideration has to pass that failure up.
            const std::string roles[] = {"WhileRunning", "Finished", "NeverRun", "SinceLastRun"};

            for (const std::string& role : roles)
            {
                RecordingLogSink logSink;
                std::string snippet = "<Consideration Type=\"ExecutionHistory\">\n"
                                      "    <" + role + " Type=\"Constant\" Addend=\"many\"/>\n"
                                      "</Consideration>";
                // Port: parsed holds the root and the factory set the creation data points at.
                LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, logSink);
                AiCreationData& creationData = parsed.CreationData;

                ExecutionHistoryConsideration loaded;

                CHECK_MESSAGE(loaded.Init(creationData) == false, role);
                CHECK_MESSAGE((logSink.GetEntries() ==
                               StringList{
                                   "Error guard.xml Line 2, the " + role + " element's Addend is not a number, it reads \"many\"",
                                   "Error guard.xml Line 2, the " + role + " element's type Constant failed to initialize",
                               }),
                              role);
            }
        }
    }
}

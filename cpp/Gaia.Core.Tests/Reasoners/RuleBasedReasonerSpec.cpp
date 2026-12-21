#include <string_view>

#include <doctest.h>

#include <Actions/ActionBase.h>
#include <Considerations/ConsiderationBase.h>
#include <Considerations/ExecutionHistoryConsideration.h>
#include <Helpers/OwnedList.h>
#include <Helpers/RecordAction.h>
#include <Helpers/RecordingLogSink.h>
#include <Helpers/SpecSupport.h>
#include <Helpers/StubConsideration.h>
#include <Helpers/StubOption.h>
#include <Reasoners/RuleBasedReasoner.h>
#include <Services/Time/ManualTimeSource.h>
#include <WeightFunctions/ConstantWeightFunction.h>
#include <WeightFunctions/WeightValues.h>

#include <memory>
#include <string>
#include <vector>

namespace Gaia::Core::Tests::Reasoners
{
    using namespace Gaia::Core::Reasoners;
    using Gaia::Core::Actions::ActionBase;
    using Gaia::Core::Considerations::ConsiderationBase;
    using Gaia::Core::Considerations::ExecutionHistoryConsideration;
    using Gaia::Core::Services::Time::ManualTimeSource;
    using Gaia::Core::WeightFunctions::ConstantWeightFunction;
    using Gaia::Core::WeightFunctions::WeightValues;
    using Helpers::MakeOwnedList;
    using Helpers::RecordAction;
    using Helpers::RecordingLogSink;
    using Helpers::StubConsideration;
    using Helpers::StubOption;
    using StringList = std::vector<std::string>;

    /// <summary>
    ///     Covers <see cref="RuleBasedReasoner" />'s selection logic, which walks its options in the order they were
    ///     added and takes the first valid one, where valid means a weight above zero. Weight and rank play no part beyond
    ///     that, which is what separates this reasoner from <see cref="DualUtilityReasoner" />.
    /// </summary>
    /// <remarks>
    ///     Considerations are stubbed rather than queried from a world, so a failure here points at the reasoner rather
    ///     than at a consideration.
    /// </remarks>
    class RuleBasedReasonerSpec
    {
    public:
        RuleBasedReasonerSpec()
        {
            BuildReasoner();
        }

        void BuildReasoner()
        {
            _executed = std::make_unique<StringList>();
            _logSink = std::make_unique<RecordingLogSink>();

            _ruleBasedReasoner = std::make_unique<RuleBasedReasoner>();
            _ruleBasedReasoner->Enable();

            // Both options start valid. Each test changes what its considerations report before the cycle runs.
            auto firstConsideration = std::make_unique<StubConsideration>(WeightValues::Neutral);
            auto secondConsideration = std::make_unique<StubConsideration>(WeightValues::Neutral);
            _firstConsideration = firstConsideration.get();
            _secondConsideration = secondConsideration.get();

            auto firstRecordAction = std::make_unique<RecordAction>("First", *_executed, false);
            auto secondRecordAction = std::make_unique<RecordAction>("Second", *_executed, false);

            auto firstOption = std::make_unique<StubOption>(MakeOwnedList<ConsiderationBase>(std::move(firstConsideration)),
                                                            MakeOwnedList<ActionBase>(std::move(firstRecordAction)));
            auto secondOption =
                std::make_unique<StubOption>(MakeOwnedList<ConsiderationBase>(std::move(secondConsideration)),
                                             MakeOwnedList<ActionBase>(std::move(secondRecordAction)));

            _ruleBasedReasoner->AddOption(std::move(firstOption));
            _ruleBasedReasoner->AddOption(std::move(secondOption));

            // Done the moment it is selected, for the tests about an option that finishes.
            _instantlyDoneAction = std::make_unique<RecordAction>("InstantlyDone", *_executed);

            _lightWeight = WeightValues(1.0f, 1.0f, WeightValues::NoRank);
            _heavyWeight = WeightValues(100.0f, 1.0f, WeightValues::NoRank);

            _lowRank = WeightValues(1.0f, 1.0f, 0.0f);
            _highRank = WeightValues(1.0f, 1.0f, 10.0f);
        }

    protected:
        std::unique_ptr<StringList> _executed;
        std::unique_ptr<RecordingLogSink> _logSink;

        std::unique_ptr<RuleBasedReasoner> _ruleBasedReasoner;

        // Port: the reasoner owns its options and they own their considerations, and the fixture keeps a pointer to
        // each to read it.
        StubConsideration* _firstConsideration = nullptr;
        StubConsideration* _secondConsideration = nullptr;

        // Port: the fixture holds the action until a test moves it into an option.
        std::unique_ptr<RecordAction> _instantlyDoneAction;

        WeightValues _lightWeight;
        WeightValues _heavyWeight;

        WeightValues _lowRank;
        WeightValues _highRank;

        /// <summary>A reasoner that appends "Reasoner.OnDisable" to a log each time its OnDisable hook runs.</summary>
        class DisableRecordingReasoner final : public RuleBasedReasoner
        {
        private:
            std::vector<std::string>& _log;

        public:
            /// <summary>Creates a reasoner that appends to the given log.</summary>
            explicit DisableRecordingReasoner(std::vector<std::string>& log) : _log(log)
            {
            }

        protected:
            /// <summary>Records "Reasoner.OnDisable".</summary>
            void OnDisable() override
            {
                _log.push_back("Reasoner.OnDisable");
            }

        public:
            // Port only: GetTypeName, the C# type name, which a message that prints GetType().Name prints.
            std::string_view GetTypeName() const override
            {
                return "DisableRecordingReasoner";
            }
        };
    };

    TEST_SUITE("RuleBasedReasonerSpec")
    {
        TEST_CASE_FIXTURE(RuleBasedReasonerSpec, "SelectsTheFirstValidOption")
        {
            _ruleBasedReasoner->Update();

            CHECK(*_executed == StringList{"First.Select", "First.Update"});
        }

        TEST_CASE_FIXTURE(RuleBasedReasonerSpec, "SkipsOptionsThatAreVetoed")
        {
            // A multiplier of 0 zeroes the weight, so the first option is not a candidate at all.
            _firstConsideration->Veto();

            _ruleBasedReasoner->Update();

            CHECK(*_executed == StringList{"Second.Select", "Second.Update"});
        }

        TEST_CASE_FIXTURE(RuleBasedReasonerSpec, "SelectsNothingWhenEveryOptionIsVetoed")
        {
            _firstConsideration->Veto();
            _secondConsideration->Veto();

            _ruleBasedReasoner->Update();

            CHECK(_executed->empty());
            CHECK(_ruleBasedReasoner->GetSelectedOption() == nullptr);
            CHECK_MESSAGE(_ruleBasedReasoner->IsDone() == false,
                          "nothing eligible is not completion, since a scoring reasoner never runs out of work");
        }

        TEST_CASE_FIXTURE(RuleBasedReasonerSpec, "IgnoresWeightWhenSeveralOptionsAreValid")
        {
            // Both are valid, and the second outweighs the first by two orders of magnitude. A DualUtilityReasoner would
            // almost always take Second, whereas this one takes First because it was added first.
            _firstConsideration->Set(_lightWeight);
            _secondConsideration->Set(_heavyWeight);

            _ruleBasedReasoner->Update();

            CHECK(*_executed == StringList{"First.Select", "First.Update"});
        }

        TEST_CASE_FIXTURE(RuleBasedReasonerSpec, "IgnoresRankWhenSeveralOptionsAreValid")
        {
            // Rank is a hard tier boundary for DualUtilityReasoner. Here it carries no meaning at all. Both considerations
            // contribute the same addend, so rank is the only difference between the two options.
            _firstConsideration->Set(_lowRank);
            _secondConsideration->Set(_highRank);

            _ruleBasedReasoner->Update();

            CHECK(*_executed == StringList{"First.Select", "First.Update"});
        }

        TEST_CASE_FIXTURE(RuleBasedReasonerSpec, "KeepsTheSameOptionSelectedAcrossCycles")
        {
            // Select and Deselect are transitions and Update is the per-cycle call. An option whose actions are still
            // running and which stays valid across cycles is selected once and updated every cycle.
            _ruleBasedReasoner->Update();
            _ruleBasedReasoner->Update();

            CHECK(*_executed == StringList{
                                    // @formatter:off
                                    "First.Select", "First.Update",
                                    "First.Update",
                                    // @formatter:on
                                });
        }

        TEST_CASE_FIXTURE(RuleBasedReasonerSpec, "SwitchesToAnEarlierOptionWhenItBecomesValid")
        {
            _firstConsideration->Veto();

            _ruleBasedReasoner->Update();

            _firstConsideration->Pass();

            _ruleBasedReasoner->Update();

            // The outgoing option is deselected before the incoming one is selected, and only the incoming option is
            // updated on the cycle that swaps them.
            CHECK(*_executed == StringList{
                                    // @formatter:off
                                    "Second.Select", "Second.Update",
                                    "Second.Deselect", "First.Select", "First.Update",
                                    // @formatter:on
                                });
        }

        TEST_CASE_FIXTURE(RuleBasedReasonerSpec, "KeepsAFinishedOptionSelectedWhileItStaysValid")
        {
            // The reasoner takes no notice of the option's actions finishing. An action that is done the moment it runs
            // leaves its option selected, being updated every cycle, the same as one that never finishes.
            auto instantlyDoneOption = std::make_unique<StubOption>(
                MakeOwnedList<ConsiderationBase>(), MakeOwnedList<ActionBase>(std::move(_instantlyDoneAction)));

            RuleBasedReasoner reasoner;
            reasoner.AddOption(std::move(instantlyDoneOption));
            reasoner.Enable();

            reasoner.Update();
            reasoner.Update();

            CHECK(*_executed == StringList{
                                    // @formatter:off
                                    "InstantlyDone.Select", "InstantlyDone.Update",
                                    "InstantlyDone.Update",
                                    // @formatter:on
                                });
        }

        TEST_CASE_FIXTURE(RuleBasedReasonerSpec, "LetsAFinishedOptionEndItselfThroughItsConsiderations")
        {
            // The Is Done pattern. ExecutionHistoryConsideration's FinishedWeightFunction vetoes once the option's IsDone
            // is true, which is what deselects it. With no SinceLastRunWeightFunction to veto it afterwards, it is valid
            // again on the next cycle and, being added first, is selected over the fallback and starts over. A cooldown on
            // SinceLastRunWeightFunction is what would hold it back.
            ManualTimeSource timeSource;
            auto vetoWhenFinished = std::make_unique<ConstantWeightFunction>();
            vetoWhenFinished->SetWeights(WeightValues::Vetoed);

            auto endsWhenFinished = std::make_unique<ExecutionHistoryConsideration>();
            endsWhenFinished->SetTimeSource(timeSource);
            endsWhenFinished->SetFinishedWeightFunction(std::move(vetoWhenFinished));

            auto fallbackAction = std::make_unique<RecordAction>("Fallback", *_executed, false);

            auto instantlyDoneOption =
                std::make_unique<StubOption>(MakeOwnedList<ConsiderationBase>(std::move(endsWhenFinished)),
                                             MakeOwnedList<ActionBase>(std::move(_instantlyDoneAction)));
            auto fallbackOption = std::make_unique<StubOption>(MakeOwnedList<ConsiderationBase>(),
                                                               MakeOwnedList<ActionBase>(std::move(fallbackAction)));

            RuleBasedReasoner reasoner;
            reasoner.AddOption(std::move(instantlyDoneOption));
            reasoner.AddOption(std::move(fallbackOption));
            reasoner.Enable();

            reasoner.Update();
            reasoner.Update();
            reasoner.Update();

            CHECK(*_executed == StringList{
                                    // @formatter:off
                                    "InstantlyDone.Select", "InstantlyDone.Update",
                                    "InstantlyDone.Deselect", "Fallback.Select", "Fallback.Update",
                                    "Fallback.Deselect", "InstantlyDone.Select", "InstantlyDone.Update",
                                    // @formatter:on
                                });
        }

        TEST_CASE_FIXTURE(RuleBasedReasonerSpec, "FallsThroughToALaterOptionWhenTheRunningOneIsVetoed")
        {
            _ruleBasedReasoner->Update();

            _firstConsideration->Veto();

            _ruleBasedReasoner->Update();

            CHECK(*_executed == StringList{
                                    // @formatter:off
                                    "First.Select", "First.Update",
                                    "First.Deselect", "Second.Select", "Second.Update",
                                    // @formatter:on
                                });
        }

        TEST_CASE_FIXTURE(RuleBasedReasonerSpec, "CallsOnDisableOnceItsOptionIsDeselected")
        {
            // The hook's remarks promise it runs after SelectedOption has been deselected, so the record shows the action's
            // Deselect before it.
            auto patrolAction = std::make_unique<RecordAction>("Patrol", *_executed, false);
            auto patrolOption = std::make_unique<StubOption>(MakeOwnedList<ConsiderationBase>(),
                                                             MakeOwnedList<ActionBase>(std::move(patrolAction)));

            DisableRecordingReasoner reasoner(*_executed);
            reasoner.AddOption(std::move(patrolOption));
            reasoner.Enable();

            reasoner.Update();

            reasoner.Disable();

            CHECK(*_executed == StringList{
                                    // @formatter:off
                                    "Patrol.Select", "Patrol.Update",
                                    "Patrol.Deselect", "Reasoner.OnDisable",
                                    // @formatter:on
                                });
        }

        TEST_CASE_FIXTURE(RuleBasedReasonerSpec, "HoldsNoOptionsOnceCleared")
        {
            _ruleBasedReasoner->Clear();

            CHECK(_ruleBasedReasoner->GetOptions().empty());
        }

        // Pending loading: LoadsItsOptionsAndRunsTheFirstValidOne.

        // Pending loading: WarnsWhenTwoLoadedOptionsShareAName.

        // Pending loading: WarnsOnceForEachLaterOptionThatSharesAName.
    }
}

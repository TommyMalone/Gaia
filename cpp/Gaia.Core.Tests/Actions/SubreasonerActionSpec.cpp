#include <doctest.h>

#include <Actions/ActionBase.h>
#include <Actions/SubreasonerAction.h>
#include <Actions/SubreasonerCompletion.h>
#include <Considerations/ConsiderationBase.h>
#include <Factories/AiCreationData.h>
#include <Factories/FactorySet.h>
#include <Helpers/LoadingSpecHelpers.h>
#include <Helpers/OwnedList.h>
#include <Helpers/RecordAction.h>
#include <Helpers/RecordingLogSink.h>
#include <Helpers/SpecSupport.h>
#include <Helpers/StubConsideration.h>
#include <Helpers/StubOption.h>
#include <Reasoners/RuleBasedReasoner.h>
#include <Reasoners/SequenceReasoner.h>
#include <WeightFunctions/WeightValues.h>

#include <cstddef>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace Gaia::Core::Tests::Actions
{
    using namespace Gaia::Core::Actions;
    using Gaia::Core::Considerations::ConsiderationBase;
    using Gaia::Core::Factories::AiCreationData;
    using Gaia::Core::Reasoners::RuleBasedReasoner;
    using Gaia::Core::Reasoners::SequenceReasoner;
    using Gaia::Core::WeightFunctions::WeightValues;
    using Helpers::LoadingSpecHelpers;
    using Helpers::MakeOwnedList;
    using Helpers::RecordAction;
    using Helpers::RecordingLogSink;
    using Helpers::StubConsideration;
    using Helpers::StubOption;
    using StringList = std::vector<std::string>;

    /// <summary>Covers how decisions flow through a hierarchy when options hold a <see cref="SubreasonerAction" />.</summary>
    /// <remarks>
    ///     The tests share one tree, except the ones that need a sequence or a third level, which build their own. The
    ///     shared tree is a root reasoner with two options, each carrying a <see cref="RecordAction" /> and a
    ///     <see cref="SubreasonerAction" />, and each subreasoner holds two options of its own.
    /// </remarks>
    class SubreasonerActionSpec
    {
    public:
        SubreasonerActionSpec()
        {
            BuildReasoners();
        }

        void BuildReasoners()
        {
            _logSink = std::make_unique<RecordingLogSink>();
            _executed = std::make_unique<StringList>();

            _reasoner = std::make_unique<RuleBasedReasoner>();
            _reasoner->Enable();

            // The subreasoners are left disabled. Enabling them is the containing action's job.
            auto subreasoner1 = std::make_unique<RuleBasedReasoner>();
            auto subreasoner2 = std::make_unique<RuleBasedReasoner>();
            _subreasoner1 = subreasoner1.get();
            _subreasoner2 = subreasoner2.get();

            auto reasonerConsideration1 = std::make_unique<StubConsideration>(WeightValues::Neutral);
            auto reasonerConsideration2 = std::make_unique<StubConsideration>(WeightValues::Neutral);
            _reasonerConsideration1 = reasonerConsideration1.get();
            _reasonerConsideration2 = reasonerConsideration2.get();

            auto subreasoner1Consideration1 = std::make_unique<StubConsideration>(WeightValues::Neutral);
            auto subreasoner1Consideration2 = std::make_unique<StubConsideration>(WeightValues::Neutral);
            _subreasoner1Consideration1 = subreasoner1Consideration1.get();
            _subreasoner1Consideration2 = subreasoner1Consideration2.get();

            auto subreasoner2Consideration1 = std::make_unique<StubConsideration>(WeightValues::Neutral);
            auto subreasoner2Consideration2 = std::make_unique<StubConsideration>(WeightValues::Neutral);
            _subreasoner2Consideration1 = subreasoner2Consideration1.get();
            _subreasoner2Consideration2 = subreasoner2Consideration2.get();

            auto reasonerRecordAction1 = std::make_unique<RecordAction>("Reasoner.First", *_executed, false);
            auto reasonerRecordAction2 = std::make_unique<RecordAction>("Reasoner.Second", *_executed, false);

            auto subreasoner1RecordAction1 = std::make_unique<RecordAction>("Subreasoner1.First", *_executed, false);
            _subreasoner1RecordAction1 = subreasoner1RecordAction1.get();
            auto subreasoner1RecordAction2 = std::make_unique<RecordAction>("Subreasoner1.Second", *_executed, false);

            auto subreasoner2RecordAction1 = std::make_unique<RecordAction>("Subreasoner2.First", *_executed, false);
            auto subreasoner2RecordAction2 = std::make_unique<RecordAction>("Subreasoner2.Second", *_executed, false);

            auto subreasonerAction1 = std::make_unique<SubreasonerAction>(std::move(subreasoner1));
            _subreasonerAction1 = subreasonerAction1.get();
            auto subreasonerAction2 = std::make_unique<SubreasonerAction>(std::move(subreasoner2));

            // The RecordAction comes first in each root option, so the log shows the parent acting before the
            // subreasoner it contains.
            auto reasonerOption1 = std::make_unique<StubOption>(
                MakeOwnedList<ConsiderationBase>(std::move(reasonerConsideration1)),
                MakeOwnedList<ActionBase>(std::move(reasonerRecordAction1), std::move(subreasonerAction1)));
            auto reasonerOption2 = std::make_unique<StubOption>(
                MakeOwnedList<ConsiderationBase>(std::move(reasonerConsideration2)),
                MakeOwnedList<ActionBase>(std::move(reasonerRecordAction2), std::move(subreasonerAction2)));

            auto subreasoner1Option1 =
                std::make_unique<StubOption>(MakeOwnedList<ConsiderationBase>(std::move(subreasoner1Consideration1)),
                                             MakeOwnedList<ActionBase>(std::move(subreasoner1RecordAction1)));
            auto subreasoner1Option2 =
                std::make_unique<StubOption>(MakeOwnedList<ConsiderationBase>(std::move(subreasoner1Consideration2)),
                                             MakeOwnedList<ActionBase>(std::move(subreasoner1RecordAction2)));

            auto subreasoner2Option1 =
                std::make_unique<StubOption>(MakeOwnedList<ConsiderationBase>(std::move(subreasoner2Consideration1)),
                                             MakeOwnedList<ActionBase>(std::move(subreasoner2RecordAction1)));
            auto subreasoner2Option2 =
                std::make_unique<StubOption>(MakeOwnedList<ConsiderationBase>(std::move(subreasoner2Consideration2)),
                                             MakeOwnedList<ActionBase>(std::move(subreasoner2RecordAction2)));

            _reasoner->AddOption(std::move(reasonerOption1));
            _reasoner->AddOption(std::move(reasonerOption2));

            _subreasoner1->AddOption(std::move(subreasoner1Option1));
            _subreasoner1->AddOption(std::move(subreasoner1Option2));

            _subreasoner2->AddOption(std::move(subreasoner2Option1));
            _subreasoner2->AddOption(std::move(subreasoner2Option2));
        }

    protected:
        std::unique_ptr<RecordingLogSink> _logSink;

        std::unique_ptr<StringList> _executed;

        // Port: the root reasoner owns the tree beneath it, and the fixture keeps a pointer to each part it reads.
        std::unique_ptr<RuleBasedReasoner> _reasoner;
        RuleBasedReasoner* _subreasoner1 = nullptr;
        RuleBasedReasoner* _subreasoner2 = nullptr;

        SubreasonerAction* _subreasonerAction1 = nullptr;
        RecordAction* _subreasoner1RecordAction1 = nullptr;

        StubConsideration* _reasonerConsideration1 = nullptr;
        StubConsideration* _reasonerConsideration2 = nullptr;

        StubConsideration* _subreasoner1Consideration1 = nullptr;
        StubConsideration* _subreasoner1Consideration2 = nullptr;

        StubConsideration* _subreasoner2Consideration1 = nullptr;
        StubConsideration* _subreasoner2Consideration2 = nullptr;

        // Port only: List.GetRange(index, count), the entries a spec reads from the given count on.
        StringList GetRange(std::size_t index, std::size_t count) const
        {
            return StringList(_executed->begin() + static_cast<std::ptrdiff_t>(index),
                              _executed->begin() + static_cast<std::ptrdiff_t>(index + count));
        }
    };

    TEST_SUITE("SubreasonerActionSpec")
    {
        TEST_CASE_FIXTURE(SubreasonerActionSpec, "UpdatesTheContainedReasonerWhenItsOptionIsSelected")
        {
            _reasoner->Update();

            CHECK(*_executed ==
                  StringList{
                      // @formatter:off
                      "Reasoner.First.Select", "Reasoner.First.Update", "Subreasoner1.First.Select", "Subreasoner1.First.Update",
                      // @formatter:on
                  });

            // Selecting the containing action is what enables the subreasoner. The other one was never selected.
            CHECK(_subreasoner1->IsEnabled() == true);
            CHECK(_subreasoner2->IsEnabled() == false);
        }

        TEST_CASE_FIXTURE(SubreasonerActionSpec, "KeepsUpdatingTheContainedReasonerAfterItHasBeenSelected")
        {
            _reasoner->Update();
            _reasoner->Update();

            // The subreasoner is updated every cycle rather than once at selection.
            CHECK(*_executed ==
                  StringList{
                      // @formatter:off
                      "Reasoner.First.Select", "Reasoner.First.Update", "Subreasoner1.First.Select", "Subreasoner1.First.Update",
                      "Reasoner.First.Update", "Subreasoner1.First.Update",
                      // @formatter:on
                  });
        }

        TEST_CASE_FIXTURE(SubreasonerActionSpec, "PropagatesDeselectionToTheContainedReasoner")
        {
            _reasoner->Update();

            _reasonerConsideration1->Veto();

            _reasoner->Update();

            // The subreasoner's running option is torn down as part of deselecting the option that contains it,
            // before the incoming branch starts up.
            CHECK(*_executed ==
                  StringList{
                      // @formatter:off
                      "Reasoner.First.Select", "Reasoner.First.Update", "Subreasoner1.First.Select", "Subreasoner1.First.Update",
                      "Reasoner.First.Deselect", "Subreasoner1.First.Deselect", "Reasoner.Second.Select", "Reasoner.Second.Update", "Subreasoner2.First.Select", "Subreasoner2.First.Update",
                      // @formatter:on
                  });

            CHECK(_subreasoner1->IsEnabled() == false);
            CHECK(_subreasoner2->IsEnabled() == true);
        }

        TEST_CASE_FIXTURE(SubreasonerActionSpec, "RestartsTheContainedReasonerWhenItsOptionIsSelectedAgain")
        {
            _reasoner->Update();

            _reasonerConsideration1->Veto();

            _reasoner->Update();

            _reasonerConsideration1->Pass();

            _reasoner->Update();

            // A subreasoner that was disabled and then selected again starts cleanly, with no state left over from its
            // first run.
            CHECK(*_executed ==
                  StringList{
                      // @formatter:off
                      "Reasoner.First.Select", "Reasoner.First.Update", "Subreasoner1.First.Select", "Subreasoner1.First.Update",
                      "Reasoner.First.Deselect", "Subreasoner1.First.Deselect", "Reasoner.Second.Select", "Reasoner.Second.Update", "Subreasoner2.First.Select", "Subreasoner2.First.Update",
                      "Reasoner.Second.Deselect", "Subreasoner2.First.Deselect", "Reasoner.First.Select", "Reasoner.First.Update", "Subreasoner1.First.Select", "Subreasoner1.First.Update",
                      // @formatter:on
                  });
        }

        TEST_CASE_FIXTURE(SubreasonerActionSpec, "SwitchesTheContainedReasonersOwnOptionWithoutDisturbingTheParent")
        {
            _reasoner->Update();

            _subreasoner1Consideration1->Veto();

            _reasoner->Update();

            // The parent's option stays selected throughout, so only the subreasoner swaps.
            CHECK(*_executed ==
                  StringList{
                      // @formatter:off
                      "Reasoner.First.Select", "Reasoner.First.Update", "Subreasoner1.First.Select", "Subreasoner1.First.Update",
                      "Reasoner.First.Update", "Subreasoner1.First.Deselect", "Subreasoner1.Second.Select", "Subreasoner1.Second.Update",
                      // @formatter:on
                  });
        }

        TEST_CASE_FIXTURE(SubreasonerActionSpec, "StopsUpdatingTheContainedReasonerOnceItsOptionIsDeselected")
        {
            _reasoner->Update();

            _reasonerConsideration1->Veto();

            _reasoner->Update();

            int countAfterTheSwap = static_cast<int>(_executed->size());

            _reasoner->Update();
            _reasoner->Update();

            // Only the branch that is still selected keeps logging. A disabled reasoner that carried on thinking would
            // show up here as extra Subreasoner1 entries.
            CHECK(GetRange(static_cast<std::size_t>(countAfterTheSwap),
                           _executed->size() - static_cast<std::size_t>(countAfterTheSwap)) ==
                  StringList{
                      // @formatter:off
                      "Reasoner.Second.Update", "Subreasoner2.First.Update",
                      "Reasoner.Second.Update", "Subreasoner2.First.Update",
                      // @formatter:on
                  });
        }

        TEST_CASE_FIXTURE(SubreasonerActionSpec, "IsNotDoneBeforeItsReasonerHasChosen")
        {
            // Nothing has run yet, so the subreasoner has no selected option, and having no selected option does not count
            // as done.
            CHECK(_subreasonerAction1->IsDone() == false);
        }

        TEST_CASE_FIXTURE(SubreasonerActionSpec, "ReportsDoneOnceTheOptionItsReasonerChoseIsDone")
        {
            _reasoner->Update();

            // The subreasoner picked an option whose action still has work, so the containing action is not finished.
            CHECK(_subreasonerAction1->IsDone() == false);

            _subreasoner1RecordAction1->SetDone(true);

            CHECK_MESSAGE(_subreasonerAction1->IsDone() == true,
                          "the step ends when what its reasoner chose has finished");
        }

        TEST_CASE_FIXTURE(SubreasonerActionSpec, "IsNotDoneOnACycleWithNothingEligible")
        {
            _reasoner->Update();

            _subreasoner1Consideration1->Veto();
            _subreasoner1Consideration2->Veto();

            _reasoner->Update();

            CHECK_MESSAGE(_subreasonerAction1->IsDone() == false,
                          "an all-vetoed cycle must not read as the subtree finishing");
        }

        TEST_CASE_FIXTURE(SubreasonerActionSpec, "ReportsDoneWhenItsSequenceRunsOffItsEnd")
        {
            // A sequence is the reasoner with an end, so a subreasoner step wrapping one ends exactly when the
            // sequence runs off its last option.
            auto sequence = std::make_unique<SequenceReasoner>();
            auto onlyStepAction = std::make_unique<RecordAction>("OnlyStep", *_executed);
            sequence->AddOption(std::make_unique<StubOption>(
                MakeOwnedList<ConsiderationBase>(std::make_unique<StubConsideration>(WeightValues::Neutral)),
                MakeOwnedList<ActionBase>(std::move(onlyStepAction))));

            SubreasonerAction sequenceAction(std::move(sequence));

            CHECK_MESSAGE(sequenceAction.IsDone() == false, "the sequence has not started, so there is work left");

            sequenceAction.Select();
            sequenceAction.Update();

            CHECK_MESSAGE(sequenceAction.IsDone() == true,
                          "the instantaneous step ran and the sequence ran off its end");
        }

        TEST_CASE_FIXTURE(SubreasonerActionSpec, "IsNotDoneWhileItsSequenceHasStepsLeft")
        {
            // A parent sequence reads this action's IsDone in its Think, before its Act runs the sequence this action holds
            // past the finished step. A finished step must therefore not make the action report done while the sequence has
            // steps left.
            auto sequence = std::make_unique<SequenceReasoner>();
            // Port: the sequence's options own the two step actions, so the test keeps a reference to each to read
            // and set it afterwards.
            auto ownedFirstStepAction = std::make_unique<RecordAction>("FirstStep", *_executed, false);
            auto ownedSecondStepAction = std::make_unique<RecordAction>("SecondStep", *_executed, false);
            RecordAction& firstStepAction = *ownedFirstStepAction;
            RecordAction& secondStepAction = *ownedSecondStepAction;
            sequence->AddOption(std::make_unique<StubOption>(
                MakeOwnedList<ConsiderationBase>(std::make_unique<StubConsideration>(WeightValues::Neutral)),
                MakeOwnedList<ActionBase>(std::move(ownedFirstStepAction))));
            sequence->AddOption(std::make_unique<StubOption>(
                MakeOwnedList<ConsiderationBase>(std::make_unique<StubConsideration>(WeightValues::Neutral)),
                MakeOwnedList<ActionBase>(std::move(ownedSecondStepAction))));

            SubreasonerAction sequenceAction(std::move(sequence));
            sequenceAction.Select();
            sequenceAction.Update();

            firstStepAction.SetDone(true);

            CHECK_MESSAGE(sequenceAction.IsDone() == false, "the first step finished, but the sequence has a second");

            sequenceAction.Update();
            secondStepAction.SetDone(true);
            sequenceAction.Update();

            CHECK_MESSAGE(sequenceAction.IsDone() == true, "the sequence ran off its last step");
        }

        TEST_CASE_FIXTURE(SubreasonerActionSpec, "LeavesTheParentRunningWhenTheContainedReasonerHasNothingValid")
        {
            _subreasoner1Consideration1->Veto();
            _subreasoner1Consideration2->Veto();

            _reasoner->Update();

            // A subtree that selected nothing is not a failure, and not completion either. The parent's option stays
            // selected, its other actions run, and the subtree stays not done, waiting for something eligible.
            CHECK(*_executed == StringList{"Reasoner.First.Select", "Reasoner.First.Update"});

            CHECK(_subreasoner1->IsEnabled() == true);
            CHECK(_subreasoner1->IsDone() == false);
        }

        TEST_CASE_FIXTURE(SubreasonerActionSpec, "PropagatesDisablingTheRootReasoner")
        {
            _reasoner->Update();

            _reasoner->Disable();

            // Brain.Disable forwards to the root reasoner's Disable, which this test calls directly. That call is a
            // different path from a veto, and it has to deselect every level beneath the root as a veto does. The last
            // two entries come from Disable rather than from a cycle.
            CHECK(*_executed ==
                  StringList{
                      // @formatter:off
                      "Reasoner.First.Select", "Reasoner.First.Update", "Subreasoner1.First.Select", "Subreasoner1.First.Update",
                      "Reasoner.First.Deselect", "Subreasoner1.First.Deselect",
                      // @formatter:on
                  });

            CHECK(_subreasoner1->IsEnabled() == false);
        }

        TEST_CASE_FIXTURE(SubreasonerActionSpec, "PropagatesThroughMoreThanTwoLevels")
        {
            // Builds its own tree rather than using the shared one, so that adding a third level does not change what
            // every other test in this fixture expects to see. Each reasoner has a single option, so vetoing the root's
            // consideration leaves nothing selected anywhere.
            RuleBasedReasoner rootReasoner;
            rootReasoner.Enable();

            // Port: the subreasoner actions own the child and grandchild reasoners, and the root option owns the root
            // consideration, so the test keeps a reference to each to read it afterwards.
            auto ownedChildReasoner = std::make_unique<RuleBasedReasoner>();
            auto ownedGrandchildReasoner = std::make_unique<RuleBasedReasoner>();
            RuleBasedReasoner& childReasoner = *ownedChildReasoner;
            RuleBasedReasoner& grandchildReasoner = *ownedGrandchildReasoner;

            auto ownedRootConsideration = std::make_unique<StubConsideration>(WeightValues::Neutral);
            auto childConsideration = std::make_unique<StubConsideration>(WeightValues::Neutral);
            auto grandchildConsideration = std::make_unique<StubConsideration>(WeightValues::Neutral);
            StubConsideration& rootConsideration = *ownedRootConsideration;

            auto rootRecordAction = std::make_unique<RecordAction>("Root", *_executed, false);
            auto childRecordAction = std::make_unique<RecordAction>("Child", *_executed, false);
            auto grandchildRecordAction = std::make_unique<RecordAction>("Grandchild", *_executed, false);

            auto childSubreasonerAction = std::make_unique<SubreasonerAction>(std::move(ownedChildReasoner));
            auto grandchildSubreasonerAction = std::make_unique<SubreasonerAction>(std::move(ownedGrandchildReasoner));

            auto rootOption = std::make_unique<StubOption>(
                MakeOwnedList<ConsiderationBase>(std::move(ownedRootConsideration)),
                MakeOwnedList<ActionBase>(std::move(rootRecordAction), std::move(childSubreasonerAction)));
            auto childOption = std::make_unique<StubOption>(
                MakeOwnedList<ConsiderationBase>(std::move(childConsideration)),
                MakeOwnedList<ActionBase>(std::move(childRecordAction), std::move(grandchildSubreasonerAction)));
            auto grandchildOption =
                std::make_unique<StubOption>(MakeOwnedList<ConsiderationBase>(std::move(grandchildConsideration)),
                                             MakeOwnedList<ActionBase>(std::move(grandchildRecordAction)));

            rootReasoner.AddOption(std::move(rootOption));
            childReasoner.AddOption(std::move(childOption));
            grandchildReasoner.AddOption(std::move(grandchildOption));

            rootReasoner.Update();

            rootConsideration.Veto();

            rootReasoner.Update();

            // Selection reaches the bottom on the first cycle, and tearing down the root disables every level below
            // it on the second.
            CHECK(*_executed ==
                  StringList{
                      // @formatter:off
                      "Root.Select", "Root.Update", "Child.Select", "Child.Update", "Grandchild.Select", "Grandchild.Update",
                      "Root.Deselect", "Child.Deselect", "Grandchild.Deselect",
                      // @formatter:on
                  });

            CHECK(childReasoner.IsEnabled() == false);
            CHECK(grandchildReasoner.IsEnabled() == false);
        }

        TEST_CASE_FIXTURE(SubreasonerActionSpec, "EndsOnceNothingHasBeenEligibleForTheConfiguredCycles")
        {
            // The limit is 2 here, so the first all-vetoed cycle is not the end and the second is.
            _subreasonerAction1->SetDoneWhen(SubreasonerCompletion::NothingEligible);
            _subreasonerAction1->SetNothingEligibleCycleLimit(2);

            _reasoner->Update();

            _subreasoner1Consideration1->Veto();
            _subreasoner1Consideration2->Veto();

            _reasoner->Update();

            CHECK_MESSAGE(_subreasonerAction1->IsDone() == false,
                          "one all-vetoed cycle is fewer than NothingEligibleCycleLimit");

            _reasoner->Update();

            CHECK_MESSAGE(_subreasonerAction1->IsDone() == true,
                          "nothing has been eligible for NothingEligibleCycleLimit cycles");
        }

        TEST_CASE_FIXTURE(SubreasonerActionSpec, "RestartsItsCountWhenSomethingIsEligibleAgain")
        {
            _subreasonerAction1->SetDoneWhen(SubreasonerCompletion::NothingEligible);
            _subreasonerAction1->SetNothingEligibleCycleLimit(2);

            _reasoner->Update();

            _subreasoner1Consideration1->Veto();
            _subreasoner1Consideration2->Veto();

            _reasoner->Update();

            _subreasoner1Consideration1->Pass();

            _reasoner->Update();

            _subreasoner1Consideration1->Veto();

            _reasoner->Update();

            CHECK_MESSAGE(_subreasonerAction1->IsDone() == false,
                          "the count restarted when the subtree selected something");
        }

        TEST_CASE_FIXTURE(SubreasonerActionSpec,
                          "IsNotDoneUnderTheNothingEligibleRuleWhileItsReasonerChoosesFinishedOptions")
        {
            _subreasonerAction1->SetDoneWhen(SubreasonerCompletion::NothingEligible);

            _reasoner->Update();

            _subreasoner1RecordAction1->SetDone(true);

            CHECK_MESSAGE(_subreasonerAction1->IsDone() == false,
                          "a finished choice is not the end while something is still eligible");
        }

        TEST_CASE_FIXTURE(SubreasonerActionSpec, "IsNotDoneUnderTheReasonerDoneRuleWhileItContainsAScoringReasoner")
        {
            _subreasonerAction1->SetDoneWhen(SubreasonerCompletion::ReasonerDone);

            _reasoner->Update();

            _subreasoner1RecordAction1->SetDone(true);

            CHECK_MESSAGE(_subreasonerAction1->IsDone() == false, "a scoring reasoner never runs out of work");

            _subreasoner1Consideration1->Veto();
            _subreasoner1Consideration2->Veto();

            _reasoner->Update();

            CHECK_MESSAGE(_subreasonerAction1->IsDone() == false, "and nothing eligible is not its end either");
        }

        TEST_CASE_FIXTURE(SubreasonerActionSpec, "ReportsDoneUnderTheReasonerDoneRuleWhenItsSequenceRunsOffItsEnd")
        {
            auto sequence = std::make_unique<SequenceReasoner>();
            auto onlyStepAction = std::make_unique<RecordAction>("OnlyStep", *_executed);
            sequence->AddOption(std::make_unique<StubOption>(
                MakeOwnedList<ConsiderationBase>(std::make_unique<StubConsideration>(WeightValues::Neutral)),
                MakeOwnedList<ActionBase>(std::move(onlyStepAction))));

            SubreasonerAction sequenceAction(std::move(sequence));
            sequenceAction.SetDoneWhen(SubreasonerCompletion::ReasonerDone);

            sequenceAction.Select();
            sequenceAction.Update();

            CHECK_MESSAGE(sequenceAction.IsDone() == true, "the reasoner's own end counts under every rule");
        }

        TEST_CASE_FIXTURE(SubreasonerActionSpec, "LoadsItsCompletionRuleInAnyCasing")
        {
            const std::string_view snippet =
                "<Action Type=\"Subreasoner\" Name=\"Investigate\" DoneWhen=\"nothingeligible\"\n"
                "        NothingEligibleCycleLimit=\"3\">\n"
                "    <Reasoner Type=\"Sequence\"/>\n"
                "</Action>";
            // Port: the parsed snippet holds the root and the factories the creation data points at, here and below.
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;

            SubreasonerAction loaded;

            CHECK(loaded.Init(creationData) == true);
            CHECK(loaded.GetDoneWhen() == SubreasonerCompletion::NothingEligible);
            CHECK(loaded.GetNothingEligibleCycleLimit() == 3);
            CHECK(_logSink->GetEntries().empty());
        }

        TEST_CASE_FIXTURE(SubreasonerActionSpec, "LoadsEachCompletionRuleByName")
        {
            // Port: the three [TestCase] rows, each run in turn as doneWhen and rule. Each row starts with
            // BuildReasoners, as NUnit runs SetUp before each row.
            struct Row
            {
                std::string_view doneWhen;
                SubreasonerCompletion rule;
            };
            const Row rows[] = {
                {"SelectedOptionDone", SubreasonerCompletion::SelectedOptionDone},
                {"NothingEligible", SubreasonerCompletion::NothingEligible},
                {"ReasonerDone", SubreasonerCompletion::ReasonerDone},
            };

            for (const Row& row : rows)
            {
                BuildReasoners();

                std::string_view doneWhen = row.doneWhen;
                SubreasonerCompletion rule = row.rule;
                CAPTURE(doneWhen);

                std::string snippet = "<Action Type=\"Subreasoner\" Name=\"Investigate\" DoneWhen=\"" +
                                      std::string(doneWhen) +
                                      "\">\n"
                                      "    <Reasoner Type=\"Sequence\"/>\n"
                                      "</Action>";
                LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
                AiCreationData& creationData = parsed.CreationData;

                SubreasonerAction loaded;

                CHECK(loaded.Init(creationData) == true);
                CHECK(loaded.GetDoneWhen() == rule);
                CHECK(_logSink->GetEntries().empty());
            }
        }

        TEST_CASE_FIXTURE(SubreasonerActionSpec, "RefusesACompletionRuleThatNamesNothing")
        {
            const std::string_view snippet = "<Action Type=\"Subreasoner\" Name=\"Investigate\" DoneWhen=\"WhenReady\">\n"
                                             "    <Reasoner Type=\"Sequence\"/>\n"
                                             "</Action>";
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;

            SubreasonerAction loaded;

            CHECK(loaded.Init(creationData) == false);
            CHECK(_logSink->GetEntries() ==
                  StringList{
                      "Error guard.xml Line 1, the Action element's DoneWhen is not SelectedOptionDone, NothingEligible or ReasonerDone, it reads \"WhenReady\"",
                  });
        }

        TEST_CASE_FIXTURE(SubreasonerActionSpec, "RefusesANothingEligibleCycleLimitBelowOne")
        {
            const std::string_view snippet =
                "<Action Type=\"Subreasoner\" Name=\"Investigate\" DoneWhen=\"NothingEligible\"\n"
                "        NothingEligibleCycleLimit=\"0\">\n"
                "    <Reasoner Type=\"Sequence\"/>\n"
                "</Action>";
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;

            SubreasonerAction loaded;

            CHECK(loaded.Init(creationData) == false);
            CHECK(_logSink->GetEntries() ==
                  StringList{
                      "Error guard.xml Line 1, the Action element's NothingEligibleCycleLimit is not 1 or more, it reads \"0\"",
                  });
        }

        TEST_CASE_FIXTURE(SubreasonerActionSpec, "LoadsANothingEligibleCycleLimitOfOne")
        {
            // 1 is the lowest limit the action takes, above the 0 that RefusesANothingEligibleCycleLimitBelowOne refuses.
            const std::string_view snippet =
                "<Action Type=\"Subreasoner\" Name=\"Investigate\" DoneWhen=\"NothingEligible\"\n"
                "        NothingEligibleCycleLimit=\"1\">\n"
                "    <Reasoner Type=\"Sequence\"/>\n"
                "</Action>";
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;

            SubreasonerAction loaded;

            CHECK(loaded.Init(creationData) == true);
            CHECK(loaded.GetNothingEligibleCycleLimit() == 1);
            CHECK(_logSink->GetEntries().empty());
        }

        TEST_CASE_FIXTURE(SubreasonerActionSpec, "RefusesANothingEligibleCycleLimitThatIsNotANumber")
        {
            const std::string_view snippet =
                "<Action Type=\"Subreasoner\" Name=\"Investigate\" DoneWhen=\"NothingEligible\"\n"
                "        NothingEligibleCycleLimit=\"many\">\n"
                "    <Reasoner Type=\"Sequence\"/>\n"
                "</Action>";
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;

            SubreasonerAction loaded;

            CHECK(loaded.Init(creationData) == false);
            CHECK(_logSink->GetEntries() ==
                  StringList{
                      "Error guard.xml Line 1, the Action element's NothingEligibleCycleLimit is not a whole number, it reads \"many\"",
                  });
        }

        TEST_CASE_FIXTURE(SubreasonerActionSpec, "RefusesANothingEligibleCycleLimitUnderAnotherRule")
        {
            // No DoneWhen is set, so the rule defaults to SelectedOptionDone, and only NothingEligible takes a cycle
            // limit.
            const std::string_view snippet =
                "<Action Type=\"Subreasoner\" Name=\"Investigate\" NothingEligibleCycleLimit=\"3\">\n"
                "    <Reasoner Type=\"Sequence\"/>\n"
                "</Action>";
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;

            SubreasonerAction loaded;

            CHECK(loaded.Init(creationData) == false);
            CHECK(_logSink->GetEntries() ==
                  StringList{
                      "Error guard.xml Line 1, the Action element sets NothingEligibleCycleLimit under the SelectedOptionDone rule",
                  });
        }

        TEST_CASE_FIXTURE(SubreasonerActionSpec, "LoadsItsContainedReasoner")
        {
            const std::string_view snippet = "<Action Type=\"Subreasoner\" Name=\"Investigate\">\n"
                                             "    <Reasoner Type=\"Sequence\"/>\n"
                                             "</Action>";
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;

            SubreasonerAction loaded;

            CHECK(loaded.Init(creationData) == true);
            // Port: Is.InstanceOf is the type name the reasoner gives, and a null reasoner fails the check rather than
            // being read.
            CHECK((loaded.GetReasoner() != nullptr && loaded.GetReasoner()->GetTypeName() == "SequenceReasoner"));
            CHECK(_logSink->GetEntries().empty());
        }

        TEST_CASE_FIXTURE(SubreasonerActionSpec, "RefusesANodeWithNoReasoner")
        {
            const std::string_view snippet = "<Action Type=\"Subreasoner\" Name=\"Investigate\"/>";
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;

            // The factory refuses the short slot after Init returns true, so the test loads through the factory rather than
            // calling Init.
            // Port only: the action the C# declares inside the call as out ActionBase? loaded.
            std::unique_ptr<ActionBase> loaded;
            bool wasCreated = creationData.GetFactories().GetActions().TryCreate(creationData, loaded);

            CHECK(wasCreated == false);
            CHECK(loaded == nullptr);
            CHECK(_logSink->GetEntries() == StringList{
                                                "Error guard.xml Line 1, the Action element has no Reasoner element",
                                            });
        }
    }
}

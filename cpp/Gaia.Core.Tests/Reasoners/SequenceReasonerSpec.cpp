#include <doctest.h>

#include <Actions/ActionBase.h>
#include <Actions/SubreasonerAction.h>
#include <Considerations/ConsiderationBase.h>
#include <Helpers/OwnedList.h>
#include <Helpers/RecordAction.h>
#include <Helpers/SpecSupport.h>
#include <Helpers/StubConsideration.h>
#include <Helpers/StubOption.h>
#include <Options/OptionBase.h>
#include <Reasoners/RuleBasedReasoner.h>
#include <Reasoners/SequenceReasoner.h>
#include <WeightFunctions/WeightValues.h>

#include <algorithm>
#include <cstddef>
#include <memory>
#include <string>
#include <vector>

namespace Gaia::Core::Tests::Reasoners
{
    using namespace Gaia::Core::Reasoners;
    using Gaia::Core::Actions::ActionBase;
    using Gaia::Core::Actions::SubreasonerAction;
    using Gaia::Core::Considerations::ConsiderationBase;
    using Gaia::Core::WeightFunctions::WeightValues;
    using Helpers::MakeOwnedList;
    using Helpers::RecordAction;
    using Helpers::StubConsideration;
    using Helpers::StubOption;
    using StringList = std::vector<std::string>;

    /// <summary>
    ///     Covers <see cref="SequenceReasoner" />, which runs its options one at a time in the order they were added and
    ///     moves on when the selected option's <see cref="OptionBase.IsDone" /> is true.
    /// </summary>
    /// <remarks>
    ///     The fixture is three options, each holding a single <see cref="RecordAction" /> constructed with work left to
    ///     do, so the sequence holds each step until a test marks it done. The instantaneous tests mark steps done up front,
    ///     which is the case <see cref="ActionBase.IsDone" /> describes, an action that answers true from the moment it is
    ///     selected.
    /// </remarks>
    /// <seealso>"Modular AI", Section 8.5.3</seealso>
    class SequenceReasonerSpec
    {
    public:
        SequenceReasonerSpec()
        {
            BuildReasoner();
        }

        void BuildReasoner()
        {
            _executed = std::make_unique<StringList>();

            _sequenceReasoner = std::make_unique<SequenceReasoner>();
            _sequenceReasoner->Enable();

            auto option1Consideration = std::make_unique<StubConsideration>(WeightValues::Neutral);
            auto option2Consideration = std::make_unique<StubConsideration>(WeightValues::Neutral);
            auto option3Consideration = std::make_unique<StubConsideration>(WeightValues::Neutral);
            _option1Consideration = option1Consideration.get();
            _option2Consideration = option2Consideration.get();
            _option3Consideration = option3Consideration.get();

            auto option1RecordAction = std::make_unique<RecordAction>("Option1", *_executed, false);
            auto option2RecordAction = std::make_unique<RecordAction>("Option2", *_executed, false);
            auto option3RecordAction = std::make_unique<RecordAction>("Option3", *_executed, false);
            _option1RecordAction = option1RecordAction.get();
            _option2RecordAction = option2RecordAction.get();
            _option3RecordAction = option3RecordAction.get();

            auto option1 = std::make_unique<StubOption>(MakeOwnedList<ConsiderationBase>(std::move(option1Consideration)),
                                                        MakeOwnedList<ActionBase>(std::move(option1RecordAction)));
            auto option2 = std::make_unique<StubOption>(MakeOwnedList<ConsiderationBase>(std::move(option2Consideration)),
                                                        MakeOwnedList<ActionBase>(std::move(option2RecordAction)));
            auto option3 = std::make_unique<StubOption>(MakeOwnedList<ConsiderationBase>(std::move(option3Consideration)),
                                                        MakeOwnedList<ActionBase>(std::move(option3RecordAction)));

            _sequenceReasoner->AddOption(std::move(option1));
            _sequenceReasoner->AddOption(std::move(option2));
            _sequenceReasoner->AddOption(std::move(option3));
        }

    protected:
        std::unique_ptr<StringList> _executed;

        std::unique_ptr<SequenceReasoner> _sequenceReasoner;

        // Port: the reasoner owns its options and they own their considerations and actions, and the fixture keeps a
        // pointer to each to read it.
        StubConsideration* _option1Consideration = nullptr;
        StubConsideration* _option2Consideration = nullptr;
        StubConsideration* _option3Consideration = nullptr;

        RecordAction* _option1RecordAction = nullptr;
        RecordAction* _option2RecordAction = nullptr;
        RecordAction* _option3RecordAction = nullptr;

        /// <summary>Runs all three options to completion, marking each done in turn, leaving the sequence finished.</summary>
        void RunTheWholeSequence()
        {
            _sequenceReasoner->Update();

            _option1RecordAction->SetDone(true);

            _sequenceReasoner->Update();

            _option2RecordAction->SetDone(true);

            _sequenceReasoner->Update();

            _option3RecordAction->SetDone(true);

            _sequenceReasoner->Update();
        }

        // Port only: List.GetRange(index, count), the entries a spec reads from the given count on.
        StringList GetRange(std::size_t index, std::size_t count) const
        {
            return StringList(_executed->begin() + static_cast<std::ptrdiff_t>(index),
                              _executed->begin() + static_cast<std::ptrdiff_t>(index + count));
        }
    };

    TEST_SUITE("SequenceReasonerSpec")
    {
        TEST_CASE_FIXTURE(SequenceReasonerSpec, "SelectsTheFirstOptionOnTheFirstCycle")
        {
            _sequenceReasoner->Update();

            CHECK(*_executed == StringList{"Option1.Select", "Option1.Update"});
        }

        TEST_CASE_FIXTURE(SequenceReasonerSpec, "AdvancesToTheNextOptionWhenTheCurrentOneIsDone")
        {
            _sequenceReasoner->Update();

            _option1RecordAction->SetDone(true);

            _sequenceReasoner->Update();

            CHECK(*_executed == StringList{
                                    // @formatter:off
                                    "Option1.Select", "Option1.Update",
                                    "Option1.Deselect", "Option2.Select", "Option2.Update",
                                    // @formatter:on
                                });
        }

        TEST_CASE_FIXTURE(SequenceReasonerSpec, "StaysWithAnOptionThatIsNotDone")
        {
            _sequenceReasoner->Update();
            _sequenceReasoner->Update();
            _sequenceReasoner->Update();

            _option1RecordAction->SetDone(true);

            _sequenceReasoner->Update();

            // This is what separates a sequence from a RuleBasedReasoner or DualUtilityReasoner, which decide from the
            // current weights alone each cycle. The decision depends on what was chosen last cycle, not only on the current
            // situation.
            CHECK(*_executed == StringList{
                                    // @formatter:off
                                    "Option1.Select", "Option1.Update",
                                    "Option1.Update",
                                    "Option1.Update",
                                    "Option1.Deselect", "Option2.Select", "Option2.Update",
                                    // @formatter:on
                                });
        }

        TEST_CASE_FIXTURE(SequenceReasonerSpec, "RunsInstantaneousStepsInASingleCycle")
        {
            _option1RecordAction->SetDone(true);
            _option2RecordAction->SetDone(true);

            _sequenceReasoner->Update();

            // Option3 still has work, so the cycle stops there. The two instantaneous steps were passed with Select and
            // Deselect and no Update between, which is why an instantaneous action completes its work in OnSelect.
            CHECK(*_executed ==
                  StringList{
                      // @formatter:off
                      "Option1.Select", "Option1.Deselect", "Option2.Select", "Option2.Deselect", "Option3.Select", "Option3.Update",
                      // @formatter:on
                  });
        }

        TEST_CASE_FIXTURE(SequenceReasonerSpec, "FinishesAWhollyInstantaneousSequenceInOneCycle")
        {
            _option1RecordAction->SetDone(true);
            _option2RecordAction->SetDone(true);
            _option3RecordAction->SetDone(true);

            _sequenceReasoner->Update();

            CHECK(*_executed ==
                  StringList{
                      // @formatter:off
                      "Option1.Select", "Option1.Deselect", "Option2.Select", "Option2.Deselect", "Option3.Select", "Option3.Deselect",
                      // @formatter:on
                  });

            CHECK(_sequenceReasoner->GetSelectedOption() == nullptr);
            CHECK(_sequenceReasoner->IsDone() == true);
        }

        TEST_CASE_FIXTURE(SequenceReasonerSpec, "ExecutesOptionsEvenWhenTheirConsiderationsVetoThem")
        {
            // A RuleBasedReasoner or DualUtilityReasoner would select nothing here. This one executes every option
            // whatever the considerations report.
            _option1Consideration->Veto();
            _option2Consideration->Veto();
            _option3Consideration->Veto();

            _sequenceReasoner->Update();

            _option1RecordAction->SetDone(true);

            _sequenceReasoner->Update();

            _option2RecordAction->SetDone(true);

            _sequenceReasoner->Update();

            CHECK(*_executed == StringList{
                                    // @formatter:off
                                    "Option1.Select", "Option1.Update",
                                    "Option1.Deselect", "Option2.Select", "Option2.Update",
                                    "Option2.Deselect", "Option3.Select", "Option3.Update",
                                    // @formatter:on
                                });
        }

        TEST_CASE_FIXTURE(SequenceReasonerSpec, "SelectsNothingOnceEveryOptionHasRun")
        {
            RunTheWholeSequence();

            // Running off the end deselects the last option and leaves the index past it, which is what makes IsDone
            // report true.
            CHECK(*_executed == StringList{
                                    // @formatter:off
                                    "Option1.Select", "Option1.Update",
                                    "Option1.Deselect", "Option2.Select", "Option2.Update",
                                    "Option2.Deselect", "Option3.Select", "Option3.Update",
                                    "Option3.Deselect",
                                    // @formatter:on
                                });

            CHECK(_sequenceReasoner->GetSelectedOption() == nullptr);
            CHECK(_sequenceReasoner->IsDone() == true);
        }

        TEST_CASE_FIXTURE(SequenceReasonerSpec, "DoesNotRestartAfterFinishing")
        {
            RunTheWholeSequence();

            int countAfterFinishing = static_cast<int>(_executed->size());

            _sequenceReasoner->Update();
            _sequenceReasoner->Update();

            // Running out of options is terminal rather than a loop back to the start.
            CHECK(GetRange(static_cast<std::size_t>(countAfterFinishing),
                           _executed->size() - static_cast<std::size_t>(countAfterFinishing))
                      .empty());
        }

        TEST_CASE_FIXTURE(SequenceReasonerSpec, "StartsOverWhenEnabledAgain")
        {
            RunTheWholeSequence();

            int countAfterFinishing = static_cast<int>(_executed->size());

            _option1RecordAction->SetDone(false);

            _sequenceReasoner->Disable();
            _sequenceReasoner->Enable();

            _sequenceReasoner->Update();

            // A SequenceReasoner held by a SubreasonerAction is enabled every time its containing option is selected, so
            // being enabled has to put it back at the top.
            CHECK(GetRange(static_cast<std::size_t>(countAfterFinishing),
                           _executed->size() - static_cast<std::size_t>(countAfterFinishing)) ==
                  StringList{"Option1.Select", "Option1.Update"});
        }

        TEST_CASE_FIXTURE(SequenceReasonerSpec, "AbandonsTheRunningOptionWhenDisabled")
        {
            _sequenceReasoner->Update();

            _sequenceReasoner->Disable();

            // Disabling mid-run tears down whatever was executing rather than leaving it selected. The last entry
            // comes from Disable rather than from a cycle.
            CHECK(*_executed == StringList{
                                    // @formatter:off
                                    "Option1.Select", "Option1.Update",
                                    "Option1.Deselect",
                                    // @formatter:on
                                });

            CHECK_MESSAGE(_sequenceReasoner->IsDone() == false,
                          "an abandoned run is not a finished one, being enabled again starts it over");
        }

        TEST_CASE_FIXTURE(SequenceReasonerSpec, "HoldsItsStepThroughATransientVeto")
        {
            // One cycle in which the nested RuleBasedReasoner has nothing eligible must hold the sequence at the fight step
            // rather than read as that step completing. With nothing selected, the nested reasoner has no selected option
            // to be done, so under its default rule the SubreasonerAction holding it is not done and the sequence stays
            // on that step.
            auto nested = std::make_unique<RuleBasedReasoner>();
            auto ownedNestedGate = std::make_unique<StubConsideration>(WeightValues::Neutral);
            StubConsideration& nestedGate = *ownedNestedGate;
            auto nestedAction = std::make_unique<RecordAction>("Nested.Work", *_executed, false);
            auto nestedOption = std::make_unique<StubOption>(MakeOwnedList<ConsiderationBase>(std::move(ownedNestedGate)),
                                                             MakeOwnedList<ActionBase>(std::move(nestedAction)));
            nested->AddOption(std::move(nestedOption));

            auto fightStep = std::make_unique<SubreasonerAction>(std::move(nested));
            auto fightOption = std::make_unique<StubOption>(
                MakeOwnedList<ConsiderationBase>(std::make_unique<StubConsideration>(WeightValues::Neutral)),
                MakeOwnedList<ActionBase>(std::move(fightStep)));

            auto lootAction = std::make_unique<RecordAction>("Loot", *_executed, false);
            auto lootOption = std::make_unique<StubOption>(
                MakeOwnedList<ConsiderationBase>(std::make_unique<StubConsideration>(WeightValues::Neutral)),
                MakeOwnedList<ActionBase>(std::move(lootAction)));

            SequenceReasoner sequence;
            sequence.AddOption(std::move(fightOption));
            sequence.AddOption(std::move(lootOption));
            sequence.Enable();

            sequence.Update();

            nestedGate.Veto();
            sequence.Update();

            nestedGate.Set(WeightValues::Neutral);
            sequence.Update();

            CHECK_MESSAGE(std::none_of(_executed->begin(), _executed->end(),
                                       [](const std::string& entry) { return entry == "Loot.Select"; }),
                          "the cycle with nothing eligible did not advance the sequence past the fight");
            CHECK_MESSAGE(std::count_if(_executed->begin(), _executed->end(),
                                        [](const std::string& entry) { return entry == "Nested.Work.Select"; }) == 2,
                          "the nested work resumed once something was eligible again");
        }
    }
}

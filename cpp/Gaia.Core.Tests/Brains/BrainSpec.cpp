#include <doctest.h>

#include <Actions/ActionBase.h>
#include <Blackboards/BrainBlackboard.h>
#include <Brains/Brain.h>
#include <Considerations/ConsiderationBase.h>
#include <Entities/Actor.h>
#include <Helpers/AssertRecorder.h>
#include <Helpers/OwnedList.h>
#include <Helpers/RecordAction.h>
#include <Helpers/RecordingLogSink.h>
#include <Helpers/SpecSupport.h>
#include <Helpers/StubOption.h>
#include <Reasoners/DualUtilityReasoner.h>

#include <memory>
#include <string>
#include <vector>

namespace Gaia::Core::Tests::Brains
{
    using namespace Gaia::Core::Brains;
    using Gaia::Core::Actions::ActionBase;
    using Gaia::Core::Blackboards::BrainBlackboard;
    using Gaia::Core::Considerations::ConsiderationBase;
    using Gaia::Core::Entities::Actor;
    using Gaia::Core::Reasoners::DualUtilityReasoner;
    using Helpers::MakeOwnedList;
    using Helpers::RecordAction;
    using Helpers::RecordingLogSink;
    using Helpers::StubOption;
    using StringList = std::vector<std::string>;

    /// <summary>Covers how enabling, disabling and updating a <see cref="Brain" /> reaches whatever its reasoner runs.</summary>
    /// <remarks>
    ///     The reasoner is a <see cref="RuleBasedReasoner" /> rather than a stub, with one always-valid option holding a
    ///     <see cref="RecordAction" />, so what is asserted is which lifecycle calls reached the action rather than anything
    ///     about how the reasoner decided.
    /// </remarks>
    // Port: the reasoner is a DualUtilityReasoner, since RuleBasedReasoner is not in the pilot. With one always-valid
    // option of weight 1 every roll lands on it, so it selects as the rule-based reasoner does.
    class BrainSpec
    {
    public:
        BrainSpec()
        {
            BuildBrain();
        }

        void BuildBrain()
        {
            _logSink = std::make_unique<RecordingLogSink>();
            _executed = std::make_unique<StringList>();

            auto action = std::make_unique<RecordAction>("Idle", *_executed, false);
            auto option = std::make_unique<StubOption>(MakeOwnedList<ConsiderationBase>(),
                                                       MakeOwnedList<ActionBase>(std::move(action)));

            auto reasoner = std::make_unique<DualUtilityReasoner>();
            reasoner->AddOption(std::move(option));
            _reasoner = reasoner.get();

            _brain = std::make_unique<Brain>();
            _brain->SetRootReasoner(std::move(reasoner));

            // The actor a loading test hands the creation data as Self, so the loaded brain takes its name.
            _guard = std::make_unique<Actor>();
            _guard->SetName("Guard");
        }

    protected:
        std::unique_ptr<RecordingLogSink> _logSink;

        std::unique_ptr<StringList> _executed;

        // Port: the brain owns its reasoner, and the fixture keeps a pointer to read it.
        DualUtilityReasoner* _reasoner = nullptr;
        std::unique_ptr<Brain> _brain;

        std::unique_ptr<Actor> _guard;
    };

    TEST_SUITE("BrainSpec")
    {
        TEST_CASE_FIXTURE(BrainSpec, "StartsDisabled")
        {
            CHECK(_brain->IsEnabled() == false);
            CHECK(_reasoner->IsEnabled() == false);
        }

        TEST_CASE_FIXTURE(BrainSpec, "HasABlackboardOfItsOwn")
        {
            Brain anotherBrain;

            BrainBlackboard* blackboard = &_brain->GetBlackboard();

            CHECK(blackboard != nullptr);
            CHECK(blackboard != &anotherBrain.GetBlackboard());
        }

        TEST_CASE_FIXTURE(BrainSpec, "TakesItsRootReasonerAtConstruction")
        {
            // Port: a brain owns its reasoner, so the fixture's reasoner, which its brain owns, cannot be handed to a
            // second brain. This test builds a reasoner of its own.
            auto reasoner = std::make_unique<DualUtilityReasoner>();
            DualUtilityReasoner* handedOver = reasoner.get();

            Brain constructed(std::move(reasoner));

            CHECK(constructed.GetRootReasoner() == handedOver);
        }

        TEST_CASE_FIXTURE(BrainSpec, "EnablesItsReasonerWhenEnabled")
        {
            _brain->Enable();

            CHECK(_brain->IsEnabled() == true);
            CHECK(_reasoner->IsEnabled() == true);
        }

        TEST_CASE_FIXTURE(BrainSpec, "UpdatesItsReasonerWhileEnabled")
        {
            _brain->Enable();

            _brain->Update();
            _brain->Update();

            CHECK(*_executed == StringList{"Idle.Select", "Idle.Update", "Idle.Update"});
        }

        TEST_CASE_FIXTURE(BrainSpec, "DoesNothingWhenUpdatedBeforeBeingEnabled")
        {
            _brain->Update();

            CHECK(_executed->empty());
        }

        TEST_CASE_FIXTURE(BrainSpec, "TearsDownWhatItWasRunningWhenDisabled")
        {
            // Disabling the reasoner deselects its option, which deselects the action. The player taking control of the
            // AI character should not leave the AI's last action running underneath.
            _brain->Enable();
            _brain->Update();

            _brain->Disable();

            CHECK(_brain->IsEnabled() == false);
            CHECK(_reasoner->IsEnabled() == false);
            CHECK(*_executed == StringList{"Idle.Select", "Idle.Update", "Idle.Deselect"});
        }

        TEST_CASE_FIXTURE(BrainSpec, "StaysQuietAfterBeingDisabled")
        {
            _brain->Enable();
            _brain->Update();
            _brain->Disable();

            _executed->clear();

            _brain->Update();

            CHECK(_executed->empty());
        }

        // Skipped: CountsNoCyclesWhileDisabled, which covers only BrainMonitor, not in the pilot.

        TEST_CASE_FIXTURE(BrainSpec, "StartsAgainWhenReEnabled")
        {
            _brain->Enable();
            _brain->Update();
            _brain->Disable();

            _executed->clear();

            _brain->Enable();
            _brain->Update();

            CHECK(*_executed == StringList{"Idle.Select", "Idle.Update"});
        }

        // Skipped: EnablesOnlyOnce, which needs a SequenceReasoner, not in the pilot, to make a restart observable.

        TEST_CASE_FIXTURE(BrainSpec, "DoesNothingWithNoReasoner")
        {
            Brain emptyBrain;

            emptyBrain.Enable();

            CHECK_NO_ASSERTS(emptyBrain.Update());
            CHECK_NO_ASSERTS(emptyBrain.Disable());
        }

        TEST_CASE_FIXTURE(BrainSpec, "WarnsWhenItIsEnabledWithNoReasoner")
        {
            Brain emptyBrain;
            emptyBrain.SetLogSink(*_logSink);
            emptyBrain.SetLogChannel("Sentry");

            emptyBrain.Enable();

            CHECK(_logSink->GetEntries() == StringList{"Warning Sentry brain enabled with no root reasoner"});
        }

        // Skipped: LoadsItsRootReasonerAndStampsItsChannel, which covers only Init, loading from a file.

        // Skipped: GivesItsOwnBlackboardToWhatItLoads, which covers only Init, loading from a file.

        // Skipped: RefusesElementsItDoesNotTake, which covers only Init, loading from a file.

        // Skipped: RefusesAnAttributeOnTheBrainElement, which covers only Init, loading from a file.

        // Skipped: RefusesATypeOnTheBrainElement, which covers only Init, loading from a file.

        // Skipped: LoadsABrainElementWithNoReasoner, which covers only Init, loading from a file.

        // Skipped: RefusesASecondReasoner, which covers only Init, loading from a file.

        // Skipped: StampsItsBlackboardWithItsSinkAndChannel, which covers only Init, loading from a file.

        // Skipped: LetsAFaultOutByDefault, which covers only FaultPolicy, not in the pilot since the port throws none.

        // Skipped: ContainsAFaultWhenAskedTo, which covers only FaultPolicy, not in the pilot since the port throws none.

        // Skipped: ReportsAFaultThatThrowsAgainWhileStopping, which covers only FaultPolicy, not in the pilot since the
        // port throws none.

        // Skipped: StaysStoppedWhenEnabledAfterAFault, which covers only FaultPolicy, not in the pilot since the port
        // throws none.

        // Not in the pilot: BuildThrowingBrain, a helper for the skipped fault tests.
    }
}

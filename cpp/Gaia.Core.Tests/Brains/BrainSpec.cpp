#include <doctest.h>

#include <Actions/ActionBase.h>
#include <Blackboards/BrainBlackboard.h>
#include <Brains/Brain.h>
#include <Considerations/ConsiderationBase.h>
#include <Entities/Actor.h>
#include <Factories/AiCreationData.h>
#include <Helpers/AssertRecorder.h>
#include <Helpers/LoadingSpecHelpers.h>
#include <Helpers/OwnedList.h>
#include <Helpers/RecordAction.h>
#include <Helpers/RecordingLogSink.h>
#include <Helpers/SpecSupport.h>
#include <Helpers/StubOption.h>
#include <Reasoners/RuleBasedReasoner.h>
#include <Reasoners/SequenceReasoner.h>
#include <Services/Diagnostics/BrainMonitor.h>
#include <Services/Diagnostics/MonitorSettings.h>
#include <Strings/AiString.h>

#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace Gaia::Core::Tests::Brains
{
    using namespace Gaia::Core::Brains;
    using Gaia::Core::Actions::ActionBase;
    using Gaia::Core::Blackboards::BrainBlackboard;
    using Gaia::Core::Considerations::ConsiderationBase;
    using Gaia::Core::Entities::Actor;
    using Gaia::Core::Factories::AiCreationData;
    using Gaia::Core::Reasoners::RuleBasedReasoner;
    using Gaia::Core::Reasoners::SequenceReasoner;
    using Gaia::Core::Services::Diagnostics::BrainMonitor;
    using Gaia::Core::Services::Diagnostics::MonitorSettings;
    using Gaia::Core::Strings::AiString;
    using Helpers::LoadingSpecHelpers;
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

            auto reasoner = std::make_unique<RuleBasedReasoner>();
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

        // Port only: the monitor CountsNoCyclesWhileDisabled attaches to the fixture's brain. The game owns a brain's
        // monitor and keeps it alive longer than the brain, so the fixture holds it, declared before the brain.
        std::unique_ptr<BrainMonitor> _monitor;

        // Port: the brain owns its reasoner, and the fixture keeps a pointer to read it.
        RuleBasedReasoner* _reasoner = nullptr;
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
            auto reasoner = std::make_unique<RuleBasedReasoner>();
            RuleBasedReasoner* handedOver = reasoner.get();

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

        TEST_CASE_FIXTURE(BrainSpec, "CountsNoCyclesWhileDisabled")
        {
            // The monitor's count numbers the cycles in the decision history. An Update on a disabled brain runs no cycle,
            // so it leaves the count where it was.
            MonitorSettings settings;
            // Port: the monitor is held in the fixture, which keeps it alive longer than the brain.
            _monitor = std::make_unique<BrainMonitor>(settings);
            BrainMonitor& monitor = *_monitor;
            _brain->SetMonitor(&monitor);

            _brain->Enable();
            _brain->Update();
            _brain->Disable();

            _brain->Update();

            CHECK(monitor.GetCycleIndex() == 1);
        }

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

        TEST_CASE_FIXTURE(BrainSpec, "EnablesOnlyOnce")
        {
            // A second Enable must not restart the reasoner. A SequenceReasoner makes that observable, since enabling one
            // puts it back at its first option. The sequence here is mid-run on Third, having passed its instantaneous
            // First and Second in the first cycle. A restart would set its position back to First, so stepping on once
            // Third finishes would land on Second and replay it instead of finishing the sequence.
            auto firstAction = std::make_unique<RecordAction>("First", *_executed);
            auto secondAction = std::make_unique<RecordAction>("Second", *_executed);
            // Port: the third step owns its action, so the test keeps a reference to it to set it done afterwards.
            auto ownedThirdAction = std::make_unique<RecordAction>("Third", *_executed, false);
            RecordAction& thirdAction = *ownedThirdAction;

            auto firstStep = std::make_unique<StubOption>(MakeOwnedList<ConsiderationBase>(),
                                                          MakeOwnedList<ActionBase>(std::move(firstAction)));
            auto secondStep = std::make_unique<StubOption>(MakeOwnedList<ConsiderationBase>(),
                                                           MakeOwnedList<ActionBase>(std::move(secondAction)));
            auto thirdStep = std::make_unique<StubOption>(MakeOwnedList<ConsiderationBase>(),
                                                          MakeOwnedList<ActionBase>(std::move(ownedThirdAction)));

            auto sequence = std::make_unique<SequenceReasoner>();
            sequence->AddOption(std::move(firstStep));
            sequence->AddOption(std::move(secondStep));
            sequence->AddOption(std::move(thirdStep));

            Brain brain;
            brain.SetRootReasoner(std::move(sequence));

            brain.Enable();
            brain.Update();
            brain.Update();

            brain.Enable();

            thirdAction.SetDone(true);
            brain.Update();

            CHECK(*_executed ==
                  StringList{
                      // @formatter:off
                      "First.Select", "First.Deselect", "Second.Select", "Second.Deselect", "Third.Select", "Third.Update",
                      "Third.Update",
                      "Third.Deselect",
                      // @formatter:on
                  });
        }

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

        TEST_CASE_FIXTURE(BrainSpec, "LoadsItsRootReasonerAndStampsItsChannel")
        {
            const std::string_view snippet = "<Brain>\n"
                                             "    <Reasoner Type=\"RuleBased\">\n"
                                             "        <Option Type=\"ConsiderationAndAction\" Name=\"Idle\"/>\n"
                                             "    </Reasoner>\n"
                                             "</Brain>";
            // Port: the parsed snippet holds the root and the factories the creation data points at, here and below.
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;

            creationData.SetSelf(_guard.get());

            AiString guardChannel = "Guard";
            Brain loaded;

            CHECK(loaded.Init(creationData) == true);
            // Port: Is.InstanceOf is the type name the reasoner gives, and a null reasoner fails the check rather than
            // being read, here and below.
            CHECK((loaded.GetRootReasoner() != nullptr && loaded.GetRootReasoner()->GetTypeName() == "RuleBasedReasoner"));
            CHECK_MESSAGE(loaded.GetLogChannel() == guardChannel, "the channel comes from the Self actor's name");
            CHECK_MESSAGE((loaded.GetRootReasoner() != nullptr && loaded.GetRootReasoner()->GetLogChannel() == guardChannel),
                          "and reaches the tree beneath");
            CHECK(_logSink->GetEntries().empty());
        }

        TEST_CASE_FIXTURE(BrainSpec, "GivesItsOwnBlackboardToWhatItLoads")
        {
            // The Watch option vetoes while SeesPlayer is missing, so it only runs if the loaded consideration reads
            // the brain's own blackboard, the one the host writes to after loading.
            const std::string_view snippet = "<Brain>\n"
                                             "    <Reasoner Type=\"RuleBased\">\n"
                                             "        <Option Type=\"ConsiderationAndAction\" Name=\"Watch\">\n"
                                             "            <Consideration Type=\"BooleanVariable\" Variable=\"SeesPlayer\">\n"
                                             "                <Missing Multiplier=\"0\"/>\n"
                                             "                <WeightFunction Type=\"Boolean\"/>\n"
                                             "            </Consideration>\n"
                                             "        </Option>\n"
                                             "    </Reasoner>\n"
                                             "</Brain>";
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;

            Brain loaded;

            CHECK(loaded.Init(creationData) == true);

            loaded.GetBlackboard().SetBool("SeesPlayer", true);
            loaded.Enable();
            loaded.Update();

            CHECK_MESSAGE((loaded.GetRootReasoner() != nullptr && loaded.GetRootReasoner()->GetSelectedOption() != nullptr),
                          "the loaded consideration read the value off the brain's own blackboard");
        }

        TEST_CASE_FIXTURE(BrainSpec, "RefusesElementsItDoesNotTake")
        {
            const std::string_view snippet = "<Brain>\n"
                                             "    <Option Type=\"ConsiderationAndAction\" Name=\"Stray\"/>\n"
                                             "</Brain>";
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;

            Brain loaded;

            CHECK(loaded.Init(creationData) == false);
            CHECK(_logSink->GetEntries() == StringList{
                                                "Error guard.xml Line 2, the Brain element does not take Option elements",
                                            });
        }

        TEST_CASE_FIXTURE(BrainSpec, "RefusesAnAttributeOnTheBrainElement")
        {
            const std::string_view snippet = "<Brain Name=\"Guard\">\n"
                                             "    <Reasoner Type=\"RuleBased\"/>\n"
                                             "</Brain>";
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;

            Brain loaded;

            CHECK(loaded.Init(creationData) == false);
            CHECK_MESSAGE(loaded.GetRootReasoner() == nullptr, "the refusal comes before any child is built");
            CHECK(_logSink->GetEntries() == StringList{
                                                "Error guard.xml Line 1, the Brain element does not take the Name attribute",
                                            });
        }

        TEST_CASE_FIXTURE(BrainSpec, "RefusesATypeOnTheBrainElement")
        {
            // No factory picks a brain by a Type, so a Type on the root is a stray, refused as any other attribute the
            // description does not name.
            LoadingSpecHelpers::LoadedSnippet parsed =
                LoadingSpecHelpers::ParseForLoad("<Brain Type=\"Guard\"/>", *_logSink);
            AiCreationData& creationData = parsed.CreationData;

            Brain loaded;

            CHECK(loaded.Init(creationData) == false);
            CHECK(_logSink->GetEntries() == StringList{
                                                "Error guard.xml Line 1, the Brain element does not take the Type attribute",
                                            });
        }

        TEST_CASE_FIXTURE(BrainSpec, "LoadsABrainElementWithNoReasoner")
        {
            // The root's Reasoner slot has a MinCount of 0, so the check after the children load refuses nothing.
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad("<Brain/>", *_logSink);
            AiCreationData& creationData = parsed.CreationData;

            Brain loaded;

            CHECK(loaded.Init(creationData) == true);
            CHECK(loaded.GetRootReasoner() == nullptr);
            CHECK(_logSink->GetEntries().empty());
        }

        TEST_CASE_FIXTURE(BrainSpec, "RefusesASecondReasoner")
        {
            const std::string_view snippet = "<Brain>\n"
                                             "    <Reasoner Type=\"RuleBased\"/>\n"
                                             "    <Reasoner Type=\"RuleBased\"/>\n"
                                             "</Brain>";
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;

            Brain loaded;

            CHECK(loaded.Init(creationData) == false);
            CHECK_MESSAGE((_logSink->GetEntries() ==
                              StringList{
                                  "Error guard.xml Line 3, the Brain element takes only one Reasoner element",
                              }),
                          "silently keeping one of two reasoners would ship half the author's tree");
        }

        TEST_CASE_FIXTURE(BrainSpec, "StampsItsBlackboardWithItsSinkAndChannel")
        {
            const std::string_view snippet = "<Brain>\n"
                                             "    <Reasoner Type=\"RuleBased\"/>\n"
                                             "</Brain>";
            LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
            AiCreationData& creationData = parsed.CreationData;

            creationData.SetSelf(_guard.get());

            Brain loaded;

            CHECK(loaded.Init(creationData) == true);
            CHECK_MESSAGE(&loaded.GetBlackboard().GetLogSink() == _logSink.get(),
                          "a mismatch on the character's own store reports where the brain reports");
            CHECK(loaded.GetBlackboard().GetLogChannel().GetText() == "Guard");
        }

        // Skipped: LetsAFaultOutByDefault, which covers only FaultPolicy, not in C++ since the port throws none.

        // Skipped: ContainsAFaultWhenAskedTo, which covers only FaultPolicy, not in C++ since the port throws none.

        // Skipped: ReportsAFaultThatThrowsAgainWhileStopping, which covers only FaultPolicy, not in C++ since the port
        // throws none.

        // Skipped: StaysStoppedWhenEnabledAfterAFault, which covers only FaultPolicy, not in C++ since the port throws
        // none.

        // Not in C++: BuildThrowingBrain, a helper for the skipped fault tests.

        // Port only, from here to the end of the fixture: a test with no C# twin. A loaded component given no time or
        // random source of the host's reads the creation data's default one, which the C# collector keeps alive while the
        // component holds it. The brain keeps a share of them, so the brain runs after every copy of the creation data is
        // gone, which the memory checkers would report otherwise. A second load that leaves the reasoner in place leaves
        // the share in place with it.
        TEST_CASE_FIXTURE(BrainSpec, "KeepsTheDefaultSourcesItsLoadedComponentsRead")
        {
            const std::string_view snippet = "<Brain>\n"
                                             "    <Reasoner Type=\"DualUtility\">\n"
                                             "        <Option Type=\"ConsiderationAndAction\" Name=\"Wait\">\n"
                                             "            <Action Type=\"Pause\" Name=\"Wait\" Duration=\"60\"/>\n"
                                             "        </Option>\n"
                                             "    </Reasoner>\n"
                                             "</Brain>";
            Brain loaded;

            {
                LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
                AiCreationData& creationData = parsed.CreationData;

                CHECK(loaded.Init(creationData) == true);
            }

            // The reasoner rolls on its default random source, and the pause reads the time from its default clock.
            loaded.Enable();
            loaded.Update();
            loaded.Update();

            // A Brain element with no Reasoner child keeps the reasoner loaded above, which still reads the first load's
            // sources.
            {
                LoadingSpecHelpers::LoadedSnippet reloaded = LoadingSpecHelpers::ParseForLoad("<Brain/>", *_logSink);

                CHECK(loaded.Init(reloaded.CreationData) == true);
            }

            loaded.Update();

            CHECK((loaded.GetRootReasoner() != nullptr && loaded.GetRootReasoner()->GetSelectedOption() != nullptr));
        }
    }
}

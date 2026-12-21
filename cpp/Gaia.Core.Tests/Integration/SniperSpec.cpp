#include <doctest.h>

#include <Actions/ActionBase.h>
#include <Actions/PauseAction.h>
#include <Actions/SubreasonerAction.h>
#include <Blackboards/BrainBlackboard.h>
#include <Brains/Brain.h>
#include <Considerations/BooleanVariableConsideration.h>
#include <Considerations/ConsiderationBase.h>
#include <Considerations/DistanceConsideration.h>
#include <Considerations/EntityExistsConsideration.h>
#include <Considerations/ExecutionHistoryConsideration.h>
#include <Entities/Actor.h>
#include <Entities/EntityBase.h>
#include <Helpers/OwnedList.h>
#include <Helpers/RecordAction.h>
#include <Helpers/RecordActionFactory.h>
#include <Helpers/RecordingLogSink.h>
#include <Helpers/SpecSupport.h>
#include <Helpers/StubEntity.h>
#include <Helpers/StubOption.h>
#include <Reasoners/RuleBasedReasoner.h>
#include <Reasoners/SequenceReasoner.h>
#include <Regions/CircleRegion.h>
#include <Regions/RectangleRegion.h>
#include <Services/Random/FixedRandomSource.h>
#include <Services/Time/ManualTimeSource.h>
#include <Services/Time/Seconds.h>
#include <Spatial/Vector2.h>
#include <Spatial/Vector3.h>
#include <Targets/PositionTarget.h>
#include <Targets/SelfTarget.h>
#include <WeightFunctions/BooleanWeightFunction.h>
#include <WeightFunctions/ConstantWeightFunction.h>
#include <WeightFunctions/FloatSequenceEntry.h>
#include <WeightFunctions/FloatSequenceWeightFunction.h>
#include <WeightFunctions/WeightValues.h>

#include <memory>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace Gaia::Core::Tests::Integration
{
    using Gaia::Core::Actions::ActionBase;
    using Gaia::Core::Actions::PauseAction;
    using Gaia::Core::Actions::SubreasonerAction;
    using Gaia::Core::Brains::Brain;
    using Gaia::Core::Considerations::BooleanVariableConsideration;
    using Gaia::Core::Considerations::ConsiderationBase;
    using Gaia::Core::Considerations::DistanceConsideration;
    using Gaia::Core::Considerations::EntityExistsConsideration;
    using Gaia::Core::Considerations::ExecutionHistoryConsideration;
    using Gaia::Core::Entities::Actor;
    using Gaia::Core::Entities::EntityBase;
    using Gaia::Core::Reasoners::RuleBasedReasoner;
    using Gaia::Core::Reasoners::SequenceReasoner;
    using Gaia::Core::Regions::CircleRegion;
    using Gaia::Core::Regions::RectangleRegion;
    using Gaia::Core::Services::Random::FixedRandomSource;
    using Gaia::Core::Services::Time::ManualTimeSource;
    using Gaia::Core::Services::Time::Seconds;
    using Gaia::Core::Spatial::Vector2;
    using Gaia::Core::Spatial::Vector3;
    using Gaia::Core::Targets::PositionTarget;
    using Gaia::Core::Targets::SelfTarget;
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
    ///     Covers the sniper from the chapter's running example, the library's reasoners, considerations, weight
    ///     functions, regions and targets working together as a whole brain, with test helpers for the options, the contacts
    ///     and the game's own actions.
    /// </summary>
    /// <remarks>
    ///     <para>
    ///         The sniper waits until there are enemies in its kill zone, then takes a shot as long as its line of retreat
    ///         is clear and it is not under attack. Under attack it retreats if it can and fights back if it cannot. A
    ///         <see cref="RuleBasedReasoner" /> holds those four options in priority order, and the Snipe option runs a
    ///         <see cref="SequenceReasoner" /> of set pose, raise weapon, a <see cref="PauseAction" /> and fire.
    ///     </para>
    ///     <para>
    ///         Sensing belongs to the game, so the spec stands in for its sensors. Before each cycle it sorts the contacts
    ///         the sniper knows about into the kill zone list and the retreat route list by asking the two regions, and the
    ///         <see cref="EntityExistsConsideration" /> instances read those lists. The concrete actions are
    ///         <see cref="RecordAction" /> instances, so what is asserted is the order things were selected in.
    ///     </para>
    /// </remarks>
    /// <seealso>"Modular AI", Section 8.3.3</seealso>
    class SniperSpec
    {
    public:
        SniperSpec()
        {
            BuildSniper();
        }

        void BuildSniper()
        {
            _timeSource = std::make_unique<ManualTimeSource>();
            _executed = std::make_unique<StringList>();
            _logSink = std::make_unique<RecordingLogSink>();
            _recordActionFactory = std::make_unique<RecordActionFactory>(*_executed, *_logSink, CharacterName);
            _contacts = std::make_unique<std::vector<EntityBase*>>();

            _sniper = std::make_unique<Actor>();
            _sniper->SetName(CharacterName);
            _sniper->SetPosition(Vector3(0.0f, 10.0f, 0.0f));

            // The kill zone is 150 meters out. The line of retreat runs the other way.
            _killZone = std::make_unique<CircleRegion>();
            _killZone->SetOrigin(Vector3(0.0f, 0.0f, 150.0f));
            _killZone->SetRadius(40.0f);
            _retreatRoute = std::make_unique<RectangleRegion>();
            _retreatRoute->SetOrigin(Vector3(0.0f, 0.0f, -105.0f));
            _retreatRoute->SetExtents(Vector2(5.0f, 95.0f));

            _brain = std::make_unique<Brain>();
            _brain->SetLogSink(*_logSink);
            _brain->SetLogChannel(CharacterName);
            _sniper->SetBrain(_brain.get());

            _targetsInKillZone = std::make_unique<std::vector<EntityBase*>>();
            _threatsOnRetreatRoute = std::make_unique<std::vector<EntityBase*>>();

            _brain->GetBlackboard().SetBool("IsUnderFire", false);
            _brain->GetBlackboard().SetEntityList("TargetsInKillZone", *_targetsInKillZone);
            _brain->GetBlackboard().SetEntityList("ThreatsOnRetreatRoute", *_threatsOnRetreatRoute);

            auto reasoner = std::make_unique<RuleBasedReasoner>();
            reasoner->SetLogSink(*_logSink);
            reasoner->SetLogChannel(CharacterName);
            reasoner->AddOption(BuildRetreatOption());
            reasoner->AddOption(BuildFightBackOption());
            reasoner->AddOption(BuildSnipeOption());
            reasoner->AddOption(BuildHideOption());

            _brain->SetRootReasoner(std::move(reasoner));
            _brain->Enable();
        }

    protected:
        static constexpr std::string_view CharacterName = "Sniper";

        static constexpr Vector3 InKillZone = Vector3(10.0f, 0.0f, 140.0f);
        static constexpr Vector3 OnRetreatRoute = Vector3(0.0f, 0.0f, -50.0f);

        static inline const Seconds OneCycleTime = Seconds(1.0f);
        static inline const Seconds CooldownMinTime = Seconds(60.0f);
        static inline const Seconds CooldownMaxTime = Seconds(120.0f);
        static inline const Seconds AimTime = Seconds(2.0f);

        std::unique_ptr<ManualTimeSource> _timeSource;
        std::unique_ptr<StringList> _executed;
        std::unique_ptr<RecordingLogSink> _logSink;
        std::unique_ptr<RecordActionFactory> _recordActionFactory;
        std::unique_ptr<std::vector<EntityBase*>> _contacts;
        std::unique_ptr<std::vector<EntityBase*>> _targetsInKillZone;
        std::unique_ptr<std::vector<EntityBase*>> _threatsOnRetreatRoute;

        // Port: the roll the cooldown's weight function refers to, which the fixture owns. It is declared before the
        // brain, so it outlives it.
        std::unique_ptr<FixedRandomSource> _halfwayRoll;

        // Port: the contacts the game would own, which the fixture owns. _contacts names them. They are declared before
        // the brain, so they outlive it.
        std::vector<std::unique_ptr<StubEntity>> _ownedContacts;

        std::unique_ptr<Actor> _sniper;
        std::unique_ptr<Brain> _brain;

        std::unique_ptr<CircleRegion> _killZone;
        std::unique_ptr<RectangleRegion> _retreatRoute;

        std::unique_ptr<StubOption> BuildRetreatOption()
        {
            std::unique_ptr<RecordAction> retreat = _recordActionFactory->Build("Retreat", false);

            auto option = std::make_unique<StubOption>(MakeOwnedList<ConsiderationBase>(UnderFire(), LineOfRetreatClear()),
                                                       MakeOwnedList<ActionBase>(std::move(retreat)));
            option->SetName("Retreat");
            return option;
        }

        std::unique_ptr<StubOption> BuildFightBackOption()
        {
            std::unique_ptr<RecordAction> fightBack = _recordActionFactory->Build("FightBack", false);

            auto option = std::make_unique<StubOption>(MakeOwnedList<ConsiderationBase>(UnderFire()),
                                                       MakeOwnedList<ActionBase>(std::move(fightBack)));
            option->SetName("FightBack");
            return option;
        }

        std::unique_ptr<StubOption> BuildSnipeOption()
        {
            std::unique_ptr<RecordAction> setPose = _recordActionFactory->Build("SetPose");
            std::unique_ptr<RecordAction> raiseWeapon = _recordActionFactory->Build("RaiseWeapon");
            std::unique_ptr<RecordAction> fire = _recordActionFactory->Build("Fire");

            auto aim = std::make_unique<PauseAction>(AimTime);
            aim->SetTimeSource(*_timeSource);
            aim->SetName("Aim");
            aim->SetLogSink(*_logSink);
            aim->SetLogChannel(CharacterName);

            auto setPoseStep = std::make_unique<StubOption>(MakeOwnedList<ConsiderationBase>(),
                                                            MakeOwnedList<ActionBase>(std::move(setPose)));
            setPoseStep->SetName("SetPoseStep");
            auto raiseWeaponStep = std::make_unique<StubOption>(MakeOwnedList<ConsiderationBase>(),
                                                                MakeOwnedList<ActionBase>(std::move(raiseWeapon)));
            raiseWeaponStep->SetName("RaiseWeaponStep");
            auto aimStep = std::make_unique<StubOption>(MakeOwnedList<ConsiderationBase>(),
                                                        MakeOwnedList<ActionBase>(std::move(aim)));
            aimStep->SetName("AimStep");
            auto fireStep = std::make_unique<StubOption>(MakeOwnedList<ConsiderationBase>(),
                                                         MakeOwnedList<ActionBase>(std::move(fire)));
            fireStep->SetName("FireStep");

            auto shot = std::make_unique<SequenceReasoner>();
            shot->SetLogSink(*_logSink);
            shot->SetLogChannel(CharacterName);
            shot->AddOption(std::move(setPoseStep));
            shot->AddOption(std::move(raiseWeaponStep));
            shot->AddOption(std::move(aimStep));
            shot->AddOption(std::move(fireStep));

            auto takeTheShot = std::make_unique<SubreasonerAction>(std::move(shot));
            takeTheShot->SetName("TakeTheShot");
            takeTheShot->SetLogSink(*_logSink);
            takeTheShot->SetLogChannel(CharacterName);

            auto option = std::make_unique<StubOption>(
                MakeOwnedList<ConsiderationBase>(LineOfRetreatClear(), TargetInKillZone(), KillZoneInRange(),
                                                 ShotCooldown()),
                MakeOwnedList<ActionBase>(std::move(takeTheShot)));
            option->SetName("Snipe");
            return option;
        }

        std::unique_ptr<StubOption> BuildHideOption()
        {
            std::unique_ptr<RecordAction> hide = _recordActionFactory->Build("Hide", false);

            auto option = std::make_unique<StubOption>(MakeOwnedList<ConsiderationBase>(),
                                                       MakeOwnedList<ActionBase>(std::move(hide)));
            option->SetName("Hide");
            return option;
        }

        /// <summary>Vetoes unless the game has flagged the sniper as under fire.</summary>
        std::unique_ptr<BooleanVariableConsideration> UnderFire()
        {
            auto allowWhenTrue = std::make_unique<BooleanWeightFunction>(WeightValues::Neutral, WeightValues::Vetoed);

            auto consideration = std::make_unique<BooleanVariableConsideration>();
            consideration->SetDataStore(&_brain->GetBlackboard());
            consideration->SetVariableName("IsUnderFire");
            consideration->SetWeightFunction(std::move(allowWhenTrue));
            consideration->SetMissingVariableWeights(WeightValues::Vetoed);
            return consideration;
        }

        /// <summary>Vetoes while any threat stands on the retreat route.</summary>
        std::unique_ptr<EntityExistsConsideration> LineOfRetreatClear()
        {
            auto vetoWhenFound = std::make_unique<BooleanWeightFunction>(WeightValues::Vetoed, WeightValues::Neutral);

            auto consideration = std::make_unique<EntityExistsConsideration>();
            consideration->SetDataStore(&_brain->GetBlackboard());
            consideration->SetVariableName("ThreatsOnRetreatRoute");
            consideration->SetWeightFunction(std::move(vetoWhenFound));
            consideration->SetMissingVariableWeights(WeightValues::Neutral);
            return consideration;
        }

        /// <summary>Vetoes until some target is in the kill zone.</summary>
        std::unique_ptr<EntityExistsConsideration> TargetInKillZone()
        {
            auto vetoWhenEmpty = std::make_unique<BooleanWeightFunction>(WeightValues::Neutral, WeightValues::Vetoed);

            auto consideration = std::make_unique<EntityExistsConsideration>();
            consideration->SetDataStore(&_brain->GetBlackboard());
            consideration->SetVariableName("TargetsInKillZone");
            consideration->SetWeightFunction(std::move(vetoWhenEmpty));
            consideration->SetMissingVariableWeights(WeightValues::Vetoed);
            return consideration;
        }

        /// <summary>Vetoes unless the kill zone is between 50 and 300 meters from the sniper.</summary>
        std::unique_ptr<DistanceConsideration> KillZoneInRange()
        {
            auto rangeBand = std::make_unique<FloatSequenceWeightFunction>(WeightValues::Vetoed);
            auto tooClose = std::make_unique<FloatSequenceEntry>(50.0f, WeightValues::Vetoed);
            auto inRange = std::make_unique<FloatSequenceEntry>(300.0f, WeightValues::Neutral);
            rangeBand->AddEntry(std::move(tooClose));
            rangeBand->AddEntry(std::move(inRange));

            auto self = std::make_unique<SelfTarget>();
            self->SetSelf(_sniper.get());
            auto killZoneCenter = std::make_unique<PositionTarget>();
            killZoneCenter->SetPosition(_killZone->GetOrigin());

            auto consideration = std::make_unique<DistanceConsideration>();
            consideration->SetFromTarget(std::move(self));
            consideration->SetToTarget(std::move(killZoneCenter));
            consideration->SetWeightFunction(std::move(rangeBand));
            return consideration;
        }

        /// <summary>Ends the shot once the sequence has fired, and vetoes for a minute or two after, rolled each time.</summary>
        std::unique_ptr<ExecutionHistoryConsideration> ShotCooldown()
        {
            // The shot ends itself. Without this the Snipe option would stay selected after firing and never cool down.
            auto vetoWhenFinished = std::make_unique<ConstantWeightFunction>();
            vetoWhenFinished->SetWeights(WeightValues::Vetoed);

            // A roll of 0.5 puts every cooldown at 90 seconds, which keeps the spec's timings exact.
            _halfwayRoll = std::make_unique<FixedRandomSource>(0.5f);
            FixedRandomSource& halfwayRoll = *_halfwayRoll;
            auto cooldown = std::make_unique<FloatSequenceWeightFunction>(WeightValues::Neutral);
            cooldown->SetRandomSource(halfwayRoll);
            auto stillCoolingDown =
                std::make_unique<FloatSequenceEntry>(static_cast<float>(CooldownMinTime.GetValue()),
                                                     static_cast<float>(CooldownMaxTime.GetValue()), WeightValues::Vetoed);
            cooldown->AddEntry(std::move(stillCoolingDown));

            auto consideration = std::make_unique<ExecutionHistoryConsideration>();
            consideration->SetTimeSource(*_timeSource);
            consideration->SetFinishedWeightFunction(std::move(vetoWhenFinished));
            consideration->SetSinceLastRunWeightFunction(std::move(cooldown));
            return consideration;
        }

        StubEntity* AddContact(std::string_view name, Vector3 position)
        {
            // Port: the fixture owns the contact, and the list names it.
            _ownedContacts.push_back(std::make_unique<StubEntity>(name));
            StubEntity* contact = _ownedContacts.back().get();
            contact->SetPosition(position);
            _contacts->push_back(contact);

            return contact;
        }

        /// <summary>Runs a cycle one second on from the previous one.</summary>
        void Cycle()
        {
            Cycle(OneCycleTime);
        }

        /// <summary>Advances the clock, sorts the contacts into the two regions as a sensor would, and runs one cycle.</summary>
        void Cycle(Seconds delta)
        {
            _timeSource->Advance(delta);

            Sense();

            _sniper->Update();
        }

        /// <summary>Sorts the valid contacts into the kill zone and retreat route lists, as the game's sensors would.</summary>
        void Sense()
        {
            _targetsInKillZone->clear();
            _threatsOnRetreatRoute->clear();

            for (EntityBase* contact : *_contacts)
            {
                if (!contact->IsValid())
                {
                    continue;
                }

                if (_killZone->IsInRegion(contact->GetPosition()))
                {
                    _targetsInKillZone->push_back(contact);
                }

                if (_retreatRoute->IsInRegion(contact->GetPosition()))
                {
                    _threatsOnRetreatRoute->push_back(contact);
                }
            }
        }

        /// <summary>The names of the actions selected so far, in order, with updates and deselections left out.</summary>
        StringList Selections() const
        {
            constexpr std::string_view suffix = ".Select";

            StringList selections;

            for (const std::string& entry : *_executed)
            {
                if (entry.ends_with(suffix))
                {
                    selections.push_back(entry.substr(0, entry.length() - suffix.length()));
                }
            }

            return selections;
        }

        int CountSelections(std::string_view actionName) const
        {
            int count = 0;

            for (const std::string& selection : Selections())
            {
                if (selection == actionName)
                {
                    count++;
                }
            }

            return count;
        }
    };

    TEST_SUITE("SniperSpec")
    {
        TEST_CASE_FIXTURE(SniperSpec, "HidesWhenThereIsNothingToShootAt")
        {
            Cycle();
            Cycle();

            CHECK(*_executed == StringList{"Hide.Select", "Hide.Update", "Hide.Update"});
        }

        TEST_CASE_FIXTURE(SniperSpec, "HidesAtSpawnBeforeTheGameHasWrittenAnything")
        {
            // Undoes SetUp's writes, leaving the blackboard as a sniper the game has just spawned finds it.
            _brain->GetBlackboard().Clear();

            Cycle();

            CHECK(Selections() == StringList{"Hide"});
        }

        TEST_CASE_FIXTURE(SniperSpec, "RetreatsUnderFireWhileTheRetreatRouteListIsUnwritten")
        {
            // The twin of the loaded sniper's test, against the hand-built brain, whose retreat route consideration sets
            // the same neutral missing values the file's empty Missing element reads as.
            _brain->GetBlackboard().Clear();
            _brain->GetBlackboard().SetBool("IsUnderFire", true);
            _brain->GetBlackboard().SetEntityList("TargetsInKillZone", *_targetsInKillZone);

            Cycle();

            CHECK(Selections() == StringList{"Retreat"});
        }

        TEST_CASE_FIXTURE(SniperSpec, "TakesAShotWhileTheRetreatRouteListIsUnwritten")
        {
            // The twin of the loaded sniper's test, against the hand-built brain, whose retreat route consideration sets
            // the same neutral missing values the file's empty Missing element reads as.
            _brain->GetBlackboard().Clear();
            _brain->GetBlackboard().SetBool("IsUnderFire", false);
            _brain->GetBlackboard().SetEntityList("TargetsInKillZone", *_targetsInKillZone);
            AddContact("Patrol", InKillZone);

            Cycle();

            CHECK(Selections() == StringList{"SetPose", "RaiseWeapon"});
        }

        TEST_CASE_FIXTURE(SniperSpec, "TakesAShotWhenAnEnemyEntersTheKillZone")
        {
            Cycle();

            AddContact("Patrol", InKillZone);

            // One cycle in which Snipe is selected, its two instantaneous steps pass, and the aim pause starts, then a
            // final cycle that advances the clock by AimTime so the pause completes and the sequence fires and finishes.
            Cycle();
            Cycle(AimTime);

            CHECK(Selections() == StringList{"Hide", "SetPose", "RaiseWeapon", "Fire"});
        }

        TEST_CASE_FIXTURE(SniperSpec, "IgnoresAnEnemyOutsideTheKillZone")
        {
            Vector3 beyondKillZone(0.0f, 0.0f, 300.0f);
            AddContact("Patrol", beyondKillZone);

            Cycle();

            CHECK(Selections() == StringList{"Hide"});
        }

        TEST_CASE_FIXTURE(SniperSpec, "HoldsFireWhileTheLineOfRetreatIsBlocked")
        {
            AddContact("Patrol", InKillZone);
            AddContact("Flanker", OnRetreatRoute);

            Cycle();

            CHECK(Selections() == StringList{"Hide"});
        }

        TEST_CASE_FIXTURE(SniperSpec, "RetreatsWhenUnderFireWithAClearLineOfRetreat")
        {
            AddContact("Patrol", InKillZone);
            Cycle();

            _brain->GetBlackboard().SetBool("IsUnderFire", true);
            Cycle();

            // The interrupted shot got as far as starting its aim pause, so both instantaneous steps show before the
            // retreat.
            CHECK(Selections() == StringList{"SetPose", "RaiseWeapon", "Retreat"});
        }

        TEST_CASE_FIXTURE(SniperSpec, "FightsBackWhenUnderFireWithTheLineOfRetreatBlocked")
        {
            AddContact("Flanker", OnRetreatRoute);
            _brain->GetBlackboard().SetBool("IsUnderFire", true);

            Cycle();

            CHECK(Selections() == StringList{"FightBack"});
        }

        TEST_CASE_FIXTURE(SniperSpec, "WaitsOutTheCooldownBeforeTheNextShot")
        {
            Vector3 alsoInKillZone(-10.0f, 0.0f, 160.0f);

            StubEntity* patrol = AddContact("Patrol", InKillZone);

            Cycle();
            Cycle(AimTime);

            CHECK(CountSelections("Fire") == 1);

            // The target is marked invalid, so Sense drops it from the kill zone list. With nothing left in the kill zone
            // the sniper hides, and the cooldown starts.
            patrol->SetIsValid(false);
            Cycle();

            AddContact("Reinforcement", alsoInKillZone);

            Seconds withinTheCooldownTime(30.0f);
            Cycle(withinTheCooldownTime);

            CHECK_MESSAGE(CountSelections("SetPose") == 1, "thirty seconds is inside the cooldown");

            Seconds beyondTheCooldownTime(61.0f);
            Cycle(beyondTheCooldownTime);

            CHECK_MESSAGE(CountSelections("SetPose") == 2, "ninety one seconds is past it");
        }

        TEST_CASE_FIXTURE(SniperSpec, "TakesAnotherShotAfterTheCooldownWithTheTargetStillStanding")
        {
            // A shot every minute or two as long as there are still enemies in the kill zone. Once the sequence has fired,
            // the Snipe option reports IsDone and its ExecutionHistoryConsideration vetoes it through
            // FinishedWeightFunction. Deselection starts the SinceLastRunWeightFunction cooldown, and the sniper hides
            // until it has passed.
            AddContact("Patrol", InKillZone);

            Cycle();
            Cycle(AimTime);

            // The sequence finished in the cycle it fired, so one more cycle is all ShotCooldown needs to see Snipe
            // IsDone and veto it.
            Cycle();

            CHECK(Selections() == StringList{"SetPose", "RaiseWeapon", "Fire", "Hide"});

            Seconds almostTheCooldownTime(89.0f);
            Cycle(almostTheCooldownTime);

            CHECK_MESSAGE(CountSelections("SetPose") == 1, "eighty nine seconds is inside the cooldown");

            Seconds beyondTheCooldownTime(2.0f);
            Cycle(beyondTheCooldownTime);

            CHECK_MESSAGE(CountSelections("SetPose") == 2, "ninety one seconds is past it");
        }

        TEST_CASE_FIXTURE(SniperSpec, "HidesWhenTheKillZoneIsOutOfRange")
        {
            // The sniper has relocated well outside the range band its Snipe option allows.
            Vector3 farBehindTheKillZone(0.0f, 10.0f, -300.0f);

            _sniper->SetPosition(farBehindTheKillZone);
            AddContact("Patrol", InKillZone);

            Cycle();

            CHECK(Selections() == StringList{"Hide"});
        }

        TEST_CASE_FIXTURE(SniperSpec, "ReportsEveryDecisionToItsLogSink")
        {
            // The same shot TakesAShotWhenAnEnemyEntersTheKillZone covers, read from the sink instead of the executed
            // list. Both levels of the tree write to the same sink, so the sequence's steps appear underneath the Snipe
            // option that started them, which is what a nested reasoner looks like from outside.

            Cycle();

            AddContact("Patrol", InKillZone);

            Cycle();
            Cycle(AimTime);

            CHECK(_logSink->GetEntries() == StringList{
                                                // @formatter:off
                                                "Message Sniper brain enabled",
                                                "Message Sniper selected Hide", "Message Sniper Hide started",
                                                "Message Sniper deselected Hide", "Message Sniper Hide stopped",
                                                "Message Sniper selected Snipe", "Message Sniper TakeTheShot started",
                                                "Message Sniper selected SetPoseStep", "Message Sniper SetPose started",
                                                "Message Sniper deselected SetPoseStep", "Message Sniper SetPose stopped",
                                                "Message Sniper selected RaiseWeaponStep", "Message Sniper RaiseWeapon started",
                                                "Message Sniper deselected RaiseWeaponStep", "Message Sniper RaiseWeapon stopped",
                                                "Message Sniper selected AimStep", "Message Sniper Aim started",
                                                "Message Sniper deselected AimStep", "Message Sniper Aim stopped",
                                                "Message Sniper selected FireStep", "Message Sniper Fire started",
                                                "Message Sniper deselected FireStep", "Message Sniper Fire stopped",
                                                // @formatter:on
                                            });
        }
    }
}

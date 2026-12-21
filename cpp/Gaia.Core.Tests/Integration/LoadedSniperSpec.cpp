#include <doctest.h>

#include <Actions/ActionBase.h>
#include <Blackboards/BrainBlackboard.h>
#include <Brains/Brain.h>
#include <Entities/Actor.h>
#include <Entities/EntityBase.h>
#include <Factories/FactorySet.h>
#include <Factories/GaiaLoader.h>
#include <Helpers/IntegrationFiles.h>
#include <Helpers/RecordAction.h>
#include <Helpers/RecordingLogSink.h>
#include <Helpers/SpecSupport.h>
#include <Helpers/StubEntity.h>
#include <Regions/CircleRegion.h>
#include <Regions/RectangleRegion.h>
#include <Services/Log/ILogSink.h>
#include <Services/Random/FixedRandomSource.h>
#include <Services/Random/Xoshiro128RandomSource.h>
#include <Services/Time/ManualTimeSource.h>
#include <Services/Time/Seconds.h>
#include <Spatial/Vector2.h>
#include <Spatial/Vector3.h>
#include <Specifications/SpecificationNode.h>
#include <Strings/AiStringTable.h>

#include <algorithm>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace Gaia::Core::Tests::Integration
{
    using Gaia::Core::Actions::ActionBase;
    using Gaia::Core::Brains::Brain;
    using Gaia::Core::Entities::Actor;
    using Gaia::Core::Entities::EntityBase;
    using Gaia::Core::Factories::FactorySet;
    using Gaia::Core::Factories::GaiaLoader;
    using Gaia::Core::Regions::CircleRegion;
    using Gaia::Core::Regions::RectangleRegion;
    using Gaia::Core::Services::Log::ILogSink;
    using Gaia::Core::Services::Random::FixedRandomSource;
    using Gaia::Core::Services::Random::Xoshiro128RandomSource;
    using Gaia::Core::Services::Time::ManualTimeSource;
    using Gaia::Core::Services::Time::Seconds;
    using Gaia::Core::Spatial::Vector2;
    using Gaia::Core::Spatial::Vector3;
    using Gaia::Core::Specifications::SpecificationNode;
    using Gaia::Core::Strings::AiStringTable;
    using Helpers::IntegrationFiles;
    using Helpers::RecordAction;
    using Helpers::RecordingLogSink;
    using Helpers::StringList;
    using Helpers::StubEntity;

    /// <summary>
    ///     Covers the sniper loaded from sniper.xml, a whole brain built from a configuration file, run through the same
    ///     behavior the hand-built <see cref="SniperSpec" /> asserts.
    /// </summary>
    /// <remarks>
    ///     The spec plays the host, through the same <see cref="GaiaLoader" /> surface a game uses. Its services, actor
    ///     and sensor work are the ones <see cref="SniperSpec" /> uses. It registers the Record action the file's Action
    ///     elements name, and writes the variables the loaded considerations read onto the brain's own blackboard. Everything
    ///     the sniper decides with comes from the file.
    /// </remarks>
    /// <seealso>"Modular AI", Section 8.3.3</seealso>
    class LoadedSniperSpec
    {
    public:
        LoadedSniperSpec()
        {
            LoadSniper();
        }

        // Port only: the destructor, which points the string table back at the sink it held before the fixture, since
        // every loader a test makes points it at a sink the fixture frees. In C# the collector keeps that sink alive.
        ~LoadedSniperSpec()
        {
            AiStringTable::SetLogSink(_standingStringTableSink);
        }

        void LoadSniper()
        {
            _timeSource = std::make_unique<ManualTimeSource>();
            _executed = std::make_unique<StringList>();
            _logSink = std::make_unique<RecordingLogSink>();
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

            std::string configurationText = IntegrationFiles::ReadAllText(ConfigurationPath);

            FactorySet factories;
            factories.GetActions().Register(
                "Record", [this]() -> std::unique_ptr<ActionBase> { return std::make_unique<RecordAction>(*_executed); },
                RecordAction::Description());

            // The cooldown roll is scripted through the brain's own source. The loader's master source only seeds
            // streams for brains that bring none, so the fixture hands its fixed rolls to the load itself.
            // Port: the fixture owns the rolls the brain reads, in _cooldownRolls, and the master source the C# makes
            // inline is a named local, since the loader holds it by address.
            _cooldownRolls = std::make_unique<FixedRandomSource>(CooldownRoll);
            FixedRandomSource& cooldownRolls = *_cooldownRolls;
            Xoshiro128RandomSource master(1);
            GaiaLoader loader(factories, *_timeSource, &master, _logSink.get());

            std::unique_ptr<Brain> brain = nullptr;
            // Port only: the local the C# declares inside the call as out SpecificationNode? root.
            std::shared_ptr<SpecificationNode> root;
            // Port: the named arguments self: and randomSource: are written positionally, after the defaults before them.
            _loaded = loader.TryParse(configurationText, "sniper.xml", root) &&
                      loader.TryLoadBrain(*root, brain, nullptr, _sniper.get(), nullptr, &cooldownRolls);

            // A failed load yields no brain. An empty stand-in keeps the fixture alive so LoadsTheWholeBrainFromTheFile
            // can report the failure instead of every test failing in SetUp.
            _brain = brain != nullptr ? std::move(brain) : std::make_unique<Brain>();
            _sniper->SetBrain(_brain.get());

            _targetsInKillZone = std::make_unique<std::vector<EntityBase*>>();
            _threatsOnRetreatRoute = std::make_unique<std::vector<EntityBase*>>();

            _brain->GetBlackboard().SetBool("IsUnderFire", false);
            _brain->GetBlackboard().SetEntityList("TargetsInKillZone", *_targetsInKillZone);
            _brain->GetBlackboard().SetEntityList("ThreatsOnRetreatRoute", *_threatsOnRetreatRoute);

            _brain->Enable();
        }

    protected:
        static constexpr std::string_view CharacterName = "Sniper";

        /// <summary>
        ///     A roll of 0.5 lands halfway along the 60 to 120 second cooldown sniper.xml configures, so every cooldown is 90
        ///     seconds and the timings are exact.
        /// </summary>
        static constexpr float CooldownRoll = 0.5f;

        static inline const std::string ConfigurationPath = IntegrationFiles::PathOf("sniper.xml");

        static constexpr Vector3 InKillZone = Vector3(10.0f, 0.0f, 140.0f);
        static constexpr Vector3 OnRetreatRoute = Vector3(0.0f, 0.0f, -50.0f);

        static inline const Seconds OneCycleTime = Seconds(1.0f);
        static inline const Seconds AimTime = Seconds(2.0f);

        std::unique_ptr<ManualTimeSource> _timeSource;
        std::unique_ptr<StringList> _executed;
        std::unique_ptr<RecordingLogSink> _logSink;
        std::unique_ptr<std::vector<EntityBase*>> _contacts;
        std::unique_ptr<std::vector<EntityBase*>> _targetsInKillZone;
        std::unique_ptr<std::vector<EntityBase*>> _threatsOnRetreatRoute;

        // Port: the rolls the loaded brain reads, which the C# makes as a local in SetUp, and which the fixture owns. They
        // are declared before the brain, so they outlive it.
        std::unique_ptr<FixedRandomSource> _cooldownRolls;

        // Port: the contacts the game would own, which the fixture owns. _contacts names them. They are declared before
        // the brain, so they outlive it.
        std::vector<std::unique_ptr<StubEntity>> _ownedContacts;

        std::unique_ptr<Actor> _sniper;
        std::unique_ptr<Brain> _brain;
        bool _loaded = false;

        std::unique_ptr<CircleRegion> _killZone;
        std::unique_ptr<RectangleRegion> _retreatRoute;

        // Port only: the sink the string table held before the fixture, which the destructor puts back.
        ILogSink& _standingStringTableSink = AiStringTable::GetLogSink();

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

    TEST_SUITE("LoadedSniperSpec")
    {
        TEST_CASE_FIXTURE(LoadedSniperSpec, "LoadsTheWholeBrainFromTheFile")
        {
            CHECK(_loaded == true);
            CHECK(_brain->GetRootReasoner() != nullptr);
            // Port: Has.None.StartsWith is std::none_of over the entries.
            CHECK_MESSAGE(std::none_of(_logSink->GetEntries().begin(), _logSink->GetEntries().end(),
                                       [](const std::string& entry) { return entry.starts_with("Error"); }),
                          "a clean load reports nothing");
        }

        TEST_CASE_FIXTURE(LoadedSniperSpec, "HidesWhenThereIsNothingToShootAt")
        {
            Cycle();
            Cycle();

            CHECK(*_executed == StringList{"Hide.Select", "Hide.Update", "Hide.Update"});
        }

        TEST_CASE_FIXTURE(LoadedSniperSpec, "HidesAtSpawnBeforeTheGameHasWrittenAnything")
        {
            // SetUp writes the under-fire flag and both lists on the brain it loads. A sniper the game has just spawned has
            // none of them, so this test loads a brain of its own and writes nothing on its blackboard.
            StringList executed;
            FactorySet factories;
            factories.GetActions().Register(
                "Record", [&executed]() -> std::unique_ptr<ActionBase> { return std::make_unique<RecordAction>(executed); },
                RecordAction::Description());
            // Port: the master source the C# makes inline is a named local, since the loader holds it by address.
            Xoshiro128RandomSource master(1);
            GaiaLoader loader(factories, *_timeSource, &master, _logSink.get());

            Actor spawned;
            spawned.SetName(CharacterName);
            spawned.SetPosition(Vector3(0.0f, 10.0f, 0.0f));

            std::string configurationText = IntegrationFiles::ReadAllText(ConfigurationPath);

            // Port only: the local the C# declares inside the call as out SpecificationNode? root.
            std::shared_ptr<SpecificationNode> root;
            // Port: an assert outside Assert.Multiple, which ends the C# test when it fails, is a REQUIRE.
            REQUIRE(loader.TryParse(configurationText, "sniper.xml", root) == true);
            // Port only: the local the C# declares inside the call as out Brain? brain.
            std::unique_ptr<Brain> brain;
            // Port: the named argument self: is written positionally.
            REQUIRE(loader.TryLoadBrain(*root, brain, nullptr, &spawned) == true);

            spawned.SetBrain(brain.get());
            brain->Enable();
            _timeSource->Advance(OneCycleTime);
            spawned.Update();

            CHECK(executed == StringList{"Hide.Select", "Hide.Update"});
        }

        TEST_CASE_FIXTURE(LoadedSniperSpec, "DoesNotWarnAtSpawnThatAVariableWasNeverWritten")
        {
            // Every variable the file reads carries a Missing element, so a brain cycled with nothing written serves each
            // one's authored missing values and warns of none of them. Without the empty Missing elements on the two
            // retreat route considerations, the two never-written warnings would be logged here.
            _brain->GetBlackboard().Clear();

            Cycle();

            // Port: Has.None.Contains is std::none_of over the entries.
            CHECK(std::none_of(_logSink->GetEntries().begin(), _logSink->GetEntries().end(),
                               [](const std::string& entry)
                               { return entry.find("has never been written") != std::string::npos; }));
        }

        TEST_CASE_FIXTURE(LoadedSniperSpec, "RetreatsUnderFireWhileTheRetreatRouteListIsUnwritten")
        {
            // The retreat route list is the one variable left unwritten, so its consideration serves the authored neutral
            // values and the route reads as clear. Were its Missing element a veto, Retreat would be ruled out and the
            // sniper would fight back instead.
            _brain->GetBlackboard().Clear();
            _brain->GetBlackboard().SetBool("IsUnderFire", true);
            _brain->GetBlackboard().SetEntityList("TargetsInKillZone", *_targetsInKillZone);

            Cycle();

            CHECK(Selections() == StringList{"Retreat"});
        }

        TEST_CASE_FIXTURE(LoadedSniperSpec, "TakesAShotWhileTheRetreatRouteListIsUnwritten")
        {
            // As above, with the sniper not under fire and a target in the kill zone: the unwritten route list does not
            // hold the shot back. Were its Missing element a veto, the sniper would hide.
            _brain->GetBlackboard().Clear();
            _brain->GetBlackboard().SetBool("IsUnderFire", false);
            _brain->GetBlackboard().SetEntityList("TargetsInKillZone", *_targetsInKillZone);
            AddContact("Patrol", InKillZone);

            Cycle();

            CHECK(Selections() == StringList{"SetPose", "RaiseWeapon"});
        }

        TEST_CASE_FIXTURE(LoadedSniperSpec, "TakesAShotWhenAnEnemyEntersTheKillZone")
        {
            Cycle();
            AddContact("Patrol", InKillZone);

            // One cycle in which Snipe is selected, its two instantaneous steps pass, and the aim pause starts, then a
            // final cycle that advances the clock by AimTime so the pause completes and the sequence fires and finishes.
            Cycle();
            Cycle(AimTime);

            CHECK(Selections() == StringList{"Hide", "SetPose", "RaiseWeapon", "Fire"});
        }

        TEST_CASE_FIXTURE(LoadedSniperSpec, "HoldsFireWhileTheLineOfRetreatIsBlocked")
        {
            AddContact("Patrol", InKillZone);
            AddContact("Flanker", OnRetreatRoute);
            Cycle();

            CHECK(Selections() == StringList{"Hide"});
        }

        TEST_CASE_FIXTURE(LoadedSniperSpec, "RetreatsWhenUnderFireWithAClearLineOfRetreat")
        {
            AddContact("Patrol", InKillZone);
            Cycle();

            _brain->GetBlackboard().SetBool("IsUnderFire", true);
            Cycle();

            // The interrupted shot got as far as starting its aim pause, so both instantaneous steps show before the
            // retreat.
            CHECK(Selections() == StringList{"SetPose", "RaiseWeapon", "Retreat"});
        }

        TEST_CASE_FIXTURE(LoadedSniperSpec, "FightsBackWhenUnderFireWithTheLineOfRetreatBlocked")
        {
            AddContact("Flanker", OnRetreatRoute);
            _brain->GetBlackboard().SetBool("IsUnderFire", true);
            Cycle();

            CHECK(Selections() == StringList{"FightBack"});
        }

        TEST_CASE_FIXTURE(LoadedSniperSpec, "TakesAnotherShotAfterTheCooldownWithTheTargetStillStanding")
        {
            AddContact("Patrol", InKillZone);
            Cycle();
            Cycle(AimTime);

            // The sequence finished in the cycle it fired, so one more cycle is all it takes for the Finished function to
            // see Snipe done and veto it.
            Cycle();

            CHECK(Selections() == StringList{"SetPose", "RaiseWeapon", "Fire", "Hide"});

            Seconds almostTheCooldownTime(89.0f);
            Cycle(almostTheCooldownTime);

            CHECK_MESSAGE(CountSelections("SetPose") == 1, "eighty nine seconds is inside the cooldown");

            Seconds beyondTheCooldownTime(2.0f);
            Cycle(beyondTheCooldownTime);

            CHECK_MESSAGE(CountSelections("SetPose") == 2, "ninety one seconds is past it");
        }

        TEST_CASE_FIXTURE(LoadedSniperSpec, "HidesWhenTheKillZoneIsOutOfRange")
        {
            // The sniper has relocated well outside the range band the file's Snipe option allows.
            Vector3 farBehindTheKillZone(0.0f, 10.0f, -300.0f);

            _sniper->SetPosition(farBehindTheKillZone);
            AddContact("Patrol", InKillZone);
            Cycle();

            CHECK(Selections() == StringList{"Hide"});
        }

        TEST_CASE_FIXTURE(LoadedSniperSpec, "ReportsTheSameDecisionsTheHandBuiltSniperDoes")
        {
            // The same shot SniperSpec's log test covers, proving the loaded tree carries the stamped channel and the
            // configured names all the way down.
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

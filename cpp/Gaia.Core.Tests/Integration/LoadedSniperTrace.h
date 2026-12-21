#pragma once

// Port only: this file's twin is cpp/Reference/GuardTraces/LoadedSniperTrace.cs, the reference half of the matching
// check, rather than a file in Gaia.Core.Tests.

#include <array>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#include <Actions/PauseAction.h>
#include <Actions/SubreasonerAction.h>
#include <Brains/Brain.h>
#include <Entities/Actor.h>
#include <Entities/EntityBase.h>
#include <Factories/FactorySet.h>
#include <Helpers/RecordingLogSink.h>
#include <Helpers/StubEntity.h>
#include <Reasoners/ReasonerBase.h>
#include <Regions/CircleRegion.h>
#include <Regions/RectangleRegion.h>
#include <Services/Diagnostics/BrainMonitor.h>
#include <Services/Diagnostics/MonitorSettings.h>
#include <Services/Log/ILogSink.h>
#include <Services/Random/Xoshiro128RandomSource.h>
#include <Services/Time/ManualTimeSource.h>
#include <Services/Time/Seconds.h>
#include <Spatial/Vector2.h>
#include <Spatial/Vector3.h>

namespace Gaia::Core::Tests::Integration
{
    // Port only: the (string Name, Vector3 Position) tuple the C# spot lists hold.
    struct TraceSpot
    {
        std::string_view Name;
        Spatial::Vector3 Position;
    };

    /// <summary>
    ///     The sniper loaded from sniper.xml as LoadedSniperSpec loads it, rolling a seeded
    ///     <see cref="Xoshiro128RandomSource" /> of its own and watched by a monitor, with the events a scripted day applies to
    ///     it and a one-line description of each cycle.
    /// </summary>
    /// <remarks>
    ///     <para>
    ///         The host's part is LoadedSniperSpec's: an actor named Sniper at the nest, the kill zone and the line of retreat
    ///         as regions of the host's own, the Record action registered on the factory set, and IsUnderFire,
    ///         TargetsInKillZone and ThreatsOnRetreatRoute written on the brain's blackboard after the load and before Enable.
    ///         Before each cycle it sorts the valid contacts into the two lists as a sensor would.
    ///     </para>
    ///     <para>
    ///         The events are appear, a new contact at a named spot; move, a contact going to another spot; vanish, a contact
    ///         lost, which is marked invalid and taken out of the contacts; fire and ceasefire, which set IsUnderFire; and
    ///         relocate, the sniper going to another spot. The spots are fixed, and the trace's header lists them.
    ///     </para>
    /// </remarks>
    class LoadedSniperTrace final
    {
    public:
        // Internal to the library.
        static constexpr std::string_view CharacterName = "Sniper";

        // Internal to the library.
        /// <summary>The spots contacts appear at and move to, in the order the script picks among them.</summary>
        static constexpr std::array<TraceSpot, 5> ContactSpots = {{
            {"KillZoneNear", Spatial::Vector3(10.0f, 0.0f, 140.0f)},
            {"KillZoneFar", Spatial::Vector3(-20.0f, 0.0f, 165.0f)},
            {"RouteNear", Spatial::Vector3(0.0f, 0.0f, -50.0f)},
            {"RouteFar", Spatial::Vector3(2.0f, 0.0f, -160.0f)},
            {"Field", Spatial::Vector3(60.0f, 0.0f, 40.0f)},
        }};

        // Internal to the library.
        /// <summary>
        ///     The spots the sniper stands at. The nest is 150 meters from the kill zone, inside the 50 to 300 the Snipe
        ///     option allows; the ridge is 450 meters off, beyond it, and the ledge 32 meters off, short of it.
        /// </summary>
        static constexpr std::array<TraceSpot, 3> SniperSpots = {{
            {"Nest", Spatial::Vector3(0.0f, 10.0f, 0.0f)},
            {"Ridge", Spatial::Vector3(0.0f, 10.0f, -300.0f)},
            {"Ledge", Spatial::Vector3(0.0f, 10.0f, 120.0f)},
        }};

    private:
        static constexpr Spatial::Vector3 KillZoneOrigin = Spatial::Vector3(0.0f, 0.0f, 150.0f);
        static constexpr float KillZoneRadius = 40.0f;
        static constexpr Spatial::Vector3 RetreatRouteOrigin = Spatial::Vector3(0.0f, 0.0f, -105.0f);
        static constexpr Spatial::Vector2 RetreatRouteExtents = Spatial::Vector2(5.0f, 95.0f);

        std::unique_ptr<Services::Time::ManualTimeSource> _timeSource;
        std::unique_ptr<std::vector<std::string>> _executed;
        std::unique_ptr<Helpers::RecordingLogSink> _logSink;
        std::vector<Helpers::StubEntity*> _contacts;
        std::unique_ptr<std::vector<Entities::EntityBase*>> _targetsInKillZone;
        std::unique_ptr<std::vector<Entities::EntityBase*>> _threatsOnRetreatRoute;

        // Port only: what the C# makes with new and the collector keeps alive while anything names it: the factory set,
        // the loader's master source and the brain's own source, which the trace owns and keeps alive longer than the
        // brain; every contact that has appeared, vanished ones included; and the sink the string table held before the
        // loader pointed it at this trace's sink, put back when the trace goes.
        std::unique_ptr<Factories::FactorySet> _factories;
        std::unique_ptr<Services::Random::Xoshiro128RandomSource> _masterRandomSource;
        std::unique_ptr<Services::Random::Xoshiro128RandomSource> _randomSource;
        std::vector<std::unique_ptr<Helpers::StubEntity>> _appearedContacts;
        Services::Log::ILogSink& _standingStringTableSink;

        std::unique_ptr<Entities::Actor> _sniper;
        std::unique_ptr<Brains::Brain> _brain;
        Reasoners::ReasonerBase* _reasoner = nullptr;

        std::unique_ptr<Regions::CircleRegion> _killZone;
        std::unique_ptr<Regions::RectangleRegion> _retreatRoute;

        Actions::SubreasonerAction* _takeTheShot = nullptr;
        Actions::PauseAction* _aim = nullptr;

        /// <summary>The spot each contact stands at, by the contact's name, for the script to read.</summary>
        std::unordered_map<std::string, std::string> _contactSpots;

        // Port only: whether the file loaded cleanly, where the C# constructor throws when it did not.
        bool _isLoaded = false;

    public:
        // Internal to the library.
        /// <summary>Loads the sniper from the file's text, rolling the given seed and watched under the given settings.</summary>
        /// <remarks>Port: where the C# throws because the file did not load cleanly, IsLoaded answers false.</remarks>
        LoadedSniperTrace(std::string_view configurationText, int seed, const Services::Diagnostics::MonitorSettings& settings);

        // Port only: the deleted copy, since the trace owns its brain and what the brain refers to.
        LoadedSniperTrace(const LoadedSniperTrace&) = delete;
        LoadedSniperTrace& operator=(const LoadedSniperTrace&) = delete;

        // Port only: puts back the string table's sink.
        ~LoadedSniperTrace();

        // Port only: whether the file loaded cleanly, and every entry the load logged, which the C# puts in its exception.
        bool IsLoaded() const;
        const std::vector<std::string>& GetLogEntries() const;

        // Internal to the library.
        /// <summary>Where the actor stands.</summary>
        Spatial::Vector3 GetActorPosition() const;

        // Internal to the library.
        /// <summary>The monitor the loader attached.</summary>
        Services::Diagnostics::BrainMonitor& GetMonitor() const;

        // Internal to the library.
        /// <summary>The option selected in the cycle just run, or "None".</summary>
        std::string GetSelectedName() const;

        // Internal to the library.
        /// <summary>The names of the contacts, in the order they appeared.</summary>
        std::vector<std::string> GetContactNames() const;

        // Internal to the library.
        /// <summary>How many contacts have appeared, which numbers the next one's name.</summary>
        int GetContactsAppeared() const;

        // Internal to the library.
        /// <summary>The name of the spot the sniper stands at.</summary>
        std::string_view GetSniperSpot() const;

        // Internal to the library.
        /// <summary>True while the sniper is flagged as under fire.</summary>
        bool IsUnderFire() const;

        // Internal to the library.
        /// <summary>The name of the spot the named contact stands at.</summary>
        /// <remarks>Port: the empty text for a contact that is not there, where the C# throws.</remarks>
        std::string ContactSpot(const std::string& contactName) const;

        // Internal to the library.
        /// <summary>Writes the spot lines of the header, the contacts' spots first and then the sniper's.</summary>
        static void AppendSpots(std::string& text);

        // Internal to the library.
        /// <summary>Applies one scripted event, before the cycle it is listed on runs.</summary>
        /// <remarks>An event is a kind, then a colon and a contact's name for the kinds that take one, then @ and a spot's name for the kinds that take one.</remarks>
        /// <returns>
        ///     Port: false for an event that does not exist, or that names a spot or a contact that does not, where the C#
        ///     throws.
        /// </returns>
        bool Apply(std::string_view sniperEvent);

        // Internal to the library.
        /// <summary>Advances the clock, sorts the contacts into the two regions as a sensor would, and runs one cycle.</summary>
        void Cycle(Services::Time::Seconds delta);

        // Internal to the library.
        /// <summary>
        ///     Describes the cycle just run on one line, and forgets its lifecycle calls so the next line holds only its own.
        /// </summary>
        /// <remarks>
        ///     The observed column holds what the library's own actions show: the shot's subreasoner's selection and whether
        ///     it is done, and whether the aim pause is done. The options are the root's, then the shot's sequence's under the
        ///     path Snipe.
        /// </remarks>
        std::string Describe(int cycle, Services::Time::Seconds delta, const std::vector<std::string>& events);

    private:
        /// <remarks>Port: null for a name no spot has, where the C# throws.</remarks>
        static const Spatial::Vector3* Spot(std::span<const TraceSpot> spots, std::string_view name);

        /// <remarks>Port: null for a name no contact has, where the C#'s First throws.</remarks>
        Helpers::StubEntity* Contact(std::string_view name) const;

        /// <summary>Sorts the valid contacts into the kill zone and retreat route lists, as the game's sensors would.</summary>
        void Sense();

        // Backing fields of the auto-properties above.
        int _contactsAppeared = 0;
        std::string_view _sniperSpot = SniperSpots[0].Name;
        bool _isUnderFire = false;
    };
}

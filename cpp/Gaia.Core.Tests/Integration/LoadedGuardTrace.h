#pragma once

// Port only: this file's twin is cpp/Reference/GuardTraces/LoadedGuardTrace.cs, the reference half of the matching
// check, rather than a file in Gaia.Core.Tests.

#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include <Brains/Brain.h>
#include <Entities/Actor.h>
#include <Entities/EntityBase.h>
#include <Factories/FactorySet.h>
#include <Helpers/RecordAction.h>
#include <Helpers/RecordingLogSink.h>
#include <Helpers/StubEntity.h>
#include <Reasoners/ReasonerBase.h>
#include <Services/Diagnostics/BrainMonitor.h>
#include <Services/Diagnostics/MonitorSettings.h>
#include <Services/Log/ILogSink.h>
#include <Services/Random/Xoshiro128RandomSource.h>
#include <Services/Time/ManualTimeSource.h>
#include <Services/Time/Seconds.h>
#include <Spatial/Vector3.h>

namespace Gaia::Core::Tests::Integration
{
    /// <summary>
    ///     The guard loaded from guard.xml as LoadedGuardSpec loads it, rolling a seeded
    ///     <see cref="Xoshiro128RandomSource" /> of its own and watched by a monitor, with the events a scripted day applies to
    ///     it and a one-line description of each cycle.
    /// </summary>
    /// <remarks>
    ///     <para>
    ///         The host's part is LoadedGuardSpec's: an actor named Guard, the Record action registered on the factory set,
    ///         and the Threats list written on the brain's blackboard after the load and before Enable. Before each cycle it
    ///         writes SecondsSinceNoise and SecondsSinceAlarm as a sensor would, once each event has happened, as
    ///         <see cref="GuardTrace" /> does for the guard built in code.
    ///     </para>
    ///     <para>
    ///         The events are GuardTrace's: noise, alarm, appear, vanish, clear and arrive. The Investigate option's Record
    ///         action is the one the loader built; the factory hands each Record action it makes to this class as well, which
    ///         is how arrive and noise reach it.
    ///     </para>
    /// </remarks>
    class LoadedGuardTrace final
    {
    public:
        // Internal to the library.
        static constexpr std::string_view CharacterName = "Guard";

    private:
        std::unique_ptr<Services::Time::ManualTimeSource> _timeSource;
        std::unique_ptr<std::vector<std::string>> _executed;
        std::unique_ptr<Helpers::RecordingLogSink> _logSink;
        std::vector<Helpers::RecordAction*> _recordActions;
        std::unique_ptr<std::vector<Entities::EntityBase*>> _threats;

        /// <summary>When the noise happened, or null while none has.</summary>
        std::optional<Services::Time::Seconds> _noiseHeardTime;

        /// <summary>When the alarm happened, or null while none has.</summary>
        std::optional<Services::Time::Seconds> _alarmHeardTime;

        // Port only: what the C# makes with new and the collector keeps alive while anything names it: the factory set,
        // the loader's master source and the brain's own source, which the trace owns and keeps alive longer than the
        // brain; the threats that have appeared; and the sink the string table held before the loader pointed it at this
        // trace's sink, put back when the trace goes.
        std::unique_ptr<Factories::FactorySet> _factories;
        std::unique_ptr<Services::Random::Xoshiro128RandomSource> _masterRandomSource;
        std::unique_ptr<Services::Random::Xoshiro128RandomSource> _randomSource;
        std::vector<std::unique_ptr<Helpers::StubEntity>> _appearedThreats;
        Services::Log::ILogSink& _standingStringTableSink;

        std::unique_ptr<Entities::Actor> _guard;
        std::unique_ptr<Brains::Brain> _brain;
        Reasoners::ReasonerBase* _reasoner = nullptr;
        Helpers::RecordAction* _investigateAction = nullptr;

        /// <summary>How many threats have appeared, which numbers the next one's name.</summary>
        int _threatsAppeared = 0;

        // Port only: whether the file loaded cleanly, where the C# constructor throws when it did not.
        bool _isLoaded = false;

    public:
        // Internal to the library.
        /// <summary>Loads the guard from the file's text, rolling the given seed and watched under the given settings.</summary>
        /// <remarks>Port: where the C# throws because the file did not load cleanly, IsLoaded answers false.</remarks>
        LoadedGuardTrace(std::string_view configurationText, int seed, const Services::Diagnostics::MonitorSettings& settings);

        // Port only: the deleted copy, since the trace owns its brain and what the brain refers to.
        LoadedGuardTrace(const LoadedGuardTrace&) = delete;
        LoadedGuardTrace& operator=(const LoadedGuardTrace&) = delete;

        // Port only: puts back the string table's sink.
        ~LoadedGuardTrace();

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
        /// <summary>How long ago the noise happened, or null while none has.</summary>
        std::optional<Services::Time::Seconds> GetTimeSinceNoise() const;

        // Internal to the library.
        /// <summary>How many threats in the list are still valid.</summary>
        int GetValidThreatCount() const;

        // Internal to the library.
        /// <summary>How many threats in the list are no longer valid.</summary>
        int GetInvalidThreatCount() const;

        // Internal to the library.
        /// <summary>True while the guard is walking to a noise it has not reached.</summary>
        bool IsWalking() const;

        // Internal to the library.
        /// <summary>Applies one scripted event, before the cycle it is listed on runs.</summary>
        /// <returns>Port: false for an event that does not exist, or a vanish with no valid threat, where the C# throws.</returns>
        bool Apply(std::string_view guardEvent);

        // Internal to the library.
        /// <summary>Advances the clock, writes how long ago each event happened as a sensor would, and runs one cycle.</summary>
        void Cycle(Services::Time::Seconds delta);

        // Internal to the library.
        /// <summary>
        ///     Describes the cycle just run on one line, and forgets its lifecycle calls so the next line holds only its own.
        /// </summary>
        /// <remarks>The guard has nothing to observe beyond its calls, so its observed column is "-".</remarks>
        std::string Describe(int cycle, Services::Time::Seconds delta, const std::vector<std::string>& events);

    private:
        /// <summary>Writes how long ago the event happened onto the blackboard, or nothing if it never happened.</summary>
        void Sense(std::string_view secondsSinceVariable, std::optional<Services::Time::Seconds> heardTime);
    };
}

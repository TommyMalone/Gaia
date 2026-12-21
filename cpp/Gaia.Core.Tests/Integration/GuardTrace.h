#pragma once

// Port only: this file's twin is cpp/Reference/GuardTraces/GuardTrace.cs, the reference half of the matching check,
// rather than a file in Gaia.Core.Tests.

#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include <Brains/Brain.h>
#include <Considerations/ExecutionHistoryConsideration.h>
#include <Considerations/FloatVariableConsideration.h>
#include <Entities/Actor.h>
#include <Entities/EntityBase.h>
#include <Helpers/RecordAction.h>
#include <Helpers/RecordActionFactory.h>
#include <Helpers/RecordingLogSink.h>
#include <Helpers/StubEntity.h>
#include <Helpers/StubOption.h>
#include <Reasoners/DualUtilityReasoner.h>
#include <Services/Random/Xoshiro128RandomSource.h>
#include <Services/Time/ManualTimeSource.h>
#include <Services/Time/Seconds.h>
#include <WeightFunctions/ConstantWeightFunction.h>

namespace Gaia::Core::Tests::Integration
{
    /// <summary>
    ///     The guard GuardSpec builds, rolling a seeded <see cref="Xoshiro128RandomSource" /> rather than a fixed 0, with
    ///     the events a scripted day applies to it and a one-line description of each cycle.
    /// </summary>
    /// <remarks>
    ///     <para>
    ///         BuildGuard and the option builders are GuardSpec's, line for line, apart from the random source and the
    ///         retention factor, which the constructor takes. This file is the port of the C# original,
    ///         cpp/Reference/GuardTraces/GuardTrace.cs, so the two build the same guard.
    ///     </para>
    ///     <para>
    ///         The events are noise and alarm, which the guard hears at the current time, appear, which adds a new valid
    ///         threat to the list, vanish, which invalidates the first valid one, clear, which takes the invalid ones out of
    ///         the list, and arrive, which marks the investigate action done. A noise also marks it not done, since a new noise
    ///         is a new place to walk to.
    ///     </para>
    /// </remarks>
    class GuardTrace final
    {
    private:
        static constexpr std::string_view CharacterName = "Guard";

        static inline const Services::Time::Seconds StaysRecentTime = Services::Time::Seconds(3.0f);

        std::unique_ptr<Services::Time::ManualTimeSource> _timeSource;
        std::unique_ptr<std::vector<std::string>> _executed;
        std::unique_ptr<Helpers::RecordingLogSink> _logSink;
        std::unique_ptr<Helpers::RecordActionFactory> _recordActionFactory;
        std::unique_ptr<std::vector<Entities::EntityBase*>> _threats;

        /// <summary>When the noise happened, or null while none has.</summary>
        std::optional<Services::Time::Seconds> _noiseHeardTime;

        /// <summary>When the alarm happened, or null while none has.</summary>
        std::optional<Services::Time::Seconds> _alarmHeardTime;

        std::unique_ptr<Brains::Brain> _brain;
        std::unique_ptr<Entities::Actor> _guard;

        // Port: the investigate option owns its action and its history once BuildInvestigateOption hands them over, and
        // the trace keeps a pointer to each. The owning pointers hold them until then.
        std::unique_ptr<Helpers::RecordAction> _ownedInvestigateAction;
        Helpers::RecordAction* _investigateAction = nullptr;
        std::unique_ptr<Considerations::ExecutionHistoryConsideration> _ownedInvestigateHistory;
        Considerations::ExecutionHistoryConsideration* _investigateHistory = nullptr;

        // Port: the random source the reasoner refers to, which the trace owns.
        std::unique_ptr<Services::Random::Xoshiro128RandomSource> _randomSource;

        // Port: the brain owns its reasoner, and the trace keeps a pointer to read it.
        Reasoners::DualUtilityReasoner* _reasoner = nullptr;

        /// <summary>How many threats have appeared, which numbers the next one's name.</summary>
        int _threatsAppeared = 0;

        // Port: the threats that have appeared, which the trace owns, as the garbage collector keeps them in C# for as
        // long as anything names them.
        std::vector<std::unique_ptr<Helpers::StubEntity>> _appearedThreats;

    public:
        // Internal to the library.
        /// <summary>Builds the guard as GuardSpec does, rolling the given seed and keeping the given share of its rank.</summary>
        GuardTrace(int seed, float rankRetentionFactor);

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
        /// <returns>Port: false for an event that does not exist, where the C# throws.</returns>
        bool Apply(std::string_view guardEvent);

        // Internal to the library.
        /// <summary>Advances the clock, writes how long ago each event happened as a sensor would, and runs one cycle.</summary>
        void Cycle(Services::Time::Seconds delta);

        // Internal to the library.
        /// <summary>
        ///     Describes the cycle just run on one line, and forgets its lifecycle calls so the next line holds only its own.
        /// </summary>
        /// <remarks>
        ///     Tab-separated: the cycle's number, its length in seconds, the events applied before it or "-", the option
        ///     selected or "None", the lifecycle calls the actions received or "-", then name:rank:weight for each option in
        ///     the order the reasoner holds them. Numbers are written in the invariant culture's shortest round-trip form.
        /// </remarks>
        std::string Describe(int cycle, Services::Time::Seconds delta, const std::vector<std::string>& events);

    private:
        std::unique_ptr<Helpers::StubOption> BuildFightOption();

        std::unique_ptr<Helpers::StubOption> BuildInvestigateOption();

        std::unique_ptr<Helpers::StubOption> BuildAlarmOption();

        std::unique_ptr<Helpers::StubOption> BuildPatrolOption();

        /// <summary>Rank 5 while the named event happened recently, nothing once it has faded, and vetoed if it never happened.</summary>
        std::unique_ptr<Considerations::FloatVariableConsideration> RecentEvent(std::string_view secondsSinceVariable);

        static std::unique_ptr<WeightFunctions::ConstantWeightFunction> VetoWhenFinished();

        /// <summary>Writes how long ago the event happened onto the blackboard, or nothing if it never happened.</summary>
        void Sense(std::string_view secondsSinceVariable, std::optional<Services::Time::Seconds> heardTime);
    };
}

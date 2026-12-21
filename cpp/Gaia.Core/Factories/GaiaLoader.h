#pragma once

#include <memory>
#include <optional>
#include <string_view>

#include "Services/Diagnostics/MonitorSettings.h"
#include "Services/Log/ILogSink.h"
#include "Services/Log/TraceLogSink.h"
#include "Services/Random/IRandomSource.h"
#include "Services/Random/Xoshiro128RandomSource.h"
#include "Services/Time/ITimeSource.h"
#include "Specifications/SpecificationNode.h"
#include "Specifications/XmlSpecificationReader.h"
#include "Strings/AiString.h"

namespace Gaia::Core::Blackboards
{
    class BrainBlackboard;
    class WorldBlackboard;
}

namespace Gaia::Core::Brains
{
    class Brain;
}

namespace Gaia::Core::Entities
{
    class Actor;
}

namespace Gaia::Core::Factories
{
    class FactorySet;

    /// <summary>
    ///     Builds a brain and the whole tree beneath it from configuration, carrying the factory set and the services
    ///     every load shares. A load starts at a Brain element, which is the document's root.
    /// </summary>
    /// <remarks>
    ///     <para>
    ///         The loader is constructed once with the game's factory set and services and then loads any number of brains.
    ///         They may come from as many documents as the game has, and one document may be loaded over and over, so five
    ///         hundred wolves from one wolf.xml are five hundred independent brains, each with its own blackboard.
    ///     </para>
    ///     <para>
    ///         Randomness is per brain. The loader's own source is a master stream, and a brain whose load is handed no
    ///         source of its own gets a <see cref="Xoshiro128RandomSource" /> seeded from the master, so one brain's rolls
    ///         never shift another's, whether the brains tick in turn or on parallel threads. When the master is a
    ///         Xoshiro128RandomSource, a brain loaded for a named actor derives its seed from the master seed and the name,
    ///         which keeps its stream when a content edit shifts the load order. Two actors with the same name therefore get
    ///         identical streams. Any other brain given no source takes the master's next value, so its stream depends on how
    ///         many loads before it took the master's next value. A loader given no random source rolls a master seed and
    ///         reports it through the sink. A fleet is every brain one loader built, and a fleet whose master is a
    ///         <see cref="Xoshiro128RandomSource" /> can be reproduced by constructing one with that source's seed and
    ///         repeating the same loads, in the same order for the brains that take the master's next value. A loader given a
    ///         source of any other kind has no master seed to derive from, so every brain given no source takes the master's
    ///         next value, and the fleet is reproduced by reproducing that source's values and repeating every load in the
    ///         same order.
    ///     </para>
    /// </remarks>
    /// <seealso>Kevin Dill, "Six Factory System Tricks for Extensibility and Library Reuse", Game AI Pro 3, CRC Press, 2017</seealso>
    class GaiaLoader final
    {
    private:
        // Port: the static readonly field is a function holding the name as a local static.
        static Strings::AiString GaiaChannel();

        /// <summary>The name every root is held to.</summary>
        // Port: the static readonly field is a function holding the name as a local static.
        static Strings::AiString RootName();

        FactorySet* _factories = nullptr;
        Services::Log::ILogSink* _logSink = nullptr;

        /// <summary>The master's seed when it is knowable, which is what a named brain's stream derives from.</summary>
        std::optional<int> _masterSeed;

        Services::Random::IRandomSource* _randomSource = nullptr;

        // Port: the reader is held through a std::unique_ptr, so it is made at the C# statement that makes it, once the
        // sink it reports to is known.
        std::unique_ptr<Specifications::XmlSpecificationReader> _reader;

        Services::Time::ITimeSource* _timeSource = nullptr;

    public:
        /// <summary>Creates a loader over the given factories and services.</summary>
        /// <param name="factories">The factory set every load builds through, the game's own registered types included.</param>
        /// <param name="timeSource">
        ///     The clock the host advances once per tick of its own loop, read by every loaded component that
        ///     measures time. It is required, because a brain whose clock is never advanced holds its cooldowns and pauses at zero
        ///     forever, with no symptom beyond behavior that looks mistuned.
        /// </param>
        /// <param name="randomSource">The master stream brain sources are seeded from, or null to roll and report a master seed.</param>
        /// <param name="logSink">Where loading and the loaded brains report, or null for <see cref="TraceLogSink" />.</param>
        /// <remarks>
        ///     Port: the game owns the factories, the time source, the random source and the sink, and keeps them alive
        ///     longer than the loader and every brain it loads. The string table reports through the sink from then on, so the
        ///     game keeps the sink alive for as long as text is hashed, or points AiStringTable's sink elsewhere first. The
        ///     master source the loader rolls when given none is the loader's own.
        /// </remarks>
        GaiaLoader(
            FactorySet& factories,
            Services::Time::ITimeSource& timeSource,
            Services::Random::IRandomSource* randomSource = nullptr,
            Services::Log::ILogSink* logSink = nullptr);

        // Port only: the deleted copy, since a loader points at the master source it owns.
        GaiaLoader(const GaiaLoader&) = delete;
        GaiaLoader& operator=(const GaiaLoader&) = delete;

        /// <summary>
        ///     The monitor settings every brain this loader loads is watched under, or null, the default, to attach no
        ///     monitor. A single load may carry its own through TryLoadBrain, so one brain can be watched on settings of its own
        ///     while the rest of the fleet keeps these.
        /// </summary>
        // Port: the settings are held by value, since a monitor keeps its own copy of the settings it is made with.
        const std::optional<Services::Diagnostics::MonitorSettings>& GetDiagnostics() const;

        /// <summary>
        ///     The monitor settings every brain this loader loads is watched under, or null, the default, to attach no
        ///     monitor. A single load may carry its own through TryLoadBrain, so one brain can be watched on settings of its own
        ///     while the rest of the fleet keeps these.
        /// </summary>
        void SetDiagnostics(std::optional<Services::Diagnostics::MonitorSettings> value);

        // Not in C++: FaultPolicy, what every brain this loader loads does with an exception a component throws, since the
        // port throws none and Brain has no FaultPolicy to set.

        /// <summary>Loads one brain from configuration text, parsing and loading in one call.</summary>
        /// <param name="configurationText">The configuration document's text.</param>
        /// <param name="sourceDocumentName">The name loading errors are filed under, usually the file's name.</param>
        /// <param name="brain">The loaded brain, or null when loading failed.</param>
        /// <param name="worldBlackboard">The blackboard every character shares, or null when the game keeps none.</param>
        /// <param name="self">
        ///     The actor the brain belongs to, or null. A load without one leaves every
        ///     <see cref="Targets.SelfTarget" /> in the brain empty and its log channel unnamed, which a host then sets in code or
        ///     leaves.
        /// </param>
        /// <param name="brainBlackboard">
        ///     The blackboard the brain keeps, or null to make its own. A host swapping a character's
        ///     brain passes the old brain's, so the character keeps what it knew.
        /// </param>
        /// <param name="randomSource">
        ///     The brain's own source, or null to derive one from the loader's master stream. Handing one
        ///     in is for scripting a single brain's rolls.
        /// </param>
        /// <param name="diagnostics">The monitor settings this brain alone is watched under, or null for the loader's Diagnostics.</param>
        /// <returns>True when the brain loaded. False after reporting what went wrong.</returns>
        /// <remarks>
        ///     Port: the caller owns the brain handed out. The brain shares the blackboard it is given, and owns the source it
        ///     derives and the monitor made for it. The game owns the world blackboard, the actor and a source it hands in, and
        ///     keeps them alive longer than the brain. A brain the caller's pointer already holds is freed at the start of the
        ///     load, whether or not the load succeeds, where the C# only clears the caller's variable and the old brain lives
        ///     on while anything names it. A host that swaps a character's brain loads into a new pointer, and replaces the old
        ///     brain once the load succeeds.
        /// </remarks>
        bool TryLoadBrain(
            std::string_view configurationText,
            std::string_view sourceDocumentName,
            std::unique_ptr<Brains::Brain>& brain,
            Blackboards::WorldBlackboard* worldBlackboard = nullptr,
            Entities::Actor* self = nullptr,
            std::shared_ptr<Blackboards::BrainBlackboard> brainBlackboard = nullptr,
            Services::Random::IRandomSource* randomSource = nullptr,
            std::optional<Services::Diagnostics::MonitorSettings> diagnostics = std::nullopt);

        /// <summary>Loads one brain from a parsed tree.</summary>
        /// <param name="root">
        ///     The Brain element to load, from the tree <see cref="TryParse" /> builds or one built in code. A root
        ///     with any name but Brain is refused, and the name is matched in any casing. A node built in code reports a missing
        ///     or malformed attribute through its own <see cref="TraceLogSink" /> rather than this loader's sink, so a host that
        ///     wants those reports in its sink writes the tree and loads the text.
        /// </param>
        /// <param name="brain">The loaded brain, or null when loading failed.</param>
        /// <param name="worldBlackboard">The blackboard every character shares, or null when the game keeps none.</param>
        /// <param name="self">
        ///     The actor the brain belongs to, or null. A load without one leaves every
        ///     <see cref="Targets.SelfTarget" /> in the brain empty and its log channel unnamed, which a host then sets in code or
        ///     leaves.
        /// </param>
        /// <param name="brainBlackboard">
        ///     The blackboard the brain keeps, or null to make its own. A host swapping a character's
        ///     brain passes the old brain's, so the character keeps what it knew.
        /// </param>
        /// <param name="randomSource">
        ///     The brain's own source, or null to derive one from the loader's master stream. Handing one
        ///     in is for scripting a single brain's rolls.
        /// </param>
        /// <param name="diagnostics">The monitor settings this brain alone is watched under, or null for the loader's Diagnostics.</param>
        /// <returns>True when the brain loaded. False after reporting what went wrong.</returns>
        /// <remarks>
        ///     Port: the caller owns the brain handed out. The brain shares the blackboard it is given, and owns the source it
        ///     derives and the monitor made for it. The game owns the world blackboard, the actor and a source it hands in, and
        ///     keeps them alive longer than the brain. A brain the caller's pointer already holds is freed at the start of the
        ///     load, whether or not the load succeeds, where the C# only clears the caller's variable and the old brain lives
        ///     on while anything names it. A host that swaps a character's brain loads into a new pointer, and replaces the old
        ///     brain once the load succeeds.
        /// </remarks>
        bool TryLoadBrain(
            Specifications::SpecificationNode& root,
            std::unique_ptr<Brains::Brain>& brain,
            Blackboards::WorldBlackboard* worldBlackboard = nullptr,
            Entities::Actor* self = nullptr,
            std::shared_ptr<Blackboards::BrainBlackboard> brainBlackboard = nullptr,
            Services::Random::IRandomSource* randomSource = nullptr,
            std::optional<Services::Diagnostics::MonitorSettings> diagnostics = std::nullopt);

        /// <summary>Parses configuration text into the tree the root overload loads from.</summary>
        /// <remarks>
        ///     Loading reads the tree and leaves it as it was, so a document loaded many times is parsed once through here
        ///     and every brain is loaded from the same root.
        /// </remarks>
        /// <param name="configurationText">The configuration document's text.</param>
        /// <param name="sourceDocumentName">The name loading errors are filed under, usually the file's name.</param>
        /// <param name="root">The parsed root, or null when the document did not parse.</param>
        /// <returns>True when the document parsed. False after reporting what went wrong.</returns>
        bool TryParse(std::string_view configurationText, std::string_view sourceDocumentName,
                      std::shared_ptr<Specifications::SpecificationNode>& root);

    private:
        /// <summary>The random source a brain gets when its load is given none.</summary>
        /// <remarks>Port: the caller owns the source made, and hands it to the brain, which must keep it as long as it lives.</remarks>
        std::unique_ptr<Services::Random::IRandomSource> DeriveBrainSource(Entities::Actor* self);

        // Port only: the sink _logSink starts at when the loader is given none, which the C# makes with new for each
        // loader. A TraceLogSink holds no state, so one serves them all, and the string table, pointed at it, can report
        // through it after the loader is gone.
        static Services::Log::TraceLogSink DefaultLogSink;

        // Port only: the master source the C# makes with new when given none, which the loader owns.
        std::unique_ptr<Services::Random::Xoshiro128RandomSource> _defaultRandomSource;

        // Backing field of the auto-property above.
        std::optional<Services::Diagnostics::MonitorSettings> _diagnostics;
    };
}

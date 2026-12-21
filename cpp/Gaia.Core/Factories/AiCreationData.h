#pragma once

#include <memory>
#include <string_view>

#include "Factories/AttributeDescription.h"
#include "Services/Log/ILogSink.h"
#include "Services/Log/TraceLogSink.h"
#include "Services/Random/IRandomSource.h"
#include "Services/Random/Xoshiro128RandomSource.h"
#include "Services/Time/ITimeSource.h"
#include "Services/Time/SystemTimeSource.h"
#include "Strings/AiString.h"

namespace Gaia::Core::Blackboards
{
    class BrainBlackboard;
    class WorldBlackboard;
}

namespace Gaia::Core::DataStores
{
    class DataStoreBase;
}

namespace Gaia::Core::Entities
{
    class Actor;
}

namespace Gaia::Core::Specifications
{
    class SpecificationNode;
}

namespace Gaia::Core::Factories
{
    class FactorySet;

    /// <summary>
    ///     Everything a component needs to construct itself, the specification node it loads from, the factories it
    ///     builds children through, and the services a factory-built component uses.
    /// </summary>
    /// <seealso>Kevin Dill, "Six Factory System Tricks for Extensibility and Library Reuse", Game AI Pro 3, CRC Press, 2017</seealso>
    // Port: a value, copied by ForChild. The node, the factories and every service it names are the caller's, kept alive
    // while any copy is read, apart from the default time and random sources, which the copies share.
    class AiCreationData final
    {
    private:
        // Port only: StaticFields, the static readonly fields of the C# class, made once in the C# order the first time
        // one is read.
        struct StaticFields;

        // Port only: the shared StaticFields.
        static const StaticFields& GetStaticFields();

    public:
        // Internal to the library.
        /// <summary>
        ///     Describes the Store attribute that <see cref="TryReadStore" /> reads, and is added to the description of every
        ///     component that reads a store.
        /// </summary>
        static const AttributeDescription& StoreAttribute();

        // Port only: DefaultSources, the time and random sources the C# makes with new for the creation data a load starts
        // from. ForChild copies the share rather than making new ones, so they live while any copy of the data does, and
        // whatever loads a brain keeps a share in the brain.
        struct DefaultSources
        {
            Services::Time::SystemTimeSource TimeSource;
            Services::Random::Xoshiro128RandomSource RandomSource;
        };

        // Internal to the library.
        /// <summary>
        ///     Creates the creation data a load starts from, which <see cref="ForChild" /> then copies for every component
        ///     beneath it.
        /// </summary>
        /// <param name="node">The specification node the component loads from.</param>
        /// <param name="factories">The factories a composite builds its children through.</param>
        /// <remarks>Port: the caller keeps the node and the factories alive for as long as the data is read.</remarks>
        AiCreationData(Specifications::SpecificationNode& node, FactorySet& factories);

        /// <summary>The specification node the component loads from.</summary>
        Specifications::SpecificationNode& GetNode() const;

        /// <summary>The factories a composite builds its children through.</summary>
        FactorySet& GetFactories() const;

        /// <summary>Where a component built from this data reports, pulled by its Init.</summary>
        Services::Log::ILogSink& GetLogSink() const;

        // Internal to the library.
        /// <summary>Where a component built from this data reports, pulled by its Init.</summary>
        /// <remarks>Port: the game owns the sink, and keeps it alive longer than what is built from the data.</remarks>
        void SetLogSink(Services::Log::ILogSink& value);

        /// <summary>
        ///     The name of the character the components being built belong to, which their Inits pull as the name their log
        ///     entries are filed under. Brain.Init sets it from Self when one is supplied.
        /// </summary>
        Strings::AiString GetLogChannel() const;

        // Internal to the library.
        /// <summary>
        ///     The name of the character the components being built belong to, which their Inits pull as the name their log
        ///     entries are filed under. Brain.Init sets it from Self when one is supplied.
        /// </summary>
        void SetLogChannel(Strings::AiString value);

        /// <summary>Where a component that measures time reads the clock, pulled by its Init.</summary>
        Services::Time::ITimeSource& GetTimeSource() const;

        // Internal to the library.
        /// <summary>Where a component that measures time reads the clock, pulled by its Init.</summary>
        /// <remarks>Port: the game owns the source, and keeps it alive longer than what is built from the data.</remarks>
        void SetTimeSource(Services::Time::ITimeSource& value);

        /// <summary>Where a component that rolls reads its randomness, pulled by its Init.</summary>
        Services::Random::IRandomSource& GetRandomSource() const;

        // Internal to the library.
        /// <summary>Where a component that rolls reads its randomness, pulled by its Init.</summary>
        /// <remarks>Port: the game owns the source, and keeps it alive longer than what is built from the data.</remarks>
        void SetRandomSource(Services::Random::IRandomSource& value);

        /// <summary>
        ///     The blackboard of the <see cref="Brains.Brain" /> being built. The data a brain itself loads from carries
        ///     none, since the brain holds its blackboard as its own <see cref="Brains.Brain.GetBlackboard" />. Brain.Init sets
        ///     that on the data it hands its root reasoner, so everything beneath a brain has one.
        /// </summary>
        Blackboards::BrainBlackboard* GetBrainBlackboard() const;

        // Internal to the library.
        /// <summary>
        ///     The blackboard of the <see cref="Brains.Brain" /> being built. The data a brain itself loads from carries
        ///     none, since the brain holds its blackboard as its own <see cref="Brains.Brain.GetBlackboard" />. Brain.Init sets
        ///     that on the data it hands its root reasoner, so everything beneath a brain has one.
        /// </summary>
        void SetBrainBlackboard(Blackboards::BrainBlackboard* value);

        /// <summary>The blackboard every character shares, or null until a host supplies one.</summary>
        Blackboards::WorldBlackboard* GetWorldBlackboard() const;

        // Internal to the library.
        /// <summary>The blackboard every character shares, or null until a host supplies one.</summary>
        /// <remarks>Port: the game owns the blackboard, and keeps it alive longer than what is built from the data.</remarks>
        void SetWorldBlackboard(Blackboards::WorldBlackboard* value);

        /// <summary>The actor the brain being built belongs to, or null until a host supplies one.</summary>
        Entities::Actor* GetSelf() const;

        // Internal to the library.
        /// <summary>The actor the brain being built belongs to, or null until a host supplies one.</summary>
        /// <remarks>Port: the game owns the actor, and keeps it alive longer than what is built from the data.</remarks>
        void SetSelf(Entities::Actor* value);

        /// <summary>
        ///     The creation data for one of this node's children, every field copied and the node replaced by the child's. A
        ///     composite is a component that builds children of its own from its node's child elements, and it calls this with
        ///     each child element it builds from.
        /// </summary>
        AiCreationData ForChild(Specifications::SpecificationNode& childNode) const;

        // Internal to the library.
        /// <summary>Reads the node's optional Store attribute, which picks between the blackboards.</summary>
        /// <remarks>
        ///     The brain blackboard is the default, matching where a character's own knowledge lives. A Store that is not
        ///     Brain or World is a reported error, and so is World when no world blackboard was supplied. Brain, or no Store at
        ///     all, takes the brain blackboard as it stands, null included, since a null store reads as one with nothing written
        ///     in it rather than as a mistake.
        /// </remarks>
        bool TryReadStore(Specifications::SpecificationNode& node, DataStores::DataStoreBase*& store) const;

        /// <summary>Reports a loading error against the node, filed under the node's source document name.</summary>
        /// <remarks>
        ///     Public so that a game's component can refuse what it reads in the loader's own grammar. The message opens
        ///     "Line n, the Element element", and a clause of the component's own follows. Here n is the line of the element at
        ///     fault, and Element is that element's name as the document spells it.
        /// </remarks>
        void ReportError(std::string_view message) const;

        /// <summary>Reports a loading warning against the node, filed under the node's source document name.</summary>
        /// <remarks>Public for the same reason <see cref="ReportError" /> is, and the message opens the same way.</remarks>
        void ReportWarning(std::string_view message) const;

        // Internal to the library.
        // Port only: the share of the default sources this data and its copies hold, for whatever loads a brain to keep in
        // the brain, so a component that took the default time or random source can read it for as long as the brain runs.
        const std::shared_ptr<DefaultSources>& GetDefaultSources() const;

    private:
        // Port only: the constructor ForChild makes the child's data through, which shares the default sources rather
        // than making new ones.
        AiCreationData(Specifications::SpecificationNode& node, FactorySet& factories,
                       std::shared_ptr<DefaultSources> defaultSources);

        // Port only: the sink LogSink starts at, which the C# makes with new for each creation data. A TraceLogSink holds
        // no state, so one serves them all.
        static Services::Log::TraceLogSink DefaultLogSink;

        // Port only: the default time and random sources, shared with every copy ForChild makes.
        std::shared_ptr<DefaultSources> _defaultSources;

        // Backing fields of the auto-properties above.
        Specifications::SpecificationNode* _node;
        FactorySet* _factories;
        Services::Log::ILogSink* _logSink = &DefaultLogSink;
        Strings::AiString _logChannel = Strings::AiString::Empty;
        Services::Time::ITimeSource* _timeSource;
        Services::Random::IRandomSource* _randomSource;
        Blackboards::BrainBlackboard* _brainBlackboard = nullptr;
        Blackboards::WorldBlackboard* _worldBlackboard = nullptr;
        Entities::Actor* _self = nullptr;
    };
}

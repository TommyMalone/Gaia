#pragma once

#include <memory>

#include "Blackboards/BrainBlackboard.h"
#include "Factories/AiCreationData.h"
#include "Factories/ComponentDescription.h"
#include "Factories/DescriptionBuilder.h"
#include "Factories/SlotDescription.h"
#include "Reasoners/ReasonerBase.h"
#include "Services/Log/ILogSink.h"
#include "Services/Log/TraceLogSink.h"
#include "Strings/AiString.h"

namespace Gaia::Core::Services::Diagnostics
{
    class BrainMonitor;
}

namespace Gaia::Core::Brains
{
    /// <summary>The decision-making logic of one character, holding its top-level reasoner and a blackboard of its own.</summary>
    /// <seealso>"Modular AI", Section 8.3.1</seealso>
    class Brain
    {
    private:
        // Port only: StaticFields, the static readonly fields of the C# class, made once in the C# order the first time
        // one is read.
        struct StaticFields;

        // Port only: the shared StaticFields.
        static const StaticFields& GetStaticFields();

        static const Factories::DescriptionBuilder& Builder();

        static const Factories::SlotDescription& ReasonerSlot();

    public:
        // Internal to the library.
        /// <summary>Describes the Brain element, which <see cref="FactorySet.GetRoot" /> reports, since no factory builds a brain.</summary>
        static const Factories::ComponentDescription& Description();

    private:
        Services::Diagnostics::BrainMonitor* _monitor = nullptr;

    public:
        /// <summary>
        ///     Creates a brain that decides nothing until a configuration supplies its reasoner. A host assembling a brain in
        ///     code uses the constructor that takes one, since RootReasoner cannot be set afterward.
        /// </summary>
        Brain();

        /// <summary>Creates a brain over the given reasoner, for a host assembling its structure in code.</summary>
        /// <remarks>Port: the brain owns its root reasoner.</remarks>
        explicit Brain(std::unique_ptr<Reasoners::ReasonerBase> rootReasoner);

        // Port only: the deleted copy, since a brain owns its root reasoner.
        Brain(const Brain&) = delete;
        Brain& operator=(const Brain&) = delete;

        // Port only: the destructor, defined where BrainMonitor is complete, since the brain may own a monitor.
        ~Brain();

        /// <summary>The values the components of this character share among themselves.</summary>
        /// <remarks>
        ///     The brain makes its own blackboard, and <see cref="Factories.GaiaLoader" /> accepts a kept one at load, so a
        ///     character whose brain is swapped keeps what it knew. What survives a swap is decided by the host, since the brain
        ///     never clears what it is handed.
        /// </remarks>
        Blackboards::BrainBlackboard& GetBlackboard();

        // Internal to the library.
        /// <summary>The values the components of this character share among themselves.</summary>
        /// <remarks>
        ///     Port: the brain shares the blackboard with whoever handed it over, such as the brain it replaces, so it lives
        ///     while either holds it.
        /// </remarks>
        void SetBlackboard(std::shared_ptr<Blackboards::BrainBlackboard> value);

        // Port only: the brain's share of its blackboard, which a host swapping a character's brain hands to the load of
        // the next one, where the C# hands over the blackboard itself.
        const std::shared_ptr<Blackboards::BrainBlackboard>& GetBlackboardShare() const;

        /// <summary>The reasoner at the top of this character's decision tree. Null means the brain decides nothing.</summary>
        Reasoners::ReasonerBase* GetRootReasoner() const;

        // Internal to the library.
        /// <summary>The reasoner at the top of this character's decision tree. Null means the brain decides nothing.</summary>
        /// <remarks>Port: the brain owns the reasoner, and frees the one it held before.</remarks>
        void SetRootReasoner(std::unique_ptr<Reasoners::ReasonerBase> value);

        /// <summary>Where this brain reports taking control of its character and giving it up.</summary>
        Services::Log::ILogSink& GetLogSink() const;

        /// <summary>Where this brain reports taking control of its character and giving it up.</summary>
        /// <remarks>Port: the game owns the sink, and keeps it alive for as long as the brain may report.</remarks>
        void SetLogSink(Services::Log::ILogSink& value);

        /// <summary>The character this brain belongs to, which its entries are filed under.</summary>
        Strings::AiString GetLogChannel() const;

        /// <summary>The character this brain belongs to, which its entries are filed under.</summary>
        void SetLogChannel(Strings::AiString value);

        /// <summary>True while the brain is in control of its character.</summary>
        bool IsEnabled() const;

    private:
        /// <summary>True while the brain is in control of its character.</summary>
        void SetIsEnabled(bool value);

    public:
        // Not in C++: FaultPolicy, what the brain does with an exception, since the port throws none.

        // Not in C++: Fault, the exception that stopped the brain, since the port throws none.

        /// <summary>The monitor watching this brain and every reasoner in its tree, or null when nothing is watching.</summary>
        /// <remarks>
        ///     Setting one attaches it, which walks the tree and gives each reasoner a <see cref="ReasonerMonitor" />, and
        ///     the walk runs again at Enable so a tree finished after attaching is covered. Diagnostics are attached from code, by
        ///     a host or by <see cref="Factories.GaiaLoader" /> for every brain it loads when it carries a
        ///     <see cref="MonitorSettings" />, and never from configuration.
        ///     <para>
        ///         Port: a monitor the loader made is the brain's and is freed with it, so a host that keeps this pointer
        ///         reads the monitor, and writes out its history, only while the brain lives, where in C# the holder keeps it
        ///         alive.
        ///     </para>
        /// </remarks>
        Services::Diagnostics::BrainMonitor* GetMonitor() const;

        /// <summary>The monitor watching this brain and every reasoner in its tree, or null when nothing is watching.</summary>
        /// <remarks>
        ///     Port: the game owns the monitor, and keeps it alive longer than the brain, since the brain's reasoners name the
        ///     monitors it made.
        /// </remarks>
        void SetMonitor(Services::Diagnostics::BrainMonitor* value);

        // Internal to the library.
        // Port only: SetOwnedMonitor, Monitor's setter for a monitor the library made, such as the one GaiaLoader makes
        // from its MonitorSettings. The brain owns that monitor and frees it with itself, where the game owns a monitor it
        // sets through SetMonitor. In C# the collector keeps either alive. A null value detaches it but keeps it until
        // another is handed over or the brain dies, since the reasoners still name the monitors it made.
        void SetOwnedMonitor(std::unique_ptr<Services::Diagnostics::BrainMonitor> value);

        // Internal to the library.
        // Port only: SetOwnedRandomSource, which hands the brain a random source the library made for it, such as the one
        // GaiaLoader derives for a brain whose load is given none, so the components that read it can for as long as the
        // brain lives. In C# the collector keeps it alive.
        void SetOwnedRandomSource(std::unique_ptr<Services::Random::IRandomSource> value);

        /// <summary>Loads this brain's configuration from the creation data's node.</summary>
        /// <remarks>
        ///     <para>
        ///         The brain stamps the tree beneath it. Its LogChannel comes from the creation data's Self actor when one is
        ///         supplied, and its own Blackboard becomes the BrainBlackboard every descendant loads against, so a host never
        ///         wires either by hand.
        ///     </para>
        ///     <para>
        ///         No factory builds a brain, so Init holds the Brain element to its description itself, before the children
        ///         load and again after. A Brain element with no Reasoner child loads, matching the runtime rule that a brain may
        ///         decide nothing, and Enable warns about it. A Reasoner child replaces whatever RootReasoner held, so a brain
        ///         built over a reasoner and then loaded keeps the loaded one.
        ///     </para>
        /// </remarks>
        /// <returns>True when the configuration loaded. False after reporting what went wrong.</returns>
        // Port: Init also keeps in the brain a share of the creation data's default time and random sources whenever it
        // takes a loaded RootReasoner, so a component loaded with either reads it for as long as the brain holds that
        // reasoner.
        bool Init(Factories::AiCreationData& creationData);

        /// <summary>Hands control to the brain, which starts RootReasoner deciding.</summary>
        /// <remarks>
        ///     Enabling and disabling live here rather than on the actor so that a character can keep its actor while the
        ///     player has control, with its brain disabled, or with no brain at all.
        /// </remarks>
        void Enable();

        /// <summary>Takes control away from the brain, which stops whatever RootReasoner was running.</summary>
        /// <remarks>
        ///     Disable disables RootReasoner, which deselects whatever it was running, so the whole tree beneath it is torn
        ///     down in one call.
        /// </remarks>
        void Disable();

        /// <summary>Runs one decision cycle, if IsEnabled.</summary>
        /// <remarks>
        ///     A cycle is one run of the decision hierarchy, the root reasoner's Update and everything it reaches, and it is
        ///     the AI's unit of time. A tick is one iteration of the host's own loop, and a host runs a brain's cycles as often as
        ///     it chooses, once per tick or less.
        /// </remarks>
        void Update();

    private:
        /// <summary>Advances the monitor's cycle and runs the root reasoner, which is one cycle.</summary>
        void RunCycle();

        // Not in C++: Contain, which keeps an exception as the brain's Fault, since the port throws none.

        // Port only: the sink LogSink starts at, which the C# makes with new for each brain. A TraceLogSink holds no
        // state, so one serves them all.
        static Services::Log::TraceLogSink DefaultLogSink;

        // Port only: the share of the default time and random sources of the creation data Init loaded RootReasoner from,
        // kept so the components that took them can read them while the brain holds it. In C# the collector keeps them
        // alive.
        std::shared_ptr<Factories::AiCreationData::DefaultSources> _defaultSources;

        // Port only: the monitor SetOwnedMonitor handed over, which the brain owns. It is declared before the root
        // reasoner, so it is freed after the reasoners that name its reasoner monitors.
        std::unique_ptr<Services::Diagnostics::BrainMonitor> _ownedMonitor;

        // Port only: the random source SetOwnedRandomSource handed over, which the brain owns. It is declared before the
        // root reasoner, so it is freed after the components that read it.
        std::unique_ptr<Services::Random::IRandomSource> _ownedRandomSource;

        // Backing fields of the auto-properties above.
        // Port: the blackboard is shared, since a host swapping a character's brain hands the old brain's blackboard to
        // the new one.
        std::shared_ptr<Blackboards::BrainBlackboard> _blackboard = std::make_shared<Blackboards::BrainBlackboard>();
        std::unique_ptr<Reasoners::ReasonerBase> _rootReasoner;
        Services::Log::ILogSink* _logSink = &DefaultLogSink;
        Strings::AiString _logChannel = Strings::AiString::Empty;
        bool _isEnabled = false;
    };
}

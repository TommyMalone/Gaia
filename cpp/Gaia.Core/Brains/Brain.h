#pragma once

#include <memory>

#include "Blackboards/BrainBlackboard.h"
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
        // Not in the pilot: Builder, a description for loading from a file.

        // Not in the pilot: ReasonerSlot, a description for loading from a file.

    public:
        // Not in the pilot: Description, a description for loading from a file.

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

        // Port only: the deleted copy, since a brain owns its root reasoner and its blackboard.
        Brain(const Brain&) = delete;
        Brain& operator=(const Brain&) = delete;

        /// <summary>The values the components of this character share among themselves.</summary>
        /// <remarks>
        ///     The brain makes its own blackboard, and <see cref="Factories.GaiaLoader" /> accepts a kept one at load, so a
        ///     character whose brain is swapped keeps what it knew. What survives a swap is decided by the host, since the brain
        ///     never clears what it is handed.
        /// </remarks>
        Blackboards::BrainBlackboard& GetBlackboard();

        // Not in the pilot: the Blackboard setter, through which loading hands a brain a kept blackboard.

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
        // Not in the pilot: FaultPolicy, what the brain does with an exception, since the port throws none.

        // Not in the pilot: Fault, the exception that stopped the brain, since the port throws none.

        /// <summary>The monitor watching this brain and every reasoner in its tree, or null when nothing is watching.</summary>
        /// <remarks>
        ///     Setting one attaches it, which walks the tree and gives each reasoner a <see cref="ReasonerMonitor" />, and
        ///     the walk runs again at Enable so a tree finished after attaching is covered. Diagnostics are attached from code, by
        ///     a host or by <see cref="Factories.GaiaLoader" /> for every brain it loads when it carries a
        ///     <see cref="MonitorSettings" />, and never from configuration.
        /// </remarks>
        Services::Diagnostics::BrainMonitor* GetMonitor() const;

        /// <summary>The monitor watching this brain and every reasoner in its tree, or null when nothing is watching.</summary>
        /// <remarks>
        ///     Port: the game owns the monitor, and keeps it alive longer than the brain, since the brain's reasoners name the
        ///     monitors it made.
        /// </remarks>
        void SetMonitor(Services::Diagnostics::BrainMonitor* value);

        // Pending loading: Init, which loads the brain from a file and keeps in the brain a share of the creation data's
        // default sources (AiCreationData::GetDefaultSources), so a component loaded with the default time or random
        // source reads it while the brain runs.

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

        // Not in the pilot: Contain, which keeps an exception as the brain's Fault, since the port throws none.

        // Port only: the sink LogSink starts at, which the C# makes with new for each brain. A TraceLogSink holds no
        // state, so one serves them all.
        static Services::Log::TraceLogSink DefaultLogSink;

        // Backing fields of the auto-properties above.
        Blackboards::BrainBlackboard _blackboard;
        std::unique_ptr<Reasoners::ReasonerBase> _rootReasoner;
        Services::Log::ILogSink* _logSink = &DefaultLogSink;
        Strings::AiString _logChannel = Strings::AiString::Empty;
        bool _isEnabled = false;
    };
}

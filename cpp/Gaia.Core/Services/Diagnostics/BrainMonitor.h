#pragma once

#include <memory>
#include <string_view>
#include <vector>

#include "Services/Diagnostics/MonitorSettings.h"
#include "Services/Diagnostics/ReasonerMonitor.h"
#include "Strings/AiString.h"

namespace Gaia::Core::Brains
{
    class Brain;
}

namespace Gaia::Core::Reasoners
{
    class ReasonerBase;
}

namespace Gaia::Core::Services::Diagnostics
{
    /// <summary>
    ///     Watches one brain. Holds the monitor on each of its reasoners, in tree order, and the cycle count those
    ///     monitors stamp their recorded cycles with.
    /// </summary>
    /// <remarks>
    ///     <para>
    ///         A host attaches one through <see cref="Brains.Brain.GetMonitor" />, and <see cref="Factories.GaiaLoader" />
    ///         attaches one to every brain it loads when it carries a <see cref="MonitorSettings" />. Each reasoner in the
    ///         tree gets a <see cref="ReasonerMonitor" /> of this monitor's own, and <see cref="GetReasonerMonitors" /> lists
    ///         them with their paths, so a nested reasoner's history is read without walking the tree. A monitor a host
    ///         attached to a reasoner by hand is replaced, so it does not survive attaching a brain monitor. Attaching runs
    ///         again when the brain is enabled, so a tree finished after attaching is still covered.
    ///     </para>
    ///     <para>
    ///         The brain's cycle is what lines the histories up. A nested reasoner runs only while its option is selected
    ///         and would otherwise count cycles of its own, so two rings from one brain could not be read against each other.
    ///     </para>
    ///     <para>
    ///         Port: the brain monitor owns the reasoner monitors it makes, and each reasoner names its monitor by address,
    ///         so the game keeps the brain monitor alive longer than the brain it is attached to.
    ///     </para>
    /// </remarks>
    class BrainMonitor final
    {
    private:
        std::vector<ReasonerMonitor*> _reasonerMonitors;

        // Port only: the reasoner monitors this one made, which the garbage collector keeps alive in C# while anything
        // names them. A monitor is kept until this one is destroyed, so one a reasoner still names never dangles.
        std::vector<std::unique_ptr<ReasonerMonitor>> _madeReasonerMonitors;

    public:
        /// <summary>Creates a monitor whose reasoner monitors record under the given settings.</summary>
        /// <remarks>Port: the monitor keeps a copy of the settings, which never change once made.</remarks>
        explicit BrainMonitor(const MonitorSettings& settings);

        // Port only: the deleted copy, since the reasoners of the brain it watches name the monitors it made by address.
        BrainMonitor(const BrainMonitor&) = delete;
        BrainMonitor& operator=(const BrainMonitor&) = delete;

        /// <summary>The settings every reasoner monitor this one makes records under.</summary>
        const MonitorSettings& GetSettings() const;

        /// <summary>The channel the brain reports under, taken at each attach, or empty before the first one.</summary>
        /// <remarks>
        ///     A report of what this monitor holds says which character it watched, the way each reasoner monitor's Path says
        ///     which reasoner. The brain is in hand only while attaching, so the channel is read there rather than reached for
        ///     later.
        /// </remarks>
        Strings::AiString GetLogChannel() const;

    private:
        /// <summary>The channel the brain reports under, taken at each attach, or empty before the first one.</summary>
        void SetLogChannel(Strings::AiString value);

    public:
        /// <summary>How many cycles the brain has run since this monitor was attached. Advanced before the root reasoner runs.</summary>
        long long GetCycleIndex() const;

    private:
        /// <summary>How many cycles the brain has run since this monitor was attached. Advanced before the root reasoner runs.</summary>
        void SetCycleIndex(long long value);

    public:
        /// <summary>The monitors on the brain's reasoners, the root first and then in tree order.</summary>
        const std::vector<ReasonerMonitor*>& GetReasonerMonitors() const;

        // Internal to the library.
        /// <summary>
        ///     Gives every reasoner in the brain's tree a monitor, keeping the ones this monitor made and their histories,
        ///     and takes the brain's log channel. Called by the brain.
        /// </summary>
        void Attach(Brains::Brain& brain);

        // Internal to the library.
        /// <summary>Opens the next brain cycle. Called by the brain before its root reasoner runs.</summary>
        void BeginCycle();

    private:
        /// <summary>Monitors the reasoner and every reasoner beneath it, each under the path of the options above it.</summary>
        void Walk(Reasoners::ReasonerBase& reasoner, std::string_view path);

        // Backing fields of the auto-properties above.
        MonitorSettings _settings;
        Strings::AiString _logChannel = Strings::AiString::Empty;
        long long _cycleIndex = 0;
    };
}

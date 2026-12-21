#pragma once

#include <string>

#include "Services/Diagnostics/DecisionHistory.h"
#include "Services/Diagnostics/MonitorSettings.h"

namespace Gaia::Core::Options
{
    class OptionBase;
}

namespace Gaia::Core::Reasoners
{
    class ReasonerBase;
}

namespace Gaia::Core::Services::Diagnostics
{
    class BrainMonitor;

    /// <summary>
    ///     Watches one reasoner, recording what its options scored and which it selected each cycle into a
    ///     <see cref="DecisionHistory" /> of its own.
    /// </summary>
    /// <remarks>
    ///     <para>
    ///         A monitor is engineer-facing and is attached from code, never from configuration. A
    ///         <see cref="Diagnostics.BrainMonitor" /> makes one for every reasoner in a brain's tree, and a host debugging a
    ///         bare reasoner sets <see cref="ReasonerBase.GetMonitor" /> by hand.
    ///     </para>
    ///     <para>
    ///         The monitor also warns about two states that the cycle allows and loading cannot detect, each of which
    ///         usually means a mistake in the tree. One is a selected option left done for a whole window with nothing ending
    ///         it, and the other is a reasoner with work left that has selected nothing for a whole window. The two windows
    ///         are <see cref="MonitorSettings.GetDoneWarningWindow" /> and
    ///         <see cref="MonitorSettings.GetNothingEligibleForSelectionWarningWindow" />, so a run is watched as closely as its
    ///         host asks and a run with no monitor is not watched at all.
    ///     </para>
    ///     <para>
    ///         A cycle is stamped with the brain's cycle when a brain monitor made this one, so the histories of every
    ///         reasoner in a brain line up, and with this monitor's own count otherwise. A cycle holds the first
    ///         OptionCapacity options and drops the rest, and the monitor warns the first time that happens, so a partial
    ///         cycle is not read as a whole one.
    ///     </para>
    /// </remarks>
    class ReasonerMonitor final
    {
    private:
        long long _cycleIndex = 0;
        int _cyclesNothingSelected = 0;
        int _cyclesSelectedAndDone = 0;
        // Port: the option the done count runs for, by address, which is compared and never read; the C# reference
        // keeps the option alive, and the address may outlive it.
        Options::OptionBase* _doneOption = nullptr;
        bool _truncationWarningIssued = false;

    public:
        /// <summary>Creates a monitor recording under the given settings.</summary>
        /// <remarks>Port: the monitor keeps a copy of the settings, which never change once made.</remarks>
        explicit ReasonerMonitor(const MonitorSettings& settings);

        // Port only: the deleted copy, since a reasoner and a brain monitor name a monitor by its address.
        ReasonerMonitor(const ReasonerMonitor&) = delete;
        ReasonerMonitor& operator=(const ReasonerMonitor&) = delete;

        /// <summary>The settings this monitor records under.</summary>
        const MonitorSettings& GetSettings() const;

        /// <summary>The ring of recent cycles this monitor has recorded.</summary>
        DecisionHistory& GetHistory();

        /// <summary>
        ///     The brain monitor that made this one, whose cycle index stamps each recorded cycle, or null for a monitor
        ///     attached by hand.
        /// </summary>
        BrainMonitor* GetBrainMonitor() const;

        // Internal to the library.
        /// <summary>
        ///     The brain monitor that made this one, whose cycle index stamps each recorded cycle, or null for a monitor
        ///     attached by hand.
        /// </summary>
        void SetBrainMonitor(BrainMonitor* value);

        /// <summary>
        ///     The names of the options above this monitor's reasoner, root first and joined with a slash, so a report says
        ///     where in the tree it came from. Empty for a root reasoner and for a monitor attached by hand.
        /// </summary>
        const std::string& GetPath() const;

        // Internal to the library.
        /// <summary>
        ///     The names of the options above this monitor's reasoner, root first and joined with a slash, so a report says
        ///     where in the tree it came from. Empty for a root reasoner and for a monitor attached by hand.
        /// </summary>
        void SetPath(std::string value);

        // Internal to the library.
        /// <summary>Records the cycle the reasoner has just decided. Called by the reasoner after Think.</summary>
        /// <remarks>
        ///     Everything here iterates the concrete option list and writes into storage allocated at construction, so
        ///     recording a cycle allocates nothing beyond its warnings, and AllocationSpec holds it to that. The truncation
        ///     warning builds its line once, and the two window warnings build theirs on the cycle a window fills, each only when
        ///     the sink is enabled at warning severity.
        /// </remarks>
        void OnCycle(Reasoners::ReasonerBase& reasoner);

    private:
        /// <summary>Warns when the selected option has been done for a whole window with nothing ending it.</summary>
        /// <remarks>
        ///     The count belongs to one selection, so selecting a different option starts it over, and the warning fires once
        ///     each time the count reaches the window rather than once per cycle past it.
        /// </remarks>
        void WarnAboutDoneOption(Reasoners::ReasonerBase& reasoner);

        /// <summary>Warns when a reasoner with work left has had options and no selection for a whole window.</summary>
        /// <remarks>
        ///     A reasoner whose <see cref="ReasonerBase.IsDone" /> is true has run out of work and selects nothing by design
        ///     until its parent ends it, so nothing selected is only worth a warning while there is work left. A
        ///     <see cref="SequenceReasoner" /> past its last step is the library's only such reasoner. The count runs over the
        ///     cycles the reasoner actually ran, so for a nested reasoner one window spans the activations of its option.
        /// </remarks>
        void WarnAboutNothingSelected(Reasoners::ReasonerBase& reasoner);

        /// <summary>Prefixes a report with this monitor's path, so a report from a nested reasoner says where it came from.</summary>
        std::string Located(std::string message) const;

        // Backing fields of the auto-properties above.
        MonitorSettings _settings;
        DecisionHistory _history;
        BrainMonitor* _brainMonitor = nullptr;
        std::string _path;
    };
}

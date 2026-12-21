#pragma once

#include <ostream>
#include <string>
#include <string_view>

#include "Services/Diagnostics/BrainMonitor.h"
#include "Services/Diagnostics/DecisionHistory.h"
#include "Services/Diagnostics/ReasonerMonitor.h"

namespace Gaia::Core::Services::Diagnostics
{
    /// <summary>
    ///     Writes what a monitor recorded out as text, so a decision that already happened can be read after the run and
    ///     one run compared against another.
    /// </summary>
    /// <remarks>
    ///     <para>
    ///         The format is one line per thing recorded, the kind first and the fields separated by tabs, so a grep picks
    ///         out one option's history and the dumps of two runs diff line for line. Every line ends with a line feed alone,
    ///         so a dump written on one platform diffs against one written on another. The columns cannot carry a name holding
    ///         a tab or a line break.
    ///     </para>
    ///     <para>
    ///         The host chooses where the text goes. The writer takes a <see cref="std::ostream" />, so the library opens no
    ///         file and a host writes to the file, console or buffer it already owns. A history runs to a couple of thousand
    ///         lines at the default capacities, so it is written out line by line rather than returned as one string.
    ///     </para>
    ///     <para>
    ///         A history holds <see cref="DecisionHistory.GetCycleCapacity" /> cycles and then overwrites its oldest, 256 of
    ///         them by default, which is about four seconds at sixty cycles a second, so the dump worth having is the one
    ///         taken as a warning fires rather than when someone reaches for it. A warning arrives at the host's
    ///         <see cref="Log.ILogSink" />, which is host code that already owns the destination, so a host that wants this
    ///         calls the writer from its own sink.
    ///     </para>
    ///     <para>
    ///         Floats are written to nine significant digits, which is what reads back as the same float on every platform
    ///         this library builds on. Everywhere else the library prints a float in its default format, which is shorter to
    ///         read. A dump is compared against another run, so a rounded number here would hide the difference it was taken
    ///         to find. An option with no rank, <see cref="WeightValues.NoRank" />, has its rank written as none.
    ///     </para>
    ///     <para>
    ///         Port: a stream opened in text mode on Windows writes each line feed as a carriage return and a line feed, so
    ///         a host that wants the bytes the C# writes opens its file in binary mode.
    ///     </para>
    /// </remarks>
    class DecisionHistoryWriter final
    {
    private:
        /// <summary>The name of the format, written after a # on the first line of every dump.</summary>
        static constexpr std::string_view FormatName = "gaia decision history 1";

    public:
        /// <summary>
        ///     Writes every reasoner the brain monitor watches, the root first and then in tree order, under a line naming
        ///     the brain.
        /// </summary>
        void Write(const BrainMonitor& brainMonitor, std::ostream& writer);

        /// <summary>Writes one reasoner's history, under a line carrying the path that says where in the tree it sits.</summary>
        void Write(ReasonerMonitor& reasonerMonitor, std::ostream& writer);

        /// <summary>Writes one history on its own, under a reasoner line whose path is empty.</summary>
        /// <remarks>A history built by hand belongs to no tree, so there is no path for its line to carry.</remarks>
        void Write(const DecisionHistory& history, std::ostream& writer);

    private:
        /// <summary>Writes the format's name and the fields of each line kind, so a dump says what its columns are.</summary>
        static void WriteLegend(std::ostream& writer);

        /// <summary>Writes a history's cycles under a line of its own, oldest first so the file reads forward in time.</summary>
        /// <remarks>
        ///     A cycle that selected nothing writes an empty name, which is what <see cref="DecisionCycle.GetSelectedName" />
        ///     holds for one.
        /// </remarks>
        static void WriteReasoner(std::ostream& writer, std::string_view path, const DecisionHistory& history);

        /// <summary>A float as it reads back, nine significant digits in the invariant culture.</summary>
        static std::string Number(float value);
    };
}

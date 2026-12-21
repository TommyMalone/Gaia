using System.Globalization;
using System.Text;
using Gaia.Core.Options;
using Gaia.Core.Reasoners;
using Gaia.Core.Services.Diagnostics;
using Gaia.Core.Services.Time;
using Gaia.Core.Spatial;

namespace Gaia.Core.Reference.GuardTraces;

/// <summary>The text the loaded brains' traces share: the header lines and the columns every cycle line starts and ends with.</summary>
/// <remarks>
///     Every number is written in the invariant culture's shortest round-trip form, which is what a float's or a double's
///     ToString gives on .NET Core 3.0 and later. The C++ side reads each number back and compares it by value.
/// </remarks>
internal static class TraceText
{
    /// <summary>The name of the format, written after a # on the first line of every loaded trace.</summary>
    internal const string FormatName = "gaia loaded trace 1";

    internal static string Number(float value)
    {
        return value.ToString(CultureInfo.InvariantCulture);
    }

    internal static string Number(double value)
    {
        return value.ToString(CultureInfo.InvariantCulture);
    }

    internal static string Number(int value)
    {
        return value.ToString(CultureInfo.InvariantCulture);
    }

    /// <summary>Writes the header lines every loaded trace opens with, up to and not including any lines of its own.</summary>
    internal static void AppendHeader(
        StringBuilder text,
        string brainFile,
        int seed,
        int scriptSeed,
        int cycleCount,
        string actorName,
        Vector3 actorPosition,
        MonitorSettings settings)
    {
        text.Append("# ").Append(FormatName).Append(", written by cpp/Reference/GuardTraces.\n");
        text.Append("# brain\t").Append(brainFile).Append('\n');
        text.Append("# seed\t").Append(Number(seed)).Append('\n');
        text.Append("# script seed\t").Append(Number(scriptSeed)).Append('\n');
        text.Append("# cycles\t").Append(Number(cycleCount)).Append('\n');
        text.Append("# actor\t").Append(actorName);
        AppendVector(text, actorPosition);
        text.Append('\n');
        text.Append("# monitor\t").Append(Number(settings.CycleCapacity));
        text.Append('\t').Append(Number(settings.OptionCapacity));
        text.Append('\t').Append(Number(settings.DoneWarningWindow));
        text.Append('\t').Append(Number(settings.NothingEligibleForSelectionWarningWindow)).Append('\n');
    }

    /// <summary>Writes the legend line naming the columns, the last line of every header.</summary>
    internal static void AppendLegend(StringBuilder text)
    {
        text.Append("# cycle\tseconds\tevents\tselected\tcalls\tobserved\tthen name:rank:weight for each option\n");
    }

    /// <summary>Writes a vector's three numbers, each after a tab.</summary>
    internal static void AppendVector(StringBuilder text, Vector3 vector)
    {
        text.Append('\t').Append(Number(vector.X));
        text.Append('\t').Append(Number(vector.Y));
        text.Append('\t').Append(Number(vector.Z));
    }

    /// <summary>Writes the first five columns: the cycle, its length, the events, the selection and the calls.</summary>
    internal static void AppendCycle(
        StringBuilder line,
        int cycle,
        Seconds delta,
        IReadOnlyList<string> events,
        string selectedName,
        IReadOnlyList<string> calls)
    {
        line.Append(Number(cycle));
        line.Append('\t').Append(Number(delta.Value));
        line.Append('\t').Append(events.Count == 0 ? "-" : string.Join(",", events));
        line.Append('\t').Append(selectedName);
        line.Append('\t').Append(calls.Count == 0 ? "-" : string.Join(",", calls));
    }

    /// <summary>
    ///     Writes name:rank:weight for each of the reasoner's options in the order it holds them, each after a tab, the
    ///     name after the given path and a slash when the path is not empty.
    /// </summary>
    internal static void AppendOptions(StringBuilder line, ReasonerBase reasoner, string path)
    {
        foreach (OptionBase option in reasoner.Options)
        {
            line.Append('\t');

            if (path.Length != 0)
            {
                line.Append(path).Append('/');
            }

            line.Append(option.Name.Text);
            line.Append(':').Append(Number(option.Rank));
            line.Append(':').Append(Number(option.Weight));
        }
    }
}

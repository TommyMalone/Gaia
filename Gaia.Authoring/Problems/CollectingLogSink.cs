using System.Collections.Generic;
using Gaia.Core.Services.Log;
using Gaia.Core.Strings;

namespace Gaia.Authoring.Problems
{
    /// <summary>Keeps every warning and error written to it, with its severity, in the order they were written.</summary>
    /// <remarks>
    ///     It answers <see cref="IsEnabled" /> false for <see cref="LogSeverity.Message" />, so a reporter that asks
    ///     first builds no message string. <see cref="LogSinkExtensions.LogMessage" /> writes without asking, so
    ///     <see cref="Write" /> drops a message too. The channel of an entry is not kept.
    /// </remarks>
    internal sealed class CollectingLogSink : ILogSink
    {
        private readonly List<(LogSeverity Severity, string Message)> _entries = new();

        /// <summary>The warnings and errors written to the sink, in the order they were written.</summary>
        public IReadOnlyList<(LogSeverity Severity, string Message)> Entries => _entries;

        /// <summary>True for a warning or an error, false for a message.</summary>
        public bool IsEnabled(LogSeverity severity)
        {
            return severity != LogSeverity.Message;
        }

        /// <summary>Keeps the entry when it is a warning or an error.</summary>
        public void Write(LogSeverity severity, AiString channel, string message)
        {
            if (IsEnabled(severity))
            {
                _entries.Add((severity, message));
            }
        }
    }
}

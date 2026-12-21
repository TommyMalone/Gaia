#pragma once

#include <string_view>

#include "Strings/AiString.h"

namespace Gaia::Core::Services::Log
{
    class ILogSink;

    /// <summary>The methods call sites use to write an entry, one per severity.</summary>
    /// <remarks>
    ///     These are free functions rather than interface members, so that a call site reads as LogWarning while a sink
    ///     implements a single Write.
    /// </remarks>
    /// <seealso>
    ///     Microsoft.Extensions.Logging.LoggerExtensions, which names the levels the same way over a single Log,
    ///     described at https://learn.microsoft.com/en-us/dotnet/api/microsoft.extensions.logging.loggerextensions
    /// </seealso>
    // Port: the static class of extension methods, which C++ writes as free functions taking the sink first.

    /// <summary>Writes an entry at <see cref="LogSeverity.Message" />.</summary>
    void LogMessage(ILogSink& logSink, Strings::AiString channel, std::string_view message);

    /// <summary>Writes an entry at <see cref="LogSeverity.Warning" />.</summary>
    void LogWarning(ILogSink& logSink, Strings::AiString channel, std::string_view message);

    /// <summary>Writes an entry at <see cref="LogSeverity.Error" />.</summary>
    void LogError(ILogSink& logSink, Strings::AiString channel, std::string_view message);
}

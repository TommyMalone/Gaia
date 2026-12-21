#pragma once

#include "Services/Log/ILogSink.h"

namespace Gaia::Core::Services::Log
{
    /// <summary>The default sink, which writes every entry to <see cref="std::clog" />.</summary>
    class TraceLogSink final : public ILogSink
    {
    public:
        /// <summary>Always true, since filtering is left to whatever std::clog is pointed at.</summary>
        bool IsEnabled(LogSeverity severity) override;

        /// <summary>Writes the entry as one line, the severity and the channel in front of the message.</summary>
        void Write(LogSeverity severity, Strings::AiString channel, std::string_view message) override;
    };
}

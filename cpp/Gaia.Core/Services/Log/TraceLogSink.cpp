#include "Services/Log/TraceLogSink.h"

#include <iostream>

namespace Gaia::Core::Services::Log
{
    bool TraceLogSink::IsEnabled([[maybe_unused]] LogSeverity severity)
    {
        return true;
    }

    void TraceLogSink::Write(LogSeverity severity, Strings::AiString channel, std::string_view message)
    {
        std::clog << ToString(severity) << ' ' << channel.GetText() << ' ' << message << '\n';
    }
}

#include "Services/Log/TraceLogSink.h"

#include <iostream>
#include <mutex>

namespace Gaia::Core::Services::Log
{
    bool TraceLogSink::IsEnabled([[maybe_unused]] LogSeverity severity)
    {
        return true;
    }

    void TraceLogSink::Write(LogSeverity severity, Strings::AiString channel, std::string_view message)
    {
        // Port: Trace.WriteLine hands each listener the whole line under a global lock, Trace.UseGlobalLock being true
        // by default. The lock here keeps a line whole the same way, without building it first.
        static std::mutex globalLock;
        std::lock_guard<std::mutex> hold(globalLock);

        std::clog << ToString(severity) << ' ' << channel.GetText() << ' ' << message << '\n';
    }
}

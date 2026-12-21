#include "Services/Log/LogSinkExtensions.h"

#include "Services/Log/ILogSink.h"

namespace Gaia::Core::Services::Log
{
    void LogMessage(ILogSink& logSink, Strings::AiString channel, std::string_view message)
    {
        logSink.Write(LogSeverity::Message, channel, message);
    }

    void LogWarning(ILogSink& logSink, Strings::AiString channel, std::string_view message)
    {
        logSink.Write(LogSeverity::Warning, channel, message);
    }

    void LogError(ILogSink& logSink, Strings::AiString channel, std::string_view message)
    {
        logSink.Write(LogSeverity::Error, channel, message);
    }
}

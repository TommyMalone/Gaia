#include "ListLogSink.h"

namespace Gaia::Core::HostSpecs
{
    const std::vector<std::string>& ListLogSink::GetEntries() const
    {
        return _entries;
    }

    std::vector<std::string> ListLogSink::GetErrors() const
    {
        std::vector<std::string> errors;

        for (const std::string& entry : _entries)
        {
            if (entry.starts_with(Services::Log::ToString(Services::Log::LogSeverity::Error)))
            {
                errors.push_back(entry);
            }
        }

        return errors;
    }

    bool ListLogSink::IsEnabled([[maybe_unused]] Services::Log::LogSeverity severity)
    {
        return true;
    }

    void ListLogSink::Write(Services::Log::LogSeverity severity, Strings::AiString channel, std::string_view message)
    {
        _entries.push_back(std::string(Services::Log::ToString(severity)) + " " + channel.GetText() + " " +
                           std::string(message));
    }
}

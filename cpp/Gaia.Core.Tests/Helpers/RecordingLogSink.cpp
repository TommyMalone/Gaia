#include "Helpers/RecordingLogSink.h"

namespace Gaia::Core::Tests::Helpers
{
    const std::vector<std::string>& RecordingLogSink::GetEntries() const
    {
        return _entries;
    }

    bool RecordingLogSink::IsEnabled([[maybe_unused]] Services::Log::LogSeverity severity)
    {
        return true;
    }

    void RecordingLogSink::Write(Services::Log::LogSeverity severity, Strings::AiString channel,
                                 std::string_view message)
    {
        _entries.push_back(std::string(Services::Log::ToString(severity)) + " " + channel.GetText() + " " +
                           std::string(message));
    }
}

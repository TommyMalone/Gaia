#pragma once

#include <string>
#include <vector>

#include <Services/Log/ILogSink.h>

namespace Gaia::Core::Tests::Helpers
{
    /// <summary>A sink that records every entry it is given, so that a spec can assert on what was logged.</summary>
    class RecordingLogSink final : public Services::Log::ILogSink
    {
    private:
        std::vector<std::string> _entries;

    public:
        /// <summary>The recorded entries, each one line of severity, channel, and message.</summary>
        const std::vector<std::string>& GetEntries() const;

        /// <summary>Always true, so that specs exercise the write path.</summary>
        bool IsEnabled(Services::Log::LogSeverity severity) override;

        /// <summary>Records the entry.</summary>
        void Write(Services::Log::LogSeverity severity, Strings::AiString channel, std::string_view message) override;
    };
}

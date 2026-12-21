#pragma once

#include <string>
#include <string_view>
#include <vector>

#include <Services/Log/ILogSink.h>
#include <Services/Log/LogSeverity.h>
#include <Strings/AiString.h>

namespace Gaia::Core::HostSpecs
{
    /// <summary>A sink built against the public ILogSink alone, keeping entries in a list the way a game console would.</summary>
    class ListLogSink final : public Services::Log::ILogSink
    {
    private:
        std::vector<std::string> _entries;

    public:
        /// <summary>Every recorded entry, one line of severity, channel, and message.</summary>
        const std::vector<std::string>& GetEntries() const;

        /// <summary>The recorded entries at <see cref="LogSeverity.Error" />.</summary>
        std::vector<std::string> GetErrors() const;

        /// <inheritdoc />
        bool IsEnabled(Services::Log::LogSeverity severity) override;

        /// <inheritdoc />
        void Write(Services::Log::LogSeverity severity, Strings::AiString channel, std::string_view message) override;
    };
}

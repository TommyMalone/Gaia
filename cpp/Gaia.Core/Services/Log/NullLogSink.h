#pragma once

#include "Services/Log/ILogSink.h"

namespace Gaia::Core::Services::Log
{
    /// <summary>A sink that discards everything, for a host that wants no logging.</summary>
    class NullLogSink final : public ILogSink
    {
    public:
        /// <summary>Always false, so that a caller can skip building messages this sink would discard.</summary>
        bool IsEnabled(LogSeverity severity) override;

        /// <summary>Discards the entry.</summary>
        void Write(LogSeverity severity, Strings::AiString channel, std::string_view message) override;
    };
}

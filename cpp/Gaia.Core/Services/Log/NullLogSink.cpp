#include "Services/Log/NullLogSink.h"

namespace Gaia::Core::Services::Log
{
    bool NullLogSink::IsEnabled([[maybe_unused]] LogSeverity severity)
    {
        return false;
    }

    void NullLogSink::Write([[maybe_unused]] LogSeverity severity, [[maybe_unused]] Strings::AiString channel,
                            [[maybe_unused]] std::string_view message)
    {
    }
}

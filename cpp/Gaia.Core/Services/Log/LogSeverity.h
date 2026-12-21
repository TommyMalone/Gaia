#pragma once

#include <string_view>

namespace Gaia::Core::Services::Log
{
    /// <summary>How important a log entry is.</summary>
    /// <seealso>"Modular AI", Section 8.4.4.3</seealso>
    enum class LogSeverity
    {
        Message,
        Warning,
        Error,
    };

    // Port only: ToString(LogSeverity), the name C# prints for an enum value.
    std::string_view ToString(LogSeverity value);
}

#pragma once

#include <array>
#include <string_view>

#include "Porting/EnumerationEntry.h"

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

    // Port only: LogSeverityNames, every value of LogSeverity with the name C# gives it, in declaration order. The one
    // place a new value is added, read by ToString and by EnumerationTable.
    inline constexpr std::array<Porting::EnumerationEntry<LogSeverity>, 3> LogSeverityNames{{
        {LogSeverity::Message, "Message"},
        {LogSeverity::Warning, "Warning"},
        {LogSeverity::Error, "Error"},
    }};

    // Port only: DescribeEnumeration(LogSeverity), what C# reflection tells about the enum, found by argument-dependent
    // lookup where EnumerationTable reads it.
    constexpr Porting::EnumerationDefinition<LogSeverity, 3> DescribeEnumeration(LogSeverity)
    {
        return {"LogSeverity", false, LogSeverityNames};
    }

    // Port only: ToString(LogSeverity), the name C# prints for an enum value.
    std::string_view ToString(LogSeverity value);
}

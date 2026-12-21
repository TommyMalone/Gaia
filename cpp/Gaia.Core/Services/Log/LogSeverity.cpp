#include "Services/Log/LogSeverity.h"

namespace Gaia::Core::Services::Log
{
    std::string_view ToString(LogSeverity value)
    {
        for (const Porting::EnumerationEntry<LogSeverity>& entry : LogSeverityNames)
        {
            if (entry.Value == value)
            {
                return entry.Name;
            }
        }

        return "";
    }
}

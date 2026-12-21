#include "Services/Log/LogSeverity.h"

namespace Gaia::Core::Services::Log
{
    std::string_view ToString(LogSeverity value)
    {
        switch (value)
        {
            case LogSeverity::Message:
                return "Message";
            case LogSeverity::Warning:
                return "Warning";
            case LogSeverity::Error:
                return "Error";
        }

        return "";
    }
}

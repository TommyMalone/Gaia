#include "Options/ConsiderationAndActionOption.h"

namespace Gaia::Core::Options
{
    ConsiderationAndActionOption::ConsiderationAndActionOption() = default;

    ConsiderationAndActionOption::ConsiderationAndActionOption(Strings::AiString name)
    {
        SetName(name);
    }
}

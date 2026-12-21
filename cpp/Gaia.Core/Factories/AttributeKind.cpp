#include "Factories/AttributeKind.h"

namespace Gaia::Core::Factories
{
    std::string_view ToString(AttributeKind value)
    {
        for (const Porting::EnumerationEntry<AttributeKind>& entry : AttributeKindNames)
        {
            if (entry.Value == value)
            {
                return entry.Name;
            }
        }

        return "";
    }
}

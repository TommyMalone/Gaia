#include "Factories/StoreKind.h"

namespace Gaia::Core::Factories
{
    std::string_view ToString(StoreKind value)
    {
        for (const Porting::EnumerationEntry<StoreKind>& entry : StoreKindNames)
        {
            if (entry.Value == value)
            {
                return entry.Name;
            }
        }

        return "";
    }
}

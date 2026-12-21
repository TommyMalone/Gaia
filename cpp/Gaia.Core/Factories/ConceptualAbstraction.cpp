#include "Factories/ConceptualAbstraction.h"

namespace Gaia::Core::Factories
{
    std::string_view ToString(ConceptualAbstraction value)
    {
        for (const Porting::EnumerationEntry<ConceptualAbstraction>& entry : ConceptualAbstractionNames)
        {
            if (entry.Value == value)
            {
                return entry.Name;
            }
        }

        return "";
    }
}

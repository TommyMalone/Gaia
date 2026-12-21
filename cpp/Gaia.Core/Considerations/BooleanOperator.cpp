#include "Considerations/BooleanOperator.h"

namespace Gaia::Core::Considerations
{
    std::string_view ToString(BooleanOperator value)
    {
        for (const Porting::EnumerationEntry<BooleanOperator>& entry : BooleanOperatorNames)
        {
            if (entry.Value == value)
            {
                return entry.Name;
            }
        }

        return "";
    }
}

#include "Considerations/RankOperator.h"

namespace Gaia::Core::Considerations
{
    std::string_view ToString(RankOperator value)
    {
        for (const Porting::EnumerationEntry<RankOperator>& entry : RankOperatorNames)
        {
            if (entry.Value == value)
            {
                return entry.Name;
            }
        }

        return "";
    }
}

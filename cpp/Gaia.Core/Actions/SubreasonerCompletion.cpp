#include "Actions/SubreasonerCompletion.h"

namespace Gaia::Core::Actions
{
    std::string_view ToString(SubreasonerCompletion value)
    {
        for (const Porting::EnumerationEntry<SubreasonerCompletion>& entry : SubreasonerCompletionNames)
        {
            if (entry.Value == value)
            {
                return entry.Name;
            }
        }

        return "";
    }
}

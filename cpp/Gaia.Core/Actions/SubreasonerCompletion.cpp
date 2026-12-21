#include "Actions/SubreasonerCompletion.h"

namespace Gaia::Core::Actions
{
    std::string_view ToString(SubreasonerCompletion value)
    {
        switch (value)
        {
            case SubreasonerCompletion::SelectedOptionDone:
                return "SelectedOptionDone";
            case SubreasonerCompletion::NothingEligible:
                return "NothingEligible";
            case SubreasonerCompletion::ReasonerDone:
                return "ReasonerDone";
        }

        return "";
    }
}

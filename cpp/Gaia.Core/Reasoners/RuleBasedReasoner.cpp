#include "Reasoners/RuleBasedReasoner.h"

namespace Gaia::Core::Reasoners
{
    using Options::OptionBase;

    RuleBasedReasoner::RuleBasedReasoner() = default;

    void RuleBasedReasoner::Think()
    {
        OptionBase* chosenOption = nullptr;

        for (const std::unique_ptr<OptionBase>& option : GetMutableOptions())
        {
            if (option->IsValid())
            {
                chosenOption = option.get();
                break;
            }
        }

        SelectOption(chosenOption);
    }

    std::string_view RuleBasedReasoner::GetTypeName() const
    {
        return "RuleBasedReasoner";
    }
}

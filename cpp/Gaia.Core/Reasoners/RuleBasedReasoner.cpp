#include "Reasoners/RuleBasedReasoner.h"

#include "Factories/ConceptualAbstraction.h"
#include "Factories/DescriptionBuilder.h"

namespace Gaia::Core::Reasoners
{
    using Factories::ComponentDescription;
    using Factories::ConceptualAbstraction;
    using Factories::DescriptionBuilder;
    using Options::OptionBase;

    struct RuleBasedReasoner::StaticFields
    {
        ComponentDescription Description =
            DescriptionBuilder(ConceptualAbstraction::Reasoners,
                               "Picks the first option, in written order, that is not ruled out.")
                .Add(OptionSlot())
                .Build();
    };

    const RuleBasedReasoner::StaticFields& RuleBasedReasoner::GetStaticFields()
    {
        static const StaticFields staticFields;
        return staticFields;
    }

    const ComponentDescription& RuleBasedReasoner::Description()
    {
        return GetStaticFields().Description;
    }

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

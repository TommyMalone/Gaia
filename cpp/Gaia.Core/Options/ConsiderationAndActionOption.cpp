#include "Options/ConsiderationAndActionOption.h"

#include <memory>

#include "Factories/AiCreationData.h"
#include "Factories/ConceptualAbstraction.h"
#include "Factories/FactorySet.h"
#include "Specifications/SpecificationNode.h"

namespace Gaia::Core::Options
{
    using Actions::ActionBase;
    using Considerations::ConsiderationBase;
    using Factories::AiCreationData;
    using Factories::ComponentDescription;
    using Factories::ConceptualAbstraction;
    using Factories::DescriptionBuilder;
    using Factories::SlotDescription;
    using Specifications::SpecificationNode;

    struct ConsiderationAndActionOption::StaticFields
    {
        // Port: the builder is moved out of the chain, since it is never copied.
        DescriptionBuilder Builder = std::move(
            DescriptionBuilder(ConceptualAbstraction::Options,
                               "One thing the character could do, scored by its considerations and carried out by its "
                               "actions.")
                .Add(NameAttribute()));

        SlotDescription ConsiderationSlot =
            Builder.Slot("Consideration", ConceptualAbstraction::Considerations, 0, SlotDescription::Unbounded);

        SlotDescription ActionSlot = Builder.Slot("Action", ConceptualAbstraction::Actions, 0, SlotDescription::Unbounded);

        ComponentDescription Description = Builder.Build();
    };

    const ConsiderationAndActionOption::StaticFields& ConsiderationAndActionOption::GetStaticFields()
    {
        static const StaticFields staticFields;
        return staticFields;
    }

    const DescriptionBuilder& ConsiderationAndActionOption::Builder()
    {
        return GetStaticFields().Builder;
    }

    const SlotDescription& ConsiderationAndActionOption::ConsiderationSlot()
    {
        return GetStaticFields().ConsiderationSlot;
    }

    const SlotDescription& ConsiderationAndActionOption::ActionSlot()
    {
        return GetStaticFields().ActionSlot;
    }

    const ComponentDescription& ConsiderationAndActionOption::Description()
    {
        return GetStaticFields().Description;
    }

    ConsiderationAndActionOption::ConsiderationAndActionOption() = default;

    ConsiderationAndActionOption::ConsiderationAndActionOption(Strings::AiString name)
    {
        SetName(name);
    }

    bool ConsiderationAndActionOption::OnInit(AiCreationData& creationData)
    {
        SpecificationNode& node = creationData.GetNode();

        // Every child is a Consideration or an Action, since the factory refused anything else against the
        // description.
        for (const std::shared_ptr<SpecificationNode>& child : node.GetChildren())
        {
            if (child->GetName() == ConsiderationSlot().GetName())
            {
                // Port: the child's creation data is a named local, since TryCreate takes it by reference, and so is the
                // consideration the C# declares inside the call as out ConsiderationBase? consideration.
                AiCreationData childData = creationData.ForChild(*child);
                std::unique_ptr<ConsiderationBase> consideration;

                if (!creationData.GetFactories().GetConsiderations().TryCreate(childData, consideration))
                {
                    return false;
                }

                AddConsideration(std::move(consideration));
            }
            else if (child->GetName() == ActionSlot().GetName())
            {
                // Port: the child's creation data is a named local, since TryCreate takes it by reference, and so is the
                // action the C# declares inside the call as out ActionBase? action.
                AiCreationData childData = creationData.ForChild(*child);
                std::unique_ptr<ActionBase> action;

                if (!creationData.GetFactories().GetActions().TryCreate(childData, action))
                {
                    return false;
                }

                AddAction(std::move(action));
            }
        }

        return true;
    }

    std::string_view ConsiderationAndActionOption::GetTypeName() const
    {
        return "ConsiderationAndActionOption";
    }
}

#include "Actions/SubreasonerAction.h"

#include <string>

#include "Factories/AiCreationData.h"
#include "Factories/AttributeKind.h"
#include "Factories/ConceptualAbstraction.h"
#include "Factories/FactorySet.h"
#include "Porting/Invariant.h"
#include "Specifications/SpecificationNode.h"

namespace Gaia::Core::Actions
{
    using Factories::AiCreationData;
    using Factories::AttributeDescription;
    using Factories::AttributeKind;
    using Factories::ComponentDescription;
    using Factories::ConceptualAbstraction;
    using Factories::DescriptionBuilder;
    using Factories::SlotDescription;
    using Reasoners::ReasonerBase;
    using Specifications::SpecificationNode;

    struct SubreasonerAction::StaticFields
    {
        // Port: the builder is moved out of the chain, since it is never copied.
        DescriptionBuilder Builder = std::move(
            DescriptionBuilder(ConceptualAbstraction::Actions,
                               "Runs a reasoner of its own while selected, which nests one decision inside another.")
                .Add(NameAttribute()));

        // Port: nameof(SubreasonerCompletion.SelectedOptionDone) is the enumeration's ToString.
        AttributeDescription DoneWhenAttribute = Builder.Enumeration<SubreasonerCompletion>(
            "DoneWhen", ToString(SubreasonerCompletion::SelectedOptionDone), "When the action reports done.");

        AttributeDescription NothingEligibleCycleLimitAttribute = Builder.Optional(
            "NothingEligibleCycleLimit", AttributeKind::Int, "1",
            "How many cycles in a row with nothing eligible end the action, under the NothingEligible rule alone.");

        SlotDescription ReasonerSlot = Builder.Slot("Reasoner", ConceptualAbstraction::Reasoners, 1, 1);

        ComponentDescription Description = Builder.Build();
    };

    const SubreasonerAction::StaticFields& SubreasonerAction::GetStaticFields()
    {
        static const StaticFields staticFields;
        return staticFields;
    }

    const DescriptionBuilder& SubreasonerAction::Builder()
    {
        return GetStaticFields().Builder;
    }

    const AttributeDescription& SubreasonerAction::DoneWhenAttribute()
    {
        return GetStaticFields().DoneWhenAttribute;
    }

    const AttributeDescription& SubreasonerAction::NothingEligibleCycleLimitAttribute()
    {
        return GetStaticFields().NothingEligibleCycleLimitAttribute;
    }

    const SlotDescription& SubreasonerAction::ReasonerSlot()
    {
        return GetStaticFields().ReasonerSlot;
    }

    const ComponentDescription& SubreasonerAction::Description()
    {
        return GetStaticFields().Description;
    }

    SubreasonerAction::SubreasonerAction() = default;

    SubreasonerAction::SubreasonerAction(std::unique_ptr<ReasonerBase> reasoner)
    {
        SetReasoner(std::move(reasoner));
    }

    ReasonerBase* SubreasonerAction::GetReasoner() const
    {
        return _reasoner.get();
    }

    void SubreasonerAction::SetReasoner(std::unique_ptr<ReasonerBase> value)
    {
        _reasoner = std::move(value);
    }

    SubreasonerCompletion SubreasonerAction::GetDoneWhen() const
    {
        return _doneWhen;
    }

    void SubreasonerAction::SetDoneWhen(SubreasonerCompletion value)
    {
        _doneWhen = value;
    }

    int SubreasonerAction::GetNothingEligibleCycleLimit() const
    {
        return _nothingEligibleCycleLimit;
    }

    void SubreasonerAction::SetNothingEligibleCycleLimit(int value)
    {
        _nothingEligibleCycleLimit = value;
    }

    bool SubreasonerAction::IsDone() const
    {
        if (GetReasoner() == nullptr || GetReasoner()->IsDone())
        {
            return true;
        }

        switch (GetDoneWhen())
        {
            case SubreasonerCompletion::SelectedOptionDone:
                return GetReasoner()->IsSelectionDone();
            case SubreasonerCompletion::NothingEligible:
                return _consecutiveCyclesNothingHasBeenEligible >= GetNothingEligibleCycleLimit();
            default:
                // ReasonerDone. The check above the switch is the whole of that rule.
                return false;
        }
    }

    bool SubreasonerAction::OnInit(AiCreationData& creationData)
    {
        SpecificationNode& node = creationData.GetNode();

        SubreasonerCompletion doneWhen = GetDoneWhen();

        if (node.HasAttribute(DoneWhenAttribute().GetName()) &&
            !node.ReadEnumeration(DoneWhenAttribute().GetName(), doneWhen))
        {
            return false;
        }

        SetDoneWhen(doneWhen);

        if (node.HasAttribute(NothingEligibleCycleLimitAttribute().GetName()))
        {
            if (GetDoneWhen() != SubreasonerCompletion::NothingEligible)
            {
                creationData.ReportError("Line " + Porting::FormatInvariant(node.GetLineNumber()) + ", the " +
                                         node.GetNameSpelling() + " element sets NothingEligibleCycleLimit under the " +
                                         std::string(ToString(GetDoneWhen())) + " rule");
                return false;
            }

            // Port only: the local the C# declares inside the call as out int nothingEligibleCycleLimit.
            int nothingEligibleCycleLimit = 0;

            if (!node.ReadInt(NothingEligibleCycleLimitAttribute().GetName(), nothingEligibleCycleLimit))
            {
                return false;
            }

            if (nothingEligibleCycleLimit < 1)
            {
                // Port only: the local the C# declares inside the call as out string nothingEligibleCycleLimitText.
                std::string nothingEligibleCycleLimitText;
                node.TryGetString(NothingEligibleCycleLimitAttribute().GetName(), nothingEligibleCycleLimitText);
                node.ReportMalformed(NothingEligibleCycleLimitAttribute().GetName(), nothingEligibleCycleLimitText,
                                     "1 or more");
                return false;
            }

            SetNothingEligibleCycleLimit(nothingEligibleCycleLimit);
        }

        // Every child is the one Reasoner, since the factory refused anything else against the description, and
        // the factory refuses an element with none once this returns.
        for (const std::shared_ptr<SpecificationNode>& child : node.GetChildren())
        {
            // Port: the child's creation data is a named local, since TryCreate takes it by reference, and so is the
            // reasoner the C# declares inside the call as out ReasonerBase? reasoner.
            AiCreationData childData = creationData.ForChild(*child);
            std::unique_ptr<ReasonerBase> reasoner;

            if (!creationData.GetFactories().GetReasoners().TryCreate(childData, reasoner))
            {
                return false;
            }

            SetReasoner(std::move(reasoner));
        }

        return true;
    }

    void SubreasonerAction::OnSelect()
    {
        _consecutiveCyclesNothingHasBeenEligible = 0;

        if (GetReasoner() != nullptr)
        {
            GetReasoner()->Enable();
        }
    }

    void SubreasonerAction::OnDeselect()
    {
        if (GetReasoner() != nullptr)
        {
            GetReasoner()->Disable();
        }
    }

    void SubreasonerAction::OnUpdate()
    {
        if (GetReasoner() == nullptr)
        {
            return;
        }

        GetReasoner()->Update();
        _consecutiveCyclesNothingHasBeenEligible = GetReasoner()->GetSelectedOption() == nullptr
                                                       ? _consecutiveCyclesNothingHasBeenEligible + 1
                                                       : 0;
    }

    SubreasonerAction* SubreasonerAction::AsSubreasonerAction()
    {
        return this;
    }

    std::string_view SubreasonerAction::GetTypeName() const
    {
        return "SubreasonerAction";
    }
}

#include "Factories/ComponentDescription.h"

#include "Factories/AiCreationData.h"
#include "Porting/Invariant.h"
#include "Specifications/SpecificationNode.h"

namespace Gaia::Core::Factories
{
    using Specifications::SpecificationNode;
    using Strings::AiString;

    ComponentDescription::ComponentDescription(
        ConceptualAbstraction abstraction,
        std::string_view summary,
        const std::vector<AttributeDescription>& attributes,
        const std::vector<SlotDescription>& slots)
        : ComponentDescription(std::optional<ConceptualAbstraction>(abstraction), summary, attributes, slots)
    {
    }

    ComponentDescription::ComponentDescription(
        std::string_view summary,
        const std::vector<AttributeDescription>& attributes,
        const std::vector<SlotDescription>& slots) : ComponentDescription(std::nullopt, summary, attributes, slots)
    {
    }

    ComponentDescription::ComponentDescription(
        std::optional<ConceptualAbstraction> abstraction,
        std::string_view summary,
        const std::vector<AttributeDescription>& attributes,
        const std::vector<SlotDescription>& slots)
    {
        _abstraction = abstraction;
        _summary = summary;
        _attributes = std::vector<AttributeDescription>(attributes);
        _slots = std::vector<SlotDescription>(slots);
    }

    std::optional<ConceptualAbstraction> ComponentDescription::GetAbstraction() const
    {
        return _abstraction;
    }

    const std::string& ComponentDescription::GetSummary() const
    {
        return _summary;
    }

    const std::vector<AttributeDescription>& ComponentDescription::GetAttributes() const
    {
        return _attributes;
    }

    const std::vector<SlotDescription>& ComponentDescription::GetSlots() const
    {
        return _slots;
    }

    bool ComponentDescription::RefuseUndescribed(const AiCreationData& creationData, bool refusesType) const
    {
        return RefuseUndescribed(creationData.GetNode(), creationData, refusesType);
    }

    bool ComponentDescription::RefuseShortSlots(const AiCreationData& creationData) const
    {
        return RefuseShortSlots(creationData.GetNode(), creationData);
    }

    bool ComponentDescription::RefuseUndescribed(const SpecificationNode& node, const AiCreationData& creationData,
                                                 bool refusesType) const
    {
        if (refusesType && !node.GetType().IsEmpty())
        {
            creationData.ReportError("Line " + Porting::FormatInvariant(node.GetLineNumber()) + ", the " +
                                     node.GetNameSpelling() + " element does not take the Type attribute");
            return false;
        }

        for (int index = 0; index < static_cast<int>(node.GetAttributeSpellings().size()); index++)
        {
            if (FindAttribute(node.AttributeNameAt(index)) == nullptr)
            {
                creationData.ReportError("Line " + Porting::FormatInvariant(node.GetLineNumber()) + ", the " +
                                         node.GetNameSpelling() + " element does not take the " +
                                         node.GetAttributeSpellings()[static_cast<std::size_t>(index)] + " attribute");
                return false;
            }
        }

        for (int index = 0; index < static_cast<int>(node.GetChildren().size()); index++)
        {
            const SpecificationNode& child = *node.GetChildren()[static_cast<std::size_t>(index)];
            const SlotDescription* slot = FindSlot(child.GetName());

            if (slot == nullptr)
            {
                creationData.ReportError("Line " + Porting::FormatInvariant(child.GetLineNumber()) + ", the " +
                                         node.GetNameSpelling() + " element does not take " + child.GetNameSpelling() +
                                         " elements");
                return false;
            }

            // The Unbounded test saves the count and decides nothing, since Unbounded is the largest integer and no
            // count of earlier siblings reaches it.
            if (slot->GetMaxCount() != SlotDescription::Unbounded &&
                CountEarlierSiblings(node, index, child.GetName()) >= slot->GetMaxCount())
            {
                creationData.ReportError(slot->GetMaxCount() == 1
                                             ? "Line " + Porting::FormatInvariant(child.GetLineNumber()) + ", the " +
                                                   node.GetNameSpelling() + " element takes only one " +
                                                   child.GetNameSpelling() + " element"
                                             : "Line " + Porting::FormatInvariant(child.GetLineNumber()) + ", the " +
                                                   node.GetNameSpelling() + " element takes at most " +
                                                   Porting::FormatInvariant(slot->GetMaxCount()) + " " +
                                                   child.GetNameSpelling() + " elements");
                return false;
            }

            if (slot->GetInline() != nullptr && !slot->GetInline()->RefuseUndescribed(child, creationData, true))
            {
                return false;
            }
        }

        return true;
    }

    bool ComponentDescription::RefuseShortSlots(const SpecificationNode& node,
                                                const AiCreationData& creationData) const
    {
        for (int index = 0; index < static_cast<int>(GetSlots().size()); index++)
        {
            const SlotDescription& slot = GetSlots()[static_cast<std::size_t>(index)];

            // The skip saves the count and decides nothing, since no count of children is fewer than zero.
            if (slot.GetMinCount() == 0)
            {
                continue;
            }

            int count = CountEarlierSiblings(node, static_cast<int>(node.GetChildren().size()), slot.GetName());

            if (count >= slot.GetMinCount())
            {
                continue;
            }

            creationData.ReportError(slot.GetMinCount() == 1
                                         ? "Line " + Porting::FormatInvariant(node.GetLineNumber()) + ", the " +
                                               node.GetNameSpelling() + " element has no " + slot.GetSpelling() +
                                               " element"
                                         : "Line " + Porting::FormatInvariant(node.GetLineNumber()) + ", the " +
                                               node.GetNameSpelling() + " element has fewer than " +
                                               Porting::FormatInvariant(slot.GetMinCount()) + " " + slot.GetSpelling() +
                                               " elements");
            return false;
        }

        for (int index = 0; index < static_cast<int>(node.GetChildren().size()); index++)
        {
            const SpecificationNode& child = *node.GetChildren()[static_cast<std::size_t>(index)];

            // Port: the property pattern FindSlot(child.Name) is { Inline: { } inline } is the slot and its inline
            // description, each tested for null.
            const SlotDescription* slot = FindSlot(child.GetName());
            const ComponentDescription* inline_ = slot == nullptr ? nullptr : slot->GetInline();

            if (inline_ != nullptr && !inline_->RefuseShortSlots(child, creationData))
            {
                return false;
            }
        }

        return true;
    }

    const AttributeDescription* ComponentDescription::FindAttribute(AiString name) const
    {
        for (int index = 0; index < static_cast<int>(GetAttributes().size()); index++)
        {
            if (GetAttributes()[static_cast<std::size_t>(index)].GetName() == name)
            {
                return &GetAttributes()[static_cast<std::size_t>(index)];
            }
        }

        return nullptr;
    }

    const SlotDescription* ComponentDescription::FindSlot(AiString name) const
    {
        for (int index = 0; index < static_cast<int>(GetSlots().size()); index++)
        {
            if (GetSlots()[static_cast<std::size_t>(index)].GetName() == name)
            {
                return &GetSlots()[static_cast<std::size_t>(index)];
            }
        }

        return nullptr;
    }

    int ComponentDescription::CountEarlierSiblings(const SpecificationNode& node, int index, AiString name)
    {
        int count = 0;

        for (int earlier = 0; earlier < index; earlier++)
        {
            if (node.GetChildren()[static_cast<std::size_t>(earlier)]->GetName() == name)
            {
                count++;
            }
        }

        return count;
    }
}

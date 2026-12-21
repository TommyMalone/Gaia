#include "WeightFunctions/StringWeightFunction.h"

#include <memory>
#include <string>

#include "Factories/AiCreationData.h"
#include "Factories/AttributeKind.h"
#include "Factories/ConceptualAbstraction.h"
#include "Porting/Dictionary.h"
#include "Specifications/SpecificationNode.h"

namespace Gaia::Core::WeightFunctions
{
    using Factories::AiCreationData;
    using Factories::AttributeDescription;
    using Factories::AttributeKind;
    using Factories::ComponentDescription;
    using Factories::ConceptualAbstraction;
    using Factories::DescriptionBuilder;
    using Factories::SlotDescription;
    using Specifications::SpecificationNode;
    using Strings::AiString;

    struct StringWeightFunction::StaticFields
    {
        DescriptionBuilder EntryBuilder = DescriptionBuilder("One piece of text and the weight values it reports.");

        AttributeDescription TextAttribute = EntryBuilder.Required(
            "Text", AttributeKind::String, "The text this entry answers for, matched without regard to case.");

        DescriptionBuilder Builder = DescriptionBuilder(
            ConceptualAbstraction::WeightFunctions,
            "Matches the input against pieces of text and reports the weight values of the one it matches.");

        // Port only: EntryDescription, the description EntryBuilder.Add(WeightValues.Attributes).Build() makes for
        // EntrySlot, held here because the slot points at it.
        ComponentDescription EntryDescription = EntryBuilder.Add(WeightValues::Attributes()).Build();

        SlotDescription EntrySlot = Builder.Slot("Entry", EntryDescription, 0, SlotDescription::Unbounded);

        SlotDescription DefaultSlot = Builder.Slot("Default", WeightValues::Description(), 0, 1);

        ComponentDescription Description = Builder.Build();
    };

    const StringWeightFunction::StaticFields& StringWeightFunction::GetStaticFields()
    {
        static const StaticFields staticFields;
        return staticFields;
    }

    const DescriptionBuilder& StringWeightFunction::EntryBuilder()
    {
        return GetStaticFields().EntryBuilder;
    }

    const AttributeDescription& StringWeightFunction::TextAttribute()
    {
        return GetStaticFields().TextAttribute;
    }

    const DescriptionBuilder& StringWeightFunction::Builder()
    {
        return GetStaticFields().Builder;
    }

    const SlotDescription& StringWeightFunction::EntrySlot()
    {
        return GetStaticFields().EntrySlot;
    }

    const SlotDescription& StringWeightFunction::DefaultSlot()
    {
        return GetStaticFields().DefaultSlot;
    }

    const ComponentDescription& StringWeightFunction::Description()
    {
        return GetStaticFields().Description;
    }

    StringWeightFunction::StringWeightFunction() : StringWeightFunction(WeightValues::Neutral)
    {
    }

    StringWeightFunction::StringWeightFunction(WeightValues defaultWeights)
    {
        SetDefaultWeights(defaultWeights);
    }

    WeightValues StringWeightFunction::GetDefaultWeights() const
    {
        return _defaultWeights;
    }

    void StringWeightFunction::SetDefaultWeights(WeightValues value)
    {
        _defaultWeights = value;
    }

    bool StringWeightFunction::ConvertsString() const
    {
        return true;
    }

    void StringWeightFunction::AddEntry(AiString value, WeightValues weights)
    {
        _entries[value] = weights;
    }

    bool StringWeightFunction::OnInit(AiCreationData& creationData)
    {
        SpecificationNode& node = creationData.GetNode();

        // Every child is a Default or an Entry, since the factory refused anything else against the description.
        for (const std::shared_ptr<SpecificationNode>& child : node.GetChildren())
        {
            if (child->GetName() == DefaultSlot().GetName())
            {
                // Port only: the local the C# declares inside the call as out WeightValues defaultWeights.
                WeightValues defaultWeights;

                if (!WeightValues::TryRead(*child, defaultWeights))
                {
                    return false;
                }

                SetDefaultWeights(defaultWeights);
            }
            else if (child->GetName() == EntrySlot().GetName())
            {
                // Port only: the locals the C# declares inside the calls as out string text and out WeightValues
                // weights.
                std::string text;
                WeightValues weights;

                if (!child->ReadString(TextAttribute().GetName(), text) || !WeightValues::TryRead(*child, weights))
                {
                    return false;
                }

                AddEntry(text, weights);
            }
        }

        return true;
    }

    WeightValues StringWeightFunction::CalculateString(AiString value)
    {
        // Port only: the local the C# declares inside the call as out WeightValues weights.
        WeightValues weights;

        return Porting::TryGetValue(_entries, value, weights) ? weights : GetDefaultWeights();
    }

    std::string_view StringWeightFunction::GetTypeName() const
    {
        return "StringWeightFunction";
    }
}

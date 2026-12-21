#include "WeightFunctions/FloatSequenceWeightFunction.h"

#include <utility>

#include "Factories/AiCreationData.h"
#include "Factories/AttributeKind.h"
#include "Factories/ConceptualAbstraction.h"
#include "Porting/GaiaAssert.h"
#include "Porting/Invariant.h"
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

    struct FloatSequenceWeightFunction::StaticFields
    {
        DescriptionBuilder EntryBuilder = DescriptionBuilder("One band of inputs and the weight values it reports.");

        AttributeDescription ThresholdAttribute = EntryBuilder.Optional(
            "Threshold", AttributeKind::Float, std::nullopt,
            "The highest input this band covers. Given alone, or ThresholdMin and ThresholdMax are given instead.");

        AttributeDescription ThresholdMinAttribute = EntryBuilder.Optional(
            "ThresholdMin", AttributeKind::Float, std::nullopt,
            "The lowest value a rolled threshold can take, given with ThresholdMax in place of Threshold.");

        AttributeDescription ThresholdMaxAttribute = EntryBuilder.Optional(
            "ThresholdMax", AttributeKind::Float, std::nullopt,
            "The highest value a rolled threshold can take, given with ThresholdMin in place of Threshold.");

        AttributeDescription RerollOnSelectAttribute = EntryBuilder.Optional(
            "RerollOnSelect", AttributeKind::Bool, "true",
            "Whether a rolled threshold is rolled again each time the option is selected.");

        DescriptionBuilder Builder = DescriptionBuilder(
            ConceptualAbstraction::WeightFunctions,
            "Divides the inputs into bands by threshold and reports a set of weight values for each band.");

        // Port only: EntryDescription, the description EntryBuilder.Add(WeightValues.Attributes).Build() makes for
        // EntrySlot, held here because the slot points at it.
        ComponentDescription EntryDescription = EntryBuilder.Add(WeightValues::Attributes()).Build();

        SlotDescription EntrySlot = Builder.Slot("Entry", EntryDescription, 0, SlotDescription::Unbounded);

        SlotDescription DefaultSlot = Builder.Slot("Default", WeightValues::Description(), 0, 1);

        ComponentDescription Description = Builder.Build();
    };

    const FloatSequenceWeightFunction::StaticFields& FloatSequenceWeightFunction::GetStaticFields()
    {
        static const StaticFields staticFields;
        return staticFields;
    }

    const DescriptionBuilder& FloatSequenceWeightFunction::EntryBuilder()
    {
        return GetStaticFields().EntryBuilder;
    }

    const AttributeDescription& FloatSequenceWeightFunction::ThresholdAttribute()
    {
        return GetStaticFields().ThresholdAttribute;
    }

    const AttributeDescription& FloatSequenceWeightFunction::ThresholdMinAttribute()
    {
        return GetStaticFields().ThresholdMinAttribute;
    }

    const AttributeDescription& FloatSequenceWeightFunction::ThresholdMaxAttribute()
    {
        return GetStaticFields().ThresholdMaxAttribute;
    }

    const AttributeDescription& FloatSequenceWeightFunction::RerollOnSelectAttribute()
    {
        return GetStaticFields().RerollOnSelectAttribute;
    }

    const DescriptionBuilder& FloatSequenceWeightFunction::Builder()
    {
        return GetStaticFields().Builder;
    }

    const SlotDescription& FloatSequenceWeightFunction::EntrySlot()
    {
        return GetStaticFields().EntrySlot;
    }

    const SlotDescription& FloatSequenceWeightFunction::DefaultSlot()
    {
        return GetStaticFields().DefaultSlot;
    }

    const ComponentDescription& FloatSequenceWeightFunction::Description()
    {
        return GetStaticFields().Description;
    }

    FloatSequenceWeightFunction::FloatSequenceWeightFunction() : FloatSequenceWeightFunction(WeightValues::Neutral)
    {
    }

    FloatSequenceWeightFunction::FloatSequenceWeightFunction(WeightValues defaultWeights)
    {
        SetDefaultWeights(defaultWeights);
    }

    WeightValues FloatSequenceWeightFunction::GetDefaultWeights() const
    {
        return _defaultWeights;
    }

    void FloatSequenceWeightFunction::SetDefaultWeights(WeightValues value)
    {
        _defaultWeights = value;
    }

    Services::Random::IRandomSource& FloatSequenceWeightFunction::GetRandomSource() const
    {
        return *_randomSource;
    }

    void FloatSequenceWeightFunction::SetRandomSource(Services::Random::IRandomSource& value)
    {
        _randomSource = &value;
    }

    bool FloatSequenceWeightFunction::ConvertsFloat() const
    {
        return true;
    }

    bool FloatSequenceWeightFunction::OnInit(AiCreationData& creationData)
    {
        SpecificationNode& node = creationData.GetNode();

        SetRandomSource(creationData.GetRandomSource());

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
                if (!TryLoadEntry(*child, creationData))
                {
                    return false;
                }
            }
        }

        return true;
    }

    void FloatSequenceWeightFunction::AddEntry(std::unique_ptr<FloatSequenceEntry> entry)
    {
        // Port only: C# fails on a null entry with a NullReferenceException. The C++ asserts, and refuses the
        // null once the assert is compiled out, rather than dereference it.
        if (entry == nullptr)
        {
            GAIA_ASSERT(entry != nullptr, "A null entry cannot be added.");
            return;
        }

        if (_entries.size() > 0)
        {
            FloatSequenceEntry& previousEntry = *_entries[_entries.size() - 1];

            if (entry->GetThresholdMin() < previousEntry.GetThresholdMax())
            {
                GAIA_ASSERT(entry->GetThresholdMin() >= previousEntry.GetThresholdMax(),
                            "A float sequence entry starting at " + Porting::FormatInvariant(entry->GetThresholdMin()) +
                                " cannot follow one reaching " +
                                Porting::FormatInvariant(previousEntry.GetThresholdMax()) +
                                ". Entries must be added in ascending order and must not overlap.");
                // Port only: the safe outcome once the assert is compiled out, the entry refused and freed, as the C#
                // leaves the function unchanged when it throws.
                return;
            }
        }

        _entries.push_back(std::move(entry));
        _entries.back()->RollThreshold(GetRandomSource());
    }

    WeightValues FloatSequenceWeightFunction::CalculateFloat(float value)
    {
        for (const std::unique_ptr<FloatSequenceEntry>& entry : _entries)
        {
            if (value <= entry->GetThreshold())
            {
                return entry->GetWeights();
            }
        }

        return GetDefaultWeights();
    }

    void FloatSequenceWeightFunction::OnSelect()
    {
        for (const std::unique_ptr<FloatSequenceEntry>& entry : _entries)
        {
            if (entry->GetRerollOnSelect())
            {
                entry->RollThreshold(GetRandomSource());
            }
        }
    }

    bool FloatSequenceWeightFunction::TryLoadEntry(const SpecificationNode& entryNode,
                                                   const AiCreationData& creationData)
    {
        // Port only: both start at 0, where the C# leaves them unassigned until a read or the else branch assigns them.
        float thresholdMin = 0.0f;
        float thresholdMax = 0.0f;

        bool hasRange = entryNode.HasAttribute(ThresholdMinAttribute().GetName()) ||
                        entryNode.HasAttribute(ThresholdMaxAttribute().GetName());

        if (hasRange && entryNode.HasAttribute(ThresholdAttribute().GetName()))
        {
            creationData.ReportError("Line " + Porting::FormatInvariant(entryNode.GetLineNumber()) + ", the " +
                                     entryNode.GetNameSpelling() +
                                     " element mixes Threshold with ThresholdMin and ThresholdMax");
            return false;
        }

        if (hasRange)
        {
            // In the C#, a Stryker directive stands here, turning off a mutant of an out variable's condition used
            // after the if, which does not compile. The C++ declares the local before the if, and Stryker does not run on
            // it.
            if (!entryNode.ReadFloat(ThresholdMinAttribute().GetName(), thresholdMin) ||
                !entryNode.ReadFloat(ThresholdMaxAttribute().GetName(), thresholdMax))
            {
                return false;
            }

            if (thresholdMax < thresholdMin)
            {
                creationData.ReportError("Line " + Porting::FormatInvariant(entryNode.GetLineNumber()) + ", the " +
                                         entryNode.GetNameSpelling() + " element's ThresholdMax " +
                                         Porting::FormatInvariant(thresholdMax) + " is below its ThresholdMin " +
                                         Porting::FormatInvariant(thresholdMin));
                return false;
            }
        }
        else
        {
            // Port only: the local the C# declares inside the call as out float threshold.
            float threshold = 0.0f;

            // In the C#, a Stryker directive stands here, turning off a mutant of an out variable's condition used
            // after the if, which does not compile. The C++ declares the local before the if, and Stryker does not run on
            // it.
            if (!entryNode.ReadFloat(ThresholdAttribute().GetName(), threshold))
            {
                return false;
            }

            thresholdMin = threshold;
            thresholdMax = threshold;
        }

        if (_entries.size() > 0 && thresholdMin < _entries[_entries.size() - 1]->GetThresholdMax())
        {
            creationData.ReportError("Line " + Porting::FormatInvariant(entryNode.GetLineNumber()) + ", the " +
                                     entryNode.GetNameSpelling() + " element is out of order, it starts at " +
                                     Porting::FormatInvariant(thresholdMin) + " and the entry before it reaches " +
                                     Porting::FormatInvariant(_entries[_entries.size() - 1]->GetThresholdMax()));
            return false;
        }

        // Port only: the local the C# declares inside the call as out WeightValues weights.
        WeightValues weights;

        // In the C#, a Stryker directive stands here, turning off a mutant of an out variable's condition used
        // after the if, which does not compile. The C++ declares the local before the if, and Stryker does not run on
        // it.
        if (!WeightValues::TryRead(entryNode, weights))
        {
            return false;
        }

        bool rerollOnSelect = true;

        if (entryNode.HasAttribute(RerollOnSelectAttribute().GetName()))
        {
            if (thresholdMax <= thresholdMin)
            {
                creationData.ReportError("Line " + Porting::FormatInvariant(entryNode.GetLineNumber()) + ", the " +
                                         entryNode.GetNameSpelling() +
                                         " element sets RerollOnSelect on a fixed threshold");
                return false;
            }

            if (!entryNode.ReadBool(RerollOnSelectAttribute().GetName(), rerollOnSelect))
            {
                return false;
            }
        }

        // Port: the entry is a named local, so the setter the C# object initializer calls runs before AddEntry takes
        // it.
        auto entry = std::make_unique<FloatSequenceEntry>(thresholdMin, thresholdMax, weights);
        entry->SetRerollOnSelect(rerollOnSelect);

        AddEntry(std::move(entry));
        return true;
    }

    std::string_view FloatSequenceWeightFunction::GetTypeName() const
    {
        return "FloatSequenceWeightFunction";
    }
}

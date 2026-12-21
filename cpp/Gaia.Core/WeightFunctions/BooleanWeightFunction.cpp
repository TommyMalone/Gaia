#include "WeightFunctions/BooleanWeightFunction.h"

#include <memory>

#include "Factories/AiCreationData.h"
#include "Factories/ConceptualAbstraction.h"
#include "Specifications/SpecificationNode.h"

namespace Gaia::Core::WeightFunctions
{
    using Factories::AiCreationData;
    using Factories::ComponentDescription;
    using Factories::ConceptualAbstraction;
    using Factories::DescriptionBuilder;
    using Factories::SlotDescription;
    using Specifications::SpecificationNode;

    struct BooleanWeightFunction::StaticFields
    {
        DescriptionBuilder Builder = DescriptionBuilder(
            ConceptualAbstraction::WeightFunctions,
            "Reports one set of weight values when the input is true and another when it is false.");

        SlotDescription TrueSlot = Builder.Slot("True", WeightValues::Description(), 0, 1);
        SlotDescription FalseSlot = Builder.Slot("False", WeightValues::Description(), 0, 1);

        ComponentDescription Description = Builder.Build();
    };

    const BooleanWeightFunction::StaticFields& BooleanWeightFunction::GetStaticFields()
    {
        static const StaticFields staticFields;
        return staticFields;
    }

    const DescriptionBuilder& BooleanWeightFunction::Builder()
    {
        return GetStaticFields().Builder;
    }

    const SlotDescription& BooleanWeightFunction::TrueSlot()
    {
        return GetStaticFields().TrueSlot;
    }

    const SlotDescription& BooleanWeightFunction::FalseSlot()
    {
        return GetStaticFields().FalseSlot;
    }

    const ComponentDescription& BooleanWeightFunction::Description()
    {
        return GetStaticFields().Description;
    }

    BooleanWeightFunction::BooleanWeightFunction() : BooleanWeightFunction(WeightValues::Neutral, WeightValues::Neutral)
    {
    }

    BooleanWeightFunction::BooleanWeightFunction(WeightValues trueWeight, WeightValues falseWeight)
    {
        SetTrueWeights(trueWeight);
        SetFalseWeights(falseWeight);
    }

    WeightValues BooleanWeightFunction::GetTrueWeights() const
    {
        return _trueWeights;
    }

    void BooleanWeightFunction::SetTrueWeights(WeightValues value)
    {
        _trueWeights = value;
    }

    WeightValues BooleanWeightFunction::GetFalseWeights() const
    {
        return _falseWeights;
    }

    void BooleanWeightFunction::SetFalseWeights(WeightValues value)
    {
        _falseWeights = value;
    }

    bool BooleanWeightFunction::ConvertsBool() const
    {
        return true;
    }

    bool BooleanWeightFunction::OnInit(AiCreationData& creationData)
    {
        SpecificationNode& node = creationData.GetNode();

        // Every child is a True or a False, since the factory refused anything else against the description.
        for (const std::shared_ptr<SpecificationNode>& child : node.GetChildren())
        {
            if (child->GetName() == TrueSlot().GetName())
            {
                // Port only: the local the C# declares inside the call as out WeightValues trueWeights.
                WeightValues trueWeights;

                if (!WeightValues::TryRead(*child, trueWeights))
                {
                    return false;
                }

                SetTrueWeights(trueWeights);
            }
            else if (child->GetName() == FalseSlot().GetName())
            {
                // Port only: the local the C# declares inside the call as out WeightValues falseWeights.
                WeightValues falseWeights;

                if (!WeightValues::TryRead(*child, falseWeights))
                {
                    return false;
                }

                SetFalseWeights(falseWeights);
            }
        }

        return true;
    }

    WeightValues BooleanWeightFunction::CalculateBool(bool value)
    {
        return value ? GetTrueWeights() : GetFalseWeights();
    }

    std::string_view BooleanWeightFunction::GetTypeName() const
    {
        return "BooleanWeightFunction";
    }
}

#include "WeightFunctions/ConstantWeightFunction.h"

#include <vector>

#include "Factories/AiCreationData.h"
#include "Factories/ConceptualAbstraction.h"
#include "Factories/SlotDescription.h"
#include "Specifications/SpecificationNode.h"

namespace Gaia::Core::WeightFunctions
{
    using Factories::AiCreationData;
    using Factories::ComponentDescription;
    using Factories::ConceptualAbstraction;
    using Factories::SlotDescription;
    using Specifications::SpecificationNode;

    struct ConstantWeightFunction::StaticFields
    {
        ComponentDescription Description = ComponentDescription(
            ConceptualAbstraction::WeightFunctions, "Reports the same weight values whatever the input.",
            WeightValues::Attributes(), std::vector<SlotDescription>());
    };

    const ConstantWeightFunction::StaticFields& ConstantWeightFunction::GetStaticFields()
    {
        static const StaticFields staticFields;
        return staticFields;
    }

    const ComponentDescription& ConstantWeightFunction::Description()
    {
        return GetStaticFields().Description;
    }

    ConstantWeightFunction::ConstantWeightFunction() = default;

    WeightValues ConstantWeightFunction::GetWeights() const
    {
        return _weights;
    }

    void ConstantWeightFunction::SetWeights(WeightValues value)
    {
        _weights = value;
    }

    bool ConstantWeightFunction::ConvertsBool() const
    {
        return true;
    }

    bool ConstantWeightFunction::ConvertsFloat() const
    {
        return true;
    }

    bool ConstantWeightFunction::ConvertsString() const
    {
        return true;
    }

    bool ConstantWeightFunction::OnInit(AiCreationData& creationData)
    {
        SpecificationNode& node = creationData.GetNode();

        // Port only: the local the C# declares inside the call as out WeightValues weights.
        WeightValues weights;

        if (!WeightValues::TryRead(node, weights))
        {
            return false;
        }

        SetWeights(weights);
        return true;
    }

    WeightValues ConstantWeightFunction::CalculateBool([[maybe_unused]] bool value)
    {
        return GetWeights();
    }

    WeightValues ConstantWeightFunction::CalculateFloat([[maybe_unused]] float value)
    {
        return GetWeights();
    }

    WeightValues ConstantWeightFunction::CalculateString([[maybe_unused]] Strings::AiString value)
    {
        return GetWeights();
    }

    std::string_view ConstantWeightFunction::GetTypeName() const
    {
        return "ConstantWeightFunction";
    }
}

#include "Considerations/TuningConsideration.h"

#include <vector>

#include "Factories/AiCreationData.h"
#include "Factories/ConceptualAbstraction.h"
#include "Factories/SlotDescription.h"
#include "Specifications/SpecificationNode.h"

namespace Gaia::Core::Considerations
{
    using Factories::AiCreationData;
    using Factories::ComponentDescription;
    using Factories::ConceptualAbstraction;
    using Factories::SlotDescription;
    using Specifications::SpecificationNode;
    using WeightFunctions::WeightValues;

    struct TuningConsideration::StaticFields
    {
        ComponentDescription Description =
            ComponentDescription(ConceptualAbstraction::Considerations, "Fixed values that tune the option by hand.",
                                 WeightValues::DescribeAttributes(Default), std::vector<SlotDescription>());
    };

    const TuningConsideration::StaticFields& TuningConsideration::GetStaticFields()
    {
        static const StaticFields staticFields;
        return staticFields;
    }

    constinit const WeightValues TuningConsideration::Default(1.0f, 1.0f, WeightValues::NoRank);

    const ComponentDescription& TuningConsideration::Description()
    {
        return GetStaticFields().Description;
    }

    TuningConsideration::TuningConsideration() : TuningConsideration(Default)
    {
    }

    TuningConsideration::TuningConsideration(WeightValues weights)
    {
        SetWeights(weights);
    }

    bool TuningConsideration::OnInit(AiCreationData& creationData)
    {
        SpecificationNode& node = creationData.GetNode();

        // Port only: the local the C# declares inside the call as out WeightValues weights.
        WeightValues weights;

        if (!WeightValues::TryRead(node, Default, weights))
        {
            return false;
        }

        SetWeights(weights);
        return true;
    }

    void TuningConsideration::Calculate()
    {
    }

    const TuningConsideration* TuningConsideration::AsTuningConsideration() const
    {
        return this;
    }

    std::string_view TuningConsideration::GetTypeName() const
    {
        return "TuningConsideration";
    }
}

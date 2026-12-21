#include "Considerations/WeightedConsiderationBase.h"

#include "Factories/AiCreationData.h"
#include "Factories/ConceptualAbstraction.h"
#include "Factories/FactorySet.h"
#include "Porting/Invariant.h"
#include "Specifications/SpecificationNode.h"

namespace Gaia::Core::Considerations
{
    using Factories::AiCreationData;
    using Factories::ConceptualAbstraction;
    using Factories::SlotDescription;
    using Specifications::SpecificationNode;
    using WeightFunctions::WeightFunctionBase;
    using WeightFunctions::WeightValues;

    struct WeightedConsiderationBase::StaticFields
    {
        SlotDescription WeightFunctionSlot = SlotDescription("WeightFunction", "WeightFunction",
                                                             ConceptualAbstraction::WeightFunctions, 1, 1);
    };

    const WeightedConsiderationBase::StaticFields& WeightedConsiderationBase::GetStaticFields()
    {
        static const StaticFields staticFields;
        return staticFields;
    }

    const SlotDescription& WeightedConsiderationBase::WeightFunctionSlot()
    {
        return GetStaticFields().WeightFunctionSlot;
    }

    WeightFunctionBase* WeightedConsiderationBase::GetWeightFunction() const
    {
        return _weightFunction.get();
    }

    void WeightedConsiderationBase::SetWeightFunction(std::unique_ptr<WeightFunctionBase> value)
    {
        _weightFunction = std::move(value);
    }

    bool WeightedConsiderationBase::TryLoadWeightFunction(SpecificationNode& child, AiCreationData& creationData)
    {
        // Port: the child's creation data is a named local, since TryCreate takes it by reference, and so is the
        // function the C# declares inside the call as out WeightFunctionBase? weightFunction.
        AiCreationData childData = creationData.ForChild(child);
        std::unique_ptr<WeightFunctionBase> weightFunction;

        if (!creationData.GetFactories().GetWeightFunctions().TryCreate(childData, weightFunction))
        {
            return false;
        }

        if (!CanConvert(*weightFunction))
        {
            creationData.ReportError("Line " + Porting::FormatInvariant(child.GetLineNumber()) + ", the " +
                                     child.GetNameSpelling() + " element's type " + child.GetTypeSpelling() +
                                     " does not convert " + std::string(GetQueryPhrase()));
            return false;
        }

        SetWeightFunction(std::move(weightFunction));
        return true;
    }

    void WeightedConsiderationBase::Calculate()
    {
        SetWeights(GetWeightFunction() == nullptr ? WeightValues::Neutral : CalculateWeights(*GetWeightFunction()));
    }

    void WeightedConsiderationBase::OnSelect()
    {
        if (GetWeightFunction() != nullptr)
        {
            GetWeightFunction()->Select();
        }
    }

    void WeightedConsiderationBase::OnDeselect()
    {
        if (GetWeightFunction() != nullptr)
        {
            GetWeightFunction()->Deselect();
        }
    }
}

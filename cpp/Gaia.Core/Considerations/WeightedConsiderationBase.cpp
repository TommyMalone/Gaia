#include "Considerations/WeightedConsiderationBase.h"

namespace Gaia::Core::Considerations
{
    using WeightFunctions::WeightFunctionBase;
    using WeightFunctions::WeightValues;

    WeightFunctionBase* WeightedConsiderationBase::GetWeightFunction() const
    {
        return _weightFunction.get();
    }

    void WeightedConsiderationBase::SetWeightFunction(std::unique_ptr<WeightFunctionBase> value)
    {
        _weightFunction = std::move(value);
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

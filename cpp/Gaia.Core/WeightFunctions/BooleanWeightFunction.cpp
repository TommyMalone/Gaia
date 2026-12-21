#include "WeightFunctions/BooleanWeightFunction.h"

namespace Gaia::Core::WeightFunctions
{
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

    WeightValues BooleanWeightFunction::CalculateBool(bool value)
    {
        return value ? GetTrueWeights() : GetFalseWeights();
    }

    std::string_view BooleanWeightFunction::GetTypeName() const
    {
        return "BooleanWeightFunction";
    }
}

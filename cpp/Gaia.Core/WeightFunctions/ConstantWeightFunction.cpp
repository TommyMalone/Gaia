#include "WeightFunctions/ConstantWeightFunction.h"

namespace Gaia::Core::WeightFunctions
{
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

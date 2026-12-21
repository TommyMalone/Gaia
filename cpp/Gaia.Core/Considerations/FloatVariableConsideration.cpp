#include "Considerations/FloatVariableConsideration.h"

namespace Gaia::Core::Considerations
{
    using DataStores::DataStoreBase;
    using WeightFunctions::WeightFunctionBase;
    using WeightFunctions::WeightValues;

    FloatVariableConsideration::FloatVariableConsideration() = default;

    std::string_view FloatVariableConsideration::GetQueryPhrase() const
    {
        return "a float";
    }

    bool FloatVariableConsideration::CanConvert(WeightFunctionBase& weightFunction)
    {
        return weightFunction.ConvertsFloat();
    }

    WeightValues FloatVariableConsideration::CalculateWeights(WeightFunctionBase& weightFunction, DataStoreBase& dataStore)
    {
        // Port only: the local the C# declares inside the call as out float value.
        float value;

        return dataStore.TryGetFloat(GetVariableName(), value)
                   ? weightFunction.CalculateFloat(value)
                   : GetMissingVariableWeightsOrWarn();
    }

    std::string_view FloatVariableConsideration::GetTypeName() const
    {
        return "FloatVariableConsideration";
    }
}

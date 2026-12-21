#include "Considerations/IntVariableConsideration.h"

namespace Gaia::Core::Considerations
{
    using DataStores::DataStoreBase;
    using WeightFunctions::WeightFunctionBase;
    using WeightFunctions::WeightValues;

    IntVariableConsideration::IntVariableConsideration() = default;

    std::string_view IntVariableConsideration::GetQueryPhrase() const
    {
        return "an int";
    }

    bool IntVariableConsideration::CanConvert(WeightFunctionBase& weightFunction)
    {
        return weightFunction.ConvertsInt();
    }

    WeightValues IntVariableConsideration::CalculateWeights(WeightFunctionBase& weightFunction, DataStoreBase& dataStore)
    {
        // Port only: the local the C# declares inside the call as out int value.
        int value;

        return dataStore.TryGetInt(GetVariableName(), value)
                   ? weightFunction.CalculateInt(value)
                   : GetMissingVariableWeightsOrWarn();
    }

    std::string_view IntVariableConsideration::GetTypeName() const
    {
        return "IntVariableConsideration";
    }
}

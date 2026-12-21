#include "Considerations/BooleanVariableConsideration.h"

namespace Gaia::Core::Considerations
{
    using DataStores::DataStoreBase;
    using WeightFunctions::WeightFunctionBase;
    using WeightFunctions::WeightValues;

    BooleanVariableConsideration::BooleanVariableConsideration() = default;

    std::string_view BooleanVariableConsideration::GetQueryPhrase() const
    {
        return "a bool";
    }

    bool BooleanVariableConsideration::CanConvert(WeightFunctionBase& weightFunction)
    {
        return weightFunction.ConvertsBool();
    }

    WeightValues BooleanVariableConsideration::CalculateWeights(WeightFunctionBase& weightFunction, DataStoreBase& dataStore)
    {
        // Port only: the local the C# declares inside the call as out bool value.
        bool value;

        return dataStore.TryGetBool(GetVariableName(), value)
                   ? weightFunction.CalculateBool(value)
                   : GetMissingVariableWeightsOrWarn();
    }

    std::string_view BooleanVariableConsideration::GetTypeName() const
    {
        return "BooleanVariableConsideration";
    }
}

#include "Considerations/StringVariableConsideration.h"

namespace Gaia::Core::Considerations
{
    using DataStores::DataStoreBase;
    using Strings::AiString;
    using WeightFunctions::WeightFunctionBase;
    using WeightFunctions::WeightValues;

    StringVariableConsideration::StringVariableConsideration() = default;

    std::string_view StringVariableConsideration::GetQueryPhrase() const
    {
        return "a string";
    }

    bool StringVariableConsideration::CanConvert(WeightFunctionBase& weightFunction)
    {
        return weightFunction.ConvertsString();
    }

    WeightValues StringVariableConsideration::CalculateWeights(WeightFunctionBase& weightFunction, DataStoreBase& dataStore)
    {
        // Port only: the local the C# declares inside the call as out AiString value.
        AiString value;

        return dataStore.TryGetString(GetVariableName(), value)
                   ? weightFunction.CalculateString(value)
                   : GetMissingVariableWeightsOrWarn();
    }

    std::string_view StringVariableConsideration::GetTypeName() const
    {
        return "StringVariableConsideration";
    }
}

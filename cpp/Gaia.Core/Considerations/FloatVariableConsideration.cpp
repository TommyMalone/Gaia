#include "Considerations/FloatVariableConsideration.h"

#include "DataStores/DataStoreValueType.h"

namespace Gaia::Core::Considerations
{
    using DataStores::DataStoreBase;
    using DataStores::DataStoreValueType;
    using Factories::ComponentDescription;
    using WeightFunctions::WeightFunctionBase;
    using WeightFunctions::WeightValues;

    struct FloatVariableConsideration::StaticFields
    {
        ComponentDescription Description = Describe("Reads a number from a blackboard.", DataStoreValueType::Float);
    };

    const FloatVariableConsideration::StaticFields& FloatVariableConsideration::GetStaticFields()
    {
        static const StaticFields staticFields;
        return staticFields;
    }

    const ComponentDescription& FloatVariableConsideration::Description()
    {
        return GetStaticFields().Description;
    }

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

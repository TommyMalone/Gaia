#include "Considerations/IntVariableConsideration.h"

#include "DataStores/DataStoreValueType.h"

namespace Gaia::Core::Considerations
{
    using DataStores::DataStoreBase;
    using DataStores::DataStoreValueType;
    using Factories::ComponentDescription;
    using WeightFunctions::WeightFunctionBase;
    using WeightFunctions::WeightValues;

    struct IntVariableConsideration::StaticFields
    {
        ComponentDescription Description = Describe("Reads a whole number from a blackboard.", DataStoreValueType::Int);
    };

    const IntVariableConsideration::StaticFields& IntVariableConsideration::GetStaticFields()
    {
        static const StaticFields staticFields;
        return staticFields;
    }

    const ComponentDescription& IntVariableConsideration::Description()
    {
        return GetStaticFields().Description;
    }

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

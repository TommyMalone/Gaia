#include "Considerations/BooleanVariableConsideration.h"

#include "DataStores/DataStoreValueType.h"

namespace Gaia::Core::Considerations
{
    using DataStores::DataStoreBase;
    using DataStores::DataStoreValueType;
    using Factories::ComponentDescription;
    using WeightFunctions::WeightFunctionBase;
    using WeightFunctions::WeightValues;

    struct BooleanVariableConsideration::StaticFields
    {
        ComponentDescription Description = Describe("Reads a true or false value from a blackboard.", DataStoreValueType::Bool);
    };

    const BooleanVariableConsideration::StaticFields& BooleanVariableConsideration::GetStaticFields()
    {
        static const StaticFields staticFields;
        return staticFields;
    }

    const ComponentDescription& BooleanVariableConsideration::Description()
    {
        return GetStaticFields().Description;
    }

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

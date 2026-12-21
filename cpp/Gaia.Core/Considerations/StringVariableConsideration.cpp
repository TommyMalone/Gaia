#include "Considerations/StringVariableConsideration.h"

#include "DataStores/DataStoreValueType.h"

namespace Gaia::Core::Considerations
{
    using DataStores::DataStoreBase;
    using DataStores::DataStoreValueType;
    using Factories::ComponentDescription;
    using Strings::AiString;
    using WeightFunctions::WeightFunctionBase;
    using WeightFunctions::WeightValues;

    struct StringVariableConsideration::StaticFields
    {
        ComponentDescription Description = Describe("Reads a piece of text from a blackboard.", DataStoreValueType::String);
    };

    const StringVariableConsideration::StaticFields& StringVariableConsideration::GetStaticFields()
    {
        static const StaticFields staticFields;
        return staticFields;
    }

    const ComponentDescription& StringVariableConsideration::Description()
    {
        return GetStaticFields().Description;
    }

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

#include "Considerations/EntityExistsConsideration.h"

namespace Gaia::Core::Considerations
{
    using DataStores::DataStoreBase;
    using Entities::EntityBase;
    using WeightFunctions::WeightFunctionBase;
    using WeightFunctions::WeightValues;

    EntityExistsConsideration::EntityExistsConsideration() = default;

    std::string_view EntityExistsConsideration::GetQueryPhrase() const
    {
        return "a bool";
    }

    bool EntityExistsConsideration::CanConvert(WeightFunctionBase& weightFunction)
    {
        return weightFunction.ConvertsBool();
    }

    WeightValues EntityExistsConsideration::CalculateWeights(WeightFunctionBase& weightFunction, DataStoreBase& dataStore)
    {
        // Port only: the local the C# declares inside the call as out List<EntityBase>? entities.
        std::vector<EntityBase*>* entities = nullptr;

        if (!dataStore.TryGetEntityList(GetVariableName(), entities))
        {
            return GetMissingVariableWeightsOrWarn("an entity list");
        }

        return weightFunction.CalculateBool(AnyValid(*entities));
    }

    bool EntityExistsConsideration::AnyValid(const std::vector<EntityBase*>& entities)
    {
        for (EntityBase* entity : entities)
        {
            if (entity->IsValid())
            {
                return true;
            }
        }

        return false;
    }

    std::string_view EntityExistsConsideration::GetTypeName() const
    {
        return "EntityExistsConsideration";
    }
}

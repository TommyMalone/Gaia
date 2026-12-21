#pragma once

#include <string_view>

#include "Considerations/VariableConsiderationBase.h"
#include "DataStores/DataStoreBase.h"
#include "WeightFunctions/WeightFunctionBase.h"
#include "WeightFunctions/WeightValues.h"

namespace Gaia::Core::Considerations
{
    /// <summary>Reads an int out of a data store.</summary>
    class IntVariableConsideration final : public VariableConsiderationBase
    {
    public:
        // Pending loading: Description.

        // Internal to the library.
        /// <summary>Creates a consideration that a configuration fills.</summary>
        IntVariableConsideration();

    protected:
        /// <inheritdoc />
        std::string_view GetQueryPhrase() const override;

        /// <inheritdoc />
        bool CanConvert(WeightFunctions::WeightFunctionBase& weightFunction) override;

        // Port only: brings the base's one-argument CalculateWeights into scope beside the override below, which would
        // otherwise hide it.
        using VariableConsiderationBase::CalculateWeights;

        /// <inheritdoc />
        WeightFunctions::WeightValues CalculateWeights(WeightFunctions::WeightFunctionBase& weightFunction,
                                                       DataStores::DataStoreBase& dataStore) override;

    public:
        // Port only: GetTypeName, the C# type name, which a message that prints GetType().Name prints.
        std::string_view GetTypeName() const override;
    };
}

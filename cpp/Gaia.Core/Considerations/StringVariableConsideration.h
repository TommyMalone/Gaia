#pragma once

#include <string_view>

#include "Considerations/VariableConsiderationBase.h"
#include "DataStores/DataStoreBase.h"
#include "Factories/ComponentDescription.h"
#include "Strings/AiString.h"
#include "WeightFunctions/WeightFunctionBase.h"
#include "WeightFunctions/WeightValues.h"

namespace Gaia::Core::Considerations
{
    /// <summary>Reads a string out of a data store.</summary>
    class StringVariableConsideration final : public VariableConsiderationBase
    {
    private:
        // Port only: StaticFields, the static readonly fields of the C# class, made once in the C# order the first time
        // one is read.
        struct StaticFields;

        // Port only: the shared StaticFields.
        static const StaticFields& GetStaticFields();

    public:
        // Internal to the library.
        static const Factories::ComponentDescription& Description();

        // Internal to the library.
        /// <summary>Creates a consideration that a configuration fills.</summary>
        StringVariableConsideration();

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

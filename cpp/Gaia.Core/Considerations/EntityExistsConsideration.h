#pragma once

#include <string_view>
#include <vector>

#include "Considerations/VariableConsiderationBase.h"
#include "DataStores/DataStoreBase.h"
#include "Entities/EntityBase.h"
#include "Factories/ComponentDescription.h"
#include "WeightFunctions/WeightFunctionBase.h"
#include "WeightFunctions/WeightValues.h"

namespace Gaia::Core::Considerations
{
    /// <summary>Reads a named entity list out of a data store and reports whether anything in it still exists.</summary>
    /// <remarks>
    ///     Each entity's <see cref="EntityBase.IsValid" /> is checked rather than the list's Count, so a list that was
    ///     never cleaned up cannot keep an option alive after everything in it has gone.
    /// </remarks>
    /// <seealso>"Modular AI", Section 8.5.1</seealso>
    class EntityExistsConsideration final : public VariableConsiderationBase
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
        EntityExistsConsideration();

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

    private:
        /// <summary>True if at least one entity in the list is still valid.</summary>
        static bool AnyValid(const std::vector<Entities::EntityBase*>& entities);

    public:
        // Port only: GetTypeName, the C# type name, which a message that prints GetType().Name prints.
        std::string_view GetTypeName() const override;
    };
}

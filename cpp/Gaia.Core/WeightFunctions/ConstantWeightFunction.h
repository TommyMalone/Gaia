#pragma once

#include <string_view>

#include "Factories/ComponentDescription.h"
#include "Strings/AiString.h"
#include "WeightFunctions/WeightFunctionBase.h"
#include "WeightFunctions/WeightValues.h"

namespace Gaia::Core::WeightFunctions
{
    /// <summary>Reports the same weight values whatever the input.</summary>
    /// <seealso>"Modular AI", Section 8.5.2</seealso>
    class ConstantWeightFunction final : public WeightFunctionBase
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
        /// <summary>Creates a function that a configuration fills.</summary>
        ConstantWeightFunction();

        /// <summary>The weight values to report for every input.</summary>
        /// <remarks>
        ///     Neutral until OnInit reads the element. An element saying nothing also reads as Neutral, so the default
        ///     contributes nothing to the option's weight, as such an element does.
        /// </remarks>
        WeightValues GetWeights() const;

        // Internal to the library.
        void SetWeights(WeightValues value);

        /// <inheritdoc />
        bool ConvertsBool() const override;

        /// <inheritdoc />
        bool ConvertsFloat() const override;

        /// <inheritdoc />
        bool ConvertsString() const override;

    protected:
        /// <inheritdoc />
        bool OnInit(Factories::AiCreationData& creationData) override;

    public:
        /// <inheritdoc />
        WeightValues CalculateBool(bool value) override;

        /// <inheritdoc />
        WeightValues CalculateFloat(float value) override;

        /// <inheritdoc />
        WeightValues CalculateString(Strings::AiString value) override;

    private:
        // Backing field of the auto-property above.
        WeightValues _weights = WeightValues::Neutral;

    public:
        // Port only: GetTypeName, the C# type name, which a message that prints GetType().Name prints.
        std::string_view GetTypeName() const override;
    };
}

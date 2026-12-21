#pragma once

#include <string_view>

#include "WeightFunctions/WeightFunctionBase.h"
#include "WeightFunctions/WeightValues.h"

namespace Gaia::Core::WeightFunctions
{
    /// <summary>Reports one set of weight values for a true input and another for a false one.</summary>
    /// <seealso>"Modular AI", Section 8.5.2</seealso>
    class BooleanWeightFunction final : public WeightFunctionBase
    {
    public:
        // Not in the pilot: Builder, a description for loading from a file.

        // Not in the pilot: TrueSlot, a description for loading from a file.

        // Not in the pilot: FalseSlot, a description for loading from a file.

        // Not in the pilot: Description, a description for loading from a file.

        // Internal to the library.
        /// <summary>Creates a function that reports Neutral for either answer until a configuration loads.</summary>
        BooleanWeightFunction();

        // Internal to the library.
        /// <summary>Creates a function that reports the given values for true and for false.</summary>
        BooleanWeightFunction(WeightValues trueWeight, WeightValues falseWeight);

        /// <summary>The weight values to report for a true input.</summary>
        WeightValues GetTrueWeights() const;

        // Internal to the library.
        void SetTrueWeights(WeightValues value);

        /// <summary>The weight values to report for a false input.</summary>
        WeightValues GetFalseWeights() const;

        // Internal to the library.
        void SetFalseWeights(WeightValues value);

        /// <inheritdoc />
        bool ConvertsBool() const override;

        // Not in the pilot: OnInit, which loads the function from a file.

        /// <inheritdoc />
        WeightValues CalculateBool(bool value) override;

    private:
        // Backing fields of the auto-properties above.
        WeightValues _trueWeights;
        WeightValues _falseWeights;

    public:
        // Port only: GetTypeName, the C# type name, which a message that prints GetType().Name prints.
        std::string_view GetTypeName() const override;
    };
}

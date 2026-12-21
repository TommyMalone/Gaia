#pragma once

#include <string_view>

#include "Factories/ComponentDescription.h"
#include "Factories/DescriptionBuilder.h"
#include "Factories/SlotDescription.h"
#include "WeightFunctions/WeightFunctionBase.h"
#include "WeightFunctions/WeightValues.h"

namespace Gaia::Core::WeightFunctions
{
    /// <summary>Reports one set of weight values for a true input and another for a false one.</summary>
    /// <seealso>"Modular AI", Section 8.5.2</seealso>
    class BooleanWeightFunction final : public WeightFunctionBase
    {
    private:
        // Port only: StaticFields, the static readonly fields of the C# class, made once in the C# order the first time
        // one is read.
        struct StaticFields;

        // Port only: the shared StaticFields.
        static const StaticFields& GetStaticFields();

        static const Factories::DescriptionBuilder& Builder();

        static const Factories::SlotDescription& TrueSlot();
        static const Factories::SlotDescription& FalseSlot();

    public:
        // Internal to the library.
        static const Factories::ComponentDescription& Description();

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

    protected:
        /// <inheritdoc />
        bool OnInit(Factories::AiCreationData& creationData) override;

    public:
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

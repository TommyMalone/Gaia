#pragma once

#include <string_view>

#include "Considerations/ConsiderationBase.h"
#include "Factories/ComponentDescription.h"
#include "WeightFunctions/WeightValues.h"

namespace Gaia::Core::Considerations
{
    /// <summary>A consideration that reports fixed values, so that an option can be tuned by hand.</summary>
    /// <seealso>"Modular AI", Section 8.6.2.3</seealso>
    class TuningConsideration final : public ConsiderationBase
    {
    private:
        // Port only: StaticFields, the static readonly fields of the C# class, made once in the C# order the first time
        // one is read.
        struct StaticFields;

        // Port only: the shared StaticFields.
        static const StaticFields& GetStaticFields();

    public:
        // Internal to the library.
        /// <summary>What a Tuning element reads as before its own attributes are applied.</summary>
        /// <remarks>
        ///     The general rule is that an unspecified weight value has no effect, and the exception is this consideration,
        ///     whose addend is 1, so that an element writing only a multiplier scales something rather than scaling nothing.
        /// </remarks>
        static const WeightFunctions::WeightValues Default;

        // Internal to the library.
        static const Factories::ComponentDescription& Description();

        // Internal to the library.
        /// <summary>Creates a consideration that reports the chapter's Tuning defaults until a configuration loads.</summary>
        TuningConsideration();

        // Internal to the library.
        /// <summary>Creates a consideration that reports the given values.</summary>
        explicit TuningConsideration(WeightFunctions::WeightValues weights);

    protected:
        /// <inheritdoc />
        bool OnInit(Factories::AiCreationData& creationData) override;

    public:
        /// <inheritdoc />
        void Calculate() override;

        // Internal to the library.
        // Port only: answers this consideration, standing in for the type test consideration is TuningConsideration.
        const TuningConsideration* AsTuningConsideration() const override;

    public:
        // Port only: GetTypeName, the C# type name, which a message that prints GetType().Name prints.
        std::string_view GetTypeName() const override;
    };
}

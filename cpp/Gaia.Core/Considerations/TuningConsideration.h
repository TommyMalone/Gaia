#pragma once

#include <string_view>

#include "Considerations/ConsiderationBase.h"
#include "WeightFunctions/WeightValues.h"

namespace Gaia::Core::Considerations
{
    /// <summary>A consideration that reports fixed values, so that an option can be tuned by hand.</summary>
    /// <seealso>"Modular AI", Section 8.6.2.3</seealso>
    class TuningConsideration final : public ConsiderationBase
    {
    public:
        // Internal to the library.
        /// <summary>What a Tuning element reads as before its own attributes are applied.</summary>
        /// <remarks>
        ///     The general rule is that an unspecified weight value has no effect, and the exception is this consideration,
        ///     whose addend is 1, so that an element writing only a multiplier scales something rather than scaling nothing.
        /// </remarks>
        static const WeightFunctions::WeightValues Default;

        // Not in the pilot: Description, a description for loading from a file.

        // Internal to the library.
        /// <summary>Creates a consideration that reports the chapter's Tuning defaults until a configuration loads.</summary>
        TuningConsideration();

        // Internal to the library.
        /// <summary>Creates a consideration that reports the given values.</summary>
        explicit TuningConsideration(WeightFunctions::WeightValues weights);

    protected:
        // Not in the pilot: OnInit, which loads the values from a file.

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

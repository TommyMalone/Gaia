#pragma once

#include <Considerations/ConsiderationBase.h>
#include <WeightFunctions/WeightValues.h>
#include <string_view>

namespace Gaia::Core::Tests::Helpers
{
    /// <summary>A consideration whose result is set by hand rather than queried from a world.</summary>
    class StubConsideration final : public Considerations::ConsiderationBase
    {
    public:
        // Internal to the library.
        /// <summary>Creates a consideration that reports the given weights until Set changes them.</summary>
        explicit StubConsideration(WeightFunctions::WeightValues weights);

        // Internal to the library.
        /// <summary>Reports the given Weights from here on.</summary>
        void Set(WeightFunctions::WeightValues weights);

        // Internal to the library.
        /// <summary>Contributes nothing and vetoes nothing, leaving the option's other considerations to decide.</summary>
        void Pass();

        // Internal to the library.
        /// <summary>Vetoes the option outright with a multiplier of 0.</summary>
        void Veto();

    protected:
        /// <inheritdoc />
        bool OnInit(Factories::AiCreationData& creationData) override;

    public:
        /// <summary>Does nothing, since Weights is set by hand rather than calculated.</summary>
        void Calculate() override;

    public:
        // Port only: GetTypeName, the C# type name, which a message that prints GetType().Name prints.
        std::string_view GetTypeName() const override;
    };
}

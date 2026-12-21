#pragma once

#include <string_view>

#include "Reasoners/ReasonerBase.h"

namespace Gaia::Core::Reasoners
{
    /// <summary>A reasoner that selects the first valid option in the order the options were added.</summary>
    /// <seealso>"Modular AI", Section 8.5.3</seealso>
    class RuleBasedReasoner : public ReasonerBase
    {
    public:
        // Pending loading: Description.

        // Port only: the public constructor, which C# gives the class without declaring one.
        RuleBasedReasoner();

    protected:
        /// <inheritdoc />
        void Think() override;

    public:
        // Port only: GetTypeName, the C# type name, which a message that prints GetType().Name prints.
        std::string_view GetTypeName() const override;
    };
}

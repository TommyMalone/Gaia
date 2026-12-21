#pragma once

#include <string_view>

#include "Factories/ComponentDescription.h"
#include "Reasoners/ReasonerBase.h"

namespace Gaia::Core::Reasoners
{
    /// <summary>A reasoner that selects the first valid option in the order the options were added.</summary>
    /// <seealso>"Modular AI", Section 8.5.3</seealso>
    class RuleBasedReasoner : public ReasonerBase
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

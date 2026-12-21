#pragma once

#include <string_view>

#include "Factories/ComponentDescription.h"
#include "Factories/DescriptionBuilder.h"
#include "Factories/SlotDescription.h"
#include "Options/OptionBase.h"
#include "Strings/AiString.h"

namespace Gaia::Core::Options
{
    /// <summary>The standard option, loading the considerations that score it and the actions it runs from its children.</summary>
    /// <remarks>
    ///     Children load in document order, so the order the actions run in is the order they are written in. An option
    ///     with no Consideration children still scores, through the default <see cref="TuningConsideration" /> that
    ///     <see cref="OptionBase.Init" /> ensures.
    /// </remarks>
    /// <seealso>"Modular AI", Listing 8.11</seealso>
    class ConsiderationAndActionOption final : public OptionBase
    {
    private:
        // Port only: StaticFields, the static readonly fields of the C# class, made once in the C# order the first time
        // one is read.
        struct StaticFields;

        // Port only: the shared StaticFields.
        static const StaticFields& GetStaticFields();

        static const Factories::DescriptionBuilder& Builder();

        static const Factories::SlotDescription& ConsiderationSlot();

        static const Factories::SlotDescription& ActionSlot();

    public:
        // Internal to the library.
        static const Factories::ComponentDescription& Description();

        // Internal to the library.
        /// <summary>Creates an option for the factories to build. Init loads its name and children.</summary>
        ConsiderationAndActionOption();

        /// <summary>Creates a named option for a host to assemble in code through AddConsideration and AddAction.</summary>
        /// <remarks>
        ///     An assembled option never runs Init. The default tuning consideration Init supplies to a loaded option arrives
        ///     when the option's reasoner is enabled, so a host adds considerations and actions and nothing more.
        /// </remarks>
        explicit ConsiderationAndActionOption(Strings::AiString name);

    protected:
        /// <inheritdoc />
        bool OnInit(Factories::AiCreationData& creationData) override;

    public:
        // Port only: GetTypeName, the C# type name, which a message that prints GetType().Name prints.
        std::string_view GetTypeName() const override;
    };
}

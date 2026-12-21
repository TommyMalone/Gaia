#pragma once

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
        // Not in the pilot: Builder, a description for loading from a file.

        // Not in the pilot: ConsiderationSlot, a description for loading from a file.

        // Not in the pilot: ActionSlot, a description for loading from a file.

    public:
        // Not in the pilot: Description, a description for loading from a file.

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
        // Not in the pilot: OnInit, which loads the option's children from a file.
    };
}

#pragma once

#include <memory>
#include <string_view>
#include <vector>

#include <Actions/ActionBase.h>
#include <Considerations/ConsiderationBase.h>
#include <Options/OptionBase.h>

namespace Gaia::Core::Tests::Helpers
{
    /// <summary>
    ///     A concrete option for specs to build by hand, finished with the default <see cref="TuningConsideration" />
    ///     that <see cref="OptionBase.Init" /> would otherwise have supplied.
    /// </summary>
    class StubOption final : public Options::OptionBase
    {
    public:
        // Internal to the library.
        /// <summary>Creates an option holding the given considerations and actions, ready to be scored.</summary>
        /// <remarks>Port: the option owns what it is given. MakeOwnedList builds either list in one expression.</remarks>
        StubOption(std::vector<std::unique_ptr<Considerations::ConsiderationBase>> considerations,
                   std::vector<std::unique_ptr<Actions::ActionBase>> actions);

    protected:
        /// <inheritdoc />
        bool OnInit(Factories::AiCreationData& creationData) override;

    public:
        // Port only: GetTypeName, the C# type name, which a message that prints GetType().Name prints.
        std::string_view GetTypeName() const override;
    };
}

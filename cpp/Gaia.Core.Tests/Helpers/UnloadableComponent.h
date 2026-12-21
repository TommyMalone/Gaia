#pragma once

#include <string_view>

#include <Factories/AiCreationData.h>
#include <Factories/IAiComponent.h>

namespace Gaia::Core::Tests::Helpers
{
    /// <summary>A component whose Init always fails, for specs that cover a factory's failure path.</summary>
    class UnloadableComponent final : public Factories::IAiComponent
    {
    public:
        /// <summary>Reports failure without loading anything.</summary>
        bool Init(Factories::AiCreationData& creationData) override;

    public:
        // Port only: GetTypeName, the C# type name, which a message that prints GetType().Name prints.
        std::string_view GetTypeName() const override;
    };
}

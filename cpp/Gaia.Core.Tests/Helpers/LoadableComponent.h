#pragma once

#include <string_view>

#include <Factories/AiCreationData.h>
#include <Factories/IAiComponent.h>

namespace Gaia::Core::Tests::Helpers
{
    /// <summary>A component whose Init succeeds, keeping the creation data it was given so a spec can assert on it.</summary>
    class LoadableComponent final : public Factories::IAiComponent
    {
    private:
        // Backing fields of the auto-properties below.
        const Factories::AiCreationData* _receivedCreationData = nullptr;
        int _initCount = 0;

    public:
        /// <summary>The creation data the last Init received, or null while none has run.</summary>
        /// <remarks>Port: the address of the data Init was handed, which the caller keeps.</remarks>
        const Factories::AiCreationData* GetReceivedCreationData() const;

        /// <summary>How many times Init has run, so a spec can tell a refusal made before Init from one made after it.</summary>
        int GetInitCount() const;

        /// <summary>Keeps the creation data, counts the call and reports success.</summary>
        bool Init(Factories::AiCreationData& creationData) override;

    public:
        // Port only: GetTypeName, the C# type name, which a message that prints GetType().Name prints.
        std::string_view GetTypeName() const override;
    };
}

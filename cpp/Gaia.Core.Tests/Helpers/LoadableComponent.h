#pragma once

#include <string_view>

#include <Factories/AiCreationData.h>
#include <Factories/IAiComponent.h>

namespace Gaia::Core::Tests::Helpers
{
    /// <summary>A component whose Init succeeds, keeping the creation data it was given so a spec can assert on it.</summary>
    class LoadableComponent final : public Factories::IAiComponent
    {
    public:
        /// <summary>The creation data the last Init received, or null while none has run.</summary>
        /// <remarks>Port: the address of the data Init was handed, which the caller keeps.</remarks>
        const Factories::AiCreationData* GetReceivedCreationData() const;

    private:
        /// <summary>The creation data the last Init received, or null while none has run.</summary>
        void SetReceivedCreationData(const Factories::AiCreationData* value);

    public:
        /// <summary>How many times Init has run, so a spec can tell a refusal made before Init from one made after it.</summary>
        int GetInitCount() const;

    private:
        /// <summary>How many times Init has run, so a spec can tell a refusal made before Init from one made after it.</summary>
        void SetInitCount(int value);

    public:
        /// <summary>Keeps the creation data, counts the call and reports success.</summary>
        bool Init(Factories::AiCreationData& creationData) override;

    public:
        // Port only: GetTypeName, the C# type name, which a message that prints GetType().Name prints.
        std::string_view GetTypeName() const override;

    private:
        // Backing fields of the auto-properties above.
        const Factories::AiCreationData* _receivedCreationData = nullptr;
        int _initCount = 0;
    };
}

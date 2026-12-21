#include "Helpers/LoadableComponent.h"

namespace Gaia::Core::Tests::Helpers
{
    const Factories::AiCreationData* LoadableComponent::GetReceivedCreationData() const
    {
        return _receivedCreationData;
    }

    void LoadableComponent::SetReceivedCreationData(const Factories::AiCreationData* value)
    {
        _receivedCreationData = value;
    }

    int LoadableComponent::GetInitCount() const
    {
        return _initCount;
    }

    void LoadableComponent::SetInitCount(int value)
    {
        _initCount = value;
    }

    bool LoadableComponent::Init(Factories::AiCreationData& creationData)
    {
        SetReceivedCreationData(&creationData);
        SetInitCount(GetInitCount() + 1);
        return true;
    }

    std::string_view LoadableComponent::GetTypeName() const
    {
        return "LoadableComponent";
    }
}

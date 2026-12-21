#include "Helpers/LoadableComponent.h"

namespace Gaia::Core::Tests::Helpers
{
    const Factories::AiCreationData* LoadableComponent::GetReceivedCreationData() const
    {
        return _receivedCreationData;
    }

    int LoadableComponent::GetInitCount() const
    {
        return _initCount;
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

namespace Gaia::Core::Tests::Helpers
{
    void LoadableComponent::SetReceivedCreationData(const Factories::AiCreationData* value)
    {
        _receivedCreationData = value;
    }

    void LoadableComponent::SetInitCount(int value)
    {
        _initCount = value;
    }
}

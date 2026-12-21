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
        _receivedCreationData = &creationData;
        _initCount++;
        return true;
    }

    std::string_view LoadableComponent::GetTypeName() const
    {
        return "LoadableComponent";
    }
}

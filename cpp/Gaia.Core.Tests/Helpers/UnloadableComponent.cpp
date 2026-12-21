#include "Helpers/UnloadableComponent.h"

namespace Gaia::Core::Tests::Helpers
{
    bool UnloadableComponent::Init([[maybe_unused]] Factories::AiCreationData& creationData)
    {
        return false;
    }

    std::string_view UnloadableComponent::GetTypeName() const
    {
        return "UnloadableComponent";
    }
}

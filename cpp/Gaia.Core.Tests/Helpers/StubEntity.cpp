#include "Helpers/StubEntity.h"

namespace Gaia::Core::Tests::Helpers
{
    StubEntity::StubEntity(std::string_view name)
    {
        SetName(name);
    }
}

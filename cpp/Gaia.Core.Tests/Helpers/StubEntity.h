#pragma once

#include <string_view>

#include <Entities/EntityBase.h>

namespace Gaia::Core::Tests::Helpers
{
    /// <summary>A concrete entity for specs that need something to point at.</summary>
    class StubEntity final : public Entities::EntityBase
    {
    public:
        // Internal to the library.
        /// <summary>Creates an entity with the given name.</summary>
        explicit StubEntity(std::string_view name);
    };
}

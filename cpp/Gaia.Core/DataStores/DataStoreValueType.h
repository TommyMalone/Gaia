#pragma once

#include <string_view>

namespace Gaia::Core::DataStores
{
    /// <summary>The kinds of value a data store can hold.</summary>
    /// <seealso>"Modular AI", Section 8.4.3</seealso>
    enum class DataStoreValueType
    {
        Bool,
        Int,
        Float,
        String,
        Vector3,
        Rotation,
        Entity,
        EntityList,
    };

    // Port only: ToString(DataStoreValueType), the name C# prints for an enum value.
    std::string_view ToString(DataStoreValueType value);
}

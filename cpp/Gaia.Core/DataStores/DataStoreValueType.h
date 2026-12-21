#pragma once

#include <array>
#include <string_view>

#include "Porting/EnumerationEntry.h"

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

    // Port only: DataStoreValueTypeNames, every value of DataStoreValueType with the name C# gives it, in declaration
    // order. The one place a new value is added, read by ToString and by EnumerationTable.
    inline constexpr std::array<Porting::EnumerationEntry<DataStoreValueType>, 8> DataStoreValueTypeNames{{
        {DataStoreValueType::Bool, "Bool"},
        {DataStoreValueType::Int, "Int"},
        {DataStoreValueType::Float, "Float"},
        {DataStoreValueType::String, "String"},
        {DataStoreValueType::Vector3, "Vector3"},
        {DataStoreValueType::Rotation, "Rotation"},
        {DataStoreValueType::Entity, "Entity"},
        {DataStoreValueType::EntityList, "EntityList"},
    }};

    // Port only: DescribeEnumeration(DataStoreValueType), what C# reflection tells about the enum, found by
    // argument-dependent lookup where EnumerationTable reads it.
    constexpr Porting::EnumerationDefinition<DataStoreValueType, 8> DescribeEnumeration(DataStoreValueType)
    {
        return {"DataStoreValueType", false, DataStoreValueTypeNames};
    }

    // Port only: ToString(DataStoreValueType), the name C# prints for an enum value.
    std::string_view ToString(DataStoreValueType value);
}

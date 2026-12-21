#pragma once

#include <array>
#include <string_view>

#include "Porting/EnumerationEntry.h"

namespace Gaia::Core::Factories
{
    // Internal to the library.
    /// <summary>The kind of store a Store attribute names, one of the blackboards.</summary>
    enum class StoreKind
    {
        /// <summary>The blackboard of the brain being built.</summary>
        Brain,

        /// <summary>The blackboard every character shares.</summary>
        World,
    };

    // Port only: StoreKindNames, every value of StoreKind with the name C# gives it, in declaration order. The one place
    // a new value is added, read by ToString and by EnumerationTable.
    inline constexpr std::array<Porting::EnumerationEntry<StoreKind>, 2> StoreKindNames{{
        {StoreKind::Brain, "Brain"},
        {StoreKind::World, "World"},
    }};

    // Port only: DescribeEnumeration(StoreKind), what C# reflection tells about the enum, found by argument-dependent
    // lookup where EnumerationTable reads it.
    constexpr Porting::EnumerationDefinition<StoreKind, 2> DescribeEnumeration(StoreKind)
    {
        return {"StoreKind", false, StoreKindNames};
    }

    // Port only: ToString(StoreKind), the name C# prints for an enum value.
    std::string_view ToString(StoreKind value);
}

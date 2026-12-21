#pragma once

// Port only: this file has no C# twin. C++ cannot list an enum's names, so each enum declares them once, beside its
// ToString, in a table of these entries that ToString and Specifications/EnumerationTable both read.

#include <array>
#include <cstddef>
#include <string_view>

namespace Gaia::Core::Porting
{
    /// <summary>One value of an enum and the name C# gives it, an entry in the enum's table of names.</summary>
    template <typename TEnum>
    struct EnumerationEntry
    {
        TEnum Value;
        std::string_view Name;
    };

    /// <summary>
    ///     What C# reflection tells about an enum: its name, whether it carries the Flags attribute, and its members in
    ///     declaration order. Each enum answers it from a function DescribeEnumeration(TEnum) beside its table of names,
    ///     which EnumerationTable finds by argument-dependent lookup, as C# finds the type through typeof.
    /// </summary>
    template <typename TEnum, std::size_t Count>
    struct EnumerationDefinition
    {
        std::string_view TypeName;
        bool IsFlags;
        std::array<EnumerationEntry<TEnum>, Count> Entries;
    };
}

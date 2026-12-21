#pragma once

// Port only: this file has no C# twin. It stands in for Enum.GetNames and Enum.GetValues, which C# answers by
// reflection, over the table of names each enum declares beside its ToString, and for the Array.Sort they order the
// members with.

#include <cstddef>
#include <string>
#include <vector>

#include "Porting/EnumerationEntry.h"

namespace Gaia::Core::Porting
{
    /// <summary>
    ///     Array.Sort(keys, items) with the default comparer: sorts the keys ascending and moves each item with its key,
    ///     by .NET 10's introspective sort, step for step.
    /// </summary>
    /// <remarks>
    ///     The sort is not stable. Items whose keys are equal come out in the order .NET's sort leaves them in, which is
    ///     their order in the list for 16 keys or fewer, sorted by insertion, and can be another order beyond that.
    /// </remarks>
    template <typename TKey, typename TItem>
    void ArraySort(std::vector<TKey>& keys, std::vector<TItem>& items);

    /// <summary>
    ///     Enum.GetNames: the enum's member names, ordered as .NET orders them, by value read as unsigned, an alias
    ///     beside the member it shares a value with.
    /// </summary>
    /// <remarks>
    ///     .NET keeps the declared order when the values are already in order, and otherwise sorts them with Array.Sort,
    ///     so the members that share a value come out as ArraySort leaves them.
    /// </remarks>
    template <typename TEnum, std::size_t Count>
    std::vector<std::string> GetEnumNames(const EnumerationDefinition<TEnum, Count>& definition);

    /// <summary>Enum.GetValues: each member's value, at the index of its name in GetEnumNames.</summary>
    template <typename TEnum, std::size_t Count>
    std::vector<TEnum> GetEnumValues(const EnumerationDefinition<TEnum, Count>& definition);
}

#include "Porting/EnumerationNames.inl"

#pragma once

// Port only: this file has no C# twin. It gives a std::unordered_map the Dictionary call the C# makes most, so each
// such call stays one statement in the C++.

#include <concepts>

namespace Gaia::Core::Porting
{
    /// <summary>
    ///     Dictionary.TryGetValue: copies the value held under the key into value and returns true, or leaves value as
    ///     its type's default and returns false.
    /// </summary>
    template <typename TMap, typename TKey, typename TValue>
    bool TryGetValue(const TMap& map, const TKey& key, TValue& value);

    /// <summary>
    ///     Dictionary.TryGetValue for a value C# holds by reference, such as a string: points value at the value held
    ///     under the key and returns true, or sets value to null and returns false. Nothing is copied, so a lookup
    ///     allocates nothing, and the pointer stays valid while the map keeps the entry.
    /// </summary>
    template <typename TMap, typename TKey, typename TValue>
        requires std::same_as<typename TMap::mapped_type, TValue>
    bool TryGetValue(const TMap& map, const TKey& key, const TValue*& value);
}

#include "Porting/Dictionary.inl"

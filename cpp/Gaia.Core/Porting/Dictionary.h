#pragma once

// Port only: this file has no C# twin. It gives a std::unordered_map the Dictionary call the C# makes most, so each
// such call stays one statement in the C++.

namespace Gaia::Core::Porting
{
    /// <summary>
    ///     Dictionary.TryGetValue: copies the value held under the key into value and returns true, or leaves value as
    ///     its type's default and returns false.
    /// </summary>
    template <typename TMap, typename TKey, typename TValue>
    bool TryGetValue(const TMap& map, const TKey& key, TValue& value);
}

#include "Porting/Dictionary.inl"

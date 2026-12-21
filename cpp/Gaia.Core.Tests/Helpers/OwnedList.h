#pragma once

// Port only: this file has no C# twin. A C# spec writes a list of components inline, as [first, second], and C++
// cannot write a list of std::unique_ptr that way, since an initializer list copies its items. MakeOwnedList takes the
// items by move instead.

#include <memory>
#include <vector>

namespace Gaia::Core::Tests::Helpers
{
    /// <summary>Moves the given items into a new list, in the order given.</summary>
    template <typename TBase, typename... TItems>
    std::vector<std::unique_ptr<TBase>> MakeOwnedList(std::unique_ptr<TItems>... items);
}


namespace Gaia::Core::Tests::Helpers
{
    /// <summary>
    ///     The plain pointers of an owning list, in order, so a spec can compare what a component holds with the items
    ///     it handed over, as NUnit compares two lists of references.
    /// </summary>
    template <typename TBase>
    std::vector<TBase*> GetPointers(const std::vector<std::unique_ptr<TBase>>& list);
}

#include "Helpers/OwnedList.inl"

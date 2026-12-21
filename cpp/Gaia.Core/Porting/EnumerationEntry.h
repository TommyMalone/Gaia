#pragma once

// Port only: this file has no C# twin. C++ cannot list an enum's names, so each enum declares them once, beside its
// ToString, in a table of these entries that ToString and Specifications/EnumerationTable both read.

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
}

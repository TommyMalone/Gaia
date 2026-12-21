#pragma once

// Port only: this file has no C# twin. It gives doctest the printing and the comparisons NUnit has built in, so a
// failed check shows the values it compared.

#include <algorithm>
#include <cmath>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

#include <doctest.h>

#include <WeightFunctions/WeightValues.h>

namespace doctest
{
    template <>
    struct StringMaker<Gaia::Core::WeightFunctions::WeightValues>
    {
        static String convert(const Gaia::Core::WeightFunctions::WeightValues& value)
        {
            return String(value.ToString().c_str());
        }
    };

    template <>
    struct StringMaker<std::vector<std::string>>
    {
        static String convert(const std::vector<std::string>& values)
        {
            std::ostringstream text;
            text << "{ ";

            for (std::size_t index = 0; index < values.size(); index++)
            {
                text << (index == 0 ? "\"" : ", \"") << values[index] << "\"";
            }

            text << " }";
            return String(text.str().c_str());
        }
    };

    template <>
    struct StringMaker<std::optional<std::string>>
    {
        static String convert(const std::optional<std::string>& value)
        {
            return value.has_value() ? String(("\"" + *value + "\"").c_str()) : String("null");
        }
    };
}

namespace Gaia::Core::Tests::Helpers
{
    /// <summary>
    ///     NUnit's Is.EqualTo(expected).Within(tolerance), an absolute tolerance on either side. As in NUnit, two NaNs
    ///     match, and an infinity matches only itself.
    /// </summary>
    inline bool IsWithin(float actual, float expected, float tolerance)
    {
        if (std::isnan(actual) && std::isnan(expected))
        {
            return true;
        }

        if (std::isinf(actual) || std::isinf(expected))
        {
            return actual == expected;
        }

        return std::fabs(actual - expected) <= tolerance;
    }

    /// <summary>A list of texts as a C# array of strings is written, for comparing with a recorded list.</summary>
    using StringList = std::vector<std::string>;
}

namespace Gaia::Core::Tests::Helpers
{
    /// <summary>NUnit's Is.EquivalentTo, the same items in any order.</summary>
    inline bool IsEquivalentTo(std::vector<std::string> actual, std::vector<std::string> expected)
    {
        std::sort(actual.begin(), actual.end());
        std::sort(expected.begin(), expected.end());

        return actual == expected;
    }
}

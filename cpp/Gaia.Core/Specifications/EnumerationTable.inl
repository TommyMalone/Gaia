#include "Specifications/EnumerationTable.h"

#include <cstddef>
#include <utility>

#include "Porting/EnumerationNames.h"
#include "Porting/GaiaAssert.h"
#include "Porting/Utf16.h"

namespace Gaia::Core::Specifications
{
    template <typename TEnum>
    inline const EnumerationTable<TEnum>& EnumerationTable<TEnum>::Shared()
    {
        static const EnumerationTable<TEnum> shared = Build();
        return shared;
    }

    template <typename TEnum>
    inline EnumerationTable<TEnum>::EnumerationTable(std::vector<std::string> names, std::vector<TEnum> values,
                                                     std::string expected, std::optional<std::string> problem)
        : _names(std::move(names)), _values(std::move(values)), _expected(std::move(expected)),
          _problem(std::move(problem))
    {
    }

    template <typename TEnum>
    inline const std::vector<std::string>& EnumerationTable<TEnum>::GetNames() const
    {
        return _names;
    }

    template <typename TEnum>
    inline const std::vector<TEnum>& EnumerationTable<TEnum>::GetValues() const
    {
        return _values;
    }

    template <typename TEnum>
    inline const std::string& EnumerationTable<TEnum>::GetExpected() const
    {
        return _expected;
    }

    template <typename TEnum>
    inline const std::optional<std::string>& EnumerationTable<TEnum>::GetProblem() const
    {
        return _problem;
    }

    template <typename TEnum>
    inline const EnumerationTable<TEnum>& EnumerationTable<TEnum>::Readable()
    {
        if (Shared().GetProblem().has_value())
        {
            GAIA_ASSERT(!Shared().GetProblem().has_value(), *Shared().GetProblem());
            // Port only: once the assert is compiled out, the shared table is returned anyway. Its names are whatever the
            // type has, so a read matches a name the C# never reads.
        }

        return Shared();
    }

    template <typename TEnum>
    inline EnumerationTable<TEnum> EnumerationTable<TEnum>::Build()
    {
        // Port: typeof(TEnum) is the definition the enum's DescribeEnumeration gives, found by argument-dependent lookup.
        constexpr auto type = DescribeEnumeration(TEnum{});
        std::vector<std::string> names = Porting::GetEnumNames(type);
        std::vector<TEnum> boxedValues = Porting::GetEnumValues(type);
        std::vector<TEnum> values(names.size());

        for (std::size_t index = 0; index < names.size(); index++)
        {
            values[index] = boxedValues[index];
        }

        return EnumerationTable<TEnum>(names, values, JoinNames(names), FindProblem(type, names));
    }

    template <typename TEnum>
    inline std::string EnumerationTable<TEnum>::JoinNames(const std::vector<std::string>& names)
    {
        if (names.size() == 0)
        {
            return std::string();
        }

        std::string joined = names[0];

        for (std::size_t index = 1; index < names.size(); index++)
        {
            std::string separator = index == names.size() - 1 ? " or " : ", ";
            // In the C#, a Stryker directive stands here, turning off a mutant of text joined with +, which does not
            // compile. Stryker does not run on the C++.
            joined = joined + separator + names[index];
        }

        return joined;
    }

    template <typename TEnum>
    template <std::size_t Count>
    inline std::optional<std::string> EnumerationTable<TEnum>::FindProblem(
        const Porting::EnumerationDefinition<TEnum, Count>& type, const std::vector<std::string>& names)
    {
        if (type.IsFlags)
        {
            return "The enumeration " + std::string(type.TypeName) +
                   " carries the Flags attribute, whose values are meant to be combined, and an enumeration attribute holds one member's name, so a file could not combine them.";
        }

        if (names.size() == 0)
        {
            return "The enumeration " + std::string(type.TypeName) +
                   " has no members, so an enumeration attribute has no name to hold.";
        }

        for (std::size_t first = 0; first < names.size(); first++)
        {
            for (std::size_t second = first + 1; second < names.size(); second++)
            {
                if (Porting::EqualsOrdinalIgnoreCase(names[first], names[second]))
                {
                    return "The enumeration " + std::string(type.TypeName) + " has the members " + names[first] + " and " +
                           names[second] +
                           ", whose names differ only in casing, so a file could not tell them apart.";
                }
            }
        }

        return std::nullopt;
    }
}

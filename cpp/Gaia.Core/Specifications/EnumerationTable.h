#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "Porting/EnumerationEntry.h"

namespace Gaia::Core::Specifications
{
    // Internal to the library.
    /// <summary>The member names and values of one enumeration, and the list of names a malformed report shows.</summary>
    /// <remarks>
    ///     The names stand in the order Enum.GetNames gives them, by value read as unsigned, and each value at its name's
    ///     index. The shared table is built the first time the type is read or described, so a read afterwards allocates
    ///     nothing, and it is where both the readers and AttributeDescription.Enumeration take the names from, so the choices
    ///     a tool offers are the names a file may hold.
    /// </remarks>
    // Port: TEnum is an enum that declares DescribeEnumeration(TEnum) beside its table of names, where C# constrains it to
    // struct, Enum.
    template <typename TEnum>
    class EnumerationTable final
    {
    private:
        /// <summary>The table the readers and the description builders share, built once for the type.</summary>
        // Port: the static readonly field is a function holding the table as a local static.
        static const EnumerationTable<TEnum>& Shared();

        /// <summary>Keeps what Build worked out from the type.</summary>
        EnumerationTable(std::vector<std::string> names, std::vector<TEnum> values, std::string expected,
                         std::optional<std::string> problem);

    public:
        /// <summary>The type's member names, in the order Enum.GetNames gives them.</summary>
        const std::vector<std::string>& GetNames() const;

        /// <summary>Each member's value, at the index of its name in Names.</summary>
        const std::vector<TEnum>& GetValues() const;

        /// <summary>The names as a malformed report lists them, "A, B or C", "A or B" or "A".</summary>
        const std::string& GetExpected() const;

        /// <summary>
        ///     What keeps a file from naming the type's members one by one, or null for a type a file can name member by
        ///     member.
        /// </summary>
        const std::optional<std::string>& GetProblem() const;

        /// <summary>The shared table, for a type a file can name member by member.</summary>
        /// <exception cref="GAIA_ASSERT">
        ///     The enumeration carries the Flags attribute, has no members, or has two member
        ///     names that differ only in casing.
        /// </exception>
        static const EnumerationTable<TEnum>& Readable();

        /// <summary>Builds a fresh table for the type.</summary>
        /// <remarks>The shared table is built through here once, and the specs call it to build their own.</remarks>
        static EnumerationTable<TEnum> Build();

    private:
        /// <summary>Joins the names with commas and an "or" before the last, with no comma before the "or".</summary>
        static std::string JoinNames(const std::vector<std::string>& names);

        /// <summary>Says what keeps a file from naming the type's members one by one, or returns null.</summary>
        // Port: the type is the definition its DescribeEnumeration gives, which holds what the C# reads from the Type.
        template <std::size_t Count>
        static std::optional<std::string> FindProblem(const Porting::EnumerationDefinition<TEnum, Count>& type,
                                                      const std::vector<std::string>& names);

        // Backing fields of the auto-properties above.
        std::vector<std::string> _names;
        std::vector<TEnum> _values;
        std::string _expected;
        std::optional<std::string> _problem;
    };
}

#include "Specifications/EnumerationTable.inl"

#include <doctest.h>

#include <Helpers/SpecSupport.h>
#include <Porting/EnumerationEntry.h>
#include <Specifications/EnumerationTable.h>

#include <array>
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace Gaia::Core::Tests::Specifications
{
    using Gaia::Core::Specifications::EnumerationTable;

    /// <summary>
    ///     Covers the table the enumeration readers and descriptions share, its names, values, report list and the types
    ///     it refuses.
    /// </summary>
    /// <remarks>
    ///     Every test builds a fresh table through Build, so what building does is reached on each call and not only by
    ///     the table the readers share, which is built once for each type.
    /// </remarks>
    namespace EnumerationTableSpecHelpers
    {
        /// <summary>The table's values as whole numbers, in the table's order.</summary>
        template <typename TEnum>
        std::vector<int> ValuesOf(const EnumerationTable<TEnum>& table)
        {
            std::vector<int> values(table.GetValues().size());

            for (std::size_t index = 0; index < values.size(); index++)
            {
                values[index] = static_cast<int>(table.GetValues()[index]);
            }

            return values;
        }

        /// <summary>Three members valued in declared order, as the library's own enumerations are.</summary>
        enum class Pace
        {
            Walk,
            Run,
            Sprint,
        };

        // Port only: PaceNames and DescribeEnumeration(Pace), the names C# reflection reads from the type.
        inline constexpr std::array<Porting::EnumerationEntry<Pace>, 3> PaceNames{{
            {Pace::Walk, "Walk"},
            {Pace::Run, "Run"},
            {Pace::Sprint, "Sprint"},
        }};

        constexpr Porting::EnumerationDefinition<Pace, 3> DescribeEnumeration(Pace)
        {
            return {"Pace", false, PaceNames};
        }

        /// <summary>One member, so the report's list is one name with no "or".</summary>
        enum class Lone
        {
            Only,
        };

        // Port only: LoneNames and DescribeEnumeration(Lone), the names C# reflection reads from the type.
        inline constexpr std::array<Porting::EnumerationEntry<Lone>, 1> LoneNames{{
            {Lone::Only, "Only"},
        }};

        constexpr Porting::EnumerationDefinition<Lone, 1> DescribeEnumeration(Lone)
        {
            return {"Lone", false, LoneNames};
        }

        /// <summary>Two members, so the report's list is two names joined by "or" alone.</summary>
        enum class Side
        {
            Left,
            Right,
        };

        // Port only: SideNames and DescribeEnumeration(Side), the names C# reflection reads from the type.
        inline constexpr std::array<Porting::EnumerationEntry<Side>, 2> SideNames{{
            {Side::Left, "Left"},
            {Side::Right, "Right"},
        }};

        constexpr Porting::EnumerationDefinition<Side, 2> DescribeEnumeration(Side)
        {
            return {"Side", false, SideNames};
        }

        /// <summary>Declared out of order, so a name read by declared position would take the wrong value.</summary>
        enum class Order
        {
            Second = 2,
            First = 1,
        };

        // Port only: OrderNames and DescribeEnumeration(Order), the names C# reflection reads from the type.
        inline constexpr std::array<Porting::EnumerationEntry<Order>, 2> OrderNames{{
            {Order::Second, "Second"},
            {Order::First, "First"},
        }};

        constexpr Porting::EnumerationDefinition<Order, 2> DescribeEnumeration(Order)
        {
            return {"Order", false, OrderNames};
        }

        /// <summary>Values meant to be combined, which one whole name cannot express.</summary>
        // Port: the Flags attribute is the true beside the table in DescribeEnumeration(Mask).
        enum class Mask
        {
            Near = 1,
            Far = 2,
        };

        // Port only: MaskNames and DescribeEnumeration(Mask), the names C# reflection reads from the type.
        inline constexpr std::array<Porting::EnumerationEntry<Mask>, 2> MaskNames{{
            {Mask::Near, "Near"},
            {Mask::Far, "Far"},
        }};

        constexpr Porting::EnumerationDefinition<Mask, 2> DescribeEnumeration(Mask)
        {
            return {"Mask", true, MaskNames};
        }

        /// <summary>No members, so there is no name for a file to give.</summary>
        enum class Empty
        {
        };

        // Port only: EmptyNames and DescribeEnumeration(Empty), the names C# reflection reads from the type.
        inline constexpr std::array<Porting::EnumerationEntry<Empty>, 0> EmptyNames{};

        constexpr Porting::EnumerationDefinition<Empty, 0> DescribeEnumeration(Empty)
        {
            return {"Empty", false, EmptyNames};
        }

        /// <summary>Two names that differ only in casing, which a reader taking a name in any casing cannot tell apart.</summary>
        enum class Twins
        {
            Fast,
            FAST,
        };

        // Port only: TwinsNames and DescribeEnumeration(Twins), the names C# reflection reads from the type.
        inline constexpr std::array<Porting::EnumerationEntry<Twins>, 2> TwinsNames{{
            {Twins::Fast, "Fast"},
            {Twins::FAST, "FAST"},
        }};

        constexpr Porting::EnumerationDefinition<Twins, 2> DescribeEnumeration(Twins)
        {
            return {"Twins", false, TwinsNames};
        }

        // Port only: what the two generic tests read from a table built for one type, so that each test's [TestCase] rows,
        // each of its own type, share one loop.
        struct BuiltTable
        {
            std::vector<std::string> Names;
            std::vector<int> Values;
            std::string Expected;
            std::optional<std::string> Problem;
        };

        template <typename TEnum>
        BuiltTable Build()
        {
            EnumerationTable<TEnum> table = EnumerationTable<TEnum>::Build();

            return {table.GetNames(), ValuesOf(table), table.GetExpected(), table.GetProblem()};
        }
    }

    TEST_SUITE("EnumerationTableSpec")
    {
        using namespace EnumerationTableSpecHelpers;

        TEST_CASE("ListsTheNamesValuesAndReportOfAType")
        {
            struct Row
            {
                BuiltTable (*build)();
                std::vector<std::string> names;
                std::vector<int> values;
                std::string expected;
            };

            const Row rows[] = {
                {&Build<Pace>, {"Walk", "Run", "Sprint"}, {0, 1, 2}, "Walk, Run or Sprint"},
                {&Build<Lone>, {"Only"}, {0}, "Only"},
                {&Build<Side>, {"Left", "Right"}, {0, 1}, "Left or Right"},
                {&Build<Order>, {"First", "Second"}, {1, 2}, "First or Second"},
            };

            for (const Row& row : rows)
            {
                const std::vector<std::string>& names = row.names;
                const std::vector<int>& values = row.values;
                const std::string& expected = row.expected;
                CAPTURE(expected);

                BuiltTable table = row.build();

                CHECK(table.Names == names);
                CHECK(table.Values == values);
                CHECK(table.Expected == expected);
            }
        }

        TEST_CASE("FindsWhatAFileCannotReadInAType")
        {
            struct Row
            {
                BuiltTable (*build)();
                std::optional<std::string> problem;
            };

            const Row rows[] = {
                {&Build<Pace>, std::nullopt},
                {&Build<Mask>,
                 "The enumeration Mask carries the Flags attribute, whose values are meant to be combined, and an enumeration attribute holds one member's name, so a file could not combine them."},
                {&Build<Empty>, "The enumeration Empty has no members, so an enumeration attribute has no name to hold."},
                {&Build<Twins>,
                 "The enumeration Twins has the members Fast and FAST, whose names differ only in casing, so a file could not tell them apart."},
            };

            for (const Row& row : rows)
            {
                const std::optional<std::string>& problem = row.problem;
                CAPTURE(problem);

                BuiltTable table = row.build();

                CHECK(table.Problem == problem);
            }
        }
    }
}

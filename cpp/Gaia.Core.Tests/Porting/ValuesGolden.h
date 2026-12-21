#pragma once

// Port only: this file has no C# twin. It is the C++ half of the values check's plumbing, the twin of
// cpp/Reference/DotNetValues/Golden.cs: the SplitMix64 both halves draw random inputs from, the special values, how a
// field is written and read, and the comparison of one golden file with what the port computes.

#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>
#include <string_view>
#include <vector>

namespace Gaia::Core::Tests::Porting
{
    /// <summary>The special values every numeric item starts from, the same lists as in Golden.cs.</summary>
    namespace Specials
    {
        inline constexpr std::uint32_t FloatBits[] = {
            0x00000000u, 0x80000000u, 0x3F800000u, 0xBF800000u, 0x7F800000u, 0xFF800000u, 0xFFC00000u,
            0x7FC00000u, 0x7F800001u, 0xFFFFFFFFu, 0x7F7FFFFFu, 0xFF7FFFFFu, 0x00000001u, 0x80000001u,
            0x00800000u, 0x007FFFFFu, 0x3F000000u, 0x4F000000u, 0xCF000000u, 0x4EFFFFFFu, 0xCF000001u,
            0x3DCCCCCDu, 0x40490FDBu, 0x38D1B717u, 0x3727C5ACu, 0x4E6E6B28u, 0x4CBEBC20u,
        };

        inline constexpr std::uint64_t DoubleBits[] = {
            0x0000000000000000u, 0x8000000000000000u, 0x3FF0000000000000u, 0xBFF0000000000000u, 0x7FF0000000000000u,
            0xFFF0000000000000u, 0xFFF8000000000000u, 0x7FF8000000000000u, 0x7FF0000000000001u, 0xFFFFFFFFFFFFFFFFu,
            0x7FEFFFFFFFFFFFFFu, 0xFFEFFFFFFFFFFFFFu, 0x0000000000000001u, 0x8000000000000001u, 0x0010000000000000u,
            0x000FFFFFFFFFFFFFu, 0x3FE0000000000000u, 0x41E0000000000000u, 0xC1E0000000000000u, 0x3FB999999999999Au,
            0x400921FB54442D18u, 0x3F1A36E2EB1C432Du, 0x3EE4F8B588E368F1u, 0x4341C37937E08000u, 0x4376345785D8A000u,
        };

        inline constexpr int Ints[] = {
            0, 1, -1, 9, 10, -10, 99, 100, 999999999, 1000000000, -1000000000, 2147483647, -2147483647 - 1, 2147483646,
            -2147483647,
        };

        inline constexpr double PowersOfTen[] = {1, 10, 100, 1000, 10000, 100000, 1000000, 10000000, 100000000};
    }

    /// <summary>SplitMix64, written as Golden.cs writes it, so both halves draw the same random inputs.</summary>
    class SplitMix64
    {
    public:
        explicit SplitMix64(std::uint64_t seed);

        std::uint64_t Next();

        /// <summary>A value at or above 0 and below the bound, as the remainder of the next draw.</summary>
        std::uint32_t Below(std::uint32_t bound);

        /// <summary>A number of tokens, between the two counts, each picked from the list, joined.</summary>
        std::string Tokens(const std::vector<std::string>& tokens, std::uint32_t minimumCount, std::uint32_t maximumCount);

        /// <summary>Picks one of the list's items, as Golden.cs indexes a list with Below of its length.</summary>
        template <typename TItem, std::size_t Count>
        const TItem& Pick(const TItem (&items)[Count])
        {
            return items[Below(static_cast<std::uint32_t>(Count))];
        }

        const std::string& Pick(const std::vector<std::string>& items);

        /// <summary>
        ///     A float that is, in equal shares, any bit pattern, one of the special values, a decimal of up to seven
        ///     digits, or a whole number from -100 to 100.
        /// </summary>
        float PickFloat();

        /// <summary>A double picked the same way.</summary>
        double PickDouble();

        /// <summary>An int that is, in equal shares, any bit pattern, a small number, or one of the special values.</summary>
        int PickInt();

        /// <summary>A double at or above 0 and below 1, from the top 53 bits of the next draw.</summary>
        double Unit();

    private:
        std::uint64_t _state;
    };

    /// <summary>How each kind of value is written into a field and read back, as Golden.cs writes it.</summary>
    namespace Field
    {
        std::string Float(float value);
        std::string Double(double value);
        std::string Int(int value);
        std::string Bool(bool value);
        std::string Unit(char16_t unit);
        std::string Hash(std::uint64_t hash);

        /// <summary>Bytes with every byte outside ! to ~, and every backslash and equals sign, written \xHH.</summary>
        std::string Text(std::string_view bytes);

        float ToFloat(std::string_view field);
        double ToDouble(std::string_view field);
        int ToInt(std::string_view field);
        std::uint32_t ToHex(std::string_view field);
        std::string ToText(std::string_view field);

        /// <summary>The UTF-8 of one UTF-16 code unit that is not a surrogate.</summary>
        std::string Utf8(char16_t unit);

        /// <summary>
        ///     Text read as .NET reads UTF-8, through Porting::Utf16Reader, and written back as UTF-8, so every malformed
        ///     sequence becomes the bytes of U+FFFD, as Encoding.UTF8.GetBytes(Encoding.UTF8.GetString(bytes)) gives.
        /// </summary>
        std::string Redecode(std::string_view bytes);
    }

    /// <summary>One line of a golden file: its name, its inputs, and what .NET gave for them.</summary>
    struct GoldenLine
    {
        std::string Name;
        std::vector<std::string> Inputs;
        std::vector<std::string> Outputs;
    };

    /// <summary>One item of the values check, which reads the golden file of its name.</summary>
    struct ValuesItem
    {
        /// <summary>The file's name without .txt, as Program.cs lists it.</summary>
        std::string Name;

        /// <summary>What the port gives for a line's inputs, one string per output field.</summary>
        std::function<std::vector<std::string>(const GoldenLine& line)> Compute;

        /// <summary>The seed of the item's random lines, as the item's function in DotNetValues seeds them.</summary>
        std::uint64_t Seed = 0;

        /// <summary>The inputs of the line random.index, drawn as DotNetValues draws them; empty for none.</summary>
        std::function<std::vector<std::string>(SplitMix64& random, std::size_t index)> Regenerate;

        /// <summary>How many random lines the file must hold at least.</summary>
        std::size_t MinimumRandomLines = 0;

        /// <summary>
        ///     The lines that may differ, each named, because of a limit the port records. Every one must differ, and only
        ///     in outputs IsLimitDifference accepts.
        /// </summary>
        std::vector<std::string> LimitLines;

        /// <summary>Whether a differing output of a listed line is the recorded limit and nothing else.</summary>
        std::function<bool(const GoldenLine& line, std::size_t output, const std::string& actual)> IsLimitDifference;
    };

    /// <summary>What comparing one item found.</summary>
    struct ValuesResult
    {
        std::size_t Lines = 0;
        std::size_t Values = 0;
        std::size_t RandomLines = 0;
        std::size_t LimitLines = 0;
        std::size_t LimitValues = 0;
        std::vector<std::string> Failures;
    };

    /// <summary>
    ///     Reads the item's golden file, checks every random line's inputs against SplitMix64, computes every line with
    ///     the port, and compares each output field.
    /// </summary>
    ValuesResult CompareValues(const ValuesItem& item);

    /// <summary>Compares the item and reports through doctest: every failure, and the counts.</summary>
    void CheckValues(const ValuesItem& item);
}

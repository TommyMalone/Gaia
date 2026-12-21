// Port only: this file has no C# twin. See ValuesGolden.h.

#include "Porting/ValuesGolden.h"

#include <doctest.h>

#include <Porting/Utf16.h>

#include <algorithm>
#include <bit>
#include <charconv>
#include <fstream>
#include <set>
#include <system_error>

namespace Gaia::Core::Tests::Porting
{
    SplitMix64::SplitMix64(std::uint64_t seed) : _state(seed)
    {
    }

    std::uint64_t SplitMix64::Next()
    {
        _state += 0x9E3779B97F4A7C15u;
        std::uint64_t mixed = _state;
        mixed = (mixed ^ (mixed >> 30)) * 0xBF58476D1CE4E5B9u;
        mixed = (mixed ^ (mixed >> 27)) * 0x94D049BB133111EBu;
        return mixed ^ (mixed >> 31);
    }

    std::uint32_t SplitMix64::Below(std::uint32_t bound)
    {
        return static_cast<std::uint32_t>(Next() % bound);
    }

    std::string SplitMix64::Tokens(const std::vector<std::string>& tokens, std::uint32_t minimumCount,
                                   std::uint32_t maximumCount)
    {
        std::uint32_t count = minimumCount + Below(maximumCount - minimumCount + 1);
        std::string bytes;

        for (std::uint32_t index = 0; index < count; index++)
        {
            bytes += Pick(tokens);
        }

        return bytes;
    }

    const std::string& SplitMix64::Pick(const std::vector<std::string>& items)
    {
        return items[Below(static_cast<std::uint32_t>(items.size()))];
    }

    float SplitMix64::PickFloat()
    {
        switch (Below(4))
        {
        case 0:
            return std::bit_cast<float>(static_cast<std::uint32_t>(Next()));
        case 1:
            return std::bit_cast<float>(Pick(Specials::FloatBits));
        case 2:
        {
            double numerator = static_cast<double>(static_cast<std::int64_t>(Below(2000001)) - 1000000);
            return static_cast<float>(numerator / Pick(Specials::PowersOfTen));
        }
        default:
            return static_cast<float>(static_cast<int>(Below(201)) - 100);
        }
    }

    double SplitMix64::PickDouble()
    {
        switch (Below(4))
        {
        case 0:
            return std::bit_cast<double>(Next());
        case 1:
            return std::bit_cast<double>(Pick(Specials::DoubleBits));
        case 2:
        {
            double numerator = static_cast<double>(static_cast<std::int64_t>(Below(2000001)) - 1000000);
            return numerator / Pick(Specials::PowersOfTen);
        }
        default:
            return static_cast<double>(static_cast<int>(Below(201)) - 100);
        }
    }

    int SplitMix64::PickInt()
    {
        switch (Below(3))
        {
        case 0:
            return static_cast<int>(static_cast<std::uint32_t>(Next()));
        case 1:
            return static_cast<int>(Below(2001)) - 1000;
        default:
            return Pick(Specials::Ints);
        }
    }

    double SplitMix64::Unit()
    {
        return static_cast<double>(Next() >> 11) * (1.0 / 9007199254740992.0);
    }

    namespace Field
    {
        namespace
        {
            std::string Hex(std::uint64_t value, int digits)
            {
                char buffer[17];
                std::snprintf(buffer, sizeof(buffer), "%0*llx", digits, static_cast<unsigned long long>(value));
                return buffer;
            }

            std::uint64_t FromHex(std::string_view field)
            {
                std::uint64_t value = 0;
                std::from_chars_result result = std::from_chars(field.data(), field.data() + field.size(), value, 16);
                if (result.ec != std::errc() || result.ptr != field.data() + field.size())
                {
                    FAIL_CHECK("not a hexadecimal field: " << std::string(field));
                }

                return value;
            }
        }

        std::string Float(float value)
        {
            return Hex(std::bit_cast<std::uint32_t>(value), 8);
        }

        std::string Double(double value)
        {
            return Hex(std::bit_cast<std::uint64_t>(value), 16);
        }

        std::string Int(int value)
        {
            return std::to_string(value);
        }

        std::string Bool(bool value)
        {
            return value ? "1" : "0";
        }

        std::string Unit(char16_t unit)
        {
            return Hex(unit, 4);
        }

        std::string Hash(std::uint64_t hash)
        {
            return Hex(hash, 16);
        }

        std::string Text(std::string_view bytes)
        {
            std::string text;

            for (char character : bytes)
            {
                unsigned char value = static_cast<unsigned char>(character);

                if (value < '!' || value > '~' || value == '\\' || value == '=')
                {
                    text += "\\x" + Hex(value, 2);
                }
                else
                {
                    text += character;
                }
            }

            return text;
        }

        float ToFloat(std::string_view field)
        {
            return std::bit_cast<float>(static_cast<std::uint32_t>(FromHex(field)));
        }

        double ToDouble(std::string_view field)
        {
            return std::bit_cast<double>(FromHex(field));
        }

        int ToInt(std::string_view field)
        {
            int value = 0;
            std::from_chars_result result = std::from_chars(field.data(), field.data() + field.size(), value);
            if (result.ec != std::errc() || result.ptr != field.data() + field.size())
            {
                FAIL_CHECK("not an int field: " << std::string(field));
            }

            return value;
        }

        std::uint32_t ToHex(std::string_view field)
        {
            return static_cast<std::uint32_t>(FromHex(field));
        }

        std::string ToText(std::string_view field)
        {
            std::string bytes;

            for (std::size_t index = 0; index < field.size(); index++)
            {
                if (field[index] == '\\')
                {
                    if (index + 3 >= field.size() || field[index + 1] != 'x')
                    {
                        FAIL_CHECK("a malformed escape: " << std::string(field));
                        return bytes;
                    }

                    bytes += static_cast<char>(FromHex(field.substr(index + 2, 2)));
                    index += 3;
                }
                else
                {
                    bytes += field[index];
                }
            }

            return bytes;
        }

        namespace
        {
            void AppendUtf8(std::string& bytes, char32_t codePoint)
            {
                if (codePoint < 0x80)
                {
                    bytes += static_cast<char>(codePoint);
                }
                else if (codePoint < 0x800)
                {
                    bytes += static_cast<char>(0xC0 | (codePoint >> 6));
                    bytes += static_cast<char>(0x80 | (codePoint & 0x3F));
                }
                else if (codePoint < 0x10000)
                {
                    bytes += static_cast<char>(0xE0 | (codePoint >> 12));
                    bytes += static_cast<char>(0x80 | ((codePoint >> 6) & 0x3F));
                    bytes += static_cast<char>(0x80 | (codePoint & 0x3F));
                }
                else
                {
                    bytes += static_cast<char>(0xF0 | (codePoint >> 18));
                    bytes += static_cast<char>(0x80 | ((codePoint >> 12) & 0x3F));
                    bytes += static_cast<char>(0x80 | ((codePoint >> 6) & 0x3F));
                    bytes += static_cast<char>(0x80 | (codePoint & 0x3F));
                }
            }
        }

        std::string Utf8(char16_t unit)
        {
            if (unit >= 0xD800 && unit <= 0xDFFF)
            {
                FAIL_CHECK("a surrogate cannot be written as UTF-8 alone");
            }

            std::string bytes;
            AppendUtf8(bytes, unit);
            return bytes;
        }

        std::string ScalarUtf8(char32_t scalar)
        {
            if ((scalar >= 0xD800 && scalar <= 0xDFFF) || scalar > 0x10FFFF)
            {
                FAIL_CHECK("not a code point UTF-8 can hold");
            }

            std::string bytes;
            AppendUtf8(bytes, scalar);
            return bytes;
        }

        std::string Redecode(std::string_view bytes)
        {
            std::string text;
            Gaia::Core::Porting::Utf16Reader reader(bytes);

            while (reader.MoveNext())
            {
                char32_t unit = reader.GetCurrent();

                // The reader hands a character beyond U+FFFF over as its two surrogates, one after the other.
                if (unit >= 0xD800 && unit <= 0xDBFF)
                {
                    if (!reader.MoveNext())
                    {
                        FAIL_CHECK("a high surrogate with no low one after it");
                        break;
                    }

                    unit = 0x10000 + ((unit - 0xD800) << 10) + (reader.GetCurrent() - 0xDC00);
                }

                AppendUtf8(text, unit);
            }

            return text;
        }
    }

    namespace
    {
        /// <summary>Splits a line at every tab.</summary>
        std::vector<std::string> SplitFields(std::string_view text)
        {
            std::vector<std::string> fields;
            std::size_t start = 0;

            while (true)
            {
                std::size_t end = text.find('\t', start);
                fields.emplace_back(text.substr(start, end == std::string_view::npos ? std::string_view::npos : end - start));

                if (end == std::string_view::npos)
                {
                    return fields;
                }

                start = end + 1;
            }
        }

        std::string Join(const std::vector<std::string>& fields)
        {
            std::string text;

            for (std::size_t index = 0; index < fields.size(); index++)
            {
                text += (index == 0 ? "" : "\t") + fields[index];
            }

            return text;
        }

        constexpr std::size_t FailuresShown = 25;
    }

    ValuesResult CompareValues(const ValuesItem& item)
    {
        ValuesResult result;
        std::string path = std::string(GAIA_VALUES_GOLDEN_DIRECTORY) + "/" + item.Name + ".txt";
        std::ifstream file(path, std::ios::binary);

        if (!file)
        {
            result.Failures.push_back("cannot open " + path);
            return result;
        }

        std::set<std::string> names;
        SplitMix64 random(item.Seed);
        std::string text;
        std::size_t lineIndex = 0;
        bool hasCounts = false;
        std::size_t handLinesWritten = 0;
        std::size_t randomLinesWritten = 0;

        while (std::getline(file, text))
        {
            // A checkout that turns line ends into CRLF leaves a carriage return on every line read here.
            if (!text.empty() && text.back() == '\r')
            {
                text.pop_back();
            }

            lineIndex++;

            if (lineIndex == 1)
            {
                if (text.rfind("# " + item.Name + ": ", 0) != 0)
                {
                    result.Failures.push_back("the header does not name the item: " + text);
                }

                continue;
            }

            // The second line says how many lines DotNetValues wrote, as "# lines: N by hand, M random".
            if (lineIndex == 2)
            {
                unsigned long long hand = 0;
                unsigned long long randomCount = 0;
                // Reads both counts, then requires the line to be exactly the text they make.
                constexpr std::string_view LinesLead = "# lines: ";
                constexpr std::string_view HandTail = " by hand, ";
                const std::string_view line = text;
                const std::size_t handEnd = line.find(HandTail, LinesLead.size());
                hasCounts = line.rfind(LinesLead, 0) == 0 && handEnd != std::string_view::npos &&
                            std::from_chars(line.data() + LinesLead.size(), line.data() + handEnd, hand).ec ==
                                std::errc() &&
                            std::from_chars(line.data() + handEnd + HandTail.size(), line.data() + line.size(),
                                            randomCount)
                                    .ec == std::errc() &&
                            text == "# lines: " + std::to_string(hand) + " by hand, " + std::to_string(randomCount) +
                                        " random";
                handLinesWritten = static_cast<std::size_t>(hand);
                randomLinesWritten = static_cast<std::size_t>(randomCount);

                if (!hasCounts)
                {
                    result.Failures.push_back("the second line does not count the lines: " + text);
                }

                continue;
            }

            if (text.empty() || text[0] == '#')
            {
                continue;
            }

            std::vector<std::string> fields = SplitFields(text);
            auto separator = std::find(fields.begin(), fields.end(), "=");

            if (fields.size() < 2 || separator == fields.end() || separator == fields.begin())
            {
                result.Failures.push_back("malformed line: " + text);
                continue;
            }

            GoldenLine line;
            line.Name = fields[0];
            line.Inputs.assign(fields.begin() + 1, separator);
            line.Outputs.assign(separator + 1, fields.end());
            result.Lines++;

            if (!names.insert(line.Name).second)
            {
                result.Failures.push_back(line.Name + ": the name is used twice");
            }

            // A random line must hold the inputs SplitMix64 draws for it, in order.
            if (line.Name.rfind("random.", 0) == 0)
            {
                std::string expectedName = "random." + std::to_string(result.RandomLines);

                if (!item.Regenerate || line.Name != expectedName)
                {
                    result.Failures.push_back(line.Name + ": a random line out of order or with no generator, expected " +
                                              expectedName);
                }
                else
                {
                    std::vector<std::string> drawn = item.Regenerate(random, result.RandomLines);

                    if (drawn != line.Inputs)
                    {
                        result.Failures.push_back(line.Name + ": inputs " + Join(line.Inputs) +
                                                  " are not what SplitMix64 draws: " + Join(drawn));
                    }
                }

                result.RandomLines++;
            }

            std::vector<std::string> actual = item.Compute(line);

            if (actual.size() != line.Outputs.size())
            {
                result.Failures.push_back(line.Name + ": " + std::to_string(line.Outputs.size()) + " outputs expected, " +
                                          std::to_string(actual.size()) + " computed");
                continue;
            }

            std::string firstDifference;

            for (std::size_t output = 0; output < actual.size(); output++)
            {
                result.Values++;

                if (actual[output] != line.Outputs[output] && firstDifference.empty())
                {
                    firstDifference = "output " + std::to_string(output) + ": .NET " + line.Outputs[output] + ", port " +
                                      actual[output];
                }
            }

            if (!firstDifference.empty())
            {
                result.Failures.push_back(line.Name + "\t" + Join(line.Inputs) + "\t" + firstDifference);
            }
        }

        // A file that has lost lines, by hand or at random, no longer holds the count DotNetValues wrote.
        std::size_t handLines = result.Lines - result.RandomLines;

        if (lineIndex < 2)
        {
            result.Failures.push_back("the file has no line counting its lines");
        }
        else if (hasCounts && (handLines != handLinesWritten || result.RandomLines != randomLinesWritten))
        {
            result.Failures.push_back("the file holds " + std::to_string(handLines) + " lines by hand and " +
                                      std::to_string(result.RandomLines) + " random, where DotNetValues wrote " +
                                      std::to_string(handLinesWritten) + " and " + std::to_string(randomLinesWritten));
        }

        if (result.RandomLines < item.MinimumRandomLines)
        {
            result.Failures.push_back("only " + std::to_string(result.RandomLines) + " random lines, where at least " +
                                      std::to_string(item.MinimumRandomLines) + " are needed");
        }

        if (result.Lines == 0)
        {
            result.Failures.push_back("the file holds no lines");
        }

        return result;
    }

    void CheckValues(const ValuesItem& item)
    {
        ValuesResult result = CompareValues(item);

        std::string failures;

        for (std::size_t index = 0; index < result.Failures.size() && index < FailuresShown; index++)
        {
            failures += "\n  " + result.Failures[index];
        }

        if (result.Failures.size() > FailuresShown)
        {
            failures += "\n  ... and " + std::to_string(result.Failures.size() - FailuresShown) + " more";
        }

        MESSAGE(item.Name << ": " << result.Lines << " lines, " << result.Values << " values compared, "
                          << result.RandomLines << " random lines");
        CHECK_MESSAGE(result.Failures.empty(), item.Name << ": " << result.Failures.size() << " lines differ from .NET"
                                                         << failures);
    }
}

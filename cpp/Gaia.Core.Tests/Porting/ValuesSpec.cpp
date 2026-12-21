// Port only: this file has no C# twin. It is the C++ half of the values check: for every place the port stands in for
// a .NET library call, it reads what cpp/Reference/DotNetValues wrote .NET 10 giving, computes the same values with
// the port's own code, and requires every line to come out the same.
//
// An item is one test here, one function in DotNetValues and one file under Golden/values. A line may differ only if
// it is listed by name below under the limit it shows, and then only in the way that limit allows.

#include <doctest.h>

#include "Porting/ValuesGolden.h"

#include <Porting/Invariant.h>
#include <Porting/NumberParsing.h>
#include <Porting/Numbers.h>
#include <Porting/Utf16.h>
#include <Services/Log/ILogSink.h>
#include <Services/Log/LogSeverity.h>
#include <Services/Random/FixedRandomSource.h>
#include <Services/Random/Xoshiro128RandomSource.h>
#include <Specifications/SpecificationNode.h>
#include <Specifications/XmlSpecificationReader.h>
#include <Specifications/XmlSpecificationWriter.h>
#include <Strings/AiString.h>
#include <Strings/AiStringTable.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <numbers>
#include <string>
#include <memory>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace Gaia::Core::Tests::Porting
{
    using namespace Gaia::Core::Porting;

    namespace
    {
        using Inputs = std::vector<std::string>;
        using Outputs = std::vector<std::string>;

        const std::string Nul(1, '\0');

        /// <summary>
        ///     What every text hashed or seeded from starts with, as in DotNetValues. AiStringTable keeps the casing a text is
        ///     first registered in, and the specs share one table, so the check registers no text another spec could name.
        /// </summary>
        const std::string RegisteredPrefix = "values:";

        // The token lists of DotNetValues, byte for byte.

        const std::vector<std::string> FloatTokens = {
            " ", "\t", "\n", "\v", "\f", "\r", "+", "-", ".", "e", "E", "0", "1", "5", "9", ",", "x", Nul, "Infinity",
            "iNfInItY", "NaN", "nan", "\xC2\xA0", "\xE2\x80\xA8", "\xE2\x88\x9E", "_",
        };

        const std::vector<std::string> IntTokens = {
            " ", "\t", "\n", "+", "-", "0", "1", "2", "7", "9", ".", "e", ",", Nul, "\xC2\xA0",
        };

        const std::vector<std::string> Signs = {"", "+", "-"};
        const std::vector<std::string> ExponentMarks = {"e", "E"};
        const std::vector<std::string> ScientificSigns = {"", "-"};
        constexpr std::uint32_t ScientificDigitCounts[] = {9, 17, 25, 40};
        const std::vector<std::string> IntPrefixes = {"", "+", "-", " ", " -"};
        const std::vector<std::string> IntSuffixes = {"", " ", Nul, "x"};

        const std::vector<std::string> BoolSubstitutes = {
            "\xC5\xBF", "\xC4\xB1", "\xC4\xB0", "\xE2\x84\xAA", " ", Nul, "x", "\xEF\xBC\xB4",
        };

        const std::vector<std::string> ByteTokens = {
            "\x41", "\x7A", "\x80", "\xBF", "\xC0", "\xC1", "\xC2", "\xDF", "\xE0", "\xA0", "\x9F", "\xED", "\xEF",
            "\xF0", "\x90", "\x8F", "\xF4", "\xF5", "\xFF", "\x61", "\xE2", "\x82", "\xAC", "\xF1", "\xEE",
        };

        const std::vector<std::string> TrimTokens = {
            "\t", "\n", "\v", "\f", "\r", " ", "\xC2\x85", "\xC2\xA0", "\xE1\x9A\x80", "\xE2\x80\x80", "\xE2\x80\x81",
            "\xE2\x80\x82", "\xE2\x80\x83", "\xE2\x80\x84", "\xE2\x80\x85", "\xE2\x80\x86", "\xE2\x80\x87",
            "\xE2\x80\x88", "\xE2\x80\x89", "\xE2\x80\x8A", "\xE2\x80\xA8", "\xE2\x80\xA9", "\xE2\x80\xAF",
            "\xE2\x81\x9F", "\xE3\x80\x80", "x", "\xE2\x80\x8B", "\xEF\xBB\xBF", "\xE1\xA0\x8E", Nul, "\xC2\xA0",
            "\xC2", "\xE2\x80", "\xA0", "\x85", "\xE3\x80",
        };

        const std::vector<std::string> CaseTokens = {
            "a", "A", "z", "Z", "m", "M", "\xC3\xA9", "\xC3\x89", "\xC3\xBE", "\xC3\x9E", "\xC3\xA0", "\xC3\x80",
            "\xC3\xB6", "\xC3\x96", "\xC3\x9F", "\xC3\x9F", "\xC3\xBF", "\xC3\xBF", "\xC3\x97", "\xC3\x97", "1", "1",
            " ", " ", "\xC2\xB5", "\xC2\xB5", "\xE6\x97\xA5", "\xE6\x97\xA5", "\xC3", "\xC3", "\xFF", "\xFF",
        };

        const std::vector<std::string> HashTokens = {
            "a", "Z", "0", " ", "_", "\xC3\x89", "\xC3\xA9", "\xC3\x9E", "\xC3\xBE", "\xC3\x97", "\xC3\xB7",
            "\xC3\x9F", "\xC3\xBF", "\xC2\xB5", "\xC3\x80", "\xC3\x96", "\xC3\x98", "\xE6\x97\xA5",
            "\xF0\x9F\x99\x82", "\xC2\xA0",
        };

        const std::vector<std::string> NameTokens = {
            "a", "Z", "0", " ", "_", "\xC3\x89", "\xC3\xA9", "\xC3\x9F", "\xC3\xBF", "\xE6\x97\xA5", "\xF0\x9F\x99\x82",
        };

        constexpr int Maxima[] = {0, 1, 2, 3, 10, 1000, 2147483647};

        struct Range
        {
            int Minimum;
            int Maximum;
        };

        constexpr Range Ranges[] = {
            {-5, 5}, {-2147483647 - 1, 2147483647}, {0, 1}, {7, 7}, {-100, -50}, {-2147483647 - 1, 0},
            {-1, 2147483647}, {-2147483647 - 1, 0x40000000},
        };

        // The documents of the XML items, as in DotNetValues' XmlValues. The names are ones no spec uses, since the specs
        // share one AiStringTable with this check.

        const std::vector<std::string> XmlTemplates = {
            "<Option Type=\"A\" Name=\"Snipe\">\n    <!-- kill zone -->\n    <Region Type=\"Circle\" Origin=\"(0, 0, 150)\" "
            "Radius=\"40\"/>\n    <Action Type=\"Pause\" Duration=\"2\"/>\n</Option>\n",
            "<?xml version=\"1.0\" encoding=\"utf-8\"?>\r\n<!-- top -->\r\n<Brain>\r\n  <a x='1' y=\"&amp;&lt;&#x41;\">text</a>"
            "\r\n  <b><![CDATA[c]]></b>\r\n</Brain>\r\n<!-- after -->\r\n",
            "<a xmlns:p=\"urn:p\"><p:b p:c=\"1\"/><?pi data?></a>",
            "<!DOCTYPE a [\n<!ENTITY e \"x\">\n]>\n<a v=\"&e;\">&e;</a>",
            "<r>\r<s t=\"1\"\r\nu=\"2\"/>\r</r>",
            "<a>\n  <b c=\"1\" d=\"2\">\n    <e/>\n  </b>\n  <!-- x -->\n</a>",
            "<?xml version=\"1.0\" standalone=\"yes\"?>\n<!DOCTYPE a PUBLIC \"p\" \"s\" [\n<!ELEMENT a (b|c)*>\n"
            "<!ATTLIST a k CDATA #IMPLIED m (x|y) \"x\">\n<!NOTATION n SYSTEM \"n\">\n<!-- d -->\n<?pi d?>\n%p;\n]>\n<a/>",
            "<a xmlns:p=\"urn:p\" xml:lang=\"en\">\r\n\t<b p:c=\"&#x9;&lt;\" d='&quot;'/>\r\n\t<c xmlns=\"\"><!-- c --></c>"
            "\r\n</a>",
            "<a><b><c><d><e><f/></e></d></c></b><!--t--><![CDATA[x]]>y&#10;</a>",
        };

        const std::vector<std::string> XmlTokens = {
            "<va", "<vb", "<vp:va", ">", "/>", "</va>", "</vb>", "</vp:va>", " ", "\n", "\r\n", "\r", "\t", "vx=\"1\"",
            " vX=\"2\"", " type=\"t\"", " Type=\"u\"", " xmlns=\"u\"", " xmlns:vp=\"u\"", " xmlns:vp=\"\"",
            " vp:vx=\"1\"", " xml:space=\"x\"", "<!--c-->", "<!--", "-->", "--", "-", "&amp;", "&e;", "&#x41;", "&#0;",
            "&#xD800;", "&", ";", "<![CDATA[z]]>", "]]>", "<?pi x?>", "<?xml version=\"1.0\"?>", "<?xml?>",
            "<!DOCTYPE a>", "<!DOCTYPE a [<!ENTITY e \"v\">]>", "\xEF\xBB\xBF", "\x01", "\xC3\xA9", "\xC3\x97",
            "\xF0\x9F\x99\x82", "'", "\"", "=", "<", ":", "text", "xmlns", "\xEF\xBF\xBE", "<!ELEMENT a ANY>",
            "<!ATTLIST a b CDATA #IMPLIED>", "%p;", "<!ENTITY % p \"x\">", " SYSTEM \"s\"", "#PCDATA", "(", ")", "|",
            " xml:lang=\"e\"", " xmlns:xml=\"x\"", "&lt;", "&#10;", "\xC2\xB7", "\xCC\x80", ".", "_", "0", "?>", "]", "[",
            "!", "/",
        };

        /// <summary>A random document, drawn as XmlValues.RandomDocument draws it.</summary>
        std::string RandomXmlDocument(SplitMix64& random, std::size_t index)
        {
            if (index % 2 == 0)
            {
                return random.Tokens(XmlTokens, 1, 12);
            }

            std::string document = random.Pick(XmlTemplates);
            std::uint32_t insertions = 1 + random.Below(3);

            for (std::uint32_t insertion = 0; insertion < insertions; insertion++)
            {
                const std::string& token = random.Pick(XmlTokens);
                std::size_t offset = random.Below(static_cast<std::uint32_t>(document.size() + 1));

                while (offset > 0 && offset < document.size() &&
                       (static_cast<unsigned char>(document[offset]) & 0xC0) == 0x80)
                {
                    offset--;
                }

                document.insert(offset, token);
            }

            return document;
        }

        /// <summary>Every entry logged, as severity, channel and message, as XmlValues records them.</summary>
        class XmlRecordingSink final : public Services::Log::ILogSink
        {
        public:
            bool IsEnabled(Services::Log::LogSeverity) override
            {
                return true;
            }

            void Write(Services::Log::LogSeverity severity, Strings::AiString channel, std::string_view message) override
            {
                Entries.push_back(std::string(Services::Log::ToString(severity)) + " " + channel.GetText() + " " + std::string(message));
            }

            std::vector<std::string> Entries;
        };

        /// <summary>
        ///     An entry cut after Gaia's words when it carries the parser's sentence, where the C++ gives pugixml's
        ///     description and the C# gives .NET's.
        /// </summary>
        std::string GaiasWords(const std::string& entry)
        {
            const std::string parsed = "could not be parsed.";
            std::size_t at = entry.find(parsed);
            return at == std::string::npos ? entry : entry.substr(0, at + parsed.size());
        }

        void DumpXmlTree(const Specifications::SpecificationNode& node, int depth, Outputs& outputs)
        {
            outputs.push_back(Field::Text("node:" + FormatInvariant(depth) + ":" + node.GetNameSpelling() + ":" +
                                          node.GetTypeSpelling() + ":" + FormatInvariant(node.GetLineNumber()) + ":" +
                                          (node.GetParent() == nullptr ? "0" : "1")));

            for (int index = 0; index < static_cast<int>(node.GetAttributeSpellings().size()); index++)
            {
                outputs.push_back(Field::Text("attr:" + node.GetAttributeSpellings()[static_cast<std::size_t>(index)] +
                                              ":" + node.AttributeTextAt(index)));
            }

            for (const std::string& comment : node.GetLeadingComments())
            {
                outputs.push_back(Field::Text("lead:" + comment));
            }

            for (const std::string& comment : node.GetTrailingComments())
            {
                outputs.push_back(Field::Text("trail:" + comment));
            }

            for (const std::shared_ptr<Specifications::SpecificationNode>& child : node.GetChildren())
            {
                DumpXmlTree(*child, depth + 1, outputs);
            }
        }

        void XmlWrittenLines(const Specifications::SpecificationNode& node,
                             const std::unordered_map<const Specifications::SpecificationNode*, int>& lineByNode,
                             Outputs& outputs)
        {
            outputs.push_back(Field::Int(lineByNode.at(&node)));

            for (const std::shared_ptr<Specifications::SpecificationNode>& child : node.GetChildren())
            {
                XmlWrittenLines(*child, lineByNode, outputs);
            }
        }

        bool StartsWith(const std::string& text, std::string_view prefix)
        {
            return text.rfind(prefix, 0) == 0;
        }

        /// <summary>Whether any UTF-16 code unit the text decodes to lies beyond Latin-1.</summary>
        bool HasUnitBeyondLatin1(std::string_view bytes)
        {
            Utf16Reader reader(bytes);

            while (reader.MoveNext())
            {
                if (reader.GetCurrent() > 0xFF)
                {
                    return true;
                }
            }

            return false;
        }

        // How DotNetValues draws each random line's inputs, statement for statement.

        std::string RandomFloatText(SplitMix64& random, std::size_t index)
        {
            std::string text;

            switch (index % 3)
            {
            case 0:
                text += random.Tokens(FloatTokens, 0, 8);
                break;
            case 1:
            {
                text += random.Pick(Signs);
                std::uint32_t integerCount = random.Below(13);

                for (std::uint32_t digit = 0; digit < integerCount; digit++)
                {
                    text += static_cast<char>('0' + random.Below(10));
                }

                if (random.Below(2) == 1)
                {
                    text += '.';
                    std::uint32_t fractionCount = random.Below(13);

                    for (std::uint32_t digit = 0; digit < fractionCount; digit++)
                    {
                        text += static_cast<char>('0' + random.Below(10));
                    }
                }

                if (random.Below(3) != 0)
                {
                    text += random.Pick(ExponentMarks);
                    text += random.Pick(Signs);
                    text += std::to_string(random.Below(46));
                }

                break;
            }
            default:
            {
                text += random.Pick(ScientificSigns);
                std::uint32_t digitCount = random.Pick(ScientificDigitCounts);
                text += static_cast<char>('1' + random.Below(9));
                text += '.';

                for (std::uint32_t digit = 1; digit < digitCount; digit++)
                {
                    text += static_cast<char>('0' + random.Below(10));
                }

                text += 'e';
                int exponent = static_cast<int>(random.Below(91)) - 50;
                text += std::to_string(exponent);
                break;
            }
            }

            return text;
        }

        std::string RandomIntText(SplitMix64& random, std::size_t index)
        {
            if (index % 2 == 0)
            {
                return random.Tokens(IntTokens, 0, 8);
            }

            std::string text = random.Pick(IntPrefixes);
            std::uint32_t zeroCount = random.Below(3);

            for (std::uint32_t zero = 0; zero < zeroCount; zero++)
            {
                text += '0';
            }

            std::uint32_t digitCount = 1 + random.Below(12);

            for (std::uint32_t digit = 0; digit < digitCount; digit++)
            {
                text += static_cast<char>('0' + random.Below(10));
            }

            text += random.Pick(IntSuffixes);
            return text;
        }

        std::string RandomBoolText(SplitMix64& random)
        {
            std::string_view word = random.Below(2) == 0 ? "true" : "false";
            std::string text;

            for (char letter : word)
            {
                std::uint32_t roll = random.Below(16);

                if (roll < 7)
                {
                    text += letter;
                }
                else if (roll < 14)
                {
                    text += static_cast<char>(letter - 'a' + 'A');
                }
                else
                {
                    text += random.Pick(BoolSubstitutes);
                }
            }

            return text;
        }

        Inputs RandomCasePair(SplitMix64& random)
        {
            std::uint32_t count = random.Below(7);
            std::string left;
            std::string right;

            for (std::uint32_t position = 0; position < count; position++)
            {
                std::size_t token = random.Below(static_cast<std::uint32_t>(CaseTokens.size()));
                left += CaseTokens[token];

                std::uint32_t roll = random.Below(8);

                if (roll < 5)
                {
                    right += CaseTokens[token];
                }
                else if (roll < 7)
                {
                    right += CaseTokens[token ^ 1u];
                }
                else
                {
                    right += random.Pick(CaseTokens);
                }
            }

            if (random.Below(8) == 0)
            {
                right += random.Pick(CaseTokens);
            }

            return {Field::Text(left), Field::Text(right)};
        }

        float PickAngle(SplitMix64& random)
        {
            constexpr double pi = std::numbers::pi;

            switch (random.Below(4))
            {
            case 0:
                return random.PickFloat();
            case 1:
                return static_cast<float>(random.Unit() * 16 * pi - 8 * pi);
            case 2:
                return static_cast<float>(random.Unit() * 2 * pi - pi);
            default:
                return static_cast<float>((random.Unit() * 2 - 1) * 1000000);
            }
        }

        float PickSine(SplitMix64& random)
        {
            return random.Below(3) == 0 ? random.PickFloat() : static_cast<float>(random.Unit() * 2.2 - 1.1);
        }

        float PickCoordinate(SplitMix64& random)
        {
            return random.Below(2) == 0 ? random.PickFloat() : static_cast<float>(random.Unit() * 2 - 1);
        }

        float PickAnyFloat(SplitMix64& random)
        {
            return random.PickFloat();
        }

        /// <summary>An item of one float in and one float out, with its random lines drawn by the given pick.</summary>
        ValuesItem UnaryItem(std::string name, std::uint64_t seed, float (*pick)(SplitMix64&), float (*function)(float))
        {
            ValuesItem item;
            item.Name = std::move(name);
            item.Seed = seed;
            item.MinimumRandomLines = 1000;
            item.Regenerate = [pick](SplitMix64& random, std::size_t) { return Inputs{Field::Float(pick(random))}; };
            item.Compute = [function](const GoldenLine& line)
            { return Outputs{Field::Float(function(Field::ToFloat(line.Inputs[0])))}; };
            return item;
        }

        /// <summary>An item of two floats in and one float out, drawn as DotNetValues' WriteBinary draws them.</summary>
        ValuesItem BinaryItem(std::string name, std::uint64_t seed, float (*pick)(SplitMix64&),
                              float (*function)(float, float))
        {
            ValuesItem item;
            item.Name = std::move(name);
            item.Seed = seed;
            item.MinimumRandomLines = 1000;
            item.Regenerate = [pick](SplitMix64& random, std::size_t)
            {
                float left = pick(random);
                float right = random.Below(4) == 0 ? -left : pick(random);
                return Inputs{Field::Float(left), Field::Float(right)};
            };
            item.Compute = [function](const GoldenLine& line)
            {
                return Outputs{Field::Float(function(Field::ToFloat(line.Inputs[0]), Field::ToFloat(line.Inputs[1])))};
            };
            return item;
        }
    }

    TEST_SUITE("ValuesSpec")
    {
        TEST_CASE("ReadsAFloatAsDotNetDoes")
        {
            ValuesItem item;
            item.Name = "parse_float";
            item.Seed = 104;
            item.MinimumRandomLines = 1000;
            item.Regenerate = [](SplitMix64& random, std::size_t index)
            { return Inputs{Field::Text(RandomFloatText(random, index))}; };
            item.Compute = [](const GoldenLine& line)
            {
                float value = 1.0f;
                bool isRead = TryParseInvariantFloat(Field::ToText(line.Inputs[0]), value);
                return Outputs{Field::Bool(isRead), Field::Float(value)};
            };
            CheckValues(item);
        }

        TEST_CASE("ReadsAnIntAsDotNetDoes")
        {
            ValuesItem item;
            item.Name = "parse_int";
            item.Seed = 105;
            item.MinimumRandomLines = 1000;
            item.Regenerate = [](SplitMix64& random, std::size_t index)
            { return Inputs{Field::Text(RandomIntText(random, index))}; };
            item.Compute = [](const GoldenLine& line)
            {
                int value = 1;
                bool isRead = TryParseInvariantInt(Field::ToText(line.Inputs[0]), value);
                return Outputs{Field::Bool(isRead), Field::Int(value)};
            };
            CheckValues(item);
        }

        TEST_CASE("ReadsTrueAndFalseAsValueParsingDoes")
        {
            // ValueParsing.TryParseBool's rule: the text equals true or false under StringComparison.OrdinalIgnoreCase.
            ValuesItem item;
            item.Name = "parse_bool";
            item.Seed = 106;
            item.MinimumRandomLines = 1000;
            item.Regenerate = [](SplitMix64& random, std::size_t) { return Inputs{Field::Text(RandomBoolText(random))}; };
            item.Compute = [](const GoldenLine& line)
            {
                std::string text = Field::ToText(line.Inputs[0]);
                bool isRead = false;
                bool value = false;

                if (EqualsOrdinalIgnoreCase(text, "true"))
                {
                    isRead = true;
                    value = true;
                }
                else if (EqualsOrdinalIgnoreCase(text, "false"))
                {
                    isRead = true;
                }

                return Outputs{Field::Bool(isRead), Field::Bool(value)};
            };
            CheckValues(item);
        }

        TEST_CASE("DecodesUtf8AsDotNetDoes")
        {
            ValuesItem item;
            item.Name = "utf8_decode";
            item.Seed = 107;
            item.MinimumRandomLines = 1000;
            item.Regenerate = [](SplitMix64& random, std::size_t)
            { return Inputs{Field::Text(random.Tokens(ByteTokens, 0, 8))}; };
            item.Compute = [](const GoldenLine& line)
            {
                Outputs units;
                std::string text = Field::ToText(line.Inputs[0]);
                Utf16Reader reader(text);

                while (reader.MoveNext())
                {
                    units.push_back(Field::Unit(reader.GetCurrent()));
                }

                return units;
            };
            CheckValues(item);
        }

        TEST_CASE("TrimsWhiteSpaceAsDotNetDoes")
        {
            ValuesItem item;
            item.Name = "trim";
            item.Seed = 108;
            item.MinimumRandomLines = 1000;
            item.Regenerate = [](SplitMix64& random, std::size_t)
            { return Inputs{Field::Text(random.Tokens(TrimTokens, 0, 6))}; };
            item.Compute = [](const GoldenLine& line)
            {
                Outputs outputs;

                if (StartsWith(line.Name, "block."))
                {
                    std::uint32_t block = Field::ToHex(line.Inputs[0]);

                    for (std::uint32_t low = 0; low <= 0xFF; low++)
                    {
                        char16_t unit = static_cast<char16_t>((block << 8) | low);

                        if (unit >= 0xD800 && unit <= 0xDFFF)
                        {
                            outputs.push_back("-");
                            continue;
                        }

                        std::string character = Field::Utf8(unit);
                        outputs.push_back(Field::Bool(TrimWhiteSpace(character + "x") == "x") +
                                          Field::Bool(TrimWhiteSpace("x" + character) == "x"));
                    }

                    return outputs;
                }

                std::string text = Field::ToText(line.Inputs[0]);
                outputs.push_back(Field::Text(Field::Redecode(TrimWhiteSpace(text))));
                return outputs;
            };
            CheckValues(item);
        }

        TEST_CASE("LowersEachCodeUnitAsDotNetDoesWithinItsRecordedLimit")
        {
            ValuesItem item;
            item.Name = "lower_invariant";
            item.Compute = [](const GoldenLine& line)
            {
                Outputs outputs;
                std::uint32_t block = Field::ToHex(line.Inputs[0]);

                for (std::uint32_t low = 0; low <= 0xFF; low++)
                {
                    outputs.push_back(Field::Unit(ToLowerInvariant(static_cast<char16_t>((block << 8) | low))));
                }

                return outputs;
            };

            // The recorded limit: a capital beyond Latin-1 is not lowered. These blocks of 256 code units hold such
            // capitals, and in them a code unit may differ only by being one, left as it is where .NET lowers it.
            item.LimitLines = {
                "block.01", "block.02", "block.03", "block.04", "block.05", "block.10", "block.13", "block.1c",
                "block.1e", "block.1f", "block.21", "block.24", "block.2c", "block.a6", "block.a7", "block.ff",
            };
            item.IsLimitDifference = [](const GoldenLine& line, std::size_t output, const std::string& actual)
            {
                std::uint32_t unit = (Field::ToHex(line.Inputs[0]) << 8) | static_cast<std::uint32_t>(output);
                return unit > 0xFF && actual == Field::Unit(static_cast<char16_t>(unit));
            };
            CheckValues(item);
        }

        TEST_CASE("ComparesIgnoringCaseAsDotNetDoesWithinItsRecordedLimit")
        {
            ValuesItem item;
            item.Name = "equals_ignore_case";
            item.Seed = 109;
            item.MinimumRandomLines = 1000;
            item.Regenerate = [](SplitMix64& random, std::size_t) { return RandomCasePair(random); };
            item.Compute = [](const GoldenLine& line)
            {
                Outputs outputs;

                if (StartsWith(line.Name, "latin1."))
                {
                    std::string left = Field::Utf8(static_cast<char16_t>(Field::ToHex(line.Inputs[0])));

                    for (char16_t right = 0; right <= 0xFF; right++)
                    {
                        outputs.push_back(Field::Bool(EqualsOrdinalIgnoreCase(left, Field::Utf8(right))));
                    }

                    return outputs;
                }

                if (StartsWith(line.Name, "partners."))
                {
                    for (const std::string& partners : line.Inputs)
                    {
                        std::string unit = Field::Utf8(static_cast<char16_t>(Field::ToHex(partners.substr(0, 4))));
                        std::string upper = Field::Utf8(static_cast<char16_t>(Field::ToHex(partners.substr(5, 4))));
                        std::string lower = Field::Utf8(static_cast<char16_t>(Field::ToHex(partners.substr(10, 4))));
                        outputs.push_back(Field::Bool(EqualsOrdinalIgnoreCase(unit, upper)) +
                                          Field::Bool(EqualsOrdinalIgnoreCase(unit, lower)));
                    }

                    return outputs;
                }

                outputs.push_back(Field::Bool(
                    EqualsOrdinalIgnoreCase(Field::ToText(line.Inputs[0]), Field::ToText(line.Inputs[1]))));
                return outputs;
            };

            // The recorded limit: case partners beyond Latin-1 are not matched. A listed line may differ only where .NET
            // calls two texts equal, the port does not, and a character beyond Latin-1 is involved. The partners lines are
            // the blocks of 256 code units with such case partners; partners.00 is here for U+00B5 and U+00FF, Latin-1
            // small letters whose capitals, U+039C and U+0178, lie beyond it. The pairs are U+00FF against U+0178, U+00B5
            // against U+03BC and U+039C, a Greek word against itself lowered, and U+10400 against U+10428.
            item.LimitLines = {
                "partners.00", "partners.01", "partners.02", "partners.03", "partners.04", "partners.05", "partners.10",
                "partners.13", "partners.1c", "partners.1d", "partners.1e", "partners.1f", "partners.21", "partners.24",
                "partners.2c", "partners.2d", "partners.a6", "partners.a7", "partners.ab", "partners.ff", "pair.8",
                "pair.9", "pair.10", "pair.16", "pair.17",
            };
            item.IsLimitDifference = [](const GoldenLine& line, std::size_t output, const std::string& actual)
            {
                if (StartsWith(line.Name, "partners."))
                {
                    const std::string& partners = line.Inputs[output];
                    std::uint32_t unit = Field::ToHex(partners.substr(0, 4));
                    std::uint32_t upper = Field::ToHex(partners.substr(5, 4));
                    std::uint32_t lower = Field::ToHex(partners.substr(10, 4));
                    const std::string& expected = line.Outputs[output];
                    bool upperIsLimit = expected[0] == actual[0] || (expected[0] == '1' && (unit > 0xFF || upper > 0xFF));
                    bool lowerIsLimit = expected[1] == actual[1] || (expected[1] == '1' && (unit > 0xFF || lower > 0xFF));
                    return upperIsLimit && lowerIsLimit;
                }

                return line.Outputs[output] == "1" && actual == "0" &&
                       (HasUnitBeyondLatin1(Field::ToText(line.Inputs[0])) ||
                        HasUnitBeyondLatin1(Field::ToText(line.Inputs[1])));
            };
            CheckValues(item);
        }

        TEST_CASE("HashesTextAsDotNetDoesWithinItsRecordedLimit")
        {
            ValuesItem item;
            item.Name = "hash";
            item.Seed = 110;
            item.MinimumRandomLines = 1000;
            item.Regenerate = [](SplitMix64& random, std::size_t index)
            { return Inputs{Field::Text(RegisteredPrefix + random.Tokens(index < 3000 ? ByteTokens : HashTokens, 0, 8))}; };
            item.Compute = [](const GoldenLine& line)
            { return Outputs{Field::Hash(Strings::AiStringTable::Register(Field::ToText(line.Inputs[0])))}; };

            // The recorded limit: text holding a capital beyond Latin-1 hashes as if that capital were lower case only in
            // .NET. DotNetValues writes these lines on purpose, to show the limit is still the one recorded.
            item.LimitLines = {
                "limit.greek", "limit.cyrillic", "limit.a.macron", "limit.y.diaeresis", "limit.kelvin", "limit.sharp.s",
                "limit.roman.numeral",
            };
            item.IsLimitDifference = [](const GoldenLine& line, std::size_t, const std::string&)
            { return HasUnitBeyondLatin1(Field::ToText(line.Inputs[0])); };
            CheckValues(item);
        }

        TEST_CASE("TakesTheLargerAsMathFMaxDoes")
        {
            CheckValues(BinaryItem("math_max", 111, PickAnyFloat, Max));
        }

        TEST_CASE("TakesTheSmallerAsMathFMinDoes")
        {
            // std::min differs from MathF.Min for NaN and signed zeros, which this item found; the port calls Porting::Min.
            CheckValues(BinaryItem("math_min", 112, PickAnyFloat, Min));
        }

        TEST_CASE("TakesTheMagnitudeAsMathFAbsDoes")
        {
            CheckValues(UnaryItem("math_abs", 113, PickAnyFloat, [](float value) { return std::abs(value); }));
        }

        TEST_CASE("TakesTheSquareRootAsMathFSqrtDoes")
        {
            CheckValues(UnaryItem("math_sqrt", 114, PickAnyFloat, [](float value) { return std::sqrt(value); }));
        }

        TEST_CASE("ClampsAFloatAsMathClampDoes")
        {
            ValuesItem item;
            item.Name = "math_clamp_float";
            item.Seed = 115;
            item.MinimumRandomLines = 1000;
            item.Regenerate = [](SplitMix64& random, std::size_t)
            {
                float value = random.PickFloat();
                float minimum = random.PickFloat();
                float maximum = random.PickFloat();

                if (minimum > maximum)
                {
                    std::swap(minimum, maximum);
                }

                return Inputs{Field::Float(value), Field::Float(minimum), Field::Float(maximum)};
            };
            item.Compute = [](const GoldenLine& line)
            {
                return Outputs{Field::Float(std::clamp(Field::ToFloat(line.Inputs[0]), Field::ToFloat(line.Inputs[1]),
                                                       Field::ToFloat(line.Inputs[2])))};
            };
            CheckValues(item);
        }

        TEST_CASE("ClampsAnIntAsMathClampDoes")
        {
            ValuesItem item;
            item.Name = "math_clamp_int";
            item.Seed = 116;
            item.MinimumRandomLines = 1000;
            item.Regenerate = [](SplitMix64& random, std::size_t)
            {
                int value = random.PickInt();
                int minimum = random.PickInt();
                int maximum = random.PickInt();

                if (minimum > maximum)
                {
                    std::swap(minimum, maximum);
                }

                return Inputs{Field::Int(value), Field::Int(minimum), Field::Int(maximum)};
            };
            item.Compute = [](const GoldenLine& line)
            {
                return Outputs{Field::Int(std::clamp(Field::ToInt(line.Inputs[0]), Field::ToInt(line.Inputs[1]),
                                                     Field::ToInt(line.Inputs[2])))};
            };
            CheckValues(item);
        }

        TEST_CASE("TakesTheSineAsMathFSinDoes")
        {
            CheckValues(UnaryItem("math_sin", 117, PickAngle, [](float value) { return std::sin(value); }));
        }

        TEST_CASE("TakesTheCosineAsMathFCosDoes")
        {
            CheckValues(UnaryItem("math_cos", 118, PickAngle, [](float value) { return std::cos(value); }));
        }

        TEST_CASE("TakesTheArcsineAsMathFAsinDoes")
        {
            CheckValues(UnaryItem("math_asin", 119, PickSine, [](float value) { return std::asin(value); }));
        }

        TEST_CASE("TakesTheArctangentAsMathFAtan2Does")
        {
            CheckValues(BinaryItem("math_atan2", 120, PickCoordinate, [](float y, float x) { return std::atan2(y, x); }));
        }

        TEST_CASE("HoldsPiAsMathFDoes")
        {
            ValuesItem item;
            item.Name = "math_constants";
            item.Compute = [](const GoldenLine&) { return Outputs{Field::Float(std::numbers::pi_v<float>)}; };
            CheckValues(item);
        }

        TEST_CASE("ComparesAndHashesAFloatAsDotNetDoes")
        {
            ValuesItem item;
            item.Name = "float_equals_hash";
            item.Seed = 121;
            item.MinimumRandomLines = 1000;
            item.Regenerate = [](SplitMix64& random, std::size_t)
            {
                float left = random.PickFloat();
                std::uint32_t roll = random.Below(3);
                float right = roll == 0 ? left : roll == 1 ? -left : random.PickFloat();
                return Inputs{Field::Float(left), Field::Float(right)};
            };
            item.Compute = [](const GoldenLine& line)
            {
                float left = Field::ToFloat(line.Inputs[0]);
                float right = Field::ToFloat(line.Inputs[1]);
                return Outputs{Field::Bool(Equals(left, right)), Field::Int(GetHashCode(left))};
            };
            CheckValues(item);
        }

        TEST_CASE("ComparesAndHashesADoubleAsDotNetDoes")
        {
            ValuesItem item;
            item.Name = "double_equals_hash";
            item.Seed = 122;
            item.MinimumRandomLines = 1000;
            item.Regenerate = [](SplitMix64& random, std::size_t)
            {
                double left = random.PickDouble();
                std::uint32_t roll = random.Below(3);
                double right = roll == 0 ? left : roll == 1 ? -left : random.PickDouble();
                return Inputs{Field::Double(left), Field::Double(right)};
            };
            item.Compute = [](const GoldenLine& line)
            {
                double left = Field::ToDouble(line.Inputs[0]);
                double right = Field::ToDouble(line.Inputs[1]);
                return Outputs{Field::Bool(Equals(left, right)), Field::Int(GetHashCode(left))};
            };
            CheckValues(item);
        }

        TEST_CASE("ConvertsAFloatToAnIntAsDotNetDoes")
        {
            ValuesItem item;
            item.Name = "float_to_int";
            item.Seed = 123;
            item.MinimumRandomLines = 1000;
            item.Regenerate = [](SplitMix64& random, std::size_t)
            {
                float value = random.Below(2) == 0 ? random.PickFloat()
                                                   : static_cast<float>((random.Unit() * 2 - 1) * 4294967296.0);
                return Inputs{Field::Float(value)};
            };
            item.Compute = [](const GoldenLine& line)
            { return Outputs{Field::Int(SaturatingToInt(Field::ToFloat(line.Inputs[0])))}; };
            CheckValues(item);
        }

        TEST_CASE("ConvertsADoubleToAFloatAsDotNetDoes")
        {
            ValuesItem item;
            item.Name = "double_to_float";
            item.Seed = 124;
            item.MinimumRandomLines = 1000;
            item.Regenerate = [](SplitMix64& random, std::size_t) { return Inputs{Field::Double(random.PickDouble())}; };
            item.Compute = [](const GoldenLine& line)
            { return Outputs{Field::Float(static_cast<float>(Field::ToDouble(line.Inputs[0])))}; };
            CheckValues(item);
        }

        TEST_CASE("CastsAndClampsAFixedValueAsFixedRandomSourceDoes")
        {
            ValuesItem item;
            item.Name = "fixed_random_source";
            item.Seed = 125;
            item.MinimumRandomLines = 1000;
            item.Regenerate = [](SplitMix64& random, std::size_t)
            {
                float value = random.Below(2) == 0 ? random.PickFloat()
                                                   : static_cast<float>((random.Unit() * 2 - 1) * 20);
                int maximum = random.Below(2) == 0 ? static_cast<int>(random.Below(30)) : random.PickInt() & 2147483647;
                int rangeMinimum = random.Below(2) == 0 ? static_cast<int>(random.Below(41)) - 20 : random.PickInt();
                int rangeMaximum = random.Below(2) == 0 ? static_cast<int>(random.Below(41)) - 20 : random.PickInt();

                if (rangeMinimum > rangeMaximum)
                {
                    std::swap(rangeMinimum, rangeMaximum);
                }

                return Inputs{Field::Float(value), Field::Int(maximum), Field::Int(rangeMinimum), Field::Int(rangeMaximum)};
            };
            item.Compute = [](const GoldenLine& line)
            {
                Services::Random::FixedRandomSource source(Field::ToFloat(line.Inputs[0]));
                return Outputs{Field::Float(source.NextFloat()), Field::Int(source.NextInt()),
                               Field::Int(source.NextInt(Field::ToInt(line.Inputs[1]))),
                               Field::Int(source.NextInt(Field::ToInt(line.Inputs[2]), Field::ToInt(line.Inputs[3])))};
            };
            CheckValues(item);
        }

        TEST_CASE("RunsTheXoshiroSourceAsDotNetDoes")
        {
            ValuesItem item;
            item.Name = "xoshiro";
            item.Seed = 126;
            item.MinimumRandomLines = 1000;
            item.Regenerate = [](SplitMix64& random, std::size_t) { return Inputs{Field::Int(random.PickInt())}; };
            item.Compute = [](const GoldenLine& line)
            {
                Services::Random::Xoshiro128RandomSource source(Field::ToInt(line.Inputs[0]));
                Outputs outputs{Field::Int(source.GetSeed())};

                for (int draw = 0; draw < 8; draw++)
                {
                    outputs.push_back(Field::Float(source.NextFloat()));
                }

                for (int draw = 0; draw < 4; draw++)
                {
                    outputs.push_back(Field::Int(source.NextInt()));
                }

                for (int maximum : Maxima)
                {
                    outputs.push_back(Field::Int(source.NextInt(maximum)));
                }

                for (const Range& range : Ranges)
                {
                    outputs.push_back(Field::Int(source.NextInt(range.Minimum, range.Maximum)));
                }

                for (int draw = 0; draw < 4; draw++)
                {
                    outputs.push_back(Field::Float(source.NextFloat()));
                }

                return outputs;
            };
            CheckValues(item);
        }

        TEST_CASE("DerivesSeedsAsDotNetDoes")
        {
            ValuesItem item;
            item.Name = "derive_seed";
            item.Seed = 127;
            item.MinimumRandomLines = 1000;
            item.Regenerate = [](SplitMix64& random, std::size_t)
            {
                int seed = random.PickInt();
                return Inputs{Field::Int(seed), Field::Text(RegisteredPrefix + random.Tokens(NameTokens, 0, 8))};
            };
            item.Compute = [](const GoldenLine& line)
            {
                Strings::AiString name(Field::ToText(line.Inputs[1]));
                return Outputs{
                    Field::Int(Services::Random::Xoshiro128RandomSource::DeriveSeed(Field::ToInt(line.Inputs[0]), name))};
            };
            CheckValues(item);
        }

        TEST_CASE("ReadsADocumentAsTheReaderOverXDocumentParseDoes")
        {
            // A read gives whether it succeeded, every entry it logged, cut after Gaia's words where the parser's
            // sentence follows, and the tree, which shows that the C++ refuses what .NET refuses at the same line.
            ValuesItem item;
            item.Name = "xml_read";
            item.Seed = 201;
            item.MinimumRandomLines = 6000;
            item.Regenerate = [](SplitMix64& random, std::size_t index)
            { return Inputs{Field::Text(RandomXmlDocument(random, index))}; };
            item.Compute = [](const GoldenLine& line)
            {
                XmlRecordingSink sink;
                Specifications::XmlSpecificationReader reader(sink);
                std::shared_ptr<Specifications::SpecificationNode> root;
                bool wasRead = reader.TryRead(Field::ToText(line.Inputs[0]), "doc.xml", root);
                Outputs outputs{Field::Bool(wasRead), Field::Int(static_cast<int>(sink.Entries.size()))};

                for (const std::string& entry : sink.Entries)
                {
                    outputs.push_back(Field::Text(GaiasWords(entry)));
                }

                if (root != nullptr)
                {
                    DumpXmlTree(*root, 0, outputs);
                }

                return outputs;
            };
            CheckValues(item);
        }

        TEST_CASE("WritesATreeAsTheWriterDoes")
        {
            ValuesItem item;
            item.Name = "xml_write";
            item.Seed = 202;
            item.MinimumRandomLines = 6000;
            item.Regenerate = [](SplitMix64& random, std::size_t index)
            { return Inputs{Field::Text(RandomXmlDocument(random, index))}; };
            item.Compute = [](const GoldenLine& line)
            {
                XmlRecordingSink sink;
                Specifications::XmlSpecificationReader reader(sink);
                std::shared_ptr<Specifications::SpecificationNode> root;

                if (!reader.TryRead(Field::ToText(line.Inputs[0]), "doc.xml", root))
                {
                    return Outputs{"refused"};
                }

                std::unordered_map<const Specifications::SpecificationNode*, int> lineByNode;
                std::string written = Specifications::XmlSpecificationWriter().Write(*root, lineByNode);
                Outputs outputs{Field::Text(written)};
                XmlWrittenLines(*root, lineByNode, outputs);
                return outputs;
            };
            CheckValues(item);
        }
    }
}

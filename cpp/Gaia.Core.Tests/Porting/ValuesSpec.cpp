// Port only: this file has no C# twin. It is the C++ half of the values check: for every place the port stands in for
// a .NET library call, it reads what cpp/Reference/DotNetValues wrote .NET 10 giving, computes the same values with
// the port's own code, and requires every line to come out the same.
//
// An item is one test here, one function in DotNetValues and one file under Golden/values. Every line must match.

#include <doctest.h>

#include "Porting/ValuesGolden.h"

#include <Actions/SubreasonerCompletion.h>
#include <Considerations/BooleanOperator.h>
#include <Considerations/RankOperator.h>
#include <DataStores/DataStoreValueType.h>
#include <Porting/EnumerationEntry.h>
#include <Porting/EnumerationNames.h>
#include <Porting/Invariant.h>
#include <Porting/NumberParsing.h>
#include <Porting/Numbers.h>
#include <Porting/Utf16.h>
#include <Porting/XmlCharacters.h>
#include <Services/Log/ILogSink.h>
#include <Services/Log/LogSeverity.h>
#include <Services/Random/FixedRandomSource.h>
#include <Services/Random/Xoshiro128RandomSource.h>
#include <Spatial/Vector2.h>
#include <Spatial/Vector3.h>
#include <Specifications/EnumerationTable.h>
#include <Specifications/SpecificationNode.h>
#include <Specifications/ValueParsing.h>
#include <Specifications/XmlSpecificationReader.h>
#include <Specifications/XmlSpecificationWriter.h>
#include <Strings/AiString.h>
#include <Strings/AiStringTable.h>

#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>
#include <cstdint>
#include <map>
#include <numbers>
#include <string>
#include <memory>
#include <string_view>
#include <type_traits>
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

        /// <summary>The letters whose mappings are unusual, case partners in pairs, as in DotNetValues.</summary>
        const std::vector<std::string> WideCaseTokens = {
            "\xC4\xB0", "i", "\xC4\xB1", "I", "\xC5\xBF", "s", "\xC5\xBF", "S", "\xC2\xB5", "\xCE\xBC", "\xC2\xB5",
            "\xCE\x9C", "\xC3\xBF", "\xC5\xB8", "\xE2\x84\xAA", "k", "\xE2\x84\xAA", "K", "\xE1\xBA\x9E", "\xC3\x9F",
            "\xCF\x83", "\xCE\xA3", "\xCF\x82", "\xCE\xA3", "\xCF\x82", "\xCF\x83", "\xE1\x8E\xA0", "\xEA\xAD\xB0",
            "\xF0\x90\x90\x80", "\xF0\x90\x90\xA8", "\xE1\xB2\x90", "\xE1\x83\x90", "\xC7\x85", "\xC7\x86",
            "\xEA\x9F\x8B", "\xC9\xA4", "\xF0\x90\xB5\x90", "\xF0\x90\xB5\xB0", "\xE2\x84\xA6", "\xCF\x89",
        };

        constexpr int PartnerOffsets[] = {
            1, -1, 32, -32, 34, -34, 40, -40, 48, -48, 64, -64, 80, -80, 0xBC0, -0xBC0, 0x1C60, -0x1C60, 0x97D0, -0x97D0,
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

        /// <summary>The code point a value counts to, counting past the surrogates.</summary>
        char32_t SkipSurrogates(std::uint32_t value)
        {
            return value < 0xD800 ? value : value + 0x800;
        }

        /// <summary>
        ///     A code point that is not a surrogate, in equal shares from the whole range, from the Basic Multilingual
        ///     Plane, and from U+10400 to U+1E95F.
        /// </summary>
        char32_t RandomScalar(SplitMix64& random)
        {
            switch (random.Below(3))
            {
            case 0:
                return SkipSurrogates(random.Below(0x110000 - 0x800));
            case 1:
                return SkipSurrogates(random.Below(0x10000 - 0x800));
            default:
                return 0x10400 + random.Below(0x1E960 - 0x10400);
            }
        }

        bool IsScalar(long long value)
        {
            return value >= 0 && value <= 0x10FFFF && (value < 0xD800 || value > 0xDFFF);
        }

        /// <summary>A text of letters from anywhere in Unicode, and beside it the same text, each letter kept or swapped.</summary>
        Inputs RandomWidePair(SplitMix64& random)
        {
            std::uint32_t count = 1 + random.Below(4);
            std::string left;
            std::string right;

            for (std::uint32_t position = 0; position < count; position++)
            {
                if (random.Below(2) == 0)
                {
                    std::size_t token = random.Below(static_cast<std::uint32_t>(WideCaseTokens.size()));
                    left += WideCaseTokens[token];
                    right += WideCaseTokens[random.Below(4) == 0 ? token : token ^ 1u];
                    continue;
                }

                char32_t scalar = RandomScalar(random);
                long long partner = static_cast<long long>(scalar) + random.Pick(PartnerOffsets);
                left += Field::ScalarUtf8(scalar);
                right += Field::ScalarUtf8(random.Below(4) == 0 || !IsScalar(partner) ? scalar
                                                                                        : static_cast<char32_t>(partner));
            }

            return {Field::Text(left), Field::Text(right)};
        }

        /// <summary>A text of up to eight letters, each one of the unusual letters or a random code point.</summary>
        std::string RandomWideText(SplitMix64& random)
        {
            std::uint32_t count = random.Below(9);
            std::string text;

            for (std::uint32_t position = 0; position < count; position++)
            {
                text += random.Below(2) == 0 ? random.Pick(WideCaseTokens) : Field::ScalarUtf8(RandomScalar(random));
            }

            return text;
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

        // The enums DotNetValues' SpecificationValues declares to reach every ordering rule of Enum.GetNames and every
        // problem EnumerationTable finds, each with its table of names in declaration order.

        /// <summary>Out of order, with a value two names share, a negative value and the int range's edges.</summary>
        enum class Scrambled
        {
            C = 3,
            A = 1,
            Negative = -1,
            B = 2,
            AliasOfB = 2,
            Zero = 0,
            Largest = 2147483647,
            Smallest = -2147483647 - 1,
        };

        inline constexpr std::array<EnumerationEntry<Scrambled>, 8> ScrambledNames{{
            {Scrambled::C, "C"},
            {Scrambled::A, "A"},
            {Scrambled::Negative, "Negative"},
            {Scrambled::B, "B"},
            {Scrambled::AliasOfB, "AliasOfB"},
            {Scrambled::Zero, "Zero"},
            {Scrambled::Largest, "Largest"},
            {Scrambled::Smallest, "Smallest"},
        }};

        constexpr EnumerationDefinition<Scrambled, 8> DescribeEnumeration(Scrambled)
        {
            return {"Scrambled", false, ScrambledNames};
        }

        /// <summary>Out of order over a long, so its values are read as a ulong.</summary>
        enum class Wide : long long
        {
            Far = -9223372036854775807LL - 1,
            Near = 1,
            Middle = -5,
            Zero = 0,
            Top = 9223372036854775807LL,
        };

        inline constexpr std::array<EnumerationEntry<Wide>, 5> WideNames{{
            {Wide::Far, "Far"},
            {Wide::Near, "Near"},
            {Wide::Middle, "Middle"},
            {Wide::Zero, "Zero"},
            {Wide::Top, "Top"},
        }};

        constexpr EnumerationDefinition<Wide, 5> DescribeEnumeration(Wide)
        {
            return {"Wide", false, WideNames};
        }

        /// <summary>Out of order over an sbyte, so its values are read as a byte.</summary>
        enum class Narrow : signed char
        {
            Low = -128,
            High = 127,
            Zero = 0,
            MinusOne = -1,
        };

        inline constexpr std::array<EnumerationEntry<Narrow>, 4> NarrowNames{{
            {Narrow::Low, "Low"},
            {Narrow::High, "High"},
            {Narrow::Zero, "Zero"},
            {Narrow::MinusOne, "MinusOne"},
        }};

        constexpr EnumerationDefinition<Narrow, 4> DescribeEnumeration(Narrow)
        {
            return {"Narrow", false, NarrowNames};
        }

        /// <summary>Twenty members out of order, eighteen sharing one value, more than the sort orders by insertion.</summary>
        enum class Crowded
        {
            A = 5,
            B = 1,
            C = 1,
            D = 1,
            E = 1,
            F = 1,
            G = 1,
            H = 1,
            I = 1,
            J = 1,
            K = 1,
            L = 1,
            M = 1,
            N = 1,
            O = 1,
            P = 1,
            Q = 1,
            R = 1,
            S = 0,
            T = 1,
        };

        inline constexpr std::array<EnumerationEntry<Crowded>, 20> CrowdedNames{{
            {Crowded::A, "A"}, {Crowded::B, "B"}, {Crowded::C, "C"}, {Crowded::D, "D"}, {Crowded::E, "E"},
            {Crowded::F, "F"}, {Crowded::G, "G"}, {Crowded::H, "H"}, {Crowded::I, "I"}, {Crowded::J, "J"},
            {Crowded::K, "K"}, {Crowded::L, "L"}, {Crowded::M, "M"}, {Crowded::N, "N"}, {Crowded::O, "O"},
            {Crowded::P, "P"}, {Crowded::Q, "Q"}, {Crowded::R, "R"}, {Crowded::S, "S"}, {Crowded::T, "T"},
        }};

        constexpr EnumerationDefinition<Crowded, 20> DescribeEnumeration(Crowded)
        {
            return {"Crowded", false, CrowdedNames};
        }

        /// <summary>A Flags enum, which a file cannot name member by member.</summary>
        enum class Marks
        {
            None = 0,
            Red = 1,
            Blue = 2,
        };

        inline constexpr std::array<EnumerationEntry<Marks>, 3> MarksNames{{
            {Marks::None, "None"},
            {Marks::Red, "Red"},
            {Marks::Blue, "Blue"},
        }};

        constexpr EnumerationDefinition<Marks, 3> DescribeEnumeration(Marks)
        {
            return {"Marks", true, MarksNames};
        }

        /// <summary>An enum with no members.</summary>
        enum class Hollow
        {
        };

        inline constexpr std::array<EnumerationEntry<Hollow>, 0> HollowNames{};

        constexpr EnumerationDefinition<Hollow, 0> DescribeEnumeration(Hollow)
        {
            return {"Hollow", false, HollowNames};
        }

        /// <summary>Two members whose names differ only in casing.</summary>
        enum class Twins
        {
            Alpha,
            Beta,
            ALPHA,
        };

        inline constexpr std::array<EnumerationEntry<Twins>, 3> TwinsNames{{
            {Twins::Alpha, "Alpha"},
            {Twins::Beta, "Beta"},
            {Twins::ALPHA, "ALPHA"},
        }};

        constexpr EnumerationDefinition<Twins, 3> DescribeEnumeration(Twins)
        {
            return {"Twins", false, TwinsNames};
        }

        /// <summary>
        ///     Two members whose names differ only in the casing of Greek letters, a final sigma among them. C++ names the
        ///     enumerators in ASCII, and the table spells them as the C# declares them.
        /// </summary>
        enum class GreekTwins
        {
            Sofias,
            Beta,
            SOFIAS,
        };

        inline constexpr std::array<EnumerationEntry<GreekTwins>, 3> GreekTwinsNames{{
            {GreekTwins::Sofias, "\xCF\x83\xCE\xBF\xCF\x86\xCE\xAF\xCE\xB1\xCF\x82"},
            {GreekTwins::Beta, "Beta"},
            {GreekTwins::SOFIAS, "\xCE\xA3\xCE\x9F\xCE\xA6\xCE\x8A\xCE\x91\xCE\xA3"},
        }};

        constexpr EnumerationDefinition<GreekTwins, 3> DescribeEnumeration(GreekTwins)
        {
            return {"GreekTwins", false, GreekTwinsNames};
        }

        /// <summary>
        ///     Members whose names lowering joins and .NET's ordinal casing keeps apart: the Kelvin sign beside K, and the
        ///     dotless i beside I. C++ names the enumerators in ASCII, and the table spells them as the C# declares them.
        /// </summary>
        enum class Apart
        {
            Kelvin,
            KelvinSign,
            Int,
            DotlessInt,
        };

        inline constexpr std::array<EnumerationEntry<Apart>, 4> ApartNames{{
            {Apart::Kelvin, "Kelvin"},
            {Apart::KelvinSign, "\xE2\x84\xAA" "elvin"},
            {Apart::Int, "Int"},
            {Apart::DotlessInt, "\xC4\xB1nt"},
        }};

        constexpr EnumerationDefinition<Apart, 4> DescribeEnumeration(Apart)
        {
            return {"Apart", false, ApartNames};
        }

        /// <summary>One member, which the expected names list alone.</summary>
        enum class Lone
        {
            Only,
        };

        inline constexpr std::array<EnumerationEntry<Lone>, 1> LoneNames{{
            {Lone::Only, "Only"},
        }};

        constexpr EnumerationDefinition<Lone, 1> DescribeEnumeration(Lone)
        {
            return {"Lone", false, LoneNames};
        }

        /// <summary>Two members, which the expected names join with "or" alone.</summary>
        enum class Pair
        {
            Yes,
            No,
        };

        inline constexpr std::array<EnumerationEntry<Pair>, 2> PairNames{{
            {Pair::Yes, "Yes"},
            {Pair::No, "No"},
        }};

        constexpr EnumerationDefinition<Pair, 2> DescribeEnumeration(Pair)
        {
            return {"Pair", false, PairNames};
        }

        /// <summary>An enum value as Convert.ToInt64 gives it, in decimal.</summary>
        template <typename TEnum>
        std::string EnumValueText(TEnum value)
        {
            return std::to_string(static_cast<long long>(static_cast<std::underlying_type_t<TEnum>>(value)));
        }

        /// <summary>Enum.GetNames and Enum.GetValues: the count, then each name and its value.</summary>
        template <typename TEnum>
        Outputs EnumNamesOutputs()
        {
            std::vector<std::string> names = GetEnumNames(DescribeEnumeration(TEnum{}));
            std::vector<TEnum> values = GetEnumValues(DescribeEnumeration(TEnum{}));
            Outputs outputs{Field::Int(static_cast<int>(names.size()))};

            for (std::size_t index = 0; index < names.size(); index++)
            {
                outputs.push_back(Field::Text(names[index]));
                outputs.push_back(EnumValueText(values[index]));
            }

            return outputs;
        }

        /// <summary>EnumerationTable.Build: its names and values, its expected names, and its problem.</summary>
        template <typename TEnum>
        Outputs EnumTableOutputs()
        {
            Specifications::EnumerationTable<TEnum> table = Specifications::EnumerationTable<TEnum>::Build();
            Outputs outputs{Field::Int(static_cast<int>(table.GetNames().size()))};

            for (std::size_t index = 0; index < table.GetNames().size(); index++)
            {
                outputs.push_back(Field::Text(table.GetNames()[index]));
                outputs.push_back(EnumValueText(table.GetValues()[index]));
            }

            outputs.push_back(Field::Text(table.GetExpected()));
            outputs.push_back(Field::Bool(table.GetProblem().has_value()));
            outputs.push_back(Field::Text(table.GetProblem().value_or("")));
            return outputs;
        }

        /// <summary>The port's ToString of each value Enum.GetValues gives.</summary>
        template <typename TEnum>
        Outputs EnumToStringOutputs()
        {
            Outputs outputs;

            for (TEnum value : GetEnumValues(DescribeEnumeration(TEnum{})))
            {
                outputs.push_back(Field::Text(ToString(value)));
            }

            return outputs;
        }

        /// <summary>What the enum_names item computes for one enum, by the kind of line; no ToString for a spec's enum.</summary>
        struct EnumComputes
        {
            Outputs (*Names)();
            Outputs (*Table)();
            Outputs (*ToString)();
        };

        /// <summary>What enum_names computes for an enum of the library, which has its ToString.</summary>
        template <typename TEnum>
        EnumComputes LibraryComputes()
        {
            return {EnumNamesOutputs<TEnum>, EnumTableOutputs<TEnum>, EnumToStringOutputs<TEnum>};
        }

        /// <summary>What enum_names computes for an enum declared above, which has no ToString.</summary>
        template <typename TEnum>
        EnumComputes DeclaredComputes()
        {
            return {EnumNamesOutputs<TEnum>, EnumTableOutputs<TEnum>, nullptr};
        }

        /// <summary>The enums of enum_names by their names, the library's with their ToString.</summary>
        const std::map<std::string, EnumComputes>& EnumComputesByName()
        {
            static const std::map<std::string, EnumComputes> computes = {
                {"LogSeverity", LibraryComputes<Services::Log::LogSeverity>()},
                {"DataStoreValueType", LibraryComputes<DataStores::DataStoreValueType>()},
                {"SubreasonerCompletion", LibraryComputes<Actions::SubreasonerCompletion>()},
                {"RankOperator", LibraryComputes<Considerations::RankOperator>()},
                {"BooleanOperator", LibraryComputes<Considerations::BooleanOperator>()},
                {"Scrambled", DeclaredComputes<Scrambled>()},
                {"Wide", DeclaredComputes<Wide>()},
                {"Narrow", DeclaredComputes<Narrow>()},
                {"Crowded", DeclaredComputes<Crowded>()},
                {"Marks", DeclaredComputes<Marks>()},
                {"Hollow", DeclaredComputes<Hollow>()},
                {"Twins", DeclaredComputes<Twins>()},
                {"Lone", DeclaredComputes<Lone>()},
                {"Pair", DeclaredComputes<Pair>()},
                {"GreekTwins", DeclaredComputes<GreekTwins>()},
                {"Apart", DeclaredComputes<Apart>()},
            };
            return computes;
        }

        // The token lists of SpecificationValues, byte for byte.

        const std::vector<std::string> TupleTokens = {
            "(", ")", ",", " ", "\t", "\xC2\xA0", "0", "1", "-2.5", "1e3", "NaN", "Infinity", ".", "+", "x", Nul, "((", "))",
        };

        const std::vector<std::string> TupleSpaces = {"", "", " ", "\t", "\xC2\xA0", "\n"};

        const std::vector<std::string> TupleNumbers = {
            "0", "-0", "1", "1.5", "-2", "+3", "1e3", "0.1", "3.4028235e38", "1e-45", "NaN", "-Infinity", "Infinity", "250",
        };

        const std::vector<std::vector<std::string>> ChoiceLists = {
            {"Bool", "Int", "Float", "String", "Vector3", "Rotation", "Entity", "EntityList"},
            {"a", "A", "b", "ab", "AB"},
            {"\xC3\x8F", "\xC3\xAF", "\xC3\xBF", "stra\xC3\x9F" "e", "\xC3\x89t\xC3\xA9"},
            {},
            {"", "x"},
            {"\xCE\xA3\xCE\xBF\xCF\x86\xCE\xAF\xCE\xB1\xCF\x82", "\xE2\x84\xAA" "elvin", "\xC4\xB0nt", "\xE1\x8E\xA0",
             "\xF0\x90\x90\x80", "\xE1\xB2\x90", "\xC7\x85"},
        };

        const std::vector<std::string> ChoiceTokens = {
            "a", "A", "b", "B", "in", "IN", "t", "T", "x", " ", Nul, "\xC5\xBF", "\xC4\xB1", "\xC4\xB0", "\xE2\x84\xAA",
            "\xC3\xAF", "\xC3\x8F", "\xC3\x9F", "\xE1\xBA\x9E", "\xC3\xBF", "\xC5\xB8", "Bool", "bool", "Entity", "List",
            "stra", "e", "\xCF\x83", "\xCE\xA3", "\xCF\x82", "\xE1\x8E\xA0", "\xEA\xAD\xB0",
            "\xF0\x90\x90\x80", "\xF0\x90\x90\xA8", "\xE1\xB2\x90", "\xE1\x83\x90", "elvin", "\xC7\x85", "\xC7\x86",
        };

        /// <summary>A code unit that is, half the time, in or beside the surrogates, and otherwise any.</summary>
        std::uint32_t RandomPairUnit(SplitMix64& random)
        {
            return random.Below(2) == 0 ? 0xD700 + random.Below(0x1A00) : random.Below(0x10000);
        }

        /// <summary>
        ///     A list of keys, a short one a quarter of the time, drawn from a range of one, two, three, eight or a
        ///     thousand values, or from every uint.
        /// </summary>
        std::vector<std::uint32_t> RandomKeys(SplitMix64& random)
        {
            std::uint32_t length = random.Below(4) == 0 ? random.Below(18) : random.Below(120);
            constexpr std::uint32_t ranges[] = {1, 2, 3, 8, 1000, 0};
            std::uint32_t range = random.Pick(ranges);
            std::vector<std::uint32_t> keys(length);

            for (std::uint32_t index = 0; index < length; index++)
            {
                keys[index] = range == 0 ? static_cast<std::uint32_t>(random.Next()) : random.Below(range);
            }

            return keys;
        }

        /// <summary>The keys as SpecificationValues writes them, in decimal joined by commas.</summary>
        std::string JoinKeys(const std::vector<std::uint32_t>& keys)
        {
            std::string text;

            for (std::size_t index = 0; index < keys.size(); index++)
            {
                text += (index == 0 ? "" : ",") + std::to_string(keys[index]);
            }

            return text;
        }

        /// <summary>
        ///     A tuple text: a quarter of the time any tokens, and otherwise numbers in parentheses, with commas and white
        ///     space between, as many as the reader takes three times in four and one to four otherwise. Each number is
        ///     half the time a plain one and otherwise drawn as the float reader's random texts are.
        /// </summary>
        std::string RandomTupleText(SplitMix64& random, std::size_t index, std::uint32_t partCount)
        {
            if (random.Below(4) == 0)
            {
                return random.Tokens(TupleTokens, 0, 12);
            }

            std::uint32_t count = random.Below(4) == 0 ? 1 + random.Below(4) : partCount;
            std::string text = random.Pick(TupleSpaces);
            text += '(';

            for (std::uint32_t part = 0; part < count; part++)
            {
                if (part > 0)
                {
                    text += ',';
                }

                text += random.Pick(TupleSpaces);
                text += random.Below(2) == 0 ? random.Pick(TupleNumbers) : RandomFloatText(random, index);
                text += random.Pick(TupleSpaces);
            }

            text += ')';
            text += random.Pick(TupleSpaces);
            return text;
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
                bool isRead = Specifications::ValueParsing::TryParseFloat(Field::ToText(line.Inputs[0]), value);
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
                bool isRead = Specifications::ValueParsing::TryParseInt(Field::ToText(line.Inputs[0]), value);
                return Outputs{Field::Bool(isRead), Field::Int(value)};
            };
            CheckValues(item);
        }

        TEST_CASE("ReadsTrueAndFalseAsValueParsingDoes")
        {
            ValuesItem item;
            item.Name = "parse_bool";
            item.Seed = 106;
            item.MinimumRandomLines = 1000;
            item.Regenerate = [](SplitMix64& random, std::size_t) { return Inputs{Field::Text(RandomBoolText(random))}; };
            item.Compute = [](const GoldenLine& line)
            {
                bool value = true;
                bool isRead = Specifications::ValueParsing::TryParseBool(Field::ToText(line.Inputs[0]), value);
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

        TEST_CASE("LowersEachCodeUnitAsDotNetDoes")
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
            CheckValues(item);
        }

        TEST_CASE("ComparesIgnoringCaseAsDotNetDoes")
        {
            ValuesItem item;
            item.Name = "equals_ignore_case";
            item.Seed = 109;
            item.MinimumRandomLines = 2000;
            item.Regenerate = [](SplitMix64& random, std::size_t index)
            { return index < 1000 ? RandomCasePair(random) : RandomWidePair(random); };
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

                // Each input is a code point and its partners, joined by dots, and each output one digit per partner.
                if (StartsWith(line.Name, "partners."))
                {
                    for (const std::string& partners : line.Inputs)
                    {
                        std::size_t end = partners.find('.');
                        std::string scalar = Field::ScalarUtf8(Field::ToHex(partners.substr(0, end)));
                        std::string digits;

                        while (end != std::string::npos)
                        {
                            std::size_t start = end + 1;
                            end = partners.find('.', start);
                            std::string partner = Field::ScalarUtf8(Field::ToHex(
                                partners.substr(start, end == std::string::npos ? std::string::npos : end - start)));
                            digits += Field::Bool(EqualsOrdinalIgnoreCase(scalar, partner));
                        }

                        outputs.push_back(digits);
                    }

                    return outputs;
                }

                outputs.push_back(Field::Bool(
                    EqualsOrdinalIgnoreCase(Field::ToText(line.Inputs[0]), Field::ToText(line.Inputs[1]))));
                return outputs;
            };
            CheckValues(item);
        }

        TEST_CASE("HashesTextAsDotNetDoes")
        {
            ValuesItem item;
            item.Name = "hash";
            item.Seed = 110;
            item.MinimumRandomLines = 1000;
            item.Regenerate = [](SplitMix64& random, std::size_t index)
            {
                std::string text = index < 3000   ? random.Tokens(ByteTokens, 0, 8)
                                   : index < 4000 ? random.Tokens(HashTokens, 0, 8)
                                                  : RandomWideText(random);
                return Inputs{Field::Text(RegisteredPrefix + text)};
            };
            item.Compute = [](const GoldenLine& line)
            {
                std::string text = Field::ToText(line.Inputs[0]);
                return Outputs{Field::Hash(Strings::AiStringTable::Register(text)),
                               Field::Int(Strings::AiString(text).GetHashCode())};
            };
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
            CheckValues(UnaryItem("math_abs", 113, PickAnyFloat, [](float value) { return Core::Porting::Abs(value); }));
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

        TEST_CASE("ClassifiesXmlCharactersAsXmlConvertDoes")
        {
            ValuesItem item;
            item.Name = "xml_characters";
            item.Seed = 203;
            item.MinimumRandomLines = 1000;
            item.Regenerate = [](SplitMix64& random, std::size_t)
            {
                std::uint32_t lowChar = RandomPairUnit(random);
                std::uint32_t highChar = RandomPairUnit(random);
                return Inputs{Field::Unit(static_cast<char16_t>(lowChar)), Field::Unit(static_cast<char16_t>(highChar))};
            };
            item.Compute = [](const GoldenLine& line)
            {
                Outputs outputs;

                if (StartsWith(line.Name, "block."))
                {
                    std::uint32_t block = Field::ToHex(line.Inputs[0]);

                    for (std::uint32_t low = 0; low <= 0xFF; low++)
                    {
                        auto character = static_cast<char16_t>((block << 8) | low);
                        outputs.push_back(Field::Bool(IsStartNCNameChar(character)) +
                                          Field::Bool(IsNCNameChar(character)) + Field::Bool(IsXmlChar(character)));
                    }

                    return outputs;
                }

                auto lowChar = static_cast<char16_t>(Field::ToHex(line.Inputs[0]));
                auto highChar = static_cast<char16_t>(Field::ToHex(line.Inputs[1]));
                outputs.push_back(Field::Bool(IsXmlSurrogatePair(lowChar, highChar)));
                return outputs;
            };
            CheckValues(item);
        }

        TEST_CASE("FindsIllFormedUtf8AsDotNetDoes")
        {
            ValuesItem item;
            item.Name = "utf8_valid";
            item.Seed = 208;
            item.MinimumRandomLines = 3000;
            item.Regenerate = [](SplitMix64& random, std::size_t)
            { return Inputs{Field::Text(random.Tokens(ByteTokens, 0, 8))}; };
            item.Compute = [](const GoldenLine& line)
            {
                Outputs outputs;

                if (StartsWith(line.Name, "block."))
                {
                    auto first = static_cast<char>(Field::ToHex(line.Inputs[0]));

                    for (int second = 0; second <= 0xFF; second++)
                    {
                        std::string text{first, static_cast<char>(second)};
                        outputs.push_back(Field::Int(static_cast<int>(FindIllFormedUtf8(text))));
                    }

                    return outputs;
                }

                outputs.push_back(Field::Int(static_cast<int>(FindIllFormedUtf8(Field::ToText(line.Inputs[0])))));
                return outputs;
            };
            CheckValues(item);
        }

        TEST_CASE("WritesHexadecimalDigitsAsDotNetDoes")
        {
            ValuesItem item;
            item.Name = "format_hex";
            item.Seed = 204;
            item.MinimumRandomLines = 1000;
            item.Regenerate = [](SplitMix64& random, std::size_t)
            {
                int value = random.PickInt();
                int digitCount = static_cast<int>(random.Below(11));
                return Inputs{Field::Int(value), Field::Int(digitCount)};
            };
            item.Compute = [](const GoldenLine& line)
            {
                Outputs outputs;

                if (StartsWith(line.Name, "block."))
                {
                    std::uint32_t block = Field::ToHex(line.Inputs[0]);

                    for (std::uint32_t low = 0; low <= 0xFF; low++)
                    {
                        auto value = static_cast<int>((block << 8) | low);
                        outputs.push_back(FormatInvariantHex(value, 4));
                        outputs.push_back(FormatInvariantHex(value, 1));
                    }

                    return outputs;
                }

                outputs.push_back(FormatInvariantHex(Field::ToInt(line.Inputs[0]), Field::ToInt(line.Inputs[1])));
                return outputs;
            };
            CheckValues(item);
        }

        TEST_CASE("SortsKeysAndItemsAsArraySortDoes")
        {
            ValuesItem item;
            item.Name = "array_sort";
            item.Seed = 205;
            item.MinimumRandomLines = 1000;
            item.Regenerate = [](SplitMix64& random, std::size_t) { return Inputs{JoinKeys(RandomKeys(random))}; };
            item.Compute = [](const GoldenLine& line)
            {
                std::vector<std::uint32_t> keys;
                std::string_view text = line.Inputs[0];

                while (!text.empty())
                {
                    std::size_t comma = text.find(',');
                    std::string_view key = text.substr(0, comma);
                    std::uint32_t value = 0;
                    std::from_chars(key.data(), key.data() + key.size(), value);
                    keys.push_back(value);
                    text = comma == std::string_view::npos ? std::string_view() : text.substr(comma + 1);
                }

                std::vector<int> items(keys.size());

                for (std::size_t index = 0; index < items.size(); index++)
                {
                    items[index] = static_cast<int>(index);
                }

                ArraySort(keys, items);
                std::string order;

                for (std::size_t index = 0; index < items.size(); index++)
                {
                    order += (index == 0 ? "" : ",") + Field::Int(items[index]);
                }

                return Outputs{order};
            };
            CheckValues(item);
        }

        TEST_CASE("NamesEachEnumAsDotNetDoes")
        {
            // The library's enums and the enums declared above, which reach every ordering rule and every problem.
            ValuesItem item;
            item.Name = "enum_names";
            item.Compute = [](const GoldenLine& line)
            {
                auto found = EnumComputesByName().find(line.Inputs[0]);

                if (found == EnumComputesByName().end())
                {
                    return Outputs{"no such enum"};
                }

                if (StartsWith(line.Name, "names."))
                {
                    return found->second.Names();
                }

                if (StartsWith(line.Name, "table."))
                {
                    return found->second.Table();
                }

                return found->second.ToString != nullptr ? found->second.ToString() : Outputs{"no ToString"};
            };
            CheckValues(item);
        }

        TEST_CASE("ReadsTuplesAsValueParsingDoes")
        {
            ValuesItem item;
            item.Name = "parse_tuple";
            item.Seed = 206;
            item.MinimumRandomLines = 3000;
            item.Regenerate = [](SplitMix64& random, std::size_t index)
            {
                int kind = static_cast<int>(random.Below(3));
                std::string text = RandomTupleText(random, index, kind == 0 ? 2u : 3u);
                return Inputs{Field::Int(kind), Field::Text(text)};
            };
            item.Compute = [](const GoldenLine& line)
            {
                std::string text = Field::ToText(line.Inputs[1]);

                switch (Field::ToInt(line.Inputs[0]))
                {
                case 0:
                {
                    Spatial::Vector2 value(1.0f, 1.0f);
                    bool isRead = Specifications::ValueParsing::TryParseVector2(text, value);
                    return Outputs{Field::Bool(isRead), Field::Float(value.GetX()), Field::Float(value.GetY())};
                }
                case 1:
                {
                    Spatial::Vector3 value(1.0f, 1.0f, 1.0f);
                    bool isRead = Specifications::ValueParsing::TryParseVector3(text, value);
                    return Outputs{Field::Bool(isRead), Field::Float(value.GetX()), Field::Float(value.GetY()),
                                   Field::Float(value.GetZ())};
                }
                default:
                {
                    float pitch = 1.0f;
                    float yaw = 1.0f;
                    float roll = 1.0f;
                    bool isRead = Specifications::ValueParsing::TryParseRotation(text, pitch, yaw, roll);
                    return Outputs{Field::Bool(isRead), Field::Float(pitch), Field::Float(yaw), Field::Float(roll)};
                }
                }
            };
            CheckValues(item);
        }

        TEST_CASE("MatchesAChoiceAsValueParsingDoes")
        {
            ValuesItem item;
            item.Name = "match_choice";
            item.Seed = 207;
            item.MinimumRandomLines = 2000;
            item.Regenerate = [](SplitMix64& random, std::size_t)
            {
                int list = static_cast<int>(random.Below(static_cast<std::uint32_t>(ChoiceLists.size())));
                std::string text = random.Tokens(ChoiceTokens, 0, 3);
                return Inputs{Field::Int(list), Field::Text(text)};
            };
            item.Compute = [](const GoldenLine& line)
            {
                std::string_view choice = "unset";
                bool isMatched = Specifications::ValueParsing::TryMatchChoice(
                    Field::ToText(line.Inputs[1]), ChoiceLists[static_cast<std::size_t>(Field::ToInt(line.Inputs[0]))],
                    choice);
                return Outputs{Field::Bool(isMatched), Field::Text(choice)};
            };
            CheckValues(item);
        }
    }
}

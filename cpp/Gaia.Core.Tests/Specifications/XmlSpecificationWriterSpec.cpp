#include <doctest.h>

#include <Helpers/AssertRecorder.h>
#include <Helpers/IntegrationFiles.h>
#include <Helpers/RecordingLogSink.h>
#include <Helpers/SpecSupport.h>
#include <Porting/Invariant.h>
#include <Specifications/SpecificationNode.h>
#include <Specifications/XmlSpecificationReader.h>
#include <Specifications/XmlSpecificationWriter.h>
#include <Strings/AiString.h>

#include <array>
#include <cstddef>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#include "Specifications/XmlSpecificationReaderSpec.h"

namespace Gaia::Core::Tests::Specifications
{
    using Gaia::Core::Specifications::SpecificationNode;
    using Gaia::Core::Specifications::XmlSpecificationReader;
    using Gaia::Core::Specifications::XmlSpecificationWriter;
    using Gaia::Core::Strings::AiString;
    using Gaia::Core::Tests::Helpers::AssertRecorder;
    using Gaia::Core::Tests::Helpers::IntegrationFiles;
    using Gaia::Core::Tests::Helpers::RecordingLogSink;
    using Gaia::Core::Tests::Helpers::StringList;

    /// <summary>Covers <see cref="XmlSpecificationWriter" />, the canonical form it emits and the round trip it keeps.</summary>
    /// <remarks>
    ///     A snippet already in the canonical form has to write back as the text it came from, and a snippet in any other
    ///     form writes back in the canonical form, which a second write leaves unchanged. A tree, whether built by hand or
    ///     read from a document, has to write and read back through <see cref="XmlSpecificationReader" /> as an equal tree.
    ///     Equal means Describe gives the same text for both trees.
    /// </remarks>
    class XmlSpecificationWriterSpec
    {
    public:
        XmlSpecificationWriterSpec()
        {
            BuildWriter();
        }

        void BuildWriter()
        {
            _logSink = std::make_unique<RecordingLogSink>();
            _reader = std::make_unique<XmlSpecificationReader>(*_logSink);
            _writer = std::make_unique<XmlSpecificationWriter>();
        }

    protected:
        static constexpr std::string_view EndOfFact = std::string_view("\0\n", 2);

        using BuildAttempt = std::function<std::shared_ptr<SpecificationNode>(const std::string&)>;

        /// <summary>Each way a member takes text, given the text and handing back the node that took it, or throwing.</summary>
        /// <remarks>Port: a function holding the list as a local static, under the start-up rule. A member asserts where the C# throws.</remarks>
        static const std::array<BuildAttempt, 8>& BuildAttempts()
        {
            static const std::array<BuildAttempt, 8> buildAttempts{
                [](const std::string& text) { return std::make_shared<SpecificationNode>(text); },
                [](const std::string& text) { return std::make_shared<SpecificationNode>("a" + text); },
                [](const std::string& text) { return std::make_shared<SpecificationNode>("a", text); },
                [](const std::string& text) { return WithAttributes(text, "v", std::nullopt); },
                [](const std::string& text) { return WithAttributes("b" + text, "v", std::nullopt); },
                [](const std::string& text) { return WithAttributes("v", text, std::nullopt); },
                [](const std::string& text) { return WithAttributes("k", "1", text); },
                [](const std::string& text) { return WithComments(text, "x" + text); },
            };

            return buildAttempts;
        }

        std::unique_ptr<RecordingLogSink> _logSink;
        std::unique_ptr<XmlSpecificationReader> _reader;
        std::unique_ptr<XmlSpecificationWriter> _writer;

        /// <summary>Parses a snippet, asserting nothing went wrong, and hands back the root.</summary>
        std::shared_ptr<SpecificationNode> Parse(std::string_view snippet)
        {
            std::shared_ptr<SpecificationNode> root;
            bool wasRead = _reader->TryRead(snippet, "guard.xml", root);

            REQUIRE_MESSAGE(wasRead == true, "the snippet parses");

            return root;
        }

        // Port only: ReplaceLineEndings, string.ReplaceLineEndings("\n"), which turns each CR LF, CR, LF, form feed, next
        // line, line separator and paragraph separator into the given text.
        static std::string ReplaceLineEndings(std::string_view text, std::string_view replacementText)
        {
            std::string replaced;

            for (std::size_t index = 0; index < text.size(); index++)
            {
                std::string_view rest = text.substr(index);

                if (rest.substr(0, 2) == "\r\n")
                {
                    replaced.append(replacementText);
                    index++;
                }
                else if (rest[0] == '\r' || rest[0] == '\n' || rest[0] == '\f')
                {
                    replaced.append(replacementText);
                }
                else if (rest.substr(0, 2) == "\xC2\x85")
                {
                    replaced.append(replacementText);
                    index++;
                }
                else if (rest.substr(0, 3) == "\xE2\x80\xA8" || rest.substr(0, 3) == "\xE2\x80\xA9")
                {
                    replaced.append(replacementText);
                    index += 2;
                }
                else
                {
                    replaced += rest[0];
                }
            }

            return replaced;
        }

        /// <summary>A snippet as the writer would emit it, line feeds and one trailing newline.</summary>
        static std::string Canonical(std::string_view snippet)
        {
            return ReplaceLineEndings(snippet, "\n") + "\n";
        }

        /// <summary>
        ///     Builds a brain by hand that holds everything a tree can, comments above and inside elements, a Type,
        ///     attributes, children, an element with no Type, and a subreasoner nested under an action.
        /// </summary>
        static std::shared_ptr<SpecificationNode> BuildBrain()
        {
            auto brain = std::make_shared<SpecificationNode>("Brain");
            brain->AddLeadingComment(" A hand-built brain. ");
            brain->AddLeadingComment(" Its second comment\n     runs over two lines. ");

            auto reasoner = std::make_shared<SpecificationNode>("Reasoner", "DualUtility");
            reasoner->AddLeadingComment(" The root reasoner. ");

            auto option = std::make_shared<SpecificationNode>("Option", "ConsiderationAndAction");
            option->SetAttribute("Name", "Fish & \"Chips\"");
            option->SetAttribute("Note", "tab\there, <angle> and\r\nline");

            auto consideration = std::make_shared<SpecificationNode>("Consideration", "Tuning");
            consideration->SetAttribute("Addend", "2");

            auto action = std::make_shared<SpecificationNode>("Action", "Subreasoner");
            action->SetAttribute("Name", "Steps");

            auto subreasoner = std::make_shared<SpecificationNode>("Reasoner", "Sequence");
            subreasoner->AddTrailingComment(" Steps go here. ");

            auto lastOption = std::make_shared<SpecificationNode>("Option", "ConsiderationAndAction");
            lastOption->SetAttribute("Name", "Idle");

            brain->AddChild(reasoner);
            reasoner->AddChild(option);
            option->AddChild(consideration);
            option->AddChild(action);
            action->AddChild(subreasoner);
            reasoner->AddChild(lastOption);
            reasoner->AddTrailingComment(" More options go here. ");

            return brain;
        }

        /// <summary>
        ///     Spells out everything a tree holds, one line per fact, without going through the writer, so two trees are
        ///     equal when their descriptions are.
        /// </summary>
        /// <remarks>
        ///     Each fact ends with the character numbered 0, which no text in a tree can hold, so a value holding a line feed
        ///     cannot pass for a second fact.
        /// </remarks>
        static std::string Describe(const SpecificationNode& node)
        {
            std::string description;
            Describe(node, 0, description);
            return description;
        }

        static void Describe(const SpecificationNode& node, int depth, std::string& description)
        {
            for (const std::string& comment : node.GetLeadingComments())
            {
                description.append(std::to_string(depth)).append(" above ").append(comment).append(EndOfFact);
            }

            // Port: a bool is spelled as C#'s StringBuilder.Append(bool) spells it.
            description.append(std::to_string(depth))
                .append(" element ")
                .append(node.GetNameSpelling())
                .append(" type ")
                .append(node.GetTypeSpelling())
                .append(" same identity ")
                .append(node.GetName() == AiString(node.GetNameSpelling()) &&
                                node.GetType() == AiString(node.GetTypeSpelling())
                            ? "True"
                            : "False")
                .append(EndOfFact);

            for (const std::string& spelling : node.GetAttributeSpellings())
            {
                std::string value;
                node.TryGetString(spelling, value);
                description.append(std::to_string(depth))
                    .append(" attribute ")
                    .append(spelling)
                    .append(" = ")
                    .append(value)
                    .append(EndOfFact);
            }

            for (const std::shared_ptr<SpecificationNode>& child : node.GetChildren())
            {
                description.append(std::to_string(depth))
                    .append(" child with this parent ")
                    .append(child->GetParent() == &node ? "True" : "False")
                    .append(EndOfFact);
                Describe(*child, depth + 1, description);
            }

            for (const std::string& comment : node.GetTrailingComments())
            {
                description.append(std::to_string(depth)).append(" inside ").append(comment).append(EndOfFact);
            }
        }

        /// <summary>Builds a node with one attribute, and a second set after it when a second name is given.</summary>
        static std::shared_ptr<SpecificationNode> WithAttributes(const std::string& name, const std::string& value,
                                                                 const std::optional<std::string>& secondName)
        {
            auto node = std::make_shared<SpecificationNode>("a");
            node->SetAttribute(name, value);

            if (secondName.has_value())
            {
                node->SetAttribute(*secondName, "2");
            }

            return node;
        }

        /// <summary>Builds a node with one comment above it and one inside it.</summary>
        static std::shared_ptr<SpecificationNode> WithComments(const std::string& leadingComment,
                                                               const std::string& trailingComment)
        {
            auto node = std::make_shared<SpecificationNode>("a");
            node->AddLeadingComment(leadingComment);
            node->AddTrailingComment(trailingComment);
            return node;
        }

        /// <summary>Gathers one line per node, parents before children, so two trees of one shape line up entry for entry.</summary>
        template <typename TLineOf>
        static void CollectLines(const SpecificationNode& node, const TLineOf& lineOf, std::vector<int>& lines)
        {
            lines.push_back(lineOf(node));

            for (const std::shared_ptr<SpecificationNode>& child : node.GetChildren())
            {
                CollectLines(*child, lineOf, lines);
            }
        }
    };

    TEST_SUITE("XmlSpecificationWriterSpec")
    {
        TEST_CASE_FIXTURE(XmlSpecificationWriterSpec, "WritesACanonicalDocumentBackByteForByte")
        {
            const std::string_view snippet = "<Option Type=\"ConsiderationAndAction\" Name=\"Snipe\">\n"
                                             "    <Consideration Type=\"Tuning\" Addend=\"2\"/>\n"
                                             "    <Action Type=\"Pause\" Name=\"Aim\" Duration=\"2\"/>\n"
                                             "</Option>";

            std::string written = _writer->Write(*Parse(snippet));

            CHECK(written == Canonical(snippet));
        }

        TEST_CASE_FIXTURE(XmlSpecificationWriterSpec, "PutsTypeFirstWhateverTheDocumentOrder")
        {
            const std::string_view snippet = "<Region Origin=\"(0, 0, 0)\" Type=\"Circle\" Radius=\"5\"/>";
            const std::string_view expected = "<Region Type=\"Circle\" Origin=\"(0, 0, 0)\" Radius=\"5\"/>";

            std::string written = _writer->Write(*Parse(snippet));

            CHECK(written == Canonical(expected));
        }

        TEST_CASE_FIXTURE(XmlSpecificationWriterSpec, "EscapesReservedCharactersAndSurvivesAReparse")
        {
            const std::string_view snippet =
                "<Option Type=\"ConsiderationAndAction\" Name=\"Fish &amp; &quot;Chips&quot;\"/>";

            std::string written = _writer->Write(*Parse(snippet));

            std::shared_ptr<SpecificationNode> reparsed = Parse(written);
            std::string name;
            reparsed->ReadString("Name", name);

            CHECK(written == Canonical(snippet));
            CHECK(name == "Fish & \"Chips\"");
        }

        TEST_CASE_FIXTURE(XmlSpecificationWriterSpec, "WritesCommentsBackWhereTheyStood")
        {
            const std::string_view snippet = "<!-- The sniper's whole brain. -->\n"
                                             "<Option Type=\"ConsiderationAndAction\" Name=\"Snipe\">\n"
                                             "    <!-- Vetoes outside the range band. -->\n"
                                             "    <Consideration Type=\"Tuning\" Addend=\"2\"/>\n"
                                             "    <!-- More considerations land here. -->\n"
                                             "</Option>";

            std::string written = _writer->Write(*Parse(snippet));

            CHECK(written == Canonical(snippet));
        }

        TEST_CASE_FIXTURE(XmlSpecificationWriterSpec, "RoundTripsTheSniperConfigurationCommentsAndAll")
        {
            // Port: the file is read where the C# project keeps it, through IntegrationFiles.
            std::string configurationPath = IntegrationFiles::PathOf("sniper.xml");
            std::string configurationText = IntegrationFiles::ReadAllText(configurationPath);

            std::string written = _writer->Write(*Parse(configurationText));

            CHECK(written == ReplaceLineEndings(configurationText, "\n"));
        }

        TEST_CASE_FIXTURE(XmlSpecificationWriterSpec, "ReachesItsFixedPointInOneWrite")
        {
            // A document however it is formatted reaches the canonical form on the first write, and reading that text back
            // and writing it again returns the same text.
            const std::string_view messySnippet = "<Option\n"
                                                  "    Name=\"Snipe\"   Type=\"ConsiderationAndAction\"><Consideration Type=\"Tuning\"/></Option>";

            std::string writtenOnce = _writer->Write(*Parse(messySnippet));
            std::string writtenTwice = _writer->Write(*Parse(writtenOnce));

            CHECK(writtenTwice == writtenOnce);
        }

        TEST_CASE_FIXTURE(XmlSpecificationWriterSpec, "RoundTripsTheGuardConfigurationCommentsAndAll")
        {
            // Port: the file is read where the C# project keeps it, through IntegrationFiles.
            std::string configurationPath = IntegrationFiles::PathOf("guard.xml");
            std::string configurationText = IntegrationFiles::ReadAllText(configurationPath);

            std::string written = _writer->Write(*Parse(configurationText));

            CHECK(written == ReplaceLineEndings(configurationText, "\n"));
        }

        TEST_CASE_FIXTURE(XmlSpecificationWriterSpec, "WritesTypeUnderThatSpellingWhateverTheDocumentUsed")
        {
            std::string written = _writer->Write(*Parse("<Region Radius=\"5\" tYPE=\"Circle\"/>"));

            CHECK(written == "<Region Type=\"Circle\" Radius=\"5\"/>\n");
        }

        TEST_CASE_FIXTURE(XmlSpecificationWriterSpec, "WritesNoTypeForAnElementThatHasNone")
        {
            // No Type is one state however it was reached, so none of the three writes an empty Type attribute.
            SpecificationNode builtWithoutAType("Region");
            SpecificationNode builtFromEmptyText("Region", "");
            std::shared_ptr<SpecificationNode> parsedFromEmptyText = Parse("<Region Type=\"\"/>");

            CHECK_MESSAGE(_writer->Write(builtWithoutAType) == "<Region/>\n", "built with no type given");
            CHECK_MESSAGE(_writer->Write(builtFromEmptyText) == "<Region/>\n", "built with a type of no text");
            CHECK_MESSAGE(_writer->Write(*parsedFromEmptyText) == "<Region/>\n", "a parsed Type of no text");
            CHECK(builtFromEmptyText.GetType() == AiString::Empty);
            CHECK(parsedFromEmptyText->GetType() == AiString::Empty);
        }

        TEST_CASE_FIXTURE(XmlSpecificationWriterSpec, "WritesWhitespaceAParserWouldTurnIntoASpaceAsACharacterReference")
        {
            struct Row
            {
                std::string value;
                std::string expected;
            };

            const Row rows[] = {
                {"a\tb", "<Region Note=\"a&#x9;b\"/>\n"},
                {"a\nb", "<Region Note=\"a&#xA;b\"/>\n"},
                {"a\r\nb", "<Region Note=\"a&#xD;&#xA;b\"/>\n"},
            };

            for (const Row& row : rows)
            {
                const std::string& value = row.value;
                const std::string& expected = row.expected;
                CAPTURE(expected);
                BuildWriter();

                SpecificationNode region("Region");
                region.SetAttribute("Note", value);

                std::string written = _writer->Write(region);

                std::string readBack;
                Parse(written)->ReadString("Note", readBack);

                CHECK(written == expected);
                CHECK(readBack == value);
            }
        }

        TEST_CASE_FIXTURE(XmlSpecificationWriterSpec, "ReadsBackACommentExactlyAsItWasAdded")
        {
            const std::string rows[] = {"-a", "", " a - b ", " one line\n     and another "};

            for (const std::string& comment : rows)
            {
                CAPTURE(comment);
                BuildWriter();

                SpecificationNode region("Region");
                region.AddLeadingComment(comment);
                region.AddTrailingComment(comment);

                std::shared_ptr<SpecificationNode> readBack = Parse(_writer->Write(region));

                CHECK(readBack->GetLeadingComments() == StringList{comment});
                CHECK(readBack->GetTrailingComments() == StringList{comment});
            }
        }

        TEST_CASE_FIXTURE(XmlSpecificationWriterSpec, "ReadsAHandBuiltTreeBackAsAnEqualTree")
        {
            std::shared_ptr<SpecificationNode> built = BuildBrain();

            std::shared_ptr<SpecificationNode> readBack = Parse(_writer->Write(*built));

            CHECK(Describe(*readBack) == Describe(*built));
        }

        TEST_CASE_FIXTURE(XmlSpecificationWriterSpec, "WritesAHandBuiltTreeTheSameAgainOnceItHasBeenReadBack")
        {
            std::string writtenOnce = _writer->Write(*BuildBrain());

            std::string writtenTwice = _writer->Write(*Parse(writtenOnce));

            CHECK(writtenTwice == writtenOnce);
        }

        TEST_CASE_FIXTURE(XmlSpecificationWriterSpec, "WritesEachDocumentInItsOwnSpellingsWhateverAnotherDocumentUsed")
        {
            // The two documents spell every name and the Type differently, and the string table keeps whichever spelling it
            // met first. Whichever that was, one of the two would be written in the other's spelling if any name's text
            // came from the table.
            const std::string_view firstDocument =
                "<ZzProbeRegion Type=\"ZzProbeCircle\" ZzProbeRadius=\"4\">\n    <ZzProbeOrigin/>\n</ZzProbeRegion>\n";
            const std::string_view secondDocument =
                "<zzprobeREGION Type=\"zzprobeCIRCLE\" zzprobeRADIUS=\"4\">\n    <zzprobeORIGIN/>\n</zzprobeREGION>\n";

            std::shared_ptr<SpecificationNode> firstRoot = Parse(firstDocument);
            std::shared_ptr<SpecificationNode> secondRoot = Parse(secondDocument);

            CHECK(_writer->Write(*firstRoot) == firstDocument);
            CHECK(_writer->Write(*secondRoot) == secondDocument);
        }

        TEST_CASE_FIXTURE(XmlSpecificationWriterSpec, "ReportsTheLinesAReaderOfTheWrittenTextRecords")
        {
            std::shared_ptr<SpecificationNode> brain = BuildBrain();

            std::unordered_map<const SpecificationNode*, int> lineByNode;
            std::string written = _writer->Write(*brain, lineByNode);

            std::shared_ptr<SpecificationNode> readBack = Parse(written);
            std::vector<int> writtenLines;
            std::vector<int> readLines;
            CollectLines(*brain, [&lineByNode](const SpecificationNode& node) { return lineByNode.at(&node); },
                         writtenLines);
            CollectLines(*readBack, [](const SpecificationNode& node) { return node.GetLineNumber(); }, readLines);

            CHECK(writtenLines == readLines);
        }

        TEST_CASE_FIXTURE(XmlSpecificationWriterSpec, "WritesTheSameTextWhetherOrNotTheLinesAreAskedFor")
        {
            std::shared_ptr<SpecificationNode> brain = BuildBrain();

            std::unordered_map<const SpecificationNode*, int> lineByNode;
            std::string writtenWithLines = _writer->Write(*brain, lineByNode);

            CHECK(writtenWithLines == _writer->Write(*brain));
        }

        TEST_CASE_FIXTURE(XmlSpecificationWriterSpec, "ReadsEveryDocumentTheReaderAcceptsBackAsAnEqualTree")
        {
            // Reads every document XmlSpecificationReaderSpec sweeps and keeps the ones the reader accepts. Each accepted
            // tree is written, the text is read back, and the tree read back has to equal the tree it was written from and
            // write the same text again.
            // Port: the C# runs the documents in parallel; the port reads them one after another.
            std::vector<std::string> failures;
            int acceptedCount = 0;

            for (int index = 0; index < static_cast<int>(XmlSpecificationReaderSpec::SweepShapes.size()) * 0x10000; index++)
            {
                int character = index % 0x10000;
                std::string_view shape = XmlSpecificationReaderSpec::SweepShapes[static_cast<std::size_t>(index / 0x10000)];
                std::string document = XmlSpecificationReaderSpec::Replace(
                    XmlSpecificationReaderSpec::Replace(shape, "{c}", XmlSpecificationReaderSpec::CharacterToString(character)),
                    "{x}", Porting::FormatInvariantHex(character, 1));

                RecordingLogSink logSink;
                XmlSpecificationReader reader(logSink);
                XmlSpecificationWriter writer;

                std::shared_ptr<SpecificationNode> root;

                if (!reader.TryRead(document, "swept.xml", root))
                {
                    continue;
                }

                acceptedCount++;

                std::string written = writer.Write(*root);
                std::shared_ptr<SpecificationNode> readBack;

                if (!reader.TryRead(written, "written.xml", readBack))
                {
                    failures.push_back("U+" + Porting::FormatInvariantHex(character, 4) + " in " + std::string(shape) +
                                       " was written as text the reader refused");
                }
                else if (Describe(*readBack) != Describe(*root))
                {
                    failures.push_back("U+" + Porting::FormatInvariantHex(character, 4) + " in " + std::string(shape) +
                                       " read back as a different tree");
                }
                else if (writer.Write(*readBack) != written)
                {
                    failures.push_back("U+" + Porting::FormatInvariantHex(character, 4) + " in " + std::string(shape) +
                                       " wrote different text the second time");
                }
            }

            CHECK(failures == StringList{});
            CHECK_MESSAGE(acceptedCount > 0x10000, "the sweep is of accepted documents, so most must be");
        }

        TEST_CASE_FIXTURE(XmlSpecificationWriterSpec, "ReadsBackAValueHoldingACharacterOutsideTheFirstPlane")
        {
            SpecificationNode region("Region");
            region.SetAttribute("Note", "a\U00010400b");

            std::string readBack;
            Parse(_writer->Write(region))->ReadString("Note", readBack);

            CHECK(readBack == "a\U00010400b");
        }

        TEST_CASE_FIXTURE(XmlSpecificationWriterSpec, "ReadsEveryTreeTheMembersAcceptBackAsAnEqualTree")
        {
            // Every character a char can hold is offered to each member that takes text, alone and after a letter in an
            // element or attribute name, as a Type, as an attribute value, as the name of a second attribute, and in a
            // comment above and inside an element. Whatever the members accept is written and read back. A member that
            // accepted text the writer cannot write or the reader cannot give back would fail here.
            // Port: the C# runs the attempts in parallel; the port makes them one after another. A member asserts where
            // the C# throws, so an attempt that fails an assert is one the C# catch returns from.
            std::vector<std::string> failures;
            int acceptedCount = 0;

            for (int index = 0; index < static_cast<int>(BuildAttempts().size()) * 0x10000; index++)
            {
                int character = index % 0x10000;
                int attempt = index / 0x10000;
                std::shared_ptr<SpecificationNode> built;

                int assertsBefore = AssertRecorder::GetCount();
                built = BuildAttempts()[static_cast<std::size_t>(attempt)](
                    XmlSpecificationReaderSpec::CharacterToString(character));

                if (AssertRecorder::GetCount() != assertsBefore)
                {
                    continue;
                }

                acceptedCount++;

                RecordingLogSink logSink;
                XmlSpecificationReader reader(logSink);
                XmlSpecificationWriter writer;

                std::shared_ptr<SpecificationNode> readBack;

                if (!reader.TryRead(writer.Write(*built), "built.xml", readBack))
                {
                    failures.push_back("U+" + Porting::FormatInvariantHex(character, 4) + " in attempt " +
                                       std::to_string(attempt) + " was written as text the reader refused");
                }
                else if (Describe(*readBack) != Describe(*built))
                {
                    failures.push_back("U+" + Porting::FormatInvariantHex(character, 4) + " in attempt " +
                                       std::to_string(attempt) + " read back as a different tree");
                }
            }

            CHECK(failures == StringList{});
            CHECK_MESSAGE(acceptedCount > 0x10000, "the sweep is of accepted text, so most must be");
        }
    }
}

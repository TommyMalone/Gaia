#include <doctest.h>

#include <Helpers/AssertRecorder.h>
#include <Helpers/RecordingLogSink.h>
#include <Helpers/SpecSupport.h>
#include <Porting/Invariant.h>
#include <Specifications/SpecificationNode.h>
#include <Specifications/XmlSpecificationReader.h>
#include <Strings/AiString.h>

#include <algorithm>
#include <cstddef>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include "Specifications/XmlSpecificationReaderSpec.h"

namespace Gaia::Core::Tests::Specifications
{
    using Gaia::Core::Specifications::SpecificationNode;
    using Gaia::Core::Specifications::XmlSpecificationReader;
    using Gaia::Core::Strings::AiString;
    using Gaia::Core::Tests::Helpers::AssertRecorder;
    using Gaia::Core::Tests::Helpers::RecordingLogSink;
    using Gaia::Core::Tests::Helpers::StringList;

    namespace
    {
        // Port only: StartsWith, the part of an entry Gaia writes, ahead of the parser's sentence.
        bool StartsWith(std::string_view text, std::string_view prefix)
        {
            return text.substr(0, prefix.size()) == prefix;
        }
    }

    TEST_SUITE("XmlSpecificationReaderSpec")
    {
        TEST_CASE_FIXTURE(XmlSpecificationReaderSpec, "BuildsTheTreeTheDocumentDescribes")
        {
            std::shared_ptr<SpecificationNode> root;
            bool wasRead = _reader->TryRead(Snippet, SourceName, root);

            AiString optionName = "Option";
            AiString optionType = "ConsiderationAndAction";
            AiString regionType = "Circle";
            AiString actionType = "Pause";

            CHECK(wasRead == true);
            CHECK((root != nullptr && root->GetName() == optionName));
            CHECK((root != nullptr && root->GetType() == optionType));
            CHECK((root != nullptr && root->GetChildren().size() == 2u));
            CHECK((root != nullptr && root->GetChildren().size() > 0 && root->GetChildren()[0]->GetType() == regionType));
            CHECK((root != nullptr && root->GetChildren().size() > 1 && root->GetChildren()[1]->GetType() == actionType));
        }

        TEST_CASE_FIXTURE(XmlSpecificationReaderSpec, "SeparatesTheTypeFromTheOtherAttributes")
        {
            std::shared_ptr<SpecificationNode> root;
            _reader->TryRead(Snippet, SourceName, root);

            REQUIRE(root != nullptr);
            REQUIRE(root->GetChildren().size() > 0);
            SpecificationNode& region = *root->GetChildren()[0];

            std::string type;
            CHECK_MESSAGE(region.TryGetString("Type", type) == false, "the discriminator is not an attribute");
            float radius{};
            CHECK(region.TryGetFloat("Radius", radius) == true);
            CHECK(radius == 40.0f);
        }

        TEST_CASE_FIXTURE(XmlSpecificationReaderSpec, "AttachesACommentToTheElementBelowIt")
        {
            std::shared_ptr<SpecificationNode> root;
            _reader->TryRead(Snippet, SourceName, root);

            CHECK_MESSAGE((root != nullptr && root->GetChildren().size() == 2u), "the comment is not a child");
            CHECK((root != nullptr && root->GetChildren().size() > 0 &&
                   root->GetChildren()[0]->GetLeadingComments() == StringList{" The marketplace kill zone. "}));
            CHECK((root != nullptr && root->GetChildren().size() > 1 && root->GetChildren()[1]->GetLeadingComments().empty()));
            CHECK_MESSAGE(_logSink->GetEntries().empty(), "the comment is not stray text");
        }

        TEST_CASE_FIXTURE(XmlSpecificationReaderSpec, "KeepsEveryCommentInARunAboveAnElement")
        {
            const std::string_view snippet = "<Option Type=\"ConsiderationAndAction\">\n"
                                             "    <!-- Waits out the cooldown. -->\n"
                                             "    <!-- Two seconds suits the guard. -->\n"
                                             "    <Action Type=\"Pause\" Duration=\"2\"/>\n"
                                             "</Option>";

            std::shared_ptr<SpecificationNode> root;
            _reader->TryRead(snippet, SourceName, root);

            CHECK((root != nullptr && root->GetChildren().size() > 0 &&
                   root->GetChildren()[0]->GetLeadingComments() ==
                       StringList{" Waits out the cooldown. ", " Two seconds suits the guard. "}));
        }

        TEST_CASE_FIXTURE(XmlSpecificationReaderSpec, "AttachesATrailingCommentToItsContainingElement")
        {
            const std::string_view snippet = "<Option Type=\"ConsiderationAndAction\">\n"
                                             "    <Action Type=\"Pause\" Duration=\"2\"/>\n"
                                             "    <!-- More actions land here. -->\n"
                                             "</Option>";

            std::shared_ptr<SpecificationNode> root;
            _reader->TryRead(snippet, SourceName, root);

            CHECK((root != nullptr && root->GetTrailingComments() == StringList{" More actions land here. "}));
            CHECK((root != nullptr && root->GetChildren().size() > 0 && root->GetChildren()[0]->GetLeadingComments().empty()));
        }

        TEST_CASE_FIXTURE(XmlSpecificationReaderSpec, "AttachesACommentAboveTheRootToTheRoot")
        {
            const std::string_view snippet = "<!-- The guard's whole brain. -->\n"
                                             "<Brain/>";

            std::shared_ptr<SpecificationNode> root;
            _reader->TryRead(snippet, SourceName, root);

            CHECK((root != nullptr && root->GetLeadingComments() == StringList{" The guard's whole brain. "}));
        }

        TEST_CASE_FIXTURE(XmlSpecificationReaderSpec, "WarnsAboutACommentAfterTheRootElement")
        {
            const std::string_view snippet = "<Brain/>\n"
                                             "<!-- Nothing below can carry this. -->";

            std::shared_ptr<SpecificationNode> root;
            bool wasRead = _reader->TryRead(snippet, SourceName, root);

            CHECK_MESSAGE(wasRead == true, "a lost comment does not fail the read");
            CHECK((root != nullptr && root->GetLeadingComments().empty()));
            CHECK(_logSink->GetEntries() ==
                  StringList{
                      "Warning test.xml Line 2, the comment after the root element is not kept",
                  });
        }

        TEST_CASE_FIXTURE(XmlSpecificationReaderSpec, "RecordsTheLineEachElementStartedOn")
        {
            std::shared_ptr<SpecificationNode> root;
            _reader->TryRead(Snippet, SourceName, root);

            CHECK((root != nullptr && root->GetLineNumber() == 1));
            CHECK((root != nullptr && root->GetChildren().size() > 0 && root->GetChildren()[0]->GetLineNumber() == 3));
        }

        TEST_CASE_FIXTURE(XmlSpecificationReaderSpec, "ReportsAMalformedDocumentAndYieldsNoTree")
        {
            std::string unclosed = "<Option>";
            // Port: the C# parses the text with XDocument.Parse first, to hold the exception it expects, and checks that it
            // names line 1. The port has no XDocument, so the line is the one in Gaia's words, and the sentence after them
            // is pugixml's, which is not checked (see "XML" in the brief).

            std::shared_ptr<SpecificationNode> root;
            bool wasRead = _reader->TryRead(unclosed, SourceName, root);

            CHECK(wasRead == false);
            CHECK(root == nullptr);
            REQUIRE(_logSink->GetEntries().size() == 1u);
            CHECK(StartsWith(_logSink->GetEntries()[0], "Error test.xml Line 1, the document could not be parsed. "));
        }

        TEST_CASE_FIXTURE(XmlSpecificationReaderSpec, "ReportsEmptyAndBlankTextAndYieldsNoTree")
        {
            std::shared_ptr<SpecificationNode> emptyRoot;
            bool wasEmptyRead = _reader->TryRead("", SourceName, emptyRoot);
            std::shared_ptr<SpecificationNode> blankRoot;
            bool wasBlankRead = _reader->TryRead("   ", SourceName, blankRoot);

            CHECK(wasEmptyRead == false);
            CHECK(wasBlankRead == false);
            CHECK(emptyRoot == nullptr);
            CHECK(blankRoot == nullptr);
            CHECK(_logSink->GetEntries().size() == 2u);
        }

        TEST_CASE_FIXTURE(XmlSpecificationReaderSpec, "ReportsADocumentWithNoRootElementUsingTheParsersMessageAndNoLine")
        {
            // @formatter:off
            const std::string rows[] = {
                "",
                "<?xml version=\"1.0\"?>",
                "\n\n<!-- A brain is yet to be written here. -->",
            };
            // @formatter:on

            for (const std::string& document : rows)
            {
                CAPTURE(document);
                BuildReader();

                // XDocument.Parse refuses text with no root element itself, at line 0 wherever the text ends. No file has a
                // line 0, so the reader's entry names no line and carries the parser's message after its own. The parser is
                // asked first, so a runtime that threw at another line fails the assertion on its line rather than reading as
                // the reader's, and the entry is expected to carry whatever message that runtime gives.
                // Port: there is no XDocument to ask, so the check that it names line 0 is left out, and the parser's
                // sentence after Gaia's words is pugixml's, which is not checked (see "XML" in the brief).

                std::shared_ptr<SpecificationNode> root;
                bool wasRead = _reader->TryRead(document, SourceName, root);

                CHECK(wasRead == false);
                CHECK(root == nullptr);
                REQUIRE(_logSink->GetEntries().size() == 1u);
                CHECK(StartsWith(_logSink->GetEntries()[0], "Error test.xml The document could not be parsed. "));
            }
        }

        TEST_CASE_FIXTURE(XmlSpecificationReaderSpec, "WarnsAboutStrayTextInsideAnElement")
        {
            std::shared_ptr<SpecificationNode> root;
            bool wasRead = _reader->TryRead("<Option>oops</Option>", SourceName, root);

            CHECK_MESSAGE(wasRead == true, "stray text does not fail the read");
            CHECK(root != nullptr);
            CHECK(_logSink->GetEntries() ==
                  StringList{
                      "Warning test.xml Line 1, the Option element holds stray text \"oops\"",
                  });
        }

        TEST_CASE_FIXTURE(XmlSpecificationReaderSpec, "TakesTheTypeInAnyCasing")
        {
            std::shared_ptr<SpecificationNode> root;
            _reader->TryRead("<Region type=\"Circle\" Radius=\"4\"/>", SourceName, root);

            AiString circleType = "Circle";

            CHECK((root != nullptr && root->GetType() == circleType));
            CHECK_MESSAGE((root != nullptr && root->GetAttributeSpellings() == StringList{"Radius"}),
                          "the discriminator is not an attribute");
            CHECK(_logSink->GetEntries().empty());
        }

        TEST_CASE_FIXTURE(XmlSpecificationReaderSpec, "KeepsTheSpellingsTheDocumentUsed")
        {
            std::shared_ptr<SpecificationNode> root;
            _reader->TryRead("<rEGION Type=\"cIRCLE\" rADIUS=\"4\"/>", SourceName, root);

            CHECK((root != nullptr && root->GetNameSpelling() == "rEGION"));
            CHECK((root != nullptr && root->GetTypeSpelling() == "cIRCLE"));
            CHECK((root != nullptr && root->GetAttributeSpellings() == StringList{"rADIUS"}));
        }

        TEST_CASE_FIXTURE(XmlSpecificationReaderSpec, "GivesEachParsedChildItsParent")
        {
            std::shared_ptr<SpecificationNode> root;
            _reader->TryRead(Snippet, SourceName, root);

            CHECK((root != nullptr && root->GetParent() == nullptr));
            CHECK((root != nullptr && root->GetChildren().size() > 0 && root->GetChildren()[0]->GetParent() == root.get()));
            CHECK((root != nullptr && root->GetChildren().size() > 1 && root->GetChildren()[1]->GetParent() == root.get()));
        }

        TEST_CASE_FIXTURE(XmlSpecificationReaderSpec, "RefusesAnElementThatCarriesOneNameInTwoSpellings")
        {
            struct Row
            {
                std::string document;
                std::string expectedEntry;
            };

            // @formatter:off
            const Row rows[] = {
                {"<Region Radius=\"4\" radius=\"5\"/>",
                    "Error test.xml Line 1, the Region element carries Radius twice, the second time as radius"},
                {"<Option>\n    <Region Radius=\"4\" radius=\"5\"/>\n</Option>",
                    "Error test.xml Line 2, the Region element carries Radius twice, the second time as radius"},
                {"<Region Type=\"Circle\" type=\"Sphere\"/>",
                    "Error test.xml Line 1, the Region element carries Type twice, the second time as type"},
                {"<Option>\n    <Region Type=\"Circle\" type=\"Sphere\"/>\n</Option>",
                    "Error test.xml Line 2, the Region element carries Type twice, the second time as type"},
            };
            // @formatter:on

            for (const Row& row : rows)
            {
                const std::string& document = row.document;
                const std::string& expectedEntry = row.expectedEntry;
                CAPTURE(document);
                BuildReader();

                std::shared_ptr<SpecificationNode> root;
                bool wasRead = _reader->TryRead(document, SourceName, root);

                CHECK(wasRead == false);
                CHECK(root == nullptr);
                CHECK(_logSink->GetEntries() == StringList{expectedEntry});
            }
        }

        TEST_CASE_FIXTURE(XmlSpecificationReaderSpec, "RefusesADefaultNamespaceDeclaration")
        {
            std::shared_ptr<SpecificationNode> root;
            bool wasRead = _reader->TryRead("<Region xmlns=\"urn:x\"><Origin/></Region>", SourceName, root);

            CHECK(wasRead == false);
            CHECK(root == nullptr);
            CHECK_MESSAGE(
                (_logSink->GetEntries() ==
                 StringList{
                     "Error test.xml Line 1, the Region element declares the XML namespace \"urn:x\", and Gaia reads no XML namespace",
                 }),
                "the elements the declaration covers are not reported again");
        }

        TEST_CASE_FIXTURE(XmlSpecificationReaderSpec, "RefusesAPrefixDeclaration")
        {
            std::shared_ptr<SpecificationNode> root;
            bool wasRead = _reader->TryRead("<Region xmlns:p=\"urn:p\"/>", SourceName, root);

            CHECK(wasRead == false);
            CHECK(root == nullptr);
            CHECK(_logSink->GetEntries() ==
                  StringList{
                      "Error test.xml Line 1, the Region element declares the XML namespace \"urn:p\", and Gaia reads no XML namespace",
                  });
        }

        TEST_CASE_FIXTURE(XmlSpecificationReaderSpec, "RefusesAnAttributeWrittenWithAPrefix")
        {
            const std::string_view snippet = "<Brain xmlns:p=\"urn:p\">\n"
                                             "    <Region p:Radius=\"4\"/>\n"
                                             "</Brain>";

            std::shared_ptr<SpecificationNode> root;
            bool wasRead = _reader->TryRead(snippet, SourceName, root);

            const std::vector<std::string>& entries = _logSink->GetEntries();

            CHECK(wasRead == false);
            CHECK(root == nullptr);
            CHECK(std::find(entries.begin(), entries.end(),
                            "Error test.xml Line 2, the Region element's Radius is in the XML namespace \"urn:p\", and Gaia reads no XML namespace") !=
                  entries.end());
        }

        TEST_CASE_FIXTURE(XmlSpecificationReaderSpec, "RefusesAnElementWrittenWithAPrefix")
        {
            const std::string_view snippet = "<Brain xmlns:p=\"urn:p\">\n"
                                             "    <p:Region Radius=\"4\"/>\n"
                                             "</Brain>";

            std::shared_ptr<SpecificationNode> root;
            bool wasRead = _reader->TryRead(snippet, SourceName, root);

            const std::vector<std::string>& entries = _logSink->GetEntries();

            CHECK(wasRead == false);
            CHECK(root == nullptr);
            CHECK(std::find(entries.begin(), entries.end(),
                            "Error test.xml Line 2, the Region element is in the XML namespace \"urn:p\", and Gaia reads no XML namespace") !=
                  entries.end());
        }

        TEST_CASE_FIXTURE(XmlSpecificationReaderSpec, "RefusesATypeWrittenWithAPrefix")
        {
            const std::string_view snippet =
                "<Region xmlns:xsi=\"http://www.w3.org/2001/XMLSchema-instance\" xsi:type=\"Circle\"/>";

            std::shared_ptr<SpecificationNode> root;
            bool wasRead = _reader->TryRead(snippet, SourceName, root);

            const std::vector<std::string>& entries = _logSink->GetEntries();

            CHECK(wasRead == false);
            CHECK(root == nullptr);
            CHECK(std::find(entries.begin(), entries.end(),
                            "Error test.xml Line 1, the Region element's type is in the XML namespace \"http://www.w3.org/2001/XMLSchema-instance\", and Gaia reads no XML namespace") !=
                  entries.end());
        }

        TEST_CASE_FIXTURE(XmlSpecificationReaderSpec, "RefusesAnElementNamedXmlns")
        {
            std::shared_ptr<SpecificationNode> root;
            bool wasRead = _reader->TryRead("<Brain><xmlns/></Brain>", SourceName, root);

            CHECK(wasRead == false);
            CHECK(root == nullptr);
            CHECK(_logSink->GetEntries() ==
                  StringList{
                      "Error test.xml Line 1, the xmlns element's name is what XML declares a namespace with, and Gaia reads no XML namespace",
                  });
        }

        TEST_CASE_FIXTURE(XmlSpecificationReaderSpec, "TakesXmlnsInAnotherCasingAsAnOrdinaryName")
        {
            std::shared_ptr<SpecificationNode> root;
            bool wasRead = _reader->TryRead("<XMLNS Xmlns=\"urn:x\"/>", SourceName, root);

            CHECK(wasRead == true);
            CHECK((root != nullptr && root->GetNameSpelling() == "XMLNS"));
            CHECK((root != nullptr && root->GetAttributeSpellings() == StringList{"Xmlns"}));
            CHECK(_logSink->GetEntries().empty());
        }

        TEST_CASE_FIXTURE(XmlSpecificationReaderSpec, "ReportsWhatIsRefusedBeneathARefusedElementInTheSameRead")
        {
            const std::string_view snippet = "<Brain xmlns=\"urn:x\">\n"
                                             "    <Region Radius=\"4\" radius=\"5\"/>\n"
                                             "    <Region Height=\"4\" HEIGHT=\"5\"/>\n"
                                             "</Brain>";

            std::shared_ptr<SpecificationNode> root;
            _reader->TryRead(snippet, SourceName, root);

            CHECK(_logSink->GetEntries() ==
                  StringList{
                      "Error test.xml Line 1, the Brain element declares the XML namespace \"urn:x\", and Gaia reads no XML namespace",
                      "Error test.xml Line 2, the Region element carries Radius twice, the second time as radius",
                      "Error test.xml Line 3, the Region element carries Height twice, the second time as HEIGHT",
                  });
        }

        TEST_CASE_FIXTURE(XmlSpecificationReaderSpec, "RefusesADocumentTypeDefinition")
        {
            // A definition can declare an attribute default the text never writes, which would load and be saved back
            // into the file, so the document is refused at the definition and no tree carries the default.
            const std::string_view snippet = "<!DOCTYPE Brain [<!ATTLIST Entry Veto CDATA \"true\">]>\n"
                                             "<Brain>\n"
                                             "    <Entry/>\n"
                                             "</Brain>";

            std::shared_ptr<SpecificationNode> root;
            bool wasRead = _reader->TryRead(snippet, SourceName, root);

            CHECK(wasRead == false);
            CHECK(root == nullptr);
            CHECK(_logSink->GetEntries() ==
                  StringList{
                      "Error test.xml Line 1, the document declares a document type, and Gaia reads no document type definition",
                  });
        }

        TEST_CASE_FIXTURE(XmlSpecificationReaderSpec, "ReturnsWithoutThrowingWhateverCharacterStandsAnywhereInADocument")
        {
            // Every value a char can take, the lone halves of a pair included, is put in the marked place of each of
            // SweepShapes. The shapes cover an element name, an attribute name, a prefix, a value and a Type as the
            // character and as a character reference, a comment in each place the reader keeps one, stray text, an
            // attribute name beside k and beside Type that may be the other's in another casing, and an attribute name
            // and an entity that a document type declares. A refused read has to log an error that names the reason. That
            // error must not come from the catch in TryRead, which reports an ArgumentException a SpecificationNode member
            // threw. Reaching that catch means the parser accepted something a member refuses and the reader called the
            // member without checking first, the way it checks NameProblem before the constructor and IndexOfAttribute
            // before SetAttribute.
            // Port: the C# runs the documents in parallel; the port reads them one after another. A member that refuses
            // asserts where the C# throws, so an assert stands for an exception, and the report the C# catch makes is the
            // port's "could not be built" report from _buildProblem.
            std::vector<std::string> failures;

            for (int index = 0; index < static_cast<int>(SweepShapes.size()) * 0x10000; index++)
            {
                int character = index % 0x10000;
                // Port only: shape, the shape SweepShapes[index / 0x10000] the C# indexes at each use.
                std::string shape(SweepShapes[static_cast<std::size_t>(index / 0x10000)]);
                std::string document = Replace(Replace(shape, "{c}", CharacterToString(character)), "{x}",
                                               Porting::FormatInvariantHex(character, 1));

                RecordingLogSink logSink;
                XmlSpecificationReader reader(logSink);

                int assertsBefore = AssertRecorder::GetCount();

                std::shared_ptr<SpecificationNode> root;
                bool wasRead = reader.TryRead(document, SourceName, root);

                if (wasRead != (root != nullptr))
                {
                    failures.push_back("U+" + Porting::FormatInvariantHex(character, 4) + " in " +
                                       shape + " returned " +
                                       (wasRead ? "True" : "False") + " beside its tree");
                }

                if (!wasRead && logSink.GetEntries().empty())
                {
                    failures.push_back("U+" + Porting::FormatInvariantHex(character, 4) + " in " +
                                       shape +
                                       " was refused in silence");
                }

                for (const std::string& entry : logSink.GetEntries())
                {
                    if (entry.find("could not be built") != std::string::npos)
                    {
                        failures.push_back("U+" + Porting::FormatInvariantHex(character, 4) + " in " +
                                           shape +
                                           " reached the guard, " + entry);
                    }
                }

                if (AssertRecorder::GetCount() != assertsBefore)
                {
                    failures.push_back("U+" + Porting::FormatInvariantHex(character, 4) + " in " +
                                       shape + " threw " +
                                       AssertRecorder::GetLastMessage());
                }
            }

            CHECK(failures == StringList{});
        }
    }
}

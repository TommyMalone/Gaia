#include <doctest.h>

#include <Factories/AttributeDescription.h>
#include <Porting/EnumerationEntry.h>
#include <Specifications/SpecificationNode.h>
#include <Specifications/XmlSpecificationReader.h>
#include <Specifications/XmlSpecificationWriter.h>

#include <array>
#include <cstddef>
#include <memory>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#include "Helpers/AssertRecorder.h"
#include "ListLogSink.h"

namespace Gaia::Core::HostSpecs
{
    using Gaia::Core::Factories::AttributeDescription;
    using Gaia::Core::Specifications::SpecificationNode;
    using Gaia::Core::Specifications::XmlSpecificationReader;
    using Gaia::Core::Specifications::XmlSpecificationWriter;

    /// <summary>
    ///     Proves that code outside the library can build a <see cref="SpecificationNode" /> tree, edit it, take each
    ///     edit back, and write it, through the public surface alone.
    /// </summary>
    /// <remarks>
    ///     What each member refuses is covered in SpecificationNodeSpec, in Gaia.Core.Tests. What is asserted here is
    ///     that the public members are enough to take back each edit and write the same text as before it. Some edits need
    ///     something read back before they can be taken back. A removed child needs its index, a removed attribute its index
    ///     and spelling, and cleared comments their text.
    /// </remarks>
    class SpecificationNodeHostSpec
    {
    public:
        SpecificationNodeHostSpec()
        {
            BuildOption();
        }

        void BuildOption()
        {
            _writer = std::make_unique<XmlSpecificationWriter>();

            _option = std::make_shared<SpecificationNode>("Option", "ConsiderationAndAction");
            _option->SetAttribute("Name", "Snipe");
            _option->AddLeadingComment(" Shoots from the tower. ");
            _option->AddTrailingComment(" More actions go here. ");

            _aim = std::make_shared<SpecificationNode>("Action", "Pause");
            _aim->SetAttribute("Name", "Aim");
            _aim->SetAttribute("Duration", "2");

            _actions = std::make_shared<SpecificationNode>("Actions");
            _actions->AddChild(_aim);
            _option->AddChild(_actions);
        }

    protected:
        static constexpr std::string_view WrittenOption = "<!-- Shoots from the tower. -->\n"
                                                          "<Option Type=\"ConsiderationAndAction\" Name=\"Snipe\">\n"
                                                          "    <Actions>\n"
                                                          "        <Action Type=\"Pause\" Name=\"Aim\" Duration=\"2\"/>\n"
                                                          "    </Actions>\n"
                                                          "    <!-- More actions go here. -->\n"
                                                          "</Option>\n";

        std::unique_ptr<XmlSpecificationWriter> _writer;
        std::shared_ptr<SpecificationNode> _option;
        std::shared_ptr<SpecificationNode> _actions;
        std::shared_ptr<SpecificationNode> _aim;

        // Port only: ReplaceLineEndings, string.ReplaceLineEndings("\n") for text whose line ends are CR LF, CR or LF.
        // The C# literal holds the line ends of the source file; the C++ literal holds line feeds already.
        static std::string ReplaceLineEndings(std::string_view text, std::string_view replacementText)
        {
            std::string replaced;

            for (std::size_t index = 0; index < text.size(); index++)
            {
                if (text[index] == '\r' || text[index] == '\n')
                {
                    replaced.append(replacementText);

                    if (text[index] == '\r' && index + 1 < text.size() && text[index + 1] == '\n')
                    {
                        index++;
                    }
                }
                else
                {
                    replaced += text[index];
                }
            }

            return replaced;
        }
    };

    namespace SpecificationNodeHostSpecHelpers
    {
        /// <summary>A game's own enumeration, public in the game's own code as a host's types are.</summary>
        enum class Stance
        {
            Crouch,
            Stand,
        };

        // Port only: StanceNames and DescribeEnumeration(Stance), the names C# reflection reads from the type, which a
        // game declares beside its own enumeration as the library's are.
        inline constexpr std::array<Porting::EnumerationEntry<Stance>, 2> StanceNames{{
            {Stance::Crouch, "Crouch"},
            {Stance::Stand, "Stand"},
        }};

        constexpr Porting::EnumerationDefinition<Stance, 2> DescribeEnumeration(Stance)
        {
            return {"Stance", false, StanceNames};
        }
    }

    TEST_SUITE("SpecificationNodeHostSpec")
    {
        TEST_CASE_FIXTURE(SpecificationNodeHostSpec, "WritesATreeBuiltInCode")
        {
            std::string written = _writer->Write(*_option);

            CHECK(written == ReplaceLineEndings(WrittenOption, "\n"));
        }

        TEST_CASE_FIXTURE(SpecificationNodeHostSpec, "ReadsBackTheTreeItWrote")
        {
            ListLogSink logSink;
            XmlSpecificationReader reader(logSink);

            std::shared_ptr<SpecificationNode> readBack;
            bool wasRead = reader.TryRead(_writer->Write(*_option), "built.xml", readBack);

            CHECK(wasRead == true);
            CHECK(logSink.GetEntries().empty());
            CHECK((readBack != nullptr && readBack->GetNameSpelling() == _option->GetNameSpelling()));
            CHECK((readBack != nullptr && readBack->GetTypeSpelling() == _option->GetTypeSpelling()));
            CHECK((readBack != nullptr && readBack->GetAttributeSpellings() == _option->GetAttributeSpellings()));
            CHECK((readBack != nullptr && readBack->GetChildren().size() > 0 &&
                   readBack->GetChildren()[0]->GetChildren().size() > 0 &&
                   readBack->GetChildren()[0]->GetChildren()[0]->GetParent() == readBack->GetChildren()[0].get()));
        }

        TEST_CASE_FIXTURE(SpecificationNodeHostSpec, "TakesBackTheChangeOfAValue")
        {
            std::string valueBefore;
            _aim->TryGetString("Duration", valueBefore);

            _aim->SetAttribute("duration", "3");
            std::string writtenChanged = _writer->Write(*_option);
            _aim->SetAttribute("DURATION", valueBefore);

            CHECK(writtenChanged != ReplaceLineEndings(WrittenOption, "\n"));
            CHECK_MESSAGE(_writer->Write(*_option) == ReplaceLineEndings(WrittenOption, "\n"),
                          "the attribute keeps the spelling and the place it had, whatever casing the change was made under");
        }

        TEST_CASE_FIXTURE(SpecificationNodeHostSpec, "TakesBackTheInsertionOfAChild")
        {
            auto fire = std::make_shared<SpecificationNode>("Action", "Fire");
            auto reload = std::make_shared<SpecificationNode>("Action", "Reload");

            _actions->InsertChild(0, fire);
            _actions->InsertChild(1, reload);
            std::string writtenWithBoth = _writer->Write(*_option);
            int reloadIndex = _actions->RemoveChild(*reload);
            int fireIndex = _actions->RemoveChild(*fire);

            CHECK(writtenWithBoth.find(
                      "<Action Type=\"Fire\"/>\n        <Action Type=\"Reload\"/>\n        <Action Type=\"Pause\"") !=
                  std::string::npos);
            CHECK_MESSAGE(reloadIndex == 1, "the index the child stood at, which an undo inserts it back at");
            CHECK(fireIndex == 0);
            CHECK(fire->GetParent() == nullptr);
            CHECK(_writer->Write(*_option) == ReplaceLineEndings(WrittenOption, "\n"));
        }

        TEST_CASE_FIXTURE(SpecificationNodeHostSpec, "TakesBackTheRemovalOfAnAttribute")
        {
            int nameIndex = _aim->IndexOfAttribute("name");
            std::string nameSpelling = _aim->GetAttributeSpellings()[static_cast<std::size_t>(nameIndex)];
            std::string nameValue;
            _aim->TryGetString("name", nameValue);

            bool wasRemoved = _aim->RemoveAttribute("name");
            std::string writtenWithoutName = _writer->Write(*_option);
            _aim->InsertAttribute(nameIndex, nameSpelling, nameValue);

            CHECK(wasRemoved == true);
            CHECK(writtenWithoutName.find("<Action Type=\"Pause\" Duration=\"2\"/>") != std::string::npos);
            CHECK(_writer->Write(*_option) == ReplaceLineEndings(WrittenOption, "\n"));
        }

        TEST_CASE_FIXTURE(SpecificationNodeHostSpec, "TakesBackTheClearingOfComments")
        {
            std::vector<std::string> leadingComments(_option->GetLeadingComments());
            std::vector<std::string> trailingComments(_option->GetTrailingComments());

            _option->ClearLeadingComments();
            _option->ClearTrailingComments();
            std::string writtenWithoutComments = _writer->Write(*_option);

            for (const std::string& comment : leadingComments)
            {
                _option->AddLeadingComment(comment);
            }

            for (const std::string& comment : trailingComments)
            {
                _option->AddTrailingComment(comment);
            }

            CHECK(writtenWithoutComments.find("<!--") == std::string::npos);
            CHECK(_writer->Write(*_option) == ReplaceLineEndings(WrittenOption, "\n"));
        }

        TEST_CASE_FIXTURE(SpecificationNodeHostSpec, "FindsTheNodeAReportNamesFromTheLineItWasWrittenOn")
        {
            std::unordered_map<const SpecificationNode*, int> lineByNode;
            _writer->Write(*_option, lineByNode);

            CHECK_MESSAGE(lineByNode.at(_option.get()) == 2, "the comment above the option is line 1");
            CHECK(lineByNode.at(_actions.get()) == 3);
            CHECK(lineByNode.at(_aim.get()) == 4);
        }

        TEST_CASE_FIXTURE(SpecificationNodeHostSpec, "ReadsAGamesOwnEnumerationThroughEitherTier")
        {
            using SpecificationNodeHostSpecHelpers::Stance;

            // Port: nameof(Stance.Stand) is the text "Stand".
            AttributeDescription stance = AttributeDescription::Enumeration<Stance>("Stance", "Stance", "Stand",
                                                                                    "How the character holds itself.");
            ListLogSink logSink;
            XmlSpecificationReader reader(logSink);
            std::shared_ptr<SpecificationNode> consideration;
            reader.TryRead("<Consideration Stance=\"crouch\" Cover=\"Prone\"/>", "stance.xml", consideration);

            Stance read{};
            bool wasStanceRead = consideration->ReadEnumeration(stance.GetName(), read);
            Stance cover{};
            bool wasCoverRead = consideration->ReadEnumeration("Cover", cover);
            Stance fallback{};
            bool hasFallback = consideration->TryGetEnumeration("Fallback", fallback);

            CHECK(stance.GetChoices().value_or(std::vector<std::string>()) == std::vector<std::string>{"Crouch", "Stand"});
            CHECK(wasStanceRead == true);
            CHECK(read == Stance::Crouch);
            CHECK(wasCoverRead == false);
            CHECK_MESSAGE(hasFallback == false, "the attribute is absent, which the silent tier does not report");
            CHECK(logSink.GetEntries() ==
                  std::vector<std::string>{
                      "Error stance.xml Line 1, the Consideration element's Cover is not Crouch or Stand, it reads \"Prone\"",
                  });
        }

        TEST_CASE_FIXTURE(SpecificationNodeHostSpec, "RefusesFromOutsideWhatItRefusesFromInside")
        {
            CHECK_ASSERTS(SpecificationNode("gaia:Option"));
            CHECK_ASSERTS(_aim->SetAttribute("Type", "Fire"));
            CHECK_ASSERTS(_actions->AddChild(_aim));
        }
    }
}

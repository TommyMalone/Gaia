#include <doctest.h>

#include <Factories/AttributeDescription.h>
#include <Helpers/AllocationCounter.h>
#include <Helpers/AssertRecorder.h>
#include <Helpers/RecordingLogSink.h>
#include <Helpers/SpecSupport.h>
#include <Porting/EnumerationEntry.h>
#include <Spatial/Rotation.h>
#include <Spatial/Vector2.h>
#include <Spatial/Vector3.h>
#include <Specifications/SpecificationNode.h>
#include <Specifications/XmlSpecificationReader.h>
#include <Specifications/XmlSpecificationWriter.h>
#include <Strings/AiString.h>

#include "Specifications/XmlSpecificationReaderSpec.h"

#include <array>
#include <cstddef>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace Gaia::Core::Tests::Specifications
{
    using Gaia::Core::Factories::AttributeDescription;
    using Gaia::Core::Spatial::Rotation;
    using Gaia::Core::Spatial::Vector2;
    using Gaia::Core::Spatial::Vector3;
    using Gaia::Core::Specifications::SpecificationNode;
    using Gaia::Core::Specifications::XmlSpecificationReader;
    using Gaia::Core::Specifications::XmlSpecificationWriter;
    using Gaia::Core::Strings::AiString;
    using Gaia::Core::Tests::Helpers::AllocationCounter;
    using Gaia::Core::Tests::Helpers::AssertRecorder;
    using Gaia::Core::Tests::Helpers::IsWithin;
    using Gaia::Core::Tests::Helpers::RecordingLogSink;
    using Gaia::Core::Tests::Helpers::StringList;


    /// <summary>
    ///     Covers <see cref="SpecificationNode" />, the typed attribute accessors in their silent TryGet tier and their
    ///     reporting Read tier, the enumeration's among them, and the members that build and edit a tree with what each
    ///     refuses.
    /// </summary>
    /// <remarks>
    ///     The accessor tests read one node parsed through <see cref="XmlSpecificationReader" />, whose element carries
    ///     well formed and malformed attributes side by side, and each reads only the ones it is about. The building tests
    ///     make their own nodes, and compare what <see cref="XmlSpecificationWriter" /> writes wherever the order or the
    ///     spelling of what a node holds is the claim.
    /// </remarks>
    class SpecificationNodeSpec
    {
    public:
        SpecificationNodeSpec()
        {
            ParseTheNode();
        }

        void ParseTheNode()
        {
            _logSink = std::make_unique<RecordingLogSink>();

            XmlSpecificationReader reader(*_logSink);
            std::shared_ptr<SpecificationNode> root;
            reader.TryRead(Snippet, SourceName, root);

            _node = root;
            _writer = std::make_unique<XmlSpecificationWriter>();
        }

    protected:
        static constexpr std::string_view SourceName = "guard.xml";

        static constexpr std::string_view Snippet =
            "<Region Type=\"Circle\" Name=\"KillZone\" Center=\"(0, 0, 150)\" Radius=\"40\" Ratio=\"1.5\" Attempts=\"10\"\n"
            "        IgnoreHeight=\"true\" Speed=\"fast\" Armed=\"yes\" Offset=\"(1, 2)\" Fraction=\"1,5\"\n"
            "        Corner=\"(0.5, -2.25)\" Facing=\"(0, 90, 0)\" Pace=\"run\" Gait=\"jog\"/>";

        std::unique_ptr<RecordingLogSink> _logSink;
        std::shared_ptr<SpecificationNode> _node;
        std::unique_ptr<XmlSpecificationWriter> _writer;

        /// <summary>Parses one element through a reader of its own on the fixture's sink, under the fixture's source name.</summary>
        std::shared_ptr<SpecificationNode> ParseProbe(std::string_view snippet)
        {
            XmlSpecificationReader reader(*_logSink);
            std::shared_ptr<SpecificationNode> probe;
            reader.TryRead(snippet, SourceName, probe);

            return probe;
        }

        /// <summary>Adds a child through AddChild, or through InsertChild at the front, which refuse the same children.</summary>
        static void Attach(SpecificationNode& parent, const std::shared_ptr<SpecificationNode>& child, bool throughInsert)
        {
            if (throughInsert)
            {
                parent.InsertChild(0, child);
            }
            else
            {
                parent.AddChild(child);
            }
        }

        // Port only: the three generic calls and typeof(TEnum).Name of the generic test, for one type, so that the test's
        // [TestCase] rows, each of its own type, share one loop.
        template <typename TEnum>
        static bool ReadEnumerationAs(const SpecificationNode& node, std::string_view name)
        {
            TEnum value{};
            return node.ReadEnumeration(name, value);
        }

        template <typename TEnum>
        static bool TryGetEnumerationAs(const SpecificationNode& node, std::string_view name)
        {
            TEnum value{};
            return node.TryGetEnumeration(name, value);
        }

        template <typename TEnum>
        static bool DescribeEnumerationAs()
        {
            static_cast<void>(AttributeDescription::Enumeration<TEnum>("Choice", "Choice", "Fast", "A choice."));
            return true;
        }

        template <typename TEnum>
        static std::string TypeNameOf()
        {
            return std::string(DescribeEnumeration(TEnum{}).TypeName);
        }

        // Port only: Replace, string.Replace with an ordinal search.
        static std::string Replace(std::string_view text, std::string_view oldValue, std::string_view newValue)
        {
            std::string replaced;
            std::size_t start = 0;

            for (std::size_t found = text.find(oldValue); found != std::string_view::npos;
                 found = text.find(oldValue, start))
            {
                replaced.append(text.substr(start, found - start)).append(newValue);
                start = found + oldValue.size();
            }

            replaced.append(text.substr(start));
            return replaced;
        }
    };

    namespace SpecificationNodeSpecHelpers
    {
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

        // Port only: ToString(Pace), the member's name as C#'s Enum.ToString gives it.
        inline std::string ToString(Pace pace)
        {
            for (const Porting::EnumerationEntry<Pace>& entry : PaceNames)
            {
                if (entry.Value == pace)
                {
                    return std::string(entry.Name);
                }
            }

            return std::to_string(static_cast<int>(pace));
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

        /// <summary>Two names for one value, each of which reads as that value.</summary>
        enum class Level
        {
            Low = 0,
            Bottom = 0,
            High = 1,
        };

        // Port only: LevelNames and DescribeEnumeration(Level), the names C# reflection reads from the type.
        inline constexpr std::array<Porting::EnumerationEntry<Level>, 3> LevelNames{{
            {Level::Low, "Low"},
            {Level::Bottom, "Bottom"},
            {Level::High, "High"},
        }};

        constexpr Porting::EnumerationDefinition<Level, 3> DescribeEnumeration(Level)
        {
            return {"Level", false, LevelNames};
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
    }

    using namespace SpecificationNodeSpecHelpers;

    TEST_SUITE("SpecificationNodeSpec")
    {
        TEST_CASE_FIXTURE(SpecificationNodeSpec, "ReadsEachKindThroughItsReadAccessor")
        {
            Vector3 killZoneCenter(0.0f, 0.0f, 150.0f);

            std::string name;
            CHECK(_node->ReadString("Name", name) == true);
            CHECK(name == "KillZone");
            float radius{};
            CHECK(_node->ReadFloat("Radius", radius) == true);
            CHECK(radius == 40.0f);
            int attempts{};
            CHECK(_node->ReadInt("Attempts", attempts) == true);
            CHECK(attempts == 10);
            bool ignoreHeight{};
            CHECK(_node->ReadBool("IgnoreHeight", ignoreHeight) == true);
            CHECK(ignoreHeight == true);
            Vector3 center;
            CHECK(_node->ReadVector3("Center", center) == true);
            CHECK(center == killZoneCenter);
            Vector2 corner;
            CHECK(_node->ReadVector2("Corner", corner) == true);
            CHECK(corner == Vector2(0.5f, -2.25f));
            Rotation facing;
            CHECK(_node->ReadRotation("Facing", facing) == true);
            CHECK_MESSAGE(IsWithin(facing.GetForward().GetX(), 1.0f, 0.001f), "a yaw of 90 faces right");
            Pace pace{};
            CHECK(_node->ReadEnumeration("Pace", pace) == true);
            CHECK(pace == Pace::Run);
            CHECK_MESSAGE(_logSink->GetEntries().empty(), "well formed reads report nothing");
        }

        TEST_CASE_FIXTURE(SpecificationNodeSpec, "ReportsARequiredAttributeThatIsMissing")
        {
            float height{};
            bool wasHeightRead = _node->ReadFloat("Height", height);
            bool sheltered{};
            bool wasShelteredRead = _node->ReadBool("Sheltered", sheltered);
            std::string label;
            bool wasLabelRead = _node->ReadString("Label", label);
            Vector3 waypoint;
            bool wasWaypointRead = _node->ReadVector3("Waypoint", waypoint);
            Pace stride{};
            bool wasStrideRead = _node->ReadEnumeration<Pace>("Stride", stride);
            int rounds{};
            bool wasRoundsRead = _node->ReadInt("Rounds", rounds);
            Rotation heading;
            bool wasHeadingRead = _node->ReadRotation("Heading", heading);

            CHECK(wasHeightRead == false);
            CHECK(wasShelteredRead == false);
            CHECK(wasLabelRead == false);
            CHECK(wasWaypointRead == false);
            CHECK(wasStrideRead == false);
            CHECK(wasRoundsRead == false);
            CHECK(wasHeadingRead == false);
            CHECK(_logSink->GetEntries() == StringList{
                                                "Error guard.xml Line 1, the Region element has no Height attribute",
                                                "Error guard.xml Line 1, the Region element has no Sheltered attribute",
                                                "Error guard.xml Line 1, the Region element has no Label attribute",
                                                "Error guard.xml Line 1, the Region element has no Waypoint attribute",
                                                "Error guard.xml Line 1, the Region element has no Stride attribute",
                                                "Error guard.xml Line 1, the Region element has no Rounds attribute",
                                                "Error guard.xml Line 1, the Region element has no Heading attribute",
                                            });
        }

        TEST_CASE_FIXTURE(SpecificationNodeSpec, "NamesTheElementAsTheDocumentSpellsIt")
        {
            // AiStringTable keeps the casing it met first, so the name is planted in one casing before the document is
            // parsed in another. Each of the three reports then shows which spelling it prints.
            AiString planted("Gizmo");

            XmlSpecificationReader reader(*_logSink);
            std::shared_ptr<SpecificationNode> root;
            reader.TryRead("<gIZMO Armed=\"yes\" Rank=\"1\" Veto=\"true\"/>", SourceName, root);

            REQUIRE(root != nullptr);
            bool armed{};
            root->ReadBool("Armed", armed);
            float height{};
            root->ReadFloat("Height", height);
            root->ReportConflict("Veto", "Rank");

            CHECK_MESSAGE(planted.GetText() == "Gizmo", "the table met the name in the planted casing first");
            CHECK(_logSink->GetEntries() ==
                  StringList{
                      "Error guard.xml Line 1, the gIZMO element's Armed is not true or false, it reads \"yes\"",
                      "Error guard.xml Line 1, the gIZMO element has no Height attribute",
                      "Error guard.xml Line 1, the gIZMO element mixes Veto with Rank",
                  });
        }

        TEST_CASE_FIXTURE(SpecificationNodeSpec, "ReportsAMalformedValueThroughEitherTier")
        {
            float speed{};
            bool hasSpeed = _node->TryGetFloat("Speed", speed);
            bool armed{};
            bool wasArmedRead = _node->ReadBool("Armed", armed);
            Vector3 offset;
            bool hasOffset = _node->TryGetVector3("Offset", offset);
            Vector2 center;
            bool wasCenterReadFlat = _node->ReadVector2("Center", center);
            Rotation offsetAsRotation;
            bool hasOffsetAsRotation = _node->TryGetRotation("Offset", offsetAsRotation);
            int fractionCount{};
            bool hasFractionCount = _node->TryGetInt("Fraction", fractionCount);
            Pace gait{};
            bool hasGait = _node->TryGetEnumeration("Gait", gait);

            CHECK(hasSpeed == false);
            CHECK(wasArmedRead == false);
            CHECK(hasOffset == false);
            CHECK_MESSAGE(wasCenterReadFlat == false, "three components is not a point in a plane");
            CHECK(hasOffsetAsRotation == false);
            CHECK(hasFractionCount == false);
            CHECK(hasGait == false);
            CHECK(_logSink->GetEntries() ==
                  StringList{
                      // @formatter:off
                      "Error guard.xml Line 1, the Region element's Speed is not a number, it reads \"fast\"",
                      "Error guard.xml Line 1, the Region element's Armed is not true or false, it reads \"yes\"",
                      "Error guard.xml Line 1, the Region element's Offset is not a tuple like (0, 1.5, 300), it reads \"(1, 2)\"",
                      "Error guard.xml Line 1, the Region element's Center is not a tuple like (0, 1.5), it reads \"(0, 0, 150)\"",
                      "Error guard.xml Line 1, the Region element's Offset is not pitch, yaw and roll in degrees like (0, 45, 0), it reads \"(1, 2)\"",
                      "Error guard.xml Line 1, the Region element's Fraction is not a whole number, it reads \"1,5\"",
                      "Error guard.xml Line 1, the Region element's Gait is not Walk, Run or Sprint, it reads \"jog\"",
                      // @formatter:on
                  });
        }

        TEST_CASE_FIXTURE(SpecificationNodeSpec, "RefusesATupleMissingEitherParenthesis")
        {
            // Each text lacks one parenthesis, and dropping its first and last character leaves "1, 2, 3", which reads as
            // three numbers. So a check that took either parenthesis as enough would read each as a vector.
            SpecificationNode region("Region");
            region.SetAttribute("NoOpening", "11, 2, 3)");
            region.SetAttribute("NoClosing", "(1, 2, 34");

            Vector3 noOpening;
            bool wasNoOpeningRead = region.ReadVector3("NoOpening", noOpening);
            Vector3 noClosing;
            bool wasNoClosingRead = region.ReadVector3("NoClosing", noClosing);

            CHECK_MESSAGE(wasNoOpeningRead == false, "no opening parenthesis");
            CHECK_MESSAGE(wasNoClosingRead == false, "no closing parenthesis");
        }

        TEST_CASE_FIXTURE(SpecificationNodeSpec, "BuildsARotationFromItsAnglesInTheOrderTyped")
        {
            // Each angle differs from the other two, so an angle passed in another's place builds another turn.
            SpecificationNode region("Region");
            region.SetAttribute("Facing", "(10, 20, 30)");
            Rotation turnTyped = Rotation::FromEulerAngles(10.0f, 20.0f, 30.0f);

            Rotation facing;
            bool wasFacingRead = region.ReadRotation("Facing", facing);

            CHECK(wasFacingRead == true);
            CHECK(facing == turnTyped);
        }

        TEST_CASE_FIXTURE(SpecificationNodeSpec, "StaysSilentAboutAnOptionalAttributeThatIsAbsent")
        {
            float height{};
            bool hasHeight = _node->TryGetFloat("Height", height);
            bool visible{};
            bool hasVisible = _node->TryGetBool("Visible", visible);
            Vector2 origin;
            bool hasOrigin = _node->TryGetVector2("Origin", origin);
            std::string label;
            bool hasLabel = _node->TryGetString("Label", label);
            Pace stride{};
            bool hasStride = _node->TryGetEnumeration<Pace>("Stride", stride);

            CHECK(hasHeight == false);
            CHECK(hasVisible == false);
            CHECK(hasOrigin == false);
            CHECK(hasLabel == false);
            CHECK(hasStride == false);
            CHECK(_logSink->GetEntries().empty());
        }

        TEST_CASE_FIXTURE(SpecificationNodeSpec, "ParsesWithInvariantCulture")
        {
            // A comma is a tuple separator rather than a decimal mark, whatever culture the host runs under.
            float ratio{};
            bool hasRatio = _node->ReadFloat("Ratio", ratio);
            float fraction{};
            bool hasFraction = _node->ReadFloat("Fraction", fraction);

            CHECK(hasRatio == true);
            CHECK(ratio == 1.5f);
            CHECK(hasFraction == false);
            CHECK(_logSink->GetEntries() ==
                  StringList{
                      "Error guard.xml Line 1, the Region element's Fraction is not a number, it reads \"1,5\"",
                  });
        }

        TEST_CASE_FIXTURE(SpecificationNodeSpec, "KnowsWhichAttributesTheElementCarries")
        {
            CHECK(_node->HasAttribute("Radius") == true);
            CHECK(_node->HasAttribute("Missing") == false);
            CHECK_MESSAGE(_logSink->GetEntries().empty(), "presence checks report nothing");
        }

        TEST_CASE_FIXTURE(SpecificationNodeSpec, "ReadsABoolInAnyCasing")
        {
            XmlSpecificationReader reader(*_logSink);

            std::shared_ptr<SpecificationNode> root;
            reader.TryRead("<Region Marked=\"True\" Guarded=\"FALSE\"/>", SourceName, root);

            bool marked{};
            CHECK((root != nullptr && root->ReadBool("Marked", marked) == true));
            CHECK(marked == true);
            bool guarded{};
            CHECK((root != nullptr && root->ReadBool("Guarded", guarded) == true));
            CHECK(guarded == false);
            CHECK(_logSink->GetEntries().empty());
        }

        TEST_CASE_FIXTURE(SpecificationNodeSpec, "ReadsAnEnumerationNameInAnyCasing")
        {
            struct Row
            {
                std::string text;
                std::string member;
            };

            const Row rows[] = {
                {"walk", "Walk"},
                {"RUN", "Run"},
                {"sPRINT", "Sprint"},
            };

            for (const Row& row : rows)
            {
                const std::string& text = row.text;
                const std::string& member = row.member;
                CAPTURE(text);
                ParseTheNode();

                std::shared_ptr<SpecificationNode> probe = ParseProbe("<Probe Pace=\"" + text + "\"/>");

                Pace pace{};
                CHECK((probe != nullptr && probe->ReadEnumeration("Pace", pace) == true));
                CHECK(ToString(pace) == member);
                CHECK(_logSink->GetEntries().empty());
            }
        }

        TEST_CASE_FIXTURE(SpecificationNodeSpec, "RefusesTextThatIsNotOneWholeName")
        {
            const std::string rows[] = {"1", "0", "Walk, Run", "", " Walk", "Walk ", "Jog"};

            for (const std::string& text : rows)
            {
                CAPTURE(text);
                ParseTheNode();

                // Enum.TryParse, ignoring casing, reads every case but the empty text and Jog. It reads "1" as Run, "0" and
                // either spaced name as Walk, and "Walk, Run" as Run, the two values combined. A reader that trims reads the
                // two spaced names.
                std::shared_ptr<SpecificationNode> probe = ParseProbe("<Probe Pace=\"" + text + "\"/>");

                Pace pace{};
                CHECK((probe != nullptr && probe->ReadEnumeration("Pace", pace) == false));
                CHECK(_logSink->GetEntries() ==
                      StringList{
                          "Error guard.xml Line 1, the Probe element's Pace is not Walk, Run or Sprint, it reads \"" + text + "\"",
                      });
            }
        }

        TEST_CASE_FIXTURE(SpecificationNodeSpec, "ReadsAMemberDeclaredOutOfOrderAsItsOwnValue")
        {
            // Names taken in declared order beside values taken in value order would read Second as 1.
            std::shared_ptr<SpecificationNode> probe = ParseProbe("<Probe Later=\"Second\" Earlier=\"First\"/>");

            Order later{};
            CHECK((probe != nullptr && probe->ReadEnumeration("Later", later) == true));
            CHECK(static_cast<int>(later) == 2);
            Order earlier{};
            CHECK((probe != nullptr && probe->ReadEnumeration("Earlier", earlier) == true));
            CHECK(static_cast<int>(earlier) == 1);
        }

        TEST_CASE_FIXTURE(SpecificationNodeSpec, "ReadsEachAliasAsTheValueItShares")
        {
            std::shared_ptr<SpecificationNode> probe = ParseProbe("<Probe Floor=\"Bottom\" Ground=\"low\" Top=\"High\"/>");

            Level floor{};
            CHECK((probe != nullptr && probe->ReadEnumeration("Floor", floor) == true));
            CHECK(static_cast<int>(floor) == 0);
            Level ground{};
            CHECK((probe != nullptr && probe->ReadEnumeration("Ground", ground) == true));
            CHECK(static_cast<int>(ground) == 0);
            Level top{};
            CHECK((probe != nullptr && probe->ReadEnumeration("Top", top) == true));
            CHECK(static_cast<int>(top) == 1);
            CHECK(_logSink->GetEntries().empty());
        }

        TEST_CASE_FIXTURE(SpecificationNodeSpec, "RefusesAnEnumerationAFileCannotNameMemberByMember")
        {
            struct Row
            {
                bool (*readEnumeration)(const SpecificationNode&, std::string_view);
                bool (*tryGetEnumeration)(const SpecificationNode&, std::string_view);
                bool (*describeEnumeration)();
                std::string (*typeNameOf)();
            };

            const Row rows[] = {
                {&ReadEnumerationAs<Mask>, &TryGetEnumerationAs<Mask>, &DescribeEnumerationAs<Mask>, &TypeNameOf<Mask>},
                {&ReadEnumerationAs<Empty>, &TryGetEnumerationAs<Empty>, &DescribeEnumerationAs<Empty>, &TypeNameOf<Empty>},
                {&ReadEnumerationAs<Twins>, &TryGetEnumerationAs<Twins>, &DescribeEnumerationAs<Twins>, &TypeNameOf<Twins>},
            };

            for (const Row& row : rows)
            {
                // The reader that is silent about absence is asked for an attribute the element does not carry, so a check
                // made only once the text is found lets it pass.
                SpecificationNode probe("Probe");
                probe.SetAttribute("Choice", "Fast");
                std::string typeName = row.typeNameOf();
                CAPTURE(typeName);

                CHECK_ASSERTS(row.readEnumeration(probe, "Choice"));
                CHECK(AssertRecorder::GetLastMessage().find(typeName) != std::string::npos);
                CHECK_ASSERTS(row.tryGetEnumeration(probe, "Absent"));
                CHECK(AssertRecorder::GetLastMessage().find(typeName) != std::string::npos);
                CHECK_ASSERTS(row.describeEnumeration());
                CHECK(AssertRecorder::GetLastMessage().find(typeName) != std::string::npos);
            }
        }

        TEST_CASE_FIXTURE(SpecificationNodeSpec, "ReadsEveryChoiceItsDescriptionLists")
        {
            AttributeDescription described = AttributeDescription::Enumeration<Pace>("Pace", "Pace", "Walk", "How fast.");
            SpecificationNode probe("Probe");

            CHECK(described.GetChoices().value_or(StringList()).size() == 3);

            for (const std::string& choice : described.GetChoices().value_or(StringList()))
            {
                probe.SetAttribute("Pace", choice);

                Pace pace{};
                CHECK_MESSAGE(probe.ReadEnumeration("Pace", pace) == true, ("the choice " + choice + " reads"));
                CHECK(ToString(pace) == choice);
            }
        }

        TEST_CASE_FIXTURE(SpecificationNodeSpec, "ReadsAnEnumerationWithoutAllocating")
        {
            // The type's table is built the first time the type is read, so one read is made before the reads measured.
            const int reads = 1000;
            AiString paceName = "Pace";

            Pace pace{};
            _node->ReadEnumeration(paceName, pace);

            int readsThatSucceeded = 0;
            std::size_t bytesBefore = AllocationCounter::GetAllocatedBytes();

            for (int read = 0; read < reads; read++)
            {
                if (_node->ReadEnumeration(paceName, pace))
                {
                    readsThatSucceeded++;
                }
            }

            std::size_t bytesAllocated = AllocationCounter::GetAllocatedBytes() - bytesBefore;

            CHECK(readsThatSucceeded == reads);
            CHECK_MESSAGE(bytesAllocated == 0u,
                          "reading " << reads << " enumeration attributes must not feed the collector");
        }

        TEST_CASE_FIXTURE(SpecificationNodeSpec, "ReadsAnAttributeThatWasSetInCode")
        {
            SpecificationNode region("Region", "Circle");
            region.SetAttribute("Radius", "40");

            float radius{};
            bool wasRead = region.ReadFloat("radius", radius);

            CHECK_MESSAGE(wasRead == true, "a name matches in any casing");
            CHECK(radius == 40.0f);
        }

        TEST_CASE_FIXTURE(SpecificationNodeSpec, "KeepsTheSpellingsItWasBuiltWith")
        {
            SpecificationNode region("rEGION", "cIRCLE");
            region.SetAttribute("rADIUS", "40");

            CHECK(region.GetNameSpelling() == "rEGION");
            CHECK(region.GetTypeSpelling() == "cIRCLE");
            CHECK(region.GetAttributeSpellings() == StringList{"rADIUS"});
        }

        TEST_CASE_FIXTURE(SpecificationNodeSpec, "RefusesAnElementNameTheWriterCouldNotWrite")
        {
            const std::string rows[] = {"A Region", "gaia:Region", "", "xmlns", "7Region"};

            for (const std::string& name : rows)
            {
                CAPTURE(name);

                CHECK_ASSERTS(SpecificationNode(name));
            }
        }

        TEST_CASE_FIXTURE(SpecificationNodeSpec, "RefusesAnAttributeNameTheWriterCouldNotWrite")
        {
            const std::string rows[] = {"A Radius", "gaia:Radius", "", "xmlns"};

            for (const std::string& name : rows)
            {
                CAPTURE(name);
                SpecificationNode region("Region");

                CHECK_ASSERTS(region.SetAttribute(name, "4"));
                CHECK_ASSERTS(region.InsertAttribute(0, name, "4"));
                CHECK(region.GetAttributeSpellings().empty());
            }
        }

        TEST_CASE_FIXTURE(SpecificationNodeSpec, "SaysThatAColonIsRefusedBecauseNoNamespaceIsRead")
        {
            CHECK_ASSERTS(SpecificationNode("gaia:Region"));
            CHECK(AssertRecorder::GetLastMessage().find("Gaia reads no XML namespace") != std::string::npos);
        }

        TEST_CASE_FIXTURE(SpecificationNodeSpec, "TakesXmlnsInAnotherCasingAsAnOrdinaryName")
        {
            SpecificationNode node("XMLNS");
            node.SetAttribute("Xmlns", "4");

            CHECK(_writer->Write(node) == "<XMLNS Xmlns=\"4\"/>\n");
        }

        TEST_CASE_FIXTURE(SpecificationNodeSpec, "RefusesAValueHoldingACharacterXmlCannotCarry")
        {
            const int rows[] = {0x0001, 0xFFFE, 0xD800, 0xDC00};

            for (int character : rows)
            {
                CAPTURE(character);

                std::string value = "a" + XmlSpecificationReaderSpec::CharacterToString(character) + "b";
                SpecificationNode region("Region");
                region.SetAttribute("Note", "kept");

                CHECK_ASSERTS(region.SetAttribute("Note", value));
                CHECK_ASSERTS(region.InsertAttribute(0, "Other", value));
                CHECK(_writer->Write(region) == "<Region Note=\"kept\"/>\n");
            }
        }

        TEST_CASE_FIXTURE(SpecificationNodeSpec, "RefusesAValueHoldingTheTwoHalvesOfACharacterInTheWrongOrder")
        {
            SpecificationNode region("Region");

            // Port: "a\uDC00\uD801b", each half in its own three-byte form.
            CHECK_ASSERTS(region.SetAttribute("Note", "a\xED\xB0\x80\xED\xA0\x81" "b"));
        }

        TEST_CASE_FIXTURE(SpecificationNodeSpec, "TakesAValueHoldingACharacterOutsideTheFirstPlane")
        {
            SpecificationNode region("Region");

            region.SetAttribute("Note", "a\U00010400b");

            CHECK(_writer->Write(region) == "<Region Note=\"a\U00010400b\"/>\n");
        }

        TEST_CASE_FIXTURE(SpecificationNodeSpec, "RefusesATypeHoldingACharacterXmlCannotCarry")
        {
            CHECK_ASSERTS(SpecificationNode("Region", "Cir\u0001cle"));
        }

        TEST_CASE_FIXTURE(SpecificationNodeSpec, "RefusesACommentHoldingACharacterXmlCannotCarry")
        {
            SpecificationNode region("Region");

            CHECK_ASSERTS(region.AddLeadingComment("a\u0001b"));
            CHECK_ASSERTS(region.AddTrailingComment("a\u0001b"));
        }

        TEST_CASE_FIXTURE(SpecificationNodeSpec, "RefusesACommentThatWouldNotReadBackAsItself")
        {
            struct Row
            {
                std::string escapedComment;
                std::string reason;
            };

            const Row rows[] = {
                {"a--b", "two hyphens end a comment"},
                {"--a", "two hyphens end a comment at its start as well"},
                {"a-", "the closing marker would make the last hyphen two"},
                {"a\\rb", "a parser turns a carriage return into a line feed"},
                {"\\ra", "a parser turns a carriage return at the start into a line feed as well"},
            };

            for (const Row& row : rows)
            {
                const std::string& escapedComment = row.escapedComment;
                const std::string& reason = row.reason;
                CAPTURE(reason);

                std::string comment = Replace(escapedComment, "\\r", "\r");

                SpecificationNode region("Region");

                CHECK_ASSERTS(region.AddLeadingComment(comment));
                CHECK_ASSERTS(region.AddTrailingComment(comment));
                CHECK(region.GetLeadingComments().empty());
                CHECK(region.GetTrailingComments().empty());
            }
        }

        TEST_CASE_FIXTURE(SpecificationNodeSpec, "ChangesOnlyTheValueWhenANameItCarriesIsSetInAnotherCasing")
        {
            SpecificationNode region("Region");
            region.SetAttribute("Radius", "4");
            region.SetAttribute("Height", "2");

            region.SetAttribute("radius", "5");

            CHECK(_writer->Write(region) == "<Region Radius=\"5\" Height=\"2\"/>\n");
        }

        TEST_CASE_FIXTURE(SpecificationNodeSpec, "RefusesToInsertANameItAlreadyCarries")
        {
            SpecificationNode region("Region");
            region.SetAttribute("Radius", "4");

            CHECK_ASSERTS(region.InsertAttribute(0, "radius", "5"));
            CHECK(_writer->Write(region) == "<Region Radius=\"4\"/>\n");
        }

        TEST_CASE_FIXTURE(SpecificationNodeSpec, "RefusesTheTypeAsAnAttributeInAnyCasing")
        {
            const std::string rows[] = {"Type", "type", "TYPE"};

            for (const std::string& name : rows)
            {
                CAPTURE(name);
                SpecificationNode region("Region", "Circle");

                CHECK_ASSERTS(region.SetAttribute(name, "Sphere"));
                CHECK_ASSERTS(region.InsertAttribute(0, name, "Sphere"));
                CHECK(_writer->Write(region) == "<Region Type=\"Circle\"/>\n");
            }
        }

        TEST_CASE_FIXTURE(SpecificationNodeSpec, "GivesAChildItsParent")
        {
            auto option = std::make_shared<SpecificationNode>("Option");
            auto action = std::make_shared<SpecificationNode>("Action");

            option->AddChild(action);

            CHECK(action->GetParent() == option.get());
            CHECK(option->GetParent() == nullptr);
        }

        TEST_CASE_FIXTURE(SpecificationNodeSpec, "LeavesARemovedChildWithoutAParent")
        {
            auto option = std::make_shared<SpecificationNode>("Option");
            auto action = std::make_shared<SpecificationNode>("Action");
            option->AddChild(action);

            option->RemoveChild(*action);

            CHECK(action->GetParent() == nullptr);
            CHECK(option->GetChildren().empty());
        }

        TEST_CASE_FIXTURE(SpecificationNodeSpec, "ReportsNoIndexForANodeThatIsNotItsChild")
        {
            auto option = std::make_shared<SpecificationNode>("Option");
            auto stranger = std::make_shared<SpecificationNode>("Action");

            CHECK(option->RemoveChild(*stranger) == -1);
        }

        TEST_CASE_FIXTURE(SpecificationNodeSpec, "RefusesToHoldItself")
        {
            for (bool throughInsert : {false, true})
            {
                CAPTURE(throughInsert);
                auto option = std::make_shared<SpecificationNode>("Option");

                CHECK_ASSERTS(Attach(*option, option, throughInsert));
                CHECK(option->GetChildren().empty());
            }
        }

        TEST_CASE_FIXTURE(SpecificationNodeSpec, "RefusesToHoldOneOfItsAncestors")
        {
            for (bool throughInsert : {false, true})
            {
                CAPTURE(throughInsert);
                auto brain = std::make_shared<SpecificationNode>("Brain");
                auto reasoner = std::make_shared<SpecificationNode>("Reasoner");
                auto option = std::make_shared<SpecificationNode>("Option");
                brain->AddChild(reasoner);
                reasoner->AddChild(option);

                CHECK_ASSERTS(Attach(*option, brain, throughInsert));
                CHECK(option->GetChildren().empty());
                CHECK(brain->GetParent() == nullptr);
            }
        }

        TEST_CASE_FIXTURE(SpecificationNodeSpec, "RefusesAChildThatAnotherNodeHolds")
        {
            for (bool throughInsert : {false, true})
            {
                CAPTURE(throughInsert);
                auto firstOption = std::make_shared<SpecificationNode>("Option");
                auto secondOption = std::make_shared<SpecificationNode>("Option");
                auto action = std::make_shared<SpecificationNode>("Action");
                firstOption->AddChild(action);

                CHECK_ASSERTS(Attach(*secondOption, action, throughInsert));
                CHECK(secondOption->GetChildren().empty());
                CHECK(action->GetParent() == firstOption.get());
            }
        }

        TEST_CASE_FIXTURE(SpecificationNodeSpec, "RefusesAChildItAlreadyHolds")
        {
            for (bool throughInsert : {false, true})
            {
                CAPTURE(throughInsert);
                auto option = std::make_shared<SpecificationNode>("Option");
                auto action = std::make_shared<SpecificationNode>("Action");
                option->AddChild(action);

                CHECK_ASSERTS(Attach(*option, action, throughInsert));
                CHECK_MESSAGE(option->GetChildren().size() == 1u, "written twice, the node would read back as two");
            }
        }

        TEST_CASE_FIXTURE(SpecificationNodeSpec, "RefusesAChildIndexOutsideItsChildren")
        {
            for (int index : {-1, 2})
            {
                CAPTURE(index);
                auto option = std::make_shared<SpecificationNode>("Option");
                auto onlyChild = std::make_shared<SpecificationNode>("Action");
                auto refused = std::make_shared<SpecificationNode>("Consideration");
                option->AddChild(onlyChild);

                CHECK_ASSERTS(option->InsertChild(index, refused));
                CHECK(AssertRecorder::GetLastMessage().find("from 0 to the 1 children") != std::string::npos);
                CHECK(option->GetChildren() == std::vector<std::shared_ptr<SpecificationNode>>{onlyChild});
                CHECK(refused->GetParent() == nullptr);
            }
        }

        TEST_CASE_FIXTURE(SpecificationNodeSpec, "RefusesAnAttributeIndexOutsideItsAttributes")
        {
            for (int index : {-1, 2})
            {
                CAPTURE(index);
                SpecificationNode region("Region");
                region.SetAttribute("Radius", "4");

                CHECK_ASSERTS(region.InsertAttribute(index, "Height", "2"));
                CHECK(AssertRecorder::GetLastMessage().find("from 0 to the 1 attributes") != std::string::npos);
                CHECK(_writer->Write(region) == "<Region Radius=\"4\"/>\n");
                CHECK(region.HasAttribute("Height") == false);
            }
        }

        TEST_CASE_FIXTURE(SpecificationNodeSpec, "FindsAnAttributeItCarriesInAnyCasing")
        {
            CHECK(_node->IndexOfAttribute("CENTER") == 1);
            CHECK(_node->IndexOfAttribute("Missing") == -1);
        }

        TEST_CASE_FIXTURE(SpecificationNodeSpec, "ReportsThatAnAbsentAttributeWasNotRemoved")
        {
            SpecificationNode region("Region");
            region.SetAttribute("Radius", "4");

            CHECK(region.RemoveAttribute("Height") == false);
            CHECK(region.RemoveAttribute("RADIUS") == true);
            CHECK(region.HasAttribute("Radius") == false);
        }
    }
}

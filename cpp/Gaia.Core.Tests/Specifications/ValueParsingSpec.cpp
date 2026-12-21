#include <doctest.h>

#include <Helpers/SpecSupport.h>
#include <Spatial/Vector2.h>
#include <Spatial/Vector3.h>
#include <Specifications/ValueParsing.h>

#include <optional>
#include <string>
#include <vector>

namespace Gaia::Core::Tests::Specifications
{
    using Gaia::Core::Spatial::Vector2;
    using Gaia::Core::Spatial::Vector3;
    using Gaia::Core::Specifications::ValueParsing;

    /// <summary>Covers <see cref="ValueParsing" />, what each function reads as a value of its kind and what it refuses.</summary>
    /// <remarks>
    ///     The texts of TakesWhatTheNodesReadersTake are the ones the tests of <see cref="SpecificationNodeSpec" /> give
    ///     the node's readers. Each goes through the function for its kind and reads as the value that test reads, or is
    ///     refused where that test reports it.
    /// </remarks>
    namespace ValueParsingSpecHelpers
    {
        /// <summary>The names of Pace, the enumeration SpecificationNodeSpec reads its Pace and Gait attributes as.</summary>
        // Port: the static readonly field is a function holding the list as a local static.
        inline const std::vector<std::string>& PaceChoices()
        {
            static const std::vector<std::string> paceChoices = {"Walk", "Run", "Sprint"};
            return paceChoices;
        }

        /// <summary>The choice the text matches, as the list spells it, or null when it matches none.</summary>
        inline std::optional<std::string> MatchOf(std::string_view text, const std::vector<std::string>& choices)
        {
            std::string choice;
            return ValueParsing::TryMatchChoice(text, choices, choice) ? std::optional<std::string>(choice)
                                                                       : std::nullopt;
        }
    }

    TEST_SUITE("ValueParsingSpec")
    {
        using namespace ValueParsingSpecHelpers;

        TEST_CASE("ReportsNothing")
        {
            // Port: the two [TestCase] rows, each run in turn as malformed.
            for (std::string malformed : {std::string("ture"), std::string("")})
            {
                CAPTURE(malformed);

                // No function takes a sink and the spec makes none, so a function has nothing to report to. The text
                // ture is true misspelled, and the empty text is an attribute typed with nothing between its quotes.
                // Neither reads as a value of any kind.
                bool ignoredBool = false;
                int ignoredInt = 0;
                float ignoredFloat = 0.0f;
                Vector2 ignoredVector2;
                Vector3 ignoredVector3;
                float ignoredPitch = 0.0f;
                float ignoredYaw = 0.0f;
                float ignoredRoll = 0.0f;
                std::string ignoredChoice;

                CHECK(ValueParsing::TryParseBool(malformed, ignoredBool) == false);
                CHECK(ValueParsing::TryParseInt(malformed, ignoredInt) == false);
                CHECK(ValueParsing::TryParseFloat(malformed, ignoredFloat) == false);
                CHECK(ValueParsing::TryParseVector2(malformed, ignoredVector2) == false);
                CHECK(ValueParsing::TryParseVector3(malformed, ignoredVector3) == false);
                CHECK(ValueParsing::TryParseRotation(malformed, ignoredPitch, ignoredYaw, ignoredRoll) == false);
                CHECK(ValueParsing::TryMatchChoice(malformed, PaceChoices(), ignoredChoice) == false);
            }
        }

        TEST_CASE("TakesWhatTheNodesReadersTake")
        {
            // Each message names the attribute the reader's test reads the text under. Where that test reads one
            // attribute in several texts, the message is the text. Each list of choices holds the member names of an
            // enumeration that test reads. A comma separates a tuple's parts and marks no decimal, so Fraction's 1,5 is
            // refused as a number and as a whole number. A function that read a decimal comma would take it as 1.5.
            Vector3 killZoneCenter(0.0f, 0.0f, 150.0f);
            Vector2 corner(0.5f, -2.25f);
            std::vector<std::string> notOneWholeNames = {"1", "0", "Walk, Run", "", " Walk", "Walk ", "Jog"};
            std::vector<std::string> orderChoices = {"First", "Second"};
            std::vector<std::string> levelChoices = {"Low", "Bottom", "High"};

            // Port: the out locals the C# declares inside the asserts, declared before them.
            float radius = 0.0f;
            float ratio = 0.0f;
            float ignoredFloat = 0.0f;
            int attempts = 0;
            int ignoredInt = 0;
            bool ignoreHeight = false;
            bool marked = false;
            bool guarded = false;
            bool ignoredBool = false;
            Vector3 center;
            Vector3 ignoredVector3;
            Vector2 cornerRead;
            Vector2 ignoredVector2;
            float pitch = 0.0f;
            float yaw = 0.0f;
            float roll = 0.0f;
            float ignoredPitch = 0.0f;
            float ignoredYaw = 0.0f;
            float ignoredRoll = 0.0f;

            CHECK_MESSAGE(ValueParsing::TryParseFloat("40", radius) == true, "Radius");
            CHECK(radius == 40.0f);
            CHECK_MESSAGE(ValueParsing::TryParseFloat("1.5", ratio) == true, "Ratio");
            CHECK(ratio == 1.5f);
            CHECK_MESSAGE(ValueParsing::TryParseFloat("fast", ignoredFloat) == false, "Speed");
            CHECK_MESSAGE(ValueParsing::TryParseFloat("1,5", ignoredFloat) == false, "Fraction as a number");

            CHECK_MESSAGE(ValueParsing::TryParseInt("10", attempts) == true, "Attempts");
            CHECK(attempts == 10);
            CHECK_MESSAGE(ValueParsing::TryParseInt("1,5", ignoredInt) == false, "Fraction as a whole number");

            CHECK_MESSAGE(ValueParsing::TryParseBool("true", ignoreHeight) == true, "IgnoreHeight");
            CHECK(ignoreHeight == true);
            CHECK_MESSAGE(ValueParsing::TryParseBool("True", marked) == true, "Marked");
            CHECK(marked == true);
            CHECK_MESSAGE(ValueParsing::TryParseBool("FALSE", guarded) == true, "Guarded");
            CHECK(guarded == false);
            CHECK_MESSAGE(ValueParsing::TryParseBool("yes", ignoredBool) == false, "Armed");

            CHECK_MESSAGE(ValueParsing::TryParseVector3("(0, 0, 150)", center) == true, "Center");
            CHECK(center == killZoneCenter);
            CHECK_MESSAGE(ValueParsing::TryParseVector3("(1, 2)", ignoredVector3) == false, "Offset");
            CHECK_MESSAGE(ValueParsing::TryParseVector3("11, 2, 3)", ignoredVector3) == false, "NoOpening");
            CHECK_MESSAGE(ValueParsing::TryParseVector3("(1, 2, 34", ignoredVector3) == false, "NoClosing");

            CHECK_MESSAGE(ValueParsing::TryParseVector2("(0.5, -2.25)", cornerRead) == true, "Corner");
            CHECK(cornerRead == corner);
            CHECK_MESSAGE(ValueParsing::TryParseVector2("(0, 0, 150)", ignoredVector2) == false, "Center as a point");

            CHECK_MESSAGE(ValueParsing::TryParseRotation("(0, 90, 0)", pitch, yaw, roll) == true, "Facing");
            std::vector<float> angles = {pitch, yaw, roll};
            CHECK_MESSAGE(angles == (std::vector<float>{0.0f, 90.0f, 0.0f}), "Facing as pitch, yaw and roll");
            CHECK_MESSAGE(ValueParsing::TryParseRotation("(1, 2)", ignoredPitch, ignoredYaw, ignoredRoll) == false,
                          "Offset as a rotation");

            CHECK_MESSAGE(MatchOf("run", PaceChoices()) == "Run", "Pace");
            CHECK_MESSAGE(MatchOf("jog", PaceChoices()) == std::nullopt, "Gait");
            CHECK_MESSAGE(MatchOf("walk", PaceChoices()) == "Walk", "walk");
            CHECK_MESSAGE(MatchOf("RUN", PaceChoices()) == "Run", "RUN");
            CHECK_MESSAGE(MatchOf("sPRINT", PaceChoices()) == "Sprint", "sPRINT");

            for (const std::string& choice : PaceChoices())
            {
                CHECK_MESSAGE(MatchOf(choice, PaceChoices()) == choice, choice);
            }

            for (const std::string& notOneWholeName : notOneWholeNames)
            {
                CHECK_MESSAGE(MatchOf(notOneWholeName, PaceChoices()) == std::nullopt, (std::string("\"") + notOneWholeName + "\""));
            }

            CHECK_MESSAGE(MatchOf("Second", orderChoices) == "Second", "Later");
            CHECK_MESSAGE(MatchOf("First", orderChoices) == "First", "Earlier");
            CHECK_MESSAGE(MatchOf("Bottom", levelChoices) == "Bottom", "Floor");
            CHECK_MESSAGE(MatchOf("low", levelChoices) == "Low", "Ground");
            CHECK_MESSAGE(MatchOf("High", levelChoices) == "High", "Top");
        }

        TEST_CASE("MatchesOnlyAWholeChoiceInAnyCasing")
        {
            // The choices are the names of BooleanOperator. The choice Or opens with the text o, and the text Or,And
            // opens with the choice Or. A match on the opening letters of a choice reads o as Or, and one on the
            // opening letters of the text reads Or,And as Or.
            std::vector<std::string> operatorChoices = {"And", "Or", "Not"};

            CHECK(MatchOf("or", operatorChoices) == "Or");
            CHECK(MatchOf("o", operatorChoices) == std::nullopt);
            CHECK(MatchOf("Or,And", operatorChoices) == std::nullopt);
        }

        TEST_CASE("HandsBackTheAnglesOfARotationInTheOrderTyped")
        {
            // Each angle differs from the other two, so an angle handed back in another's place reads wrong.
            float pitch = 0.0f;
            float yaw = 0.0f;
            float roll = 0.0f;

            CHECK(ValueParsing::TryParseRotation("(10, 20, 30)", pitch, yaw, roll) == true);
            std::vector<float> angles = {pitch, yaw, roll};
            CHECK(angles == (std::vector<float>{10.0f, 20.0f, 30.0f}));
        }

        TEST_CASE("RefusesATupleWithAPartThatIsNotANumber")
        {
            // Each text has both parentheses and as many parts as its kind takes, so the one part that is not a number
            // is what refuses it. That part is never the first, so a version that read only the first part would take
            // each text.
            Vector2 ignoredVector2;
            Vector3 ignoredVector3;
            float ignoredPitch = 0.0f;
            float ignoredYaw = 0.0f;
            float ignoredRoll = 0.0f;

            CHECK(ValueParsing::TryParseVector2("(0, high)", ignoredVector2) == false);
            CHECK(ValueParsing::TryParseVector3("(0, O, 150)", ignoredVector3) == false);
            CHECK(ValueParsing::TryParseRotation("(0, 90, up)", ignoredPitch, ignoredYaw, ignoredRoll) == false);
        }

        TEST_CASE("RefusesAWholeNumberWrittenWithADecimalPoint")
        {
            // TryParseFloat reads 3.0, and a whole number read by its rule would take it as 3.
            int ignoredInt = 0;

            CHECK(ValueParsing::TryParseInt("3.0", ignoredInt) == false);
        }

        TEST_CASE("ReadsANumberWithSpacesAroundIt")
        {
            // A space stands on each side of the digits, which the number rule and the whole-number rule both allow, so
            // a rule that read the digits alone would refuse each text.
            float radius = 0.0f;
            int attempts = 0;

            CHECK(ValueParsing::TryParseFloat(" 40 ", radius) == true);
            CHECK(radius == 40.0f);
            CHECK(ValueParsing::TryParseInt(" 10 ", attempts) == true);
            CHECK(attempts == 10);
        }

        TEST_CASE("ReadsATupleWithSpacesAroundItsParentheses")
        {
            // A space stands before the opening parenthesis and after the closing one, so the text reads only once it
            // is trimmed.
            Vector3 killZoneCenter(0.0f, 0.0f, 150.0f);
            Vector3 center;

            CHECK(ValueParsing::TryParseVector3(" (0, 0, 150) ", center) == true);
            CHECK(center == killZoneCenter);
        }
    }
}

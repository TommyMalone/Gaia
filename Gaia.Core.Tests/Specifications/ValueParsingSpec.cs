using Gaia.Core.Spatial;
using Gaia.Core.Specifications;

namespace Gaia.Core.Tests.Specifications;

/// <summary>Covers <see cref="ValueParsing" />, what each function reads as a value of its kind and what it refuses.</summary>
/// <remarks>
///     The texts of TakesWhatTheNodesReadersTake are the ones the tests of <see cref="SpecificationNodeSpec" /> give
///     the node's readers. Each goes through the function for its kind and reads as the value that test reads, or is
///     refused where that test reports it.
/// </remarks>
[TestFixture]
public class ValueParsingSpec
{
    /// <summary>The names of Pace, the enumeration SpecificationNodeSpec reads its Pace and Gait attributes as.</summary>
    private static readonly string[] PaceChoices = { "Walk", "Run", "Sprint" };

    [TestCase("ture")]
    [TestCase("")]
    public void ReportsNothing(string malformed)
    {
        // No function takes a sink and the spec makes none, so a function has nothing to report to. The text ture is
        // true misspelled, and the empty text is an attribute typed with nothing between its quotes. Neither reads as a
        // value of any kind.
        Assert.Multiple(() =>
        {
            Assert.That(ValueParsing.TryParseBool(malformed, out bool _), Is.False);
            Assert.That(ValueParsing.TryParseInt(malformed, out int _), Is.False);
            Assert.That(ValueParsing.TryParseFloat(malformed, out float _), Is.False);
            Assert.That(ValueParsing.TryParseVector2(malformed, out Vector2 _), Is.False);
            Assert.That(ValueParsing.TryParseVector3(malformed, out Vector3 _), Is.False);
            Assert.That(ValueParsing.TryParseRotation(malformed, out float _, out float _, out float _), Is.False);
            Assert.That(ValueParsing.TryMatchChoice(malformed, PaceChoices, out string _), Is.False);
        });
    }

    [Test]
    public void TakesWhatTheNodesReadersTake()
    {
        // Each message names the attribute the reader's test reads the text under. Where that test reads one attribute
        // in several texts, the message is the text. Each list of choices holds the member names of an enumeration that
        // test reads. A comma separates a tuple's parts and marks no decimal, so Fraction's 1,5 is refused as a number
        // and as a whole number. A function that read a decimal comma would take it as 1.5.
        Vector3 killZoneCenter = new(0f, 0f, 150f);
        Vector2 corner = new(0.5f, -2.25f);
        string[] notOneWholeNames = { "1", "0", "Walk, Run", "", " Walk", "Walk ", "Jog" };
        string[] orderChoices = { "First", "Second" };
        string[] levelChoices = { "Low", "Bottom", "High" };

        Assert.Multiple(() =>
        {
            Assert.That(ValueParsing.TryParseFloat("40", out float radius), Is.True, "Radius");
            Assert.That(radius, Is.EqualTo(40f));
            Assert.That(ValueParsing.TryParseFloat("1.5", out float ratio), Is.True, "Ratio");
            Assert.That(ratio, Is.EqualTo(1.5f));
            Assert.That(ValueParsing.TryParseFloat("fast", out float _), Is.False, "Speed");
            Assert.That(ValueParsing.TryParseFloat("1,5", out float _), Is.False, "Fraction as a number");

            Assert.That(ValueParsing.TryParseInt("10", out int attempts), Is.True, "Attempts");
            Assert.That(attempts, Is.EqualTo(10));
            Assert.That(ValueParsing.TryParseInt("1,5", out int _), Is.False, "Fraction as a whole number");

            Assert.That(ValueParsing.TryParseBool("true", out bool ignoreHeight), Is.True, "IgnoreHeight");
            Assert.That(ignoreHeight, Is.True);
            Assert.That(ValueParsing.TryParseBool("True", out bool marked), Is.True, "Marked");
            Assert.That(marked, Is.True);
            Assert.That(ValueParsing.TryParseBool("FALSE", out bool guarded), Is.True, "Guarded");
            Assert.That(guarded, Is.False);
            Assert.That(ValueParsing.TryParseBool("yes", out bool _), Is.False, "Armed");

            Assert.That(ValueParsing.TryParseVector3("(0, 0, 150)", out Vector3 center), Is.True, "Center");
            Assert.That(center, Is.EqualTo(killZoneCenter));
            Assert.That(ValueParsing.TryParseVector3("(1, 2)", out Vector3 _), Is.False, "Offset");
            Assert.That(ValueParsing.TryParseVector3("11, 2, 3)", out Vector3 _), Is.False, "NoOpening");
            Assert.That(ValueParsing.TryParseVector3("(1, 2, 34", out Vector3 _), Is.False, "NoClosing");

            Assert.That(ValueParsing.TryParseVector2("(0.5, -2.25)", out Vector2 cornerRead), Is.True, "Corner");
            Assert.That(cornerRead, Is.EqualTo(corner));
            Assert.That(ValueParsing.TryParseVector2("(0, 0, 150)", out Vector2 _), Is.False, "Center as a point");

            Assert.That(ValueParsing.TryParseRotation("(0, 90, 0)", out float pitch, out float yaw, out float roll),
                Is.True, "Facing");
            float[] angles = { pitch, yaw, roll };
            Assert.That(angles, Is.EqualTo(new[] { 0f, 90f, 0f }), "Facing as pitch, yaw and roll");
            Assert.That(ValueParsing.TryParseRotation("(1, 2)", out float _, out float _, out float _), Is.False,
                "Offset as a rotation");

            Assert.That(MatchOf("run", PaceChoices), Is.EqualTo("Run"), "Pace");
            Assert.That(MatchOf("jog", PaceChoices), Is.Null, "Gait");
            Assert.That(MatchOf("walk", PaceChoices), Is.EqualTo("Walk"), "walk");
            Assert.That(MatchOf("RUN", PaceChoices), Is.EqualTo("Run"), "RUN");
            Assert.That(MatchOf("sPRINT", PaceChoices), Is.EqualTo("Sprint"), "sPRINT");

            foreach (string choice in PaceChoices)
            {
                Assert.That(MatchOf(choice, PaceChoices), Is.EqualTo(choice), choice);
            }

            foreach (string notOneWholeName in notOneWholeNames)
            {
                Assert.That(MatchOf(notOneWholeName, PaceChoices), Is.Null, $"\"{notOneWholeName}\"");
            }

            Assert.That(MatchOf("Second", orderChoices), Is.EqualTo("Second"), "Later");
            Assert.That(MatchOf("First", orderChoices), Is.EqualTo("First"), "Earlier");
            Assert.That(MatchOf("Bottom", levelChoices), Is.EqualTo("Bottom"), "Floor");
            Assert.That(MatchOf("low", levelChoices), Is.EqualTo("Low"), "Ground");
            Assert.That(MatchOf("High", levelChoices), Is.EqualTo("High"), "Top");
        });
    }

    [Test]
    public void MatchesOnlyAWholeChoiceInAnyCasing()
    {
        // The choices are the names of BooleanOperator. The choice Or opens with the text o, and the text Or,And opens
        // with the choice Or. A match on the opening letters of a choice reads o as Or, and one on the opening letters
        // of the text reads Or,And as Or.
        string[] operatorChoices = { "And", "Or", "Not" };

        Assert.Multiple(() =>
        {
            Assert.That(MatchOf("or", operatorChoices), Is.EqualTo("Or"));
            Assert.That(MatchOf("o", operatorChoices), Is.Null);
            Assert.That(MatchOf("Or,And", operatorChoices), Is.Null);
        });
    }

    [Test]
    public void HandsBackTheAnglesOfARotationInTheOrderTyped()
    {
        // Each angle differs from the other two, so an angle handed back in another's place reads wrong.
        Assert.Multiple(() =>
        {
            Assert.That(ValueParsing.TryParseRotation("(10, 20, 30)", out float pitch, out float yaw, out float roll),
                Is.True);
            float[] angles = { pitch, yaw, roll };
            Assert.That(angles, Is.EqualTo(new[] { 10f, 20f, 30f }));
        });
    }

    [Test]
    public void RefusesATupleWithAPartThatIsNotANumber()
    {
        // Each text has both parentheses and as many parts as its kind takes, so the one part that is not a number is
        // what refuses it. That part is never the first, so a version that read only the first part would take each
        // text.
        Assert.Multiple(() =>
        {
            Assert.That(ValueParsing.TryParseVector2("(0, high)", out Vector2 _), Is.False);
            Assert.That(ValueParsing.TryParseVector3("(0, O, 150)", out Vector3 _), Is.False);
            Assert.That(ValueParsing.TryParseRotation("(0, 90, up)", out float _, out float _, out float _), Is.False);
        });
    }

    [Test]
    public void RefusesAWholeNumberWrittenWithADecimalPoint()
    {
        // TryParseFloat reads 3.0, and a whole number read by its rule would take it as 3.
        Assert.That(ValueParsing.TryParseInt("3.0", out int _), Is.False);
    }

    [Test]
    public void ReadsANumberWithSpacesAroundIt()
    {
        // A space stands on each side of the digits, which the number rule and the whole-number rule both allow, so a
        // rule that read the digits alone would refuse each text.
        Assert.Multiple(() =>
        {
            Assert.That(ValueParsing.TryParseFloat(" 40 ", out float radius), Is.True);
            Assert.That(radius, Is.EqualTo(40f));
            Assert.That(ValueParsing.TryParseInt(" 10 ", out int attempts), Is.True);
            Assert.That(attempts, Is.EqualTo(10));
        });
    }

    [Test]
    public void ReadsATupleWithSpacesAroundItsParentheses()
    {
        // A space stands before the opening parenthesis and after the closing one, so the text reads only once it is
        // trimmed.
        Vector3 killZoneCenter = new(0f, 0f, 150f);

        Assert.Multiple(() =>
        {
            Assert.That(ValueParsing.TryParseVector3(" (0, 0, 150) ", out Vector3 center), Is.True);
            Assert.That(center, Is.EqualTo(killZoneCenter));
        });
    }

    /// <summary>The choice the text matches, as the list spells it, or null when it matches none.</summary>
    private static string? MatchOf(string text, IReadOnlyList<string> choices)
    {
        return ValueParsing.TryMatchChoice(text, choices, out string choice) ? choice : null;
    }
}

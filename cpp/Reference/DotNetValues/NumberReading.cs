using System.Globalization;
using System.Numerics;
using System.Text;
using Gaia.Core.Specifications;

namespace Gaia.Core.Reference.DotNetValues;

/// <summary>Numbers and yes or no read from text, through the library's own ValueParsing.</summary>
internal static class NumberReading
{
    /// <summary>Texts a float reader must take or refuse, the edges of each rule in .NET's parser.</summary>
    private static readonly string[] FloatTexts =
    {
        "0", "00", "0.0", "-0", "+0", "-0.0", "-0e5", "0e-5", "1", "-1", "+1", " 1", "1 ", " \t\n\v\f\r1 \t\n\v\f\r",
        "\u00A01", "1\u00A0", "\u20001", "\u30001", "\u00851", "\u00A0 1", "1.", ".1", "-.1", "+.1", ".", "-.", "+.", "..1",
        "1..", "1.2.3", "1e5", "1E5", "1e+5", "1e-5", "1e05", "1e", "1e+", "1e-", "e5", ".e5", "1.e5", "1 e5", "1e 5",
        "1e5 ", "1e+-5", "1e--5", "1.5e3.5", "1,5", "1,000", "1,000.5", "1_000", "1 000", "0x1A", "0X1A", "0b1", "1f", "1d",
        "1m", "1F", "+-1", "-+1", "--1", "++1", "- 1", "+ 1", "1-", "1+", "(1)", "$1", "\u22121", "\uFF11", "\u0661", "",
        " ", "\t", "\0", "1\0", "1\0\0", "1\0 ", "1 \0", "1 \0 ", "\u00001", "1\u00001", "1e5\0", "Infinity", "infinity",
        "INFINITY", "InFiNiTy", "-Infinity", "-infinity", "+Infinity", "+infinity", "Infinity ", " Infinity",
        "\u00A0Infinity\u00A0", "\u3000-Infinity\u2028", "\u200BInfinity", "\uFEFFInfinity", "Infinity\0", "+-Infinity",
        "-+Infinity", "--Infinity", "++Infinity", "- Infinity", "+ Infinity", "Inf", "inf", "-inf", "Infinit", "Infinityy",
        "Infinity1", "1Infinity", "\u221E", "-\u221E", "+\u221E", "NaN", "nan", "NAN", "nAn", "-NaN", "+NaN", "-nan", "--NaN",
        "+-NaN", "-+NaN", "- NaN", "+ NaN", " NaN ", "\u0085NaN\u0085", "\u2212NaN", "NaN1", "nanq", "snan", "NaN(1)",
        "\u0131nf\u0131n\u0131ty", "\u0130nfinity", "Infin\u0131ty", "nan\0", "1e38", "3.4e38", "3.4028234e38",
        "3.4028235e38", "3.40282356e38", "3.4028235677973366e38", "3.40282357e38", "3.4028236e38", "1e39", "-1e39", "1e400",
        "1e-38", "1.17549435e-38", "1e-45", "1.4e-45", "1.401298464324817e-45", "7e-46", "7.006492321624085e-46",
        "7.0064923216240854e-46", "7.1e-46", "1e-46", "-1e-46", "1e-400", "-1e-400", "1e2147483647", "1e2147483648",
        "1e99999999999999999999", "1e-2147483648", "1e-99999999999999999999", "0e99999999999999999999",
        "0.000000000000000000000000000000000000000000000001e48", "100000000000000000000000000000000000000000000000000e-50",
        "1e000000000000000000000000000000000000000000000005", "1e100000000", "1e-100000000", "1e999999999", "16777216",
        "16777217", "16777218", "16777219", "33554433", "0.1", "0.2", "0.3", "1.1", "3.14159265358979323846",
        "2.718281828459045", "1e-5", "1E-05", "0.0001", "9.9999997e-05",
    };

    /// <summary>Texts an int reader must take or refuse.</summary>
    private static readonly string[] IntTexts =
    {
        "0", "-0", "+0", "00", "1", "-1", "+1", " 1", "1 ", " \t\n\v\f\r1\r\f\v\n\t ", "\u00A01", "1\u00A0", "2147483647",
        "2147483648", "-2147483648", "-2147483649", "+2147483647", "+2147483648", "4294967295", "4294967296", "9999999999",
        "10000000000", "00000000000000000000002147483647", "-00000000000000000000002147483648", "99999999999999999999999",
        "1.0", "1.", "1e3", "1E3", "1,000", "1_000", "1 000", "0x10", "", "+", "-", " ", "\0", "1\0", "1\0\0", "1\0 ", "1 \0",
        "1 \0 ", "\u00001", "--1", "+-1", "-+1", "- 1", "+ 1", "1-", "\u22121", "\uFF11", "\u0661", "(1)", "1f", "Infinity",
        "NaN",
    };

    /// <summary>Texts a yes or no reader must take or refuse.</summary>
    private static readonly string[] BoolTexts =
    {
        "true", "True", "TRUE", "tRuE", "false", "False", "FALSE", "fAlSe", " true", "true ", " false", "false ",
        "\u00A0true", "1", "0", "yes", "no", "t", "f", "", "tru", "truee", "falsee", "fals", "true\0", "fal\u017Fe",
        "FAL\u017FE", "\uFF54\uFF52\uFF55\uFF45", "TRUE\u200B", "true,false", "truefalse", "\u0074rue", "tr\u00FCe",
        "f\u00C1lse",
    };

    /// <summary>The tokens the random texts of a float reader are made of.</summary>
    private static readonly byte[][] FloatTokens = Tokens(
        " ", "\t", "\n", "\v", "\f", "\r", "+", "-", ".", "e", "E", "0", "1", "5", "9", ",", "x", "\0", "Infinity",
        "iNfInItY", "NaN", "nan", "\u00A0", "\u2028", "\u221E", "_");

    /// <summary>The tokens the random texts of an int reader are made of.</summary>
    private static readonly byte[][] IntTokens = Tokens(
        " ", "\t", "\n", "+", "-", "0", "1", "2", "7", "9", ".", "e", ",", "\0", "\u00A0");

    private static readonly byte[][] Signs = Tokens("", "+", "-");
    private static readonly byte[][] ExponentMarks = Tokens("e", "E");
    private static readonly byte[][] ScientificSigns = Tokens("", "-");
    private static readonly uint[] ScientificDigitCounts = { 9, 17, 25, 40 };
    private static readonly byte[][] IntPrefixes = Tokens("", "+", "-", " ", " -");
    private static readonly byte[][] IntSuffixes = Tokens("", " ", "\0", "x");

    /// <summary>What may stand in for a letter of true or false in the random texts of a yes or no reader.</summary>
    private static readonly byte[][] BoolSubstitutes = Tokens("\u017F", "\u0131", "\u0130", "\u212A", " ", "\0", "x", "\uFF34");

    public static byte[][] Tokens(params string[] texts)
    {
        return texts.Select(Field.Utf8).ToArray();
    }

    public static void ParseFloat(GoldenFile file)
    {
        void Write(string name, byte[] bytes)
        {
            bool isRead = ValueParsing.TryParseFloat(Field.Decode(bytes), out float value);
            file.Line(name, new[] { Field.Text(bytes) }, new[] { Field.Bool(isRead), Field.Float(value) });
        }

        void WriteText(string name, string text)
        {
            Write(name, Field.Utf8(text));
        }

        for (int index = 0; index < FloatTexts.Length; index++)
        {
            WriteText($"hand.{index}", FloatTexts[index]);
        }

        for (int exponent = -50; exponent <= 41; exponent++)
        {
            WriteText($"exponent.{exponent}", $"1e{exponent}");
            WriteText($"exponent.{exponent}.nines", $"-9.999999e{exponent}");
        }

        WriteText("long.one", "1" + new string('0', 1000) + "e-1000");
        WriteText("long.fraction", "0." + new string('0', 1000) + "1e1001");
        WriteText("long.tail", "1." + new string('0', 1000) + "1");
        WriteText("long.nines", new string('9', 999));
        WriteText("long.nines.fraction", "0." + new string('9', 999));
        WriteText("long.zeros", new string('0', 1000));

        // The midpoint between two neighboring floats, written exactly, must round to the even one of the two. A digit
        // more above or below it must round to the nearer, and so must a nonzero digit far past .NET's 113-digit buffer.
        float largest = float.MaxValue;
        WriteMidpoints(Write, "midpoint.zero", 0f);
        WriteMidpoints(Write, "midpoint.largest", largest);
        WriteMidpoints(Write, "midpoint.subnormal", float.BitDecrement(1.17549435E-38f));
        WriteMidpoints(Write, "midpoint.normal", 1.17549435E-38f);
        WriteMidpoints(Write, "midpoint.one", 1f);
        WriteMidpoints(Write, "midpoint.twopow24", 16777216f);

        SplitMix64 constructed = new(1104);

        for (int index = 0; index < 300; index++)
        {
            float value = MathF.Abs(constructed.PickFloat());

            if (!float.IsFinite(value) || value == float.MaxValue)
            {
                value = 0.5f;
            }

            WriteMidpoints(Write, $"midpoint.{index}", value);
        }

        // Texts .NET writes for floats, at the digits a game's data would hold and well past them.
        for (int index = 0; index < 300; index++)
        {
            float value = constructed.PickFloat();
            WriteText($"text.{index}.shortest", value.ToString("R", CultureInfo.InvariantCulture));
            WriteText($"text.{index}.e10", value.ToString("E10", CultureInfo.InvariantCulture));
            WriteText($"text.{index}.double", ((double)value).ToString("R", CultureInfo.InvariantCulture));
            WriteText($"text.{index}.e25", ((double)value).ToString("E25", CultureInfo.InvariantCulture));
        }

        SplitMix64 random = new(104);

        for (int index = 0; index < 3000; index++)
        {
            Write($"random.{index}", RandomFloatText(random, index));
        }
    }

    /// <summary>The Nth random text of a float reader: in turn, tokens, a decimal and a long scientific number.</summary>
    public static byte[] RandomFloatText(SplitMix64 random, int index)
    {
        List<byte> text = new();

        switch (index % 3)
        {
            case 0:
                text.AddRange(random.Tokens(FloatTokens, 0, 8));
                break;
            case 1:
            {
                text.AddRange(Signs[(int)random.Below((uint)Signs.Length)]);
                uint integerCount = random.Below(13);

                for (uint digit = 0; digit < integerCount; digit++)
                {
                    text.Add((byte)('0' + random.Below(10)));
                }

                if (random.Below(2) == 1)
                {
                    text.Add((byte)'.');
                    uint fractionCount = random.Below(13);

                    for (uint digit = 0; digit < fractionCount; digit++)
                    {
                        text.Add((byte)('0' + random.Below(10)));
                    }
                }

                if (random.Below(3) != 0)
                {
                    text.AddRange(ExponentMarks[(int)random.Below((uint)ExponentMarks.Length)]);
                    text.AddRange(Signs[(int)random.Below((uint)Signs.Length)]);
                    text.AddRange(Encoding.ASCII.GetBytes(random.Below(46).ToString(CultureInfo.InvariantCulture)));
                }

                break;
            }
            default:
            {
                text.AddRange(ScientificSigns[(int)random.Below((uint)ScientificSigns.Length)]);
                uint digitCount = ScientificDigitCounts[(int)random.Below((uint)ScientificDigitCounts.Length)];
                text.Add((byte)('1' + random.Below(9)));
                text.Add((byte)'.');

                for (uint digit = 1; digit < digitCount; digit++)
                {
                    text.Add((byte)('0' + random.Below(10)));
                }

                text.Add((byte)'e');
                int exponent = (int)random.Below(91) - 50;
                text.AddRange(Encoding.ASCII.GetBytes(exponent.ToString(CultureInfo.InvariantCulture)));
                break;
            }
        }

        return text.ToArray();
    }

    /// <summary>
    ///     Writes the exact midpoint between a float and the next one up, a digit above and below it, a nonzero digit 150
    ///     places past it either way, and the midpoint negated.
    /// </summary>
    private static void WriteMidpoints(Action<string, byte[]> write, string name, float value)
    {
        double next = float.IsFinite(float.BitIncrement(value)) ? float.BitIncrement(value) : Math.Pow(2, 128);
        double midpoint = ((double)value + next) / 2;
        (BigInteger digits, int places) = Exact(midpoint);
        BigInteger far = BigInteger.Pow(10, 150);

        write(name, Scientific("", digits, places));
        write(name + ".above", Scientific("", digits * 10 + 1, places + 1));
        write(name + ".below", Scientific("", digits * 10 - 1, places + 1));
        write(name + ".far.above", Scientific("", digits * far + 1, places + 150));
        write(name + ".far.below", Scientific("", digits * far - 1, places + 150));
        write(name + ".negative", Scientific("-", digits, places));
    }

    /// <summary>A double as a whole number of digits and how many places to move the point left: exactly its value.</summary>
    private static (BigInteger Digits, int Places) Exact(double value)
    {
        ulong bits = BitConverter.DoubleToUInt64Bits(value);
        int biasedExponent = (int)((bits >> 52) & 0x7FF);
        BigInteger mantissa = bits & 0xFFFFFFFFFFFFFUL;
        int exponent;

        if (biasedExponent == 0)
        {
            exponent = -1074;
        }
        else
        {
            mantissa += BigInteger.One << 52;
            exponent = biasedExponent - 1075;
        }

        if (exponent >= 0)
        {
            return (mantissa << exponent, 0);
        }

        return (mantissa * BigInteger.Pow(5, -exponent), -exponent);
    }

    private static byte[] Scientific(string sign, BigInteger digits, int places)
    {
        return Field.Utf8(sign + digits.ToString(CultureInfo.InvariantCulture) + "e-" +
                          places.ToString(CultureInfo.InvariantCulture));
    }

    public static void ParseInt(GoldenFile file)
    {
        void Write(string name, byte[] bytes)
        {
            bool isRead = ValueParsing.TryParseInt(Field.Decode(bytes), out int value);
            file.Line(name, new[] { Field.Text(bytes) }, new[] { Field.Bool(isRead), Field.Int(value) });
        }

        for (int index = 0; index < IntTexts.Length; index++)
        {
            Write($"hand.{index}", Field.Utf8(IntTexts[index]));
        }

        for (long edge = int.MaxValue - 2L; edge <= int.MaxValue + 2L; edge++)
        {
            Write($"edge.{edge}", Field.Utf8(edge.ToString(CultureInfo.InvariantCulture)));
            Write($"edge.{-edge - 1}", Field.Utf8((-edge - 1).ToString(CultureInfo.InvariantCulture)));
        }

        SplitMix64 random = new(105);

        for (int index = 0; index < 2000; index++)
        {
            Write($"random.{index}", RandomIntText(random, index));
        }
    }

    /// <summary>The Nth random text of an int reader: in turn, tokens and a run of digits.</summary>
    public static byte[] RandomIntText(SplitMix64 random, int index)
    {
        if (index % 2 == 0)
        {
            return random.Tokens(IntTokens, 0, 8);
        }

        List<byte> text = new();
        text.AddRange(IntPrefixes[(int)random.Below((uint)IntPrefixes.Length)]);
        uint zeroCount = random.Below(3);

        for (uint zero = 0; zero < zeroCount; zero++)
        {
            text.Add((byte)'0');
        }

        uint digitCount = 1 + random.Below(12);

        for (uint digit = 0; digit < digitCount; digit++)
        {
            text.Add((byte)('0' + random.Below(10)));
        }

        text.AddRange(IntSuffixes[(int)random.Below((uint)IntSuffixes.Length)]);
        return text.ToArray();
    }

    public static void ParseBool(GoldenFile file)
    {
        void Write(string name, byte[] bytes)
        {
            bool isRead = ValueParsing.TryParseBool(Field.Decode(bytes), out bool value);
            file.Line(name, new[] { Field.Text(bytes) }, new[] { Field.Bool(isRead), Field.Bool(value) });
        }

        for (int index = 0; index < BoolTexts.Length; index++)
        {
            Write($"hand.{index}", Field.Utf8(BoolTexts[index]));
        }

        SplitMix64 random = new(106);

        for (int index = 0; index < 1000; index++)
        {
            Write($"random.{index}", RandomBoolText(random));
        }
    }

    /// <summary>True or false with each letter lower case, upper case or, now and then, something else.</summary>
    public static byte[] RandomBoolText(SplitMix64 random)
    {
        string word = random.Below(2) == 0 ? "true" : "false";
        List<byte> text = new();

        foreach (char letter in word)
        {
            uint roll = random.Below(16);

            if (roll < 7)
            {
                text.Add((byte)letter);
            }
            else if (roll < 14)
            {
                text.Add((byte)char.ToUpperInvariant(letter));
            }
            else
            {
                text.AddRange(BoolSubstitutes[(int)random.Below((uint)BoolSubstitutes.Length)]);
            }
        }

        return text.ToArray();
    }
}

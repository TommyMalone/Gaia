using System.Buffers;
using System.Globalization;
using System.Text.Unicode;
using System.Xml;
using Gaia.Core.Actions;
using Gaia.Core.Considerations;
using Gaia.Core.DataStores;
using Gaia.Core.Services.Log;
using Gaia.Core.Spatial;
using Gaia.Core.Specifications;

namespace Gaia.Core.Reference.DotNetValues;

/// <summary>
///     The .NET calls the C++ Specifications stand in for besides reading numbers and XML: the character classes of
///     XmlConvert, hexadecimal digits, Array.Sort with keys and items, Enum.GetNames and Enum.GetValues with the tables
///     EnumerationTable builds from them, and ValueParsing's tuples and choices.
/// </summary>
internal static class SpecificationValues
{
    /// <summary>The code units each side of a surrogate's edges, every pair of which IsXmlSurrogatePair is asked about.</summary>
    private static readonly int[] PairUnits =
    {
        0x0000, 0x0041, 0xD7FF, 0xD800, 0xD801, 0xDA00, 0xDBFE, 0xDBFF, 0xDC00, 0xDC01, 0xDE00, 0xDFFE, 0xDFFF, 0xE000,
        0xFFFF,
    };

    /// <summary>Values whose hexadecimal digits are written at every count.</summary>
    private static readonly int[] HexValues =
    {
        0, 1, 0xF, 0x10, 0xFF, 0xFFF, 0xFFFF, 0x10000, 0xFFFFF, 0x12345678, 0x7FFFFFFF, -1, -2, int.MinValue, -0x10000,
    };

    /// <summary>Lists of keys that reach the sort's heap sort, as ArraySort explains.</summary>
    private static readonly string[] HeapKeys =
    {
        "0,64,5,64,7,64,9,64,11,64,13,64,15,64,17,64,19,64,21,64,23,64,25,64,27,64,64,64,64,64,64,3,2,4,6,8,"
            + "10,12,14,16,18,20,22,24,26,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,1",
        "0,100,5,100,7,100,9,100,11,100,13,100,15,100,17,100,19,100,21,100,23,100,25,100,27,100,100,100,100,"
            + "100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,3,2,4,6,8,10,12,14,"
            + "16,18,20,22,24,26,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,"
            + "100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,1",
    };

    /// <summary>Texts the tuple readers must take or refuse.</summary>
    private static readonly string[] TupleTexts =
    {
        "(0, 1.5)", "(0, 1.5, 300)", "(0,0)", "(0,0,0)", "( 0 , 0 )", " (0, 0) ", "\t(\t1\t,\t2\t)\t", "\u00A0(1, 2)\u00A0",
        "(1, 2", "1, 2)", "1, 2", "(1 2)", "(1; 2)", "(1, 2,)", "(,1, 2)", "(1,, 2)", "()", "( )", "(1)", "(1, 2, 3, 4)",
        "", " ", "(", ")", ")(", "((1, 2))", "(1, 2))", "((1, 2)", "(1, 2) x", "x (1, 2)", "(1,2)(3,4)", "(+1, -2)",
        "(1e3, 1E-3)", "(NaN, Infinity)", "(-Infinity, nan)", "(1,000, 2)", "(1.5.5, 2)", "(0x10, 2)", "(1f, 2)",
        "(1, 2\0)", "(1\0, 2)", "\0(1, 2)", "(1, 2)\0", "(3.4028236e38, 0)", "(1e-46, -1e-46)", "(\u2212" + "1, 2)",
        "(\uFF11, 2)", "(1 , 2 , 3)", "[1, 2]", "{1, 2}", "<1, 2>", "(1. , .2)", "(., 2)", "(1,\u00A02)", "(1,\u20282)",
    };

    /// <summary>The tokens the random tuple texts are made of.</summary>
    private static readonly byte[][] TupleTokens = NumberReading.Tokens(
        "(", ")", ",", " ", "\t", "\u00A0", "0", "1", "-2.5", "1e3", "NaN", "Infinity", ".", "+", "x", "\0", "((", "))");

    /// <summary>What may stand around and between the parts of a random tuple built in its form.</summary>
    private static readonly byte[][] TupleSpaces = NumberReading.Tokens("", "", " ", "\t", "\u00A0", "\n");

    /// <summary>The plain numbers a random tuple's parts are half the time.</summary>
    private static readonly byte[][] TupleNumbers = NumberReading.Tokens(
        "0", "-0", "1", "1.5", "-2", "+3", "1e3", "0.1", "3.4028235e38", "1e-45", "NaN", "-Infinity", "Infinity", "250");

    /// <summary>The lists of choices the choice texts are matched against.</summary>
    private static readonly string[][] ChoiceLists =
    {
        new[] { "Bool", "Int", "Float", "String", "Vector3", "Rotation", "Entity", "EntityList" },
        new[] { "a", "A", "b", "ab", "AB" },
        new[] { "\u00CF", "\u00EF", "\u00FF", "stra\u00DFe", "\u00C9t\u00E9" },
        Array.Empty<string>(),
        new[] { "", "x" },
        new[] { "\u03A3\u03BF\u03C6\u03AF\u03B1\u03C2", "\u212Aelvin", "\u0130nt", "\u13A0", "\U00010400", "\u1C90", "\u01C5" },
    };

    /// <summary>Texts matched against every list of choices.</summary>
    private static readonly string[] ChoiceTexts =
    {
        "Bool", "bool", "BOOL", "bOoL", " Bool", "Bool ", "Bo", "Booll", "Bool,Int", "Entity", "entitylist", "ENTITYLIST",
        "EntityLis", "Vector3", "VECTOR3", "vector 3", "a", "A", "b", "B", "ab", "Ab", "aB", "AB", "abc", "", " ", "x", "X",
        "\u00CF", "\u00EF", "\u00FF", "\u0178", "STRA\u00DFE", "strasse", "STRASSE", "stra\u1E9Ee", "\u00C9T\u00C9",
        "\u00E9t\u00E9", "Bool\0", "\0", "\u017F", "\u0131nt", "\u0130NT", "\u212Aey", "\uFF22ool",
        "\u03C3\u03BF\u03C6\u03AF\u03B1\u03C2", "\u03A3\u039F\u03A6\u038A\u0391\u03A3", "\u03A3\u039F\u03A6\u0399\u0391\u03A3",
        "kelvin", "\u212AELVIN", "int", "\u0130NT", "\uAB70", "\U00010428", "\u10D0", "\u01C4", "\u01C6",
    };

    /// <summary>The tokens the random choice texts are made of.</summary>
    private static readonly byte[][] ChoiceTokens = NumberReading.Tokens(
        "a", "A", "b", "B", "in", "IN", "t", "T", "x", " ", "\0", "\u017F", "\u0131", "\u0130", "\u212A", "\u00EF", "\u00CF",
        "\u00DF", "\u1E9E", "\u00FF", "\u0178", "Bool", "bool", "Entity", "List", "stra", "e", "\u03C3", "\u03A3", "\u03C2",
        "\u13A0", "\uAB70", "\U00010400", "\U00010428", "\u1C90", "\u10D0", "elvin", "\u01C5", "\u01C6");

    /// <summary>
    ///     XmlConvert.IsStartNCNameChar, IsNCNameChar and IsXmlChar for every code unit, in blocks of 256, each written as
    ///     three digits; and IsXmlSurrogatePair over the edges of the surrogate ranges and random pairs.
    /// </summary>
    public static void XmlCharacters(GoldenFile file)
    {
        for (int block = 0; block <= 0xFF; block++)
        {
            List<string> outputs = new();

            for (int low = 0; low <= 0xFF; low++)
            {
                char character = (char)((block << 8) | low);
                outputs.Add(Field.Bool(XmlConvert.IsStartNCNameChar(character)) +
                            Field.Bool(XmlConvert.IsNCNameChar(character)) + Field.Bool(XmlConvert.IsXmlChar(character)));
            }

            file.Line($"block.{block:x2}", new[] { block.ToString("x2") }, outputs);
        }

        void WritePair(string name, int lowChar, int highChar)
        {
            bool isPair = XmlConvert.IsXmlSurrogatePair((char)lowChar, (char)highChar);
            file.Line(name, new[] { Field.Unit(lowChar), Field.Unit(highChar) }, new[] { Field.Bool(isPair) });
        }

        for (int low = 0; low < PairUnits.Length; low++)
        {
            for (int high = 0; high < PairUnits.Length; high++)
            {
                WritePair($"edge.{low}.{high}", PairUnits[low], PairUnits[high]);
            }
        }

        SplitMix64 random = new(203);

        for (int index = 0; index < 1000; index++)
        {
            int lowChar = RandomPairUnit(random);
            int highChar = RandomPairUnit(random);
            WritePair($"random.{index}", lowChar, highChar);
        }
    }

    /// <summary>A code unit that is, half the time, in or beside the surrogates, and otherwise any.</summary>
    private static int RandomPairUnit(SplitMix64 random)
    {
        return random.Below(2) == 0 ? 0xD700 + (int)random.Below(0x1A00) : (int)random.Below(0x10000);
    }

    /// <summary>
    ///     Where UTF-8 text first stops being well formed, as Utf8.ToUtf16 reports it when it is not to replace what it
    ///     cannot read: every two bytes, in blocks by the first, three and four bytes after each lead, and random bytes.
    ///     Each line gives the offset of the first byte it could not read, or the text's length when it read them all.
    /// </summary>
    public static void Utf8Valid(GoldenFile file)
    {
        void Write(string name, byte[] bytes)
        {
            file.Line(name, new[] { Field.Text(bytes) }, new[] { Field.Int(IllFormedOffset(bytes)) });
        }

        for (int first = 0; first <= 0xFF; first++)
        {
            List<string> outputs = new();

            for (int second = 0; second <= 0xFF; second++)
            {
                outputs.Add(Field.Int(IllFormedOffset(new[] { (byte)first, (byte)second })));
            }

            file.Line($"block.{first:x2}", new[] { first.ToString("x2") }, outputs);
        }

        byte[] edges = { 0x41, 0x7F, 0x80, 0x8F, 0x90, 0x9F, 0xA0, 0xBF, 0xC0 };

        for (int lead = 0xC0; lead <= 0xFF; lead++)
        {
            foreach (byte second in edges)
            {
                foreach (byte third in edges)
                {
                    Write($"three.{lead:x2}.{second:x2}.{third:x2}", new[] { (byte)lead, second, third });
                    Write($"four.{lead:x2}.{second:x2}.{third:x2}", new[] { (byte)lead, second, third, (byte)0x80 });
                }
            }
        }

        SplitMix64 random = new(208);

        for (int index = 0; index < 3000; index++)
        {
            Write($"random.{index}", random.Tokens(TextValues.ByteTokens, 0, 8));
        }
    }

    /// <summary>The offset of the first byte Utf8.ToUtf16 cannot read, or the length when it reads them all.</summary>
    private static int IllFormedOffset(byte[] bytes)
    {
        char[] units = new char[bytes.Length + 1];
        OperationStatus status = Utf8.ToUtf16(bytes, units, out int bytesRead, out _, false, true);
        return status == OperationStatus.Done ? bytes.Length : bytesRead;
    }

    /// <summary>
    ///     int.ToString with the format "X" and a count of digits: "X4" and "X" for every code unit, in blocks of 256, and
    ///     every count from 0 to 10 for the int range's edges and random ints.
    /// </summary>
    public static void Hex(GoldenFile file)
    {
        for (int block = 0; block <= 0xFF; block++)
        {
            List<string> outputs = new();

            for (int low = 0; low <= 0xFF; low++)
            {
                int value = (block << 8) | low;
                outputs.Add(value.ToString("X4", CultureInfo.InvariantCulture));
                outputs.Add(value.ToString("X", CultureInfo.InvariantCulture));
            }

            file.Line($"block.{block:x2}", new[] { block.ToString("x2") }, outputs);
        }

        void WriteHex(string name, int value, int digitCount)
        {
            string text = value.ToString("X" + digitCount.ToString(CultureInfo.InvariantCulture), CultureInfo.InvariantCulture);
            file.Line(name, new[] { Field.Int(value), Field.Int(digitCount) }, new[] { text });
        }

        for (int index = 0; index < HexValues.Length; index++)
        {
            for (int digitCount = 0; digitCount <= 10; digitCount++)
            {
                WriteHex($"edge.{index}.{digitCount}", HexValues[index], digitCount);
            }
        }

        SplitMix64 random = new(204);

        for (int index = 0; index < 1000; index++)
        {
            int value = random.PickInt();
            int digitCount = (int)random.Below(11);
            WriteHex($"random.{index}", value, digitCount);
        }
    }

    /// <summary>
    ///     Array.Sort of uint keys with int items, each item its starting index, written as the items' order after the
    ///     sort: lists in order, reversed, alike, in pipes and saws, at the lengths the sort switches at, and random lists.
    /// </summary>
    public static void ArraySort(GoldenFile file)
    {
        void WriteSort(string name, uint[] keys)
        {
            int[] items = Enumerable.Range(0, keys.Length).ToArray();
            string input = string.Join(",", keys.Select(key => key.ToString(CultureInfo.InvariantCulture)));
            Array.Sort(keys, items);
            file.Line(name, new[] { input }, new[] { string.Join(",", items.Select(Field.Int)) });
        }

        int[] lengths = { 0, 1, 2, 3, 4, 15, 16, 17, 18, 31, 32, 33, 64, 100, 257 };

        foreach (int length in lengths)
        {
            WriteSort($"sorted.{length}", Enumerable.Range(0, length).Select(index => (uint)index).ToArray());
            WriteSort($"reversed.{length}", Enumerable.Range(0, length).Select(index => (uint)(length - index)).ToArray());
            WriteSort($"alike.{length}", Enumerable.Repeat(7u, length).ToArray());
            WriteSort($"pipe.{length}", Enumerable.Range(0, length).Select(index => (uint)Math.Min(index, length - index)).ToArray());
            WriteSort($"saw.{length}", Enumerable.Range(0, length).Select(index => (uint)(index % 5)).ToArray());
            WriteSort($"pairs.{length}", Enumerable.Range(0, length).Select(index => (uint)(index / 2 % 3)).ToArray());
            WriteSort($"edges.{length}", Enumerable.Range(0, length).Select(index => index % 3 == 0 ? uint.MaxValue : (uint)(index % 2)).ToArray());
        }

        // Keys that drive the sort past its depth limit to the heap sort, found by playing McIlroy's quicksort adversary
        // against the C++ port: each key of the list's length is one the adversary left undecided, and the sort reaches
        // the heap sort with all of them still in the part it sorts, where they stand equal, or in three values.
        foreach (string text in HeapKeys)
        {
            uint[] keys = text.Split(',').Select(key => uint.Parse(key, CultureInfo.InvariantCulture)).ToArray();
            uint length = (uint)keys.Length;
            uint[] threeValues = keys.Select((key, index) => key == length ? length + (uint)(index % 3) : key).ToArray();
            WriteSort($"heap.{length}", keys);
            WriteSort($"heap.{length}.three", threeValues);
        }

        SplitMix64 random = new(205);

        for (int index = 0; index < 1000; index++)
        {
            WriteSort($"random.{index}", RandomKeys(random));
        }
    }

    /// <summary>
    ///     A list of keys, a short one a quarter of the time, drawn from a range of one, two, three, eight or a thousand
    ///     values, or from every uint.
    /// </summary>
    private static uint[] RandomKeys(SplitMix64 random)
    {
        uint length = random.Below(4) == 0 ? random.Below(18) : random.Below(120);
        uint[] ranges = { 1, 2, 3, 8, 1000, 0 };
        uint range = ranges[(int)random.Below((uint)ranges.Length)];
        uint[] keys = new uint[length];

        for (uint index = 0; index < length; index++)
        {
            keys[index] = range == 0 ? (uint)random.Next() : random.Below(range);
        }

        return keys;
    }

    /// <summary>
    ///     Enum.GetNames and Enum.GetValues of each enum the library declares and of enums declared here to reach every
    ///     ordering rule, with what EnumerationTable.Build makes of them; and ToString of each library enum's values.
    /// </summary>
    public static void EnumNames(GoldenFile file)
    {
        WriteEnum<LogSeverity>(file, true);
        WriteEnum<DataStoreValueType>(file, true);
        WriteEnum<SubreasonerCompletion>(file, true);
        WriteEnum<RankOperator>(file, true);
        WriteEnum<BooleanOperator>(file, true);
        WriteEnum<Scrambled>(file, false);
        WriteEnum<Wide>(file, false);
        WriteEnum<Narrow>(file, false);
        WriteEnum<Crowded>(file, false);
        WriteEnum<Marks>(file, false);
        WriteEnum<Hollow>(file, false);
        WriteEnum<Twins>(file, false);
        WriteEnum<Lone>(file, false);
        WriteEnum<Pair>(file, false);
        WriteEnum<GreekTwins>(file, false);
        WriteEnum<Apart>(file, false);
    }

    private static void WriteEnum<TEnum>(GoldenFile file, bool writeToString) where TEnum : struct, Enum
    {
        string typeName = typeof(TEnum).Name;
        string[] names = Enum.GetNames<TEnum>();
        TEnum[] values = Enum.GetValues<TEnum>();
        List<string> outputs = new() { Field.Int(names.Length) };

        for (int index = 0; index < names.Length; index++)
        {
            outputs.Add(Field.Text(Field.Utf8(names[index])));
            outputs.Add(Convert.ToInt64(values[index], CultureInfo.InvariantCulture).ToString(CultureInfo.InvariantCulture));
        }

        file.Line($"names.{typeName}", new[] { typeName }, outputs);

        EnumerationTable<TEnum> table = EnumerationTable<TEnum>.Build();
        List<string> tableOutputs = new() { Field.Int(table.Names.Length) };

        for (int index = 0; index < table.Names.Length; index++)
        {
            tableOutputs.Add(Field.Text(Field.Utf8(table.Names[index])));
            tableOutputs.Add(Convert.ToInt64(table.Values[index], CultureInfo.InvariantCulture).ToString(CultureInfo.InvariantCulture));
        }

        tableOutputs.Add(Field.Text(Field.Utf8(table.Expected)));
        tableOutputs.Add(Field.Bool(table.Problem != null));
        tableOutputs.Add(Field.Text(Field.Utf8(table.Problem ?? string.Empty)));
        file.Line($"table.{typeName}", new[] { typeName }, tableOutputs);

        if (writeToString)
        {
            file.Line($"tostring.{typeName}", new[] { typeName },
                values.Select(value => Field.Text(Field.Utf8(value.ToString()))));
        }
    }

    /// <summary>
    ///     ValueParsing.TryParseVector2, TryParseVector3 and TryParseRotation of texts by hand and at random, written as
    ///     whether the text was read and each number's bits.
    /// </summary>
    public static void ParseTuple(GoldenFile file)
    {
        void Write(string name, int kind, byte[] bytes)
        {
            string text = Field.Decode(bytes);
            string[] inputs = { Field.Int(kind), Field.Text(bytes) };

            switch (kind)
            {
                case 0:
                {
                    bool isRead = ValueParsing.TryParseVector2(text, out Vector2 value);
                    file.Line(name, inputs, new[] { Field.Bool(isRead), Field.Float(value.X), Field.Float(value.Y) });
                    break;
                }
                case 1:
                {
                    bool isRead = ValueParsing.TryParseVector3(text, out Vector3 value);
                    file.Line(name, inputs,
                        new[] { Field.Bool(isRead), Field.Float(value.X), Field.Float(value.Y), Field.Float(value.Z) });
                    break;
                }
                default:
                {
                    bool isRead = ValueParsing.TryParseRotation(text, out float pitch, out float yaw, out float roll);
                    file.Line(name, inputs,
                        new[] { Field.Bool(isRead), Field.Float(pitch), Field.Float(yaw), Field.Float(roll) });
                    break;
                }
            }
        }

        for (int index = 0; index < TupleTexts.Length; index++)
        {
            for (int kind = 0; kind < 3; kind++)
            {
                Write($"hand.{index}.{kind}", kind, Field.Utf8(TupleTexts[index]));
            }
        }

        SplitMix64 random = new(206);

        for (int index = 0; index < 3000; index++)
        {
            int kind = (int)random.Below(3);
            Write($"random.{index}", kind, RandomTupleText(random, index, kind == 0 ? 2u : 3u));
        }
    }

    /// <summary>
    ///     A tuple text: a quarter of the time any tokens, and otherwise numbers in parentheses, with commas and white
    ///     space between, as many as the reader takes three times in four and one to four otherwise. Each number is half
    ///     the time a plain one and otherwise drawn as the float reader's random texts are.
    /// </summary>
    private static byte[] RandomTupleText(SplitMix64 random, int index, uint partCount)
    {
        if (random.Below(4) == 0)
        {
            return random.Tokens(TupleTokens, 0, 12);
        }

        uint count = random.Below(4) == 0 ? 1 + random.Below(4) : partCount;
        List<byte> bytes = new();
        bytes.AddRange(TupleSpaces[(int)random.Below((uint)TupleSpaces.Length)]);
        bytes.Add((byte)'(');

        for (uint part = 0; part < count; part++)
        {
            if (part > 0)
            {
                bytes.Add((byte)',');
            }

            bytes.AddRange(TupleSpaces[(int)random.Below((uint)TupleSpaces.Length)]);
            bytes.AddRange(random.Below(2) == 0
                ? TupleNumbers[(int)random.Below((uint)TupleNumbers.Length)]
                : NumberReading.RandomFloatText(random, index));
            bytes.AddRange(TupleSpaces[(int)random.Below((uint)TupleSpaces.Length)]);
        }

        bytes.Add((byte)')');
        bytes.AddRange(TupleSpaces[(int)random.Below((uint)TupleSpaces.Length)]);
        return bytes.ToArray();
    }

    /// <summary>
    ///     ValueParsing.TryMatchChoice of texts by hand and at random against each list of choices, written as whether a
    ///     choice matched and the choice handed back.
    /// </summary>
    public static void MatchChoice(GoldenFile file)
    {
        void Write(string name, int list, byte[] bytes)
        {
            bool isMatched = ValueParsing.TryMatchChoice(Field.Decode(bytes), ChoiceLists[list], out string choice);
            file.Line(name, new[] { Field.Int(list), Field.Text(bytes) },
                new[] { Field.Bool(isMatched), Field.Text(Field.Utf8(choice)) });
        }

        for (int index = 0; index < ChoiceTexts.Length; index++)
        {
            for (int list = 0; list < ChoiceLists.Length; list++)
            {
                Write($"hand.{index}.{list}", list, Field.Utf8(ChoiceTexts[index]));
            }
        }

        SplitMix64 random = new(207);

        for (int index = 0; index < 2000; index++)
        {
            int list = (int)random.Below((uint)ChoiceLists.Length);
            Write($"random.{index}", list, random.Tokens(ChoiceTokens, 0, 3));
        }
    }

    // The enums declared to reach every ordering rule of Enum.GetNames and every problem EnumerationTable finds. ValuesSpec
    // declares each the same way, with its table of names in declaration order.

    /// <summary>Out of order, with a value two names share, a negative value and the int range's edges.</summary>
    internal enum Scrambled
    {
        C = 3,
        A = 1,
        Negative = -1,
        B = 2,
        AliasOfB = 2,
        Zero = 0,
        Largest = int.MaxValue,
        Smallest = int.MinValue,
    }

    /// <summary>Out of order over a long, so its values are read as a ulong.</summary>
    internal enum Wide : long
    {
        Far = long.MinValue,
        Near = 1,
        Middle = -5,
        Zero = 0,
        Top = long.MaxValue,
    }

    /// <summary>Out of order over an sbyte, so its values are read as a byte.</summary>
    internal enum Narrow : sbyte
    {
        Low = sbyte.MinValue,
        High = sbyte.MaxValue,
        Zero = 0,
        MinusOne = -1,
    }

    /// <summary>Twenty members out of order, eighteen sharing one value, more than the sort orders by insertion.</summary>
    internal enum Crowded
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
    }

    /// <summary>A Flags enum, which a file cannot name member by member.</summary>
    [Flags]
    internal enum Marks
    {
        None = 0,
        Red = 1,
        Blue = 2,
    }

    /// <summary>An enum with no members.</summary>
    internal enum Hollow
    {
    }

    /// <summary>Two members whose names differ only in casing.</summary>
    internal enum Twins
    {
        Alpha,
        Beta,
        ALPHA,
    }

    /// <summary>Two members whose names differ only in the casing of Greek letters, a final sigma among them.</summary>
    internal enum GreekTwins
    {
        σοφίας,
        Beta,
        ΣΟΦΊΑΣ,
    }

    /// <summary>
    ///     Members whose names lowering joins and .NET's ordinal casing keeps apart: the Kelvin sign beside K, and the
    ///     dotless i beside I.
    /// </summary>
    internal enum Apart
    {
        Kelvin,
        \u212Aelvin,
        Int,
        \u0131nt,
    }

    /// <summary>One member, which the expected names list alone.</summary>
    internal enum Lone
    {
        Only,
    }

    /// <summary>Two members, which the expected names join with "or" alone.</summary>
    internal enum Pair
    {
        Yes,
        No,
    }
}

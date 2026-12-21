using Gaia.Core.Strings;

namespace Gaia.Core.Reference.DotNetValues;

/// <summary>Text decoded, trimmed, lowered, compared and hashed as .NET does each.</summary>
internal static class TextValues
{
    /// <summary>
    ///     Single bytes that make well-formed and malformed UTF-8 when strung together: ASCII, continuation bytes at the
    ///     edges of the ranges the second byte of a sequence may take, every kind of lead byte, and bytes that never appear.
    /// </summary>
    internal static readonly byte[][] ByteTokens =
        new byte[]
        {
            0x41, 0x7A, 0x80, 0xBF, 0xC0, 0xC1, 0xC2, 0xDF, 0xE0, 0xA0, 0x9F, 0xED, 0xEF, 0xF0, 0x90, 0x8F, 0xF4, 0xF5, 0xFF,
            0x61, 0xE2, 0x82, 0xAC, 0xF1, 0xEE,
        }.Select(value => new[] { value }).ToArray();

    /// <summary>Second, third and fourth bytes tried after every lead byte.</summary>
    private static readonly byte[][] Continuations =
    {
        new byte[0], new byte[] { 0x80 }, new byte[] { 0xBF }, new byte[] { 0xA0, 0x80 }, new byte[] { 0x9F, 0xBF },
        new byte[] { 0x90, 0x80, 0x80 }, new byte[] { 0x8F, 0xBF, 0xBF }, new byte[] { 0x80, 0x41 },
    };

    /// <summary>Every character char.IsWhiteSpace calls white space, as .NET 10 has it.</summary>
    private static readonly string[] WhiteSpace =
    {
        "\t", "\n", "\v", "\f", "\r", " ", "\u0085", "\u00A0", "\u1680", "\u2000", "\u2001", "\u2002", "\u2003", "\u2004",
        "\u2005", "\u2006", "\u2007", "\u2008", "\u2009", "\u200A", "\u2028", "\u2029", "\u202F", "\u205F", "\u3000",
    };

    /// <summary>The tokens the random texts to trim are made of: white space, what is not, and broken sequences.</summary>
    private static readonly byte[][] TrimTokens = WhiteSpace.Select(Field.Utf8)
        .Concat(NumberReading.Tokens("x", "\u200B", "\uFEFF", "\u180E", "\0", "\u00A0"))
        .Concat(new[] { new byte[] { 0xC2 }, new byte[] { 0xE2, 0x80 }, new byte[] { 0xA0 }, new byte[] { 0x85 }, new byte[] { 0xE3, 0x80 } })
        .ToArray();

    private static readonly string[] TrimTexts =
    {
        "", " ", "x", " x ", "\t\n\v\f\rx\r\f\v\n\t", "\u00A0x\u00A0", "\u3000\u2028x\u2029\u205F", "\u200Bx\u200B",
        "\uFEFFx\uFEFF", "x y", " x y ", "\0 x \0", "\u0085\u1680\u2000\u200Ax\u202F",
    };

    /// <summary>Case partners in pairs, so token 2k and token 2k + 1 differ only in case, if at all.</summary>
    private static readonly byte[][] CaseTokens = NumberReading.Tokens(
            "a", "A", "z", "Z", "m", "M", "\u00E9", "\u00C9", "\u00FE", "\u00DE", "\u00E0", "\u00C0", "\u00F6", "\u00D6", "\u00DF",
            "\u00DF", "\u00FF", "\u00FF", "\u00D7", "\u00D7", "1", "1", " ", " ", "\u00B5", "\u00B5", "\u65E5", "\u65E5")
        .Concat(new[] { new byte[] { 0xC3 }, new byte[] { 0xC3 }, new byte[] { 0xFF }, new byte[] { 0xFF } })
        .ToArray();

    private static readonly (string Left, string Right)[] CasePairs =
    {
        ("", ""), ("a", ""), ("", "a"), ("Patrol", "patrol"), ("PATROL", "patrol"), ("Patrol", "Patrols"),
        ("\u00C9lan", "\u00E9LAN"), ("stra\u00DFe", "STRASSE"), ("\u00FF", "\u0178"), ("\u00B5", "\u03BC"), ("\u00B5", "\u039C"),
        ("\u0131", "I"), ("\u0130", "i"), ("\u212A", "k"), ("\u017F", "s"), ("\u00DF", "\u1E9E"), ("\u0391\u03BB\u03C6\u03B1", "\u03B1\u03BB\u03C6\u03B1"),
        ("\U00010400", "\U00010428"), ("\U0001F642", "\U0001F642"), ("true", "TRUE"), ("false", "FaLsE"), ("\u00D7", "\u00F7"),
        ("x\u00C0y", "X\u00E0Y"),
    };

    /// <summary>Texts the C++ must hash as the C# does, from names to lower cased Latin-1 capitals.</summary>
    private static readonly string[] HashTexts =
    {
        "", "a", "A", "Patrol", "PATROL", "patrol", "Investigate", "HeardNoiseTime", "Guard_01", "x y z", "0123456789",
        "The quick brown fox jumps over the lazy dog", "\u00C9lan", "\u00E9lan", "stra\u00DFe", "\u00D7", "\u00DE\u00FE",
        "na\u00EFve", "\u00C0\u00D6\u00D8", "\u03B1\u03BB\u03C6\u03B1", "\u65E5\u672C\u8A9E", "\U0001F642", "a\U0001F642b",
        "\uFFFD", "tab\there", "\U00010400", "\U00010428", "\u00FF", "\u00B5",
    };

    /// <summary>
    ///     Texts holding capital letters outside ASCII and Latin-1, which .NET lowers before hashing and the port, by its
    ///     recorded limit, does not. ValuesSpec lists each of these lines by name.
    /// </summary>
    private static readonly (string Name, string Text)[] HashLimitTexts =
    {
        ("limit.greek", "\u0391\u03BB\u03C6\u03B1"), ("limit.cyrillic", "\u041F\u0440\u0438"), ("limit.a.macron", "\u0100"),
        ("limit.y.diaeresis", "\u0178"), ("limit.kelvin", "\u212A"), ("limit.sharp.s", "\u1E9E"),
        ("limit.roman.numeral", "\u2160"),
    };

    /// <summary>Characters, well formed, that random texts to hash are made of.</summary>
    private static readonly byte[][] HashTokens = NumberReading.Tokens(
        "a", "Z", "0", " ", "_", "\u00C9", "\u00E9", "\u00DE", "\u00FE", "\u00D7", "\u00F7", "\u00DF", "\u00FF", "\u00B5",
        "\u00C0", "\u00D6", "\u00D8", "\u65E5", "\U0001F642", "\u00A0");

    public static void Utf8Decode(GoldenFile file)
    {
        void Write(string name, byte[] bytes)
        {
            file.Line(name, new[] { Field.Text(bytes) }, Field.Decode(bytes).Select(unit => Field.Unit(unit)));
        }

        for (int lead = 0; lead <= 0xFF; lead++)
        {
            for (int index = 0; index < Continuations.Length; index++)
            {
                Write($"lead.{lead:x2}.{index}", new[] { (byte)lead }.Concat(Continuations[index]).ToArray());
            }
        }

        Write("truncated", new byte[] { 0xE2, 0x82, 0x41, 0xF0, 0x9F, 0x98 });
        Write("out.of.range", new byte[] { 0xC0, 0x80, 0xED, 0xA0, 0x80, 0xF4, 0x90, 0x80, 0x80, 0xE0, 0x80 });
        Write("surrogate.pair", new byte[] { 0xF0, 0x9F, 0x98, 0x80 });
        Write("largest", new byte[] { 0xF4, 0x8F, 0xBF, 0xBF });

        SplitMix64 random = new(107);

        for (int index = 0; index < 3000; index++)
        {
            Write($"random.{index}", random.Tokens(ByteTokens, 0, 8));
        }
    }

    public static void Trim(GoldenFile file)
    {
        void Write(string name, byte[] bytes)
        {
            file.Line(name, Field.Text(bytes), Field.Text(Field.Utf8(Field.Decode(bytes).Trim())));
        }

        for (int index = 0; index < TrimTexts.Length; index++)
        {
            Write($"hand.{index}", Field.Utf8(TrimTexts[index]));
        }

        Write("broken.lead", new byte[] { 0x20, 0xC2, 0x20 });
        Write("broken.before.space", new byte[] { 0xE2, 0xC2, 0xA0, 0x78, 0xC2, 0xA0, 0xE2 });
        Write("broken.half.space", new byte[] { 0xA0, 0x78, 0xE2, 0x80 });

        // Each code unit, before and after an x: 1 where Trim takes it away, 0 where it stays, and - for a surrogate,
        // which UTF-8 cannot hold alone.
        for (int block = 0; block <= 0xFF; block++)
        {
            List<string> outputs = new();

            for (int low = 0; low <= 0xFF; low++)
            {
                char unit = (char)((block << 8) | low);

                if (char.IsSurrogate(unit))
                {
                    outputs.Add("-");
                }
                else
                {
                    outputs.Add(Field.Bool((unit + "x").Trim() == "x") + Field.Bool(("x" + unit).Trim() == "x"));
                }
            }

            file.Line($"block.{block:x2}", new[] { block.ToString("x2") }, outputs);
        }

        SplitMix64 random = new(108);

        for (int index = 0; index < 1000; index++)
        {
            Write($"random.{index}", random.Tokens(TrimTokens, 0, 6));
        }
    }

    public static void LowerInvariant(GoldenFile file)
    {
        for (int block = 0; block <= 0xFF; block++)
        {
            List<string> outputs = new();

            for (int low = 0; low <= 0xFF; low++)
            {
                outputs.Add(Field.Unit(char.ToLowerInvariant((char)((block << 8) | low))));
            }

            file.Line($"block.{block:x2}", new[] { block.ToString("x2") }, outputs);
        }
    }

    public static void EqualsIgnoreCase(GoldenFile file)
    {
        static bool Compare(string left, string right)
        {
            return string.Equals(left, right, StringComparison.OrdinalIgnoreCase);
        }

        // Every pair of Latin-1 characters.
        for (int left = 0; left <= 0xFF; left++)
        {
            List<string> outputs = new();

            for (int right = 0; right <= 0xFF; right++)
            {
                outputs.Add(Field.Bool(Compare(((char)left).ToString(), ((char)right).ToString())));
            }

            file.Line($"latin1.{left:x2}", new[] { left.ToString("x2") }, outputs);
        }

        // Every character with a case partner, against its upper and its lower case.
        for (int block = 0; block <= 0xFF; block++)
        {
            List<string> inputs = new();
            List<string> outputs = new();

            for (int low = 0; low <= 0xFF; low++)
            {
                char unit = (char)((block << 8) | low);
                char upper = char.ToUpperInvariant(unit);
                char lower = char.ToLowerInvariant(unit);

                if (char.IsSurrogate(unit) || (upper == unit && lower == unit))
                {
                    continue;
                }

                inputs.Add($"{Field.Unit(unit)}.{Field.Unit(upper)}.{Field.Unit(lower)}");
                outputs.Add(Field.Bool(Compare(unit.ToString(), upper.ToString())) +
                            Field.Bool(Compare(unit.ToString(), lower.ToString())));
            }

            if (inputs.Count > 0)
            {
                file.Line($"partners.{block:x2}", inputs, outputs);
            }
        }

        for (int index = 0; index < CasePairs.Length; index++)
        {
            (string left, string right) = CasePairs[index];
            file.Line($"pair.{index}", new[] { Field.Text(Field.Utf8(left)), Field.Text(Field.Utf8(right)) },
                new[] { Field.Bool(Compare(left, right)) });
        }

        SplitMix64 random = new(109);

        for (int index = 0; index < 1000; index++)
        {
            (byte[] left, byte[] right) = RandomCasePair(random);
            file.Line($"random.{index}", new[] { Field.Text(left), Field.Text(right) },
                new[] { Field.Bool(Compare(Field.Decode(left), Field.Decode(right))) });
        }
    }

    /// <summary>
    ///     A text of case tokens, and beside it the same text with most tokens kept, some swapped for their case partner,
    ///     some for any token, and now and then one more token at the end.
    /// </summary>
    private static (byte[] Left, byte[] Right) RandomCasePair(SplitMix64 random)
    {
        uint count = random.Below(7);
        List<byte> left = new();
        List<byte> right = new();

        for (uint position = 0; position < count; position++)
        {
            int token = (int)random.Below((uint)CaseTokens.Length);
            left.AddRange(CaseTokens[token]);

            uint roll = random.Below(8);

            if (roll < 5)
            {
                right.AddRange(CaseTokens[token]);
            }
            else if (roll < 7)
            {
                right.AddRange(CaseTokens[token ^ 1]);
            }
            else
            {
                right.AddRange(CaseTokens[(int)random.Below((uint)CaseTokens.Length)]);
            }
        }

        if (random.Below(8) == 0)
        {
            right.AddRange(CaseTokens[(int)random.Below((uint)CaseTokens.Length)]);
        }

        return (left.ToArray(), right.ToArray());
    }

    /// <summary>
    ///     What every text hashed or seeded from starts with. AiStringTable keeps the casing a text is first registered in,
    ///     and the C++ specs share one table, so the check registers no text another spec could name.
    /// </summary>
    public static readonly byte[] RegisteredPrefix = Field.Utf8("values:");

    public static void Hash(GoldenFile file)
    {
        void Write(string name, byte[] bytes)
        {
            byte[] text = RegisteredPrefix.Concat(bytes).ToArray();
            file.Line(name, Field.Text(text), Field.Hash(AiStringTable.Register(Field.Decode(text))));
        }

        for (int index = 0; index < HashTexts.Length; index++)
        {
            Write($"text.{index}", Field.Utf8(HashTexts[index]));
        }

        foreach ((string name, string text) in HashLimitTexts)
        {
            Write(name, Field.Utf8(text));
        }

        SplitMix64 random = new(110);

        for (int index = 0; index < 4000; index++)
        {
            Write($"random.{index}", RandomHashText(random, index));
        }
    }

    /// <summary>The Nth random text to hash: 3000 strings of bytes, well formed or not, then 1000 of characters.</summary>
    private static byte[] RandomHashText(SplitMix64 random, int index)
    {
        return index < 3000 ? random.Tokens(ByteTokens, 0, 8) : random.Tokens(HashTokens, 0, 8);
    }
}

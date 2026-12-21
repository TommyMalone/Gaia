using System.Text;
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

        // The letters whose mappings are unusual: the dotted and dotless i, the long s, the micro sign, y with diaeresis,
        // the Kelvin and Ohm signs, the capital sharp s, the sigmas, title case, Cherokee, Deseret and Georgian Mtavruli,
        // and letters newer than .NET's ordinal casing, which keeps them apart though Unicode 16 pairs them.
        ("\u0130", "I"), ("\u0130", "\u0069\u0307"), ("\u0131", "i"), ("\u017F", "S"), ("\u00FF", "\u00DF"), ("\u212A", "K"),
        ("\u2126", "\u03C9"), ("\u2126", "\u03A9"), ("\u212B", "\u00E5"), ("\u1E9E", "ss"), ("\u03C3", "\u03A3"), ("\u03C2", "\u03A3"),
        ("\u03C2", "\u03C3"), ("\u03F2", "\u03F9"), ("\u03C3\u03BF\u03C6\u03AF\u03B1\u03C2", "\u03A3\u039F\u03A6\u038A\u0391\u03A3"),
        ("\u0345", "\u0399"), ("\u1FBE", "\u03B9"), ("\u01C4", "\u01C5"), ("\u01C5", "\u01C6"), ("\u13A0", "\uAB70"),
        ("\u13F5", "\u13FD"), ("\u13F8", "\u13F0"), ("\U00010427", "\U0001044F"), ("\u1C90", "\u10D0"), ("\u1CBF", "\u10FF"),
        ("\u10A0", "\u2D00"), ("\u2160", "\u2170"), ("\u24B6", "\u24D0"), ("\uFF21", "\uFF41"), ("\U000104B0", "\U000104D8"),
        ("\U0001E900", "\U0001E922"), ("\U00010D50", "\U00010D70"), ("\uA7CB", "\u0264"), ("\uA7CC", "\uA7CD"),
        ("\uA7DA", "\uA7DB"), ("\uA7DC", "\u019B"), ("\u1C89", "\u1C8A"), ("a\U00010400b", "A\U00010428B"),
        ("\U00010400", "ab"), ("\U00010400x", "\U00010428X"), ("\U0001F642", "\U0001F643"),
    };

    /// <summary>
    ///     The same letters as case partners in pairs, token 2k beside token 2k + 1, which the random texts of the whole
    ///     Unicode range draw from.
    /// </summary>
    private static readonly byte[][] WideCaseTokens = NumberReading.Tokens(
        "\u0130", "i", "\u0131", "I", "\u017F", "s", "\u017F", "S", "\u00B5", "\u03BC", "\u00B5", "\u039C", "\u00FF", "\u0178",
        "\u212A", "k", "\u212A", "K", "\u1E9E", "\u00DF", "\u03C3", "\u03A3", "\u03C2", "\u03A3", "\u03C2", "\u03C3", "\u13A0",
        "\uAB70", "\U00010400", "\U00010428", "\u1C90", "\u10D0", "\u01C5", "\u01C6", "\uA7CB", "\u0264", "\U00010D50",
        "\U00010D70", "\u2126", "\u03C9");

    /// <summary>The distances between the code points of case partners in most scripts, added to random code points.</summary>
    private static readonly int[] PartnerOffsets =
    {
        1, -1, 32, -32, 34, -34, 40, -40, 48, -48, 64, -64, 80, -80, 0xBC0, -0xBC0, 0x1C60, -0x1C60, 0x97D0, -0x97D0,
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
    ///     Texts holding letters beyond Latin-1, each of which .NET lowers code unit by code unit before hashing, so a
    ///     character beyond U+FFFF, whose surrogates char.ToLowerInvariant leaves alone, hashes as it is.
    /// </summary>
    private static readonly (string Name, string Text)[] CasedTexts =
    {
        ("cased.greek", "\u0391\u03BB\u03C6\u03B1"), ("cased.cyrillic", "\u041F\u0440\u0438"), ("cased.a.macron", "\u0100"),
        ("cased.y.diaeresis", "\u0178"), ("cased.kelvin", "\u212A"), ("cased.sharp.s", "\u1E9E"),
        ("cased.roman.numeral", "\u2160"), ("cased.dotted.i", "\u0130"), ("cased.dotless.i", "\u0131"), ("cased.long.s", "\u017F"),
        ("cased.micro", "\u00B5"), ("cased.sigmas", "\u03A3\u03C3\u03C2"), ("cased.title", "\u01C5"),
        ("cased.cherokee", "\u13A0\u13F5"), ("cased.cherokee.small", "\uAB70\u13FD"), ("cased.deseret", "\U00010400\U00010427"),
        ("cased.deseret.small", "\U00010428\U0001044F"), ("cased.mtavruli", "\u1C90\u1CBF"), ("cased.mkhedruli", "\u10D0\u10FF"),
        ("cased.unicode.16", "\uA7CB\uA7DC\u1C89"), ("cased.garay", "\U00010D50"), ("cased.ohm", "\u2126"),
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

        // Every code point of the whole Unicode range with a case partner, in blocks of 256, against each partner: its
        // upper and its lower case, the lower case of its upper case and the upper case of its lower case, so that two
        // small letters that share a capital, such as U+00B5 and U+03BC, meet. Each input is the code point and its
        // partners, and each output one digit per partner.
        for (int block = 0; block <= 0x10FF; block++)
        {
            List<string> inputs = new();
            List<string> outputs = new();

            for (int low = 0; low <= 0xFF; low++)
            {
                int scalar = (block << 8) | low;

                if (!Rune.IsValid(scalar))
                {
                    continue;
                }

                int upper = Rune.ToUpperInvariant(new Rune(scalar)).Value;
                int lower = Rune.ToLowerInvariant(new Rune(scalar)).Value;
                int[] partners = new[]
                    {
                        upper, lower, Rune.ToLowerInvariant(new Rune(upper)).Value, Rune.ToUpperInvariant(new Rune(lower)).Value,
                    }
                    .Where(partner => partner != scalar).Distinct().ToArray();

                if (partners.Length == 0)
                {
                    continue;
                }

                string text = char.ConvertFromUtf32(scalar);
                inputs.Add(string.Join(".", new[] { scalar }.Concat(partners).Select(Field.Unit)));
                outputs.Add(string.Concat(partners.Select(partner => Field.Bool(Compare(text, char.ConvertFromUtf32(partner))))));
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

        for (int index = 0; index < 2000; index++)
        {
            (byte[] left, byte[] right) = index < 1000 ? RandomCasePair(random) : RandomWidePair(random);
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
    ///     A text of one to four letters from anywhere in Unicode, and beside it the same text with each letter kept or
    ///     swapped: half the letters are the unusual ones, swapped for their partner three times in four, and half are
    ///     random code points, moved by one of the distances between case partners three times in four.
    /// </summary>
    private static (byte[] Left, byte[] Right) RandomWidePair(SplitMix64 random)
    {
        uint count = 1 + random.Below(4);
        List<byte> left = new();
        List<byte> right = new();

        for (uint position = 0; position < count; position++)
        {
            if (random.Below(2) == 0)
            {
                int token = (int)random.Below((uint)WideCaseTokens.Length);
                left.AddRange(WideCaseTokens[token]);
                right.AddRange(WideCaseTokens[random.Below(4) == 0 ? token : token ^ 1]);
                continue;
            }

            int scalar = RandomScalar(random);
            int partner = scalar + PartnerOffsets[(int)random.Below((uint)PartnerOffsets.Length)];
            left.AddRange(ScalarUtf8(scalar));
            right.AddRange(ScalarUtf8(random.Below(4) == 0 || !Rune.IsValid(partner) ? scalar : partner));
        }

        return (left.ToArray(), right.ToArray());
    }

    /// <summary>
    ///     A text of up to eight letters, each one of the unusual letters or a random code point, half and half, as the
    ///     random texts to hash beyond Latin-1 are drawn.
    /// </summary>
    private static byte[] RandomWideText(SplitMix64 random)
    {
        uint count = random.Below(9);
        List<byte> text = new();

        for (uint position = 0; position < count; position++)
        {
            text.AddRange(random.Below(2) == 0
                ? WideCaseTokens[(int)random.Below((uint)WideCaseTokens.Length)]
                : ScalarUtf8(RandomScalar(random)));
        }

        return text.ToArray();
    }

    /// <summary>
    ///     A code point that is not a surrogate, in equal shares from the whole range, from the Basic Multilingual Plane, and
    ///     from U+10400 to U+1E95F, where the cased scripts beyond it lie.
    /// </summary>
    private static int RandomScalar(SplitMix64 random)
    {
        switch (random.Below(3))
        {
            case 0:
                return SkipSurrogates(random.Below(0x110000 - 0x800));
            case 1:
                return SkipSurrogates(random.Below(0x10000 - 0x800));
            default:
                return 0x10400 + (int)random.Below(0x1E960 - 0x10400);
        }
    }

    /// <summary>The code point a value counts to, counting past the surrogates.</summary>
    private static int SkipSurrogates(uint value)
    {
        return value < 0xD800 ? (int)value : (int)value + 0x800;
    }

    private static byte[] ScalarUtf8(int scalar)
    {
        return Field.Utf8(char.ConvertFromUtf32(scalar));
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
            string decoded = Field.Decode(text);
            file.Line(name, new[] { Field.Text(text) },
                new[] { Field.Hash(AiStringTable.Register(decoded)), Field.Int(new AiString(decoded).GetHashCode()) });
        }

        for (int index = 0; index < HashTexts.Length; index++)
        {
            Write($"text.{index}", Field.Utf8(HashTexts[index]));
        }

        foreach ((string name, string text) in CasedTexts)
        {
            Write(name, Field.Utf8(text));
        }

        SplitMix64 random = new(110);

        for (int index = 0; index < 5000; index++)
        {
            Write($"random.{index}", RandomHashText(random, index));
        }
    }

    /// <summary>
    ///     The Nth random text to hash: 3000 strings of bytes, well formed or not, then 1000 of characters, then 1000 of
    ///     letters from the whole Unicode range.
    /// </summary>
    private static byte[] RandomHashText(SplitMix64 random, int index)
    {
        return index < 3000 ? random.Tokens(ByteTokens, 0, 8) :
            index < 4000 ? random.Tokens(HashTokens, 0, 8) : RandomWideText(random);
    }
}

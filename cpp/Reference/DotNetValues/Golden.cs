using System.Globalization;
using System.Text;

namespace Gaia.Core.Reference.DotNetValues;

/// <summary>The lines of one golden file, each a name, its inputs, a field "=", and what .NET gives for them.</summary>
/// <remarks>
///     <para>
///         The file starts with two lines: the item's name and what it holds, then how many lines follow, written by hand
///         and drawn at random, which ValuesSpec counts again, so a file that has lost lines fails.
///     </para>
///     <para>
///         Fields are separated by tabs. Every field is plain ASCII: a float or double is its bits in hexadecimal, an int
///         is decimal, a yes or no is 1 or 0, and text is its UTF-8 bytes with every byte outside ! to ~ and every
///         backslash and equals sign written \xHH, so no input field can be the separator "=".
///     </para>
///     <para>
///         A line named random.N is the Nth line drawn from the item's SplitMix64 with the item's seed. ValuesSpec draws
///         the same inputs from its own SplitMix64 and checks they are the ones written here.
///     </para>
/// </remarks>
internal sealed class GoldenFile
{
    private readonly StringBuilder _text = new();
    private readonly HashSet<string> _names = new();
    private readonly string _description;

    public GoldenFile(string item, string description)
    {
        Item = item;
        _description = description;
    }

    public string Item { get; }

    public int LineCount { get; private set; }

    /// <summary>How many of the lines are named random.N.</summary>
    public int RandomLineCount { get; private set; }

    public string Text => $"# {Item}: {_description}, written by cpp/Reference/DotNetValues.\n" +
                          $"# lines: {LineCount - RandomLineCount} by hand, {RandomLineCount} random\n" + _text;

    /// <summary>Adds one line.</summary>
    public void Line(string name, IEnumerable<string> inputs, IEnumerable<string> outputs)
    {
        if (!_names.Add(name))
        {
            throw new InvalidOperationException($"{Item}: the line name {name} is used twice.");
        }

        _text.Append(name);

        foreach (string input in inputs)
        {
            Check(input);
            _text.Append('\t').Append(input);
        }

        _text.Append("\t=");

        foreach (string output in outputs)
        {
            Check(output);
            _text.Append('\t').Append(output);
        }

        _text.Append('\n');
        LineCount++;

        if (name.StartsWith("random.", StringComparison.Ordinal))
        {
            RandomLineCount++;
        }
    }

    public void Line(string name, string input, string output)
    {
        Line(name, new[] { input }, new[] { output });
    }

    private void Check(string field)
    {
        if (field == "=" || field.Any(character => character < '!' || character > '~'))
        {
            throw new InvalidOperationException($"{Item}: the field \"{field}\" is not plain ASCII.");
        }
    }
}

/// <summary>How each kind of value is written into a field.</summary>
internal static class Field
{
    public static string Float(float value)
    {
        return BitConverter.SingleToUInt32Bits(value).ToString("x8", CultureInfo.InvariantCulture);
    }

    public static string Double(double value)
    {
        return BitConverter.DoubleToUInt64Bits(value).ToString("x16", CultureInfo.InvariantCulture);
    }

    public static string Int(int value)
    {
        return value.ToString(CultureInfo.InvariantCulture);
    }

    public static string Bool(bool value)
    {
        return value ? "1" : "0";
    }

    public static string Unit(int unit)
    {
        return unit.ToString("x4", CultureInfo.InvariantCulture);
    }

    public static string Hash(ulong hash)
    {
        return hash.ToString("x16", CultureInfo.InvariantCulture);
    }

    /// <summary>Text as its UTF-8 bytes, escaped as the class remarks say.</summary>
    public static string Text(byte[] bytes)
    {
        StringBuilder text = new();

        foreach (byte value in bytes)
        {
            if (value < '!' || value > '~' || value == '\\' || value == '=')
            {
                text.Append("\\x").Append(value.ToString("x2", CultureInfo.InvariantCulture));
            }
            else
            {
                text.Append((char)value);
            }
        }

        return text.ToString();
    }

    /// <summary>The UTF-8 bytes of well-formed text.</summary>
    public static byte[] Utf8(string text)
    {
        return new UTF8Encoding(false, true).GetBytes(text);
    }

    /// <summary>Bytes read as .NET reads UTF-8, each maximal ill-formed subpart becoming one U+FFFD.</summary>
    public static string Decode(byte[] bytes)
    {
        return Encoding.UTF8.GetString(bytes);
    }

    public static float FloatFromBits(uint bits)
    {
        return BitConverter.UInt32BitsToSingle(bits);
    }

    public static double DoubleFromBits(ulong bits)
    {
        return BitConverter.UInt64BitsToDouble(bits);
    }
}

/// <summary>
///     SplitMix64, the generator both halves of the check draw their random inputs from, written the same way in
///     ValuesGolden.cpp.
/// </summary>
internal sealed class SplitMix64
{
    private ulong _state;

    public SplitMix64(ulong seed)
    {
        _state = seed;
    }

    public ulong Next()
    {
        _state += 0x9E3779B97F4A7C15UL;
        ulong mixed = _state;
        mixed = (mixed ^ (mixed >> 30)) * 0xBF58476D1CE4E5B9UL;
        mixed = (mixed ^ (mixed >> 27)) * 0x94D049BB133111EBUL;
        return mixed ^ (mixed >> 31);
    }

    /// <summary>A value at or above 0 and below the bound, as the remainder of the next draw.</summary>
    public uint Below(uint bound)
    {
        return (uint)(Next() % bound);
    }

    /// <summary>A number of tokens, between the two counts, each picked from the list, joined.</summary>
    public byte[] Tokens(IReadOnlyList<byte[]> tokens, uint minimumCount, uint maximumCount)
    {
        uint count = minimumCount + Below(maximumCount - minimumCount + 1);
        List<byte> bytes = new();

        for (uint index = 0; index < count; index++)
        {
            bytes.AddRange(tokens[(int)Below((uint)tokens.Count)]);
        }

        return bytes.ToArray();
    }

    /// <summary>
    ///     A float that is, in equal shares, any bit pattern, one of the special values, a decimal of up to seven digits,
    ///     or a whole number from -100 to 100.
    /// </summary>
    public float PickFloat()
    {
        switch (Below(4))
        {
            case 0:
                return Field.FloatFromBits((uint)Next());
            case 1:
                return Field.FloatFromBits(Specials.FloatBits[(int)Below((uint)Specials.FloatBits.Length)]);
            case 2:
            {
                double numerator = (long)Below(2000001) - 1000000;
                return (float)(numerator / Specials.PowersOfTen[(int)Below((uint)Specials.PowersOfTen.Length)]);
            }
            default:
                return (int)Below(201) - 100;
        }
    }

    /// <summary>A double picked the same way.</summary>
    public double PickDouble()
    {
        switch (Below(4))
        {
            case 0:
                return Field.DoubleFromBits(Next());
            case 1:
                return Field.DoubleFromBits(Specials.DoubleBits[(int)Below((uint)Specials.DoubleBits.Length)]);
            case 2:
            {
                double numerator = (long)Below(2000001) - 1000000;
                return numerator / Specials.PowersOfTen[(int)Below((uint)Specials.PowersOfTen.Length)];
            }
            default:
                return (int)Below(201) - 100;
        }
    }

    /// <summary>An int that is, in equal shares, any bit pattern, a small number, or one of the special values.</summary>
    public int PickInt()
    {
        switch (Below(3))
        {
            case 0:
                return (int)(uint)Next();
            case 1:
                return (int)Below(2001) - 1000;
            default:
                return Specials.Ints[(int)Below((uint)Specials.Ints.Length)];
        }
    }

    /// <summary>A double at or above 0 and below 1, from the top 53 bits of the next draw.</summary>
    public double Unit()
    {
        return (Next() >> 11) * (1.0 / 9007199254740992.0);
    }
}

/// <summary>The special values every numeric item starts from, the same list as in ValuesGolden.cpp.</summary>
internal static class Specials
{
    /// <summary>
    ///     Zeros, ones, infinities, four NaNs (.NET's float.NaN, C++'s quiet_NaN, a signaling NaN and all bits set), the
    ///     largest and smallest values, subnormals, the int range's edges, and the thresholds the formatter switches at.
    /// </summary>
    public static readonly uint[] FloatBits =
    {
        0x00000000, 0x80000000, 0x3F800000, 0xBF800000, 0x7F800000, 0xFF800000, 0xFFC00000, 0x7FC00000, 0x7F800001,
        0xFFFFFFFF, 0x7F7FFFFF, 0xFF7FFFFF, 0x00000001, 0x80000001, 0x00800000, 0x007FFFFF, 0x3F000000, 0x4F000000,
        0xCF000000, 0x4EFFFFFF, 0xCF000001, 0x3DCCCCCD, 0x40490FDB, 0x38D1B717, 0x3727C5AC, 0x4E6E6B28, 0x4CBEBC20,
    };

    public static readonly ulong[] DoubleBits =
    {
        0x0000000000000000, 0x8000000000000000, 0x3FF0000000000000, 0xBFF0000000000000, 0x7FF0000000000000,
        0xFFF0000000000000, 0xFFF8000000000000, 0x7FF8000000000000, 0x7FF0000000000001, 0xFFFFFFFFFFFFFFFF,
        0x7FEFFFFFFFFFFFFF, 0xFFEFFFFFFFFFFFFF, 0x0000000000000001, 0x8000000000000001, 0x0010000000000000,
        0x000FFFFFFFFFFFFF, 0x3FE0000000000000, 0x41E0000000000000, 0xC1E0000000000000, 0x3FB999999999999A,
        0x400921FB54442D18, 0x3F1A36E2EB1C432D, 0x3EE4F8B588E368F1, 0x4341C37937E08000, 0x4376345785D8A000,
    };

    public static readonly int[] Ints =
    {
        0, 1, -1, 9, 10, -10, 99, 100, 999999999, 1000000000, -1000000000, int.MaxValue, int.MinValue, int.MaxValue - 1,
        int.MinValue + 1,
    };

    public static readonly double[] PowersOfTen = { 1, 10, 100, 1000, 10000, 100000, 1000000, 10000000, 100000000 };
}

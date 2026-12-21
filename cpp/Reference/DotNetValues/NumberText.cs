using System.Globalization;

namespace Gaia.Core.Reference.DotNetValues;

/// <summary>Numbers written as text, as the library writes them with FormattableString.Invariant.</summary>
internal static class NumberText
{
    /// <summary>The mantissas each power of ten is also scaled by, to reach the digits on both sides of a switch.</summary>
    private static readonly double[] Mantissas = { 1.5, 9.99, 1.2345678, 9.9999999, 9.99999999999999999 };

    public static void FormatFloat(GoldenFile file)
    {
        void Write(string name, float value)
        {
            file.Line(name, Field.Float(value), FormattableString.Invariant($"{value}"));
        }

        for (int index = 0; index < Specials.FloatBits.Length; index++)
        {
            Write($"special.{index}", Field.FloatFromBits(Specials.FloatBits[index]));
        }

        // Every power of ten in the float range, the float just below it and the float just above it, so each side of
        // every switch between fixed and E notation is written.
        for (int exponent = -45; exponent <= 38; exponent++)
        {
            float power = float.Parse($"1e{exponent}", CultureInfo.InvariantCulture);
            Write($"pow10.{exponent}", power);
            Write($"pow10.{exponent}.down", float.BitDecrement(power));
            Write($"pow10.{exponent}.up", float.BitIncrement(power));
            Write($"pow10.{exponent}.negative", -power);

            for (int index = 0; index < Mantissas.Length; index++)
            {
                Write($"scaled.{exponent}.{index}", (float)(Mantissas[index] * Math.Pow(10, exponent)));
            }
        }

        SplitMix64 random = new(101);

        for (int index = 0; index < 2000; index++)
        {
            Write($"random.{index}", random.PickFloat());
        }
    }

    public static void FormatDouble(GoldenFile file)
    {
        void Write(string name, double value)
        {
            file.Line(name, Field.Double(value), FormattableString.Invariant($"{value}"));
        }

        for (int index = 0; index < Specials.DoubleBits.Length; index++)
        {
            Write($"special.{index}", Field.DoubleFromBits(Specials.DoubleBits[index]));
        }

        for (int exponent = -323; exponent <= 308; exponent++)
        {
            double power = double.Parse($"1e{exponent}", CultureInfo.InvariantCulture);
            Write($"pow10.{exponent}", power);
            Write($"pow10.{exponent}.down", double.BitDecrement(power));
            Write($"pow10.{exponent}.up", double.BitIncrement(power));

            if (exponent >= -30 && exponent <= 30)
            {
                Write($"pow10.{exponent}.negative", -power);

                for (int index = 0; index < Mantissas.Length; index++)
                {
                    Write($"scaled.{exponent}.{index}", Mantissas[index] * Math.Pow(10, exponent));
                }
            }
        }

        SplitMix64 random = new(102);

        for (int index = 0; index < 2000; index++)
        {
            Write($"random.{index}", random.PickDouble());
        }
    }

    public static void FormatInt(GoldenFile file)
    {
        void Write(string name, int value)
        {
            file.Line(name, Field.Int(value), FormattableString.Invariant($"{value}"));
        }

        for (int index = 0; index < Specials.Ints.Length; index++)
        {
            Write($"special.{index}", Specials.Ints[index]);
        }

        int power = 1;

        for (int exponent = 0; exponent <= 9; exponent++)
        {
            Write($"pow10.{exponent}", power);
            Write($"pow10.{exponent}.down", power - 1);
            Write($"pow10.{exponent}.negative", -power);
            Write($"pow10.{exponent}.negative.down", -power + 1);

            if (exponent < 9)
            {
                power *= 10;
            }
        }

        SplitMix64 random = new(103);

        for (int index = 0; index < 2000; index++)
        {
            Write($"random.{index}", random.PickInt());
        }
    }
}

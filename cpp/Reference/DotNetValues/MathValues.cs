namespace Gaia.Core.Reference.DotNetValues;

/// <summary>The MathF and Math calls the library makes, float and double equality and hashing, and its casts.</summary>
internal static class MathValues
{
    /// <summary>Bounds tried around each special value by the clamps.</summary>
    private static readonly (float Minimum, float Maximum)[] FloatBounds =
    {
        (0f, 1f), (-1f, 1f), (-0f, 0f), (0f, -0f), (5f, 5f), (float.NegativeInfinity, float.PositiveInfinity),
        (float.NaN, 1f), (0f, float.NaN),
    };

    private static readonly (int Minimum, int Maximum)[] IntBounds =
    {
        (0, 0), (0, 1), (-7, 8), (int.MinValue, int.MaxValue), (int.MinValue, int.MinValue), (int.MaxValue, int.MaxValue),
    };

    private static float Special(int index)
    {
        return Field.FloatFromBits(Specials.FloatBits[index]);
    }

    private static double SpecialDouble(int index)
    {
        return Field.DoubleFromBits(Specials.DoubleBits[index]);
    }

    /// <summary>Writes a function of one float over the special values and 2000 random ones.</summary>
    private static void WriteUnary(GoldenFile file, ulong seed, Func<SplitMix64, float> pick, Func<float, float> function)
    {
        for (int index = 0; index < Specials.FloatBits.Length; index++)
        {
            file.Line($"special.{index}", Field.Float(Special(index)), Field.Float(function(Special(index))));
        }

        SplitMix64 random = new(seed);

        for (int index = 0; index < 2000; index++)
        {
            float value = pick(random);
            file.Line($"random.{index}", Field.Float(value), Field.Float(function(value)));
        }
    }

    /// <summary>Writes a function of two floats over every pair of special values and 2000 random pairs.</summary>
    private static void WriteBinary(GoldenFile file, ulong seed, Func<SplitMix64, float> pick, Func<float, float, float> function)
    {
        for (int left = 0; left < Specials.FloatBits.Length; left++)
        {
            for (int right = 0; right < Specials.FloatBits.Length; right++)
            {
                file.Line($"special.{left}.{right}", new[] { Field.Float(Special(left)), Field.Float(Special(right)) },
                    new[] { Field.Float(function(Special(left), Special(right))) });
            }
        }

        SplitMix64 random = new(seed);

        for (int index = 0; index < 2000; index++)
        {
            float left = pick(random);
            float right = random.Below(4) == 0 ? -left : pick(random);
            file.Line($"random.{index}", new[] { Field.Float(left), Field.Float(right) }, new[] { Field.Float(function(left, right)) });
        }
    }

    /// <summary>An angle: in equal shares, any float, one within four turns of zero, one within half a turn, or a large one.</summary>
    public static float PickAngle(SplitMix64 random)
    {
        switch (random.Below(4))
        {
            case 0:
                return random.PickFloat();
            case 1:
                return (float)(random.Unit() * 16 * Math.PI - 8 * Math.PI);
            case 2:
                return (float)(random.Unit() * 2 * Math.PI - Math.PI);
            default:
                return (float)((random.Unit() * 2 - 1) * 1000000);
        }
    }

    /// <summary>A sine: any float a third of the time, otherwise one from a little below -1 to a little above 1.</summary>
    public static float PickSine(SplitMix64 random)
    {
        return random.Below(3) == 0 ? random.PickFloat() : (float)(random.Unit() * 2.2 - 1.1);
    }

    /// <summary>A coordinate: any float half the time, otherwise one from -1 to 1.</summary>
    public static float PickCoordinate(SplitMix64 random)
    {
        return random.Below(2) == 0 ? random.PickFloat() : (float)(random.Unit() * 2 - 1);
    }

    public static void Max(GoldenFile file)
    {
        WriteBinary(file, 111, random => random.PickFloat(), MathF.Max);
    }

    public static void Min(GoldenFile file)
    {
        WriteBinary(file, 112, random => random.PickFloat(), MathF.Min);
    }

    public static void Abs(GoldenFile file)
    {
        WriteUnary(file, 113, random => random.PickFloat(), MathF.Abs);
    }

    public static void Sqrt(GoldenFile file)
    {
        WriteUnary(file, 114, random => random.PickFloat(), MathF.Sqrt);
    }

    public static void ClampFloat(GoldenFile file)
    {
        for (int index = 0; index < Specials.FloatBits.Length; index++)
        {
            for (int bound = 0; bound < FloatBounds.Length; bound++)
            {
                (float minimum, float maximum) = FloatBounds[bound];
                file.Line($"special.{index}.{bound}",
                    new[] { Field.Float(Special(index)), Field.Float(minimum), Field.Float(maximum) },
                    new[] { Field.Float(Math.Clamp(Special(index), minimum, maximum)) });
            }
        }

        SplitMix64 random = new(115);

        for (int index = 0; index < 2000; index++)
        {
            float value = random.PickFloat();
            float minimum = random.PickFloat();
            float maximum = random.PickFloat();

            // Math.Clamp throws for a minimum above the maximum, and the library never asks for one.
            if (minimum > maximum)
            {
                (minimum, maximum) = (maximum, minimum);
            }

            file.Line($"random.{index}", new[] { Field.Float(value), Field.Float(minimum), Field.Float(maximum) },
                new[] { Field.Float(Math.Clamp(value, minimum, maximum)) });
        }
    }

    public static void ClampInt(GoldenFile file)
    {
        for (int index = 0; index < Specials.Ints.Length; index++)
        {
            for (int bound = 0; bound < IntBounds.Length; bound++)
            {
                (int minimum, int maximum) = IntBounds[bound];
                file.Line($"special.{index}.{bound}",
                    new[] { Field.Int(Specials.Ints[index]), Field.Int(minimum), Field.Int(maximum) },
                    new[] { Field.Int(Math.Clamp(Specials.Ints[index], minimum, maximum)) });
            }
        }

        SplitMix64 random = new(116);

        for (int index = 0; index < 1000; index++)
        {
            int value = random.PickInt();
            int minimum = random.PickInt();
            int maximum = random.PickInt();

            if (minimum > maximum)
            {
                (minimum, maximum) = (maximum, minimum);
            }

            file.Line($"random.{index}", new[] { Field.Int(value), Field.Int(minimum), Field.Int(maximum) },
                new[] { Field.Int(Math.Clamp(value, minimum, maximum)) });
        }
    }

    public static void Sin(GoldenFile file)
    {
        WriteUnary(file, 117, PickAngle, MathF.Sin);
    }

    public static void Cos(GoldenFile file)
    {
        WriteUnary(file, 118, PickAngle, MathF.Cos);
    }

    public static void Asin(GoldenFile file)
    {
        WriteUnary(file, 119, PickSine, MathF.Asin);
    }

    public static void Atan2(GoldenFile file)
    {
        WriteBinary(file, 120, PickCoordinate, MathF.Atan2);
    }

    public static void Constants(GoldenFile file)
    {
        file.Line("pi", new string[0], new[] { Field.Float(MathF.PI) });
    }

    public static void FloatEqualsAndHash(GoldenFile file)
    {
        void Write(string name, float left, float right)
        {
            file.Line(name, new[] { Field.Float(left), Field.Float(right) },
                new[] { Field.Bool(left.Equals(right)), Field.Int(left.GetHashCode()) });
        }

        for (int left = 0; left < Specials.FloatBits.Length; left++)
        {
            for (int right = 0; right < Specials.FloatBits.Length; right++)
            {
                Write($"special.{left}.{right}", Special(left), Special(right));
            }
        }

        SplitMix64 random = new(121);

        for (int index = 0; index < 2000; index++)
        {
            float left = random.PickFloat();
            uint roll = random.Below(3);
            float right = roll == 0 ? left : roll == 1 ? -left : random.PickFloat();
            Write($"random.{index}", left, right);
        }
    }

    public static void DoubleEqualsAndHash(GoldenFile file)
    {
        void Write(string name, double left, double right)
        {
            file.Line(name, new[] { Field.Double(left), Field.Double(right) },
                new[] { Field.Bool(left.Equals(right)), Field.Int(left.GetHashCode()) });
        }

        for (int left = 0; left < Specials.DoubleBits.Length; left++)
        {
            for (int right = 0; right < Specials.DoubleBits.Length; right++)
            {
                Write($"special.{left}.{right}", SpecialDouble(left), SpecialDouble(right));
            }
        }

        SplitMix64 random = new(122);

        for (int index = 0; index < 2000; index++)
        {
            double left = random.PickDouble();
            uint roll = random.Below(3);
            double right = roll == 0 ? left : roll == 1 ? -left : random.PickDouble();
            Write($"random.{index}", left, right);
        }
    }

    public static void FloatToInt(GoldenFile file)
    {
        void Write(string name, float value)
        {
            file.Line(name, Field.Float(value), Field.Int((int)value));
        }

        for (int index = 0; index < Specials.FloatBits.Length; index++)
        {
            Write($"special.{index}", Special(index));
        }

        // Each side of both ends of the int range, a few floats either way.
        float top = 2147483648f;
        float bottom = -2147483648f;

        for (int step = 0; step < 4; step++)
        {
            Write($"top.up.{step}", top);
            Write($"bottom.down.{step}", bottom);
            top = float.BitIncrement(top);
            bottom = float.BitDecrement(bottom);
        }

        top = float.BitDecrement(2147483648f);
        bottom = float.BitIncrement(-2147483648f);

        for (int step = 0; step < 4; step++)
        {
            Write($"top.down.{step}", top);
            Write($"bottom.up.{step}", bottom);
            top = float.BitDecrement(top);
            bottom = float.BitIncrement(bottom);
        }

        SplitMix64 random = new(123);

        for (int index = 0; index < 2000; index++)
        {
            float value = random.Below(2) == 0 ? random.PickFloat() : (float)((random.Unit() * 2 - 1) * 4294967296.0);
            Write($"random.{index}", value);
        }
    }

    public static void DoubleToFloat(GoldenFile file)
    {
        void Write(string name, double value)
        {
            file.Line(name, Field.Double(value), Field.Float((float)value));
        }

        for (int index = 0; index < Specials.DoubleBits.Length; index++)
        {
            Write($"special.{index}", SpecialDouble(index));
        }

        // The midpoint between two neighboring floats, held exactly in a double, and the doubles either side of it.
        SplitMix64 constructed = new(1124);

        for (int index = 0; index < 300; index++)
        {
            float low = constructed.PickFloat();

            if (!float.IsFinite(low) || float.Abs(low) == float.MaxValue)
            {
                low = 0.5f;
            }

            double midpoint = ((double)low + float.BitIncrement(low)) / 2;
            Write($"midpoint.{index}", midpoint);
            Write($"midpoint.{index}.down", double.BitDecrement(midpoint));
            Write($"midpoint.{index}.up", double.BitIncrement(midpoint));
        }

        SplitMix64 random = new(124);

        for (int index = 0; index < 2000; index++)
        {
            Write($"random.{index}", random.PickDouble());
        }
    }
}

using Gaia.Core.Services.Random;

namespace Gaia.Core.Reference.DotNetValues;

/// <summary>The library's random sources and its derived seeds.</summary>
internal static class RandomValues
{
    /// <summary>The bounds each seed's source is asked for, after its first floats and ints.</summary>
    private static readonly int[] Maxima = { 0, 1, 2, 3, 10, 1000, int.MaxValue };

    /// <summary>
    ///     The ranges each seed's source is asked for. The last asks for a bound of 0xC0000000, which redraws a quarter of
    ///     its draws, so the redraw path runs often.
    /// </summary>
    private static readonly (int Minimum, int Maximum)[] Ranges =
    {
        (-5, 5), (int.MinValue, int.MaxValue), (0, 1), (7, 7), (-100, -50), (int.MinValue, 0), (-1, int.MaxValue),
        (int.MinValue, 0x40000000),
    };

    private static readonly string[] Names =
    {
        "Guard", "Patrol", "Investigate", "alarm", "A longer Name with Spaces", "", "\u00C9lan", "\U0001F642",
    };

    /// <summary>Characters the random names are made of.</summary>
    private static readonly byte[][] NameTokens = NumberReading.Tokens(
        "a", "Z", "0", " ", "_", "\u00C9", "\u00E9", "\u00DF", "\u00FF", "\u65E5", "\U0001F642");

    public static void FixedRandom(GoldenFile file)
    {
        void Write(string name, float value, int maximum, int rangeMinimum, int rangeMaximum)
        {
            FixedRandomSource source = new(value);
            file.Line(name, new[] { Field.Float(value), Field.Int(maximum), Field.Int(rangeMinimum), Field.Int(rangeMaximum) },
                new[]
                {
                    Field.Float(source.NextFloat()), Field.Int(source.NextInt()), Field.Int(source.NextInt(maximum)),
                    Field.Int(source.NextInt(rangeMinimum, rangeMaximum)),
                });
        }

        for (int index = 0; index < Specials.FloatBits.Length; index++)
        {
            Write($"special.{index}", Field.FloatFromBits(Specials.FloatBits[index]), 10, -7, 9);
            Write($"special.{index}.wide", Field.FloatFromBits(Specials.FloatBits[index]), int.MaxValue, int.MinValue, int.MaxValue);
        }

        SplitMix64 random = new(125);

        for (int index = 0; index < 1000; index++)
        {
            float value = random.Below(2) == 0 ? random.PickFloat() : (float)((random.Unit() * 2 - 1) * 20);
            int maximum = random.Below(2) == 0 ? (int)random.Below(30) : random.PickInt() & int.MaxValue;
            int rangeMinimum = random.Below(2) == 0 ? (int)random.Below(41) - 20 : random.PickInt();
            int rangeMaximum = random.Below(2) == 0 ? (int)random.Below(41) - 20 : random.PickInt();

            if (rangeMinimum > rangeMaximum)
            {
                (rangeMinimum, rangeMaximum) = (rangeMaximum, rangeMinimum);
            }

            Write($"random.{index}", value, maximum, rangeMinimum, rangeMaximum);
        }
    }

    public static void Xoshiro(GoldenFile file)
    {
        void Write(string name, int seed)
        {
            Xoshiro128RandomSource source = new(seed);
            List<string> outputs = new() { Field.Int(source.Seed) };

            for (int draw = 0; draw < 8; draw++)
            {
                outputs.Add(Field.Float(source.NextFloat()));
            }

            for (int draw = 0; draw < 4; draw++)
            {
                outputs.Add(Field.Int(source.NextInt()));
            }

            foreach (int maximum in Maxima)
            {
                outputs.Add(Field.Int(source.NextInt(maximum)));
            }

            foreach ((int minimum, int maximum) in Ranges)
            {
                outputs.Add(Field.Int(source.NextInt(minimum, maximum)));
            }

            for (int draw = 0; draw < 4; draw++)
            {
                outputs.Add(Field.Float(source.NextFloat()));
            }

            file.Line(name, new[] { Field.Int(seed) }, outputs);
        }

        for (int index = 0; index < Specials.Ints.Length; index++)
        {
            Write($"special.{index}", Specials.Ints[index]);
        }

        SplitMix64 random = new(126);

        for (int index = 0; index < 1000; index++)
        {
            Write($"random.{index}", random.PickInt());
        }
    }

    public static void DeriveSeed(GoldenFile file)
    {
        void Write(string name, int seed, byte[] bytes)
        {
            byte[] text = TextValues.RegisteredPrefix.Concat(bytes).ToArray();
            file.Line(name, new[] { Field.Int(seed), Field.Text(text) },
                new[] { Field.Int(Xoshiro128RandomSource.DeriveSeed(seed, Field.Decode(text))) });
        }

        for (int seed = 0; seed < Specials.Ints.Length; seed++)
        {
            for (int name = 0; name < Names.Length; name++)
            {
                Write($"name.{seed}.{name}", Specials.Ints[seed], Field.Utf8(Names[name]));
            }
        }

        SplitMix64 random = new(127);

        for (int index = 0; index < 1000; index++)
        {
            int seed = random.PickInt();
            Write($"random.{index}", seed, random.Tokens(NameTokens, 0, 8));
        }
    }
}

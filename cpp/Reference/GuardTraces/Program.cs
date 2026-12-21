using System.Globalization;
using System.Text;
using Gaia.Core.Services.Random;
using Gaia.Core.Services.Time;

namespace Gaia.Core.Reference.GuardTraces;

/// <summary>
///     Writes one trace per seed of the guard GuardSpec builds, through a scripted day of noises, alarms, threats that
///     appear and vanish, and walks that arrive, for the C++ port to match line for line.
/// </summary>
/// <remarks>
///     <para>
///         Run from the repository root as dotnet run --project cpp/Reference/GuardTraces -- cpp/Gaia.Core.Tests/Golden.
///         Each seed drives two sources. The guard's reasoner rolls a Xoshiro128RandomSource of the seed itself, and the
///         script rolls one of its own, so the events do not disturb the guard's rolls. The C++ replay reads the events
///         from the file and never rolls the script.
///     </para>
///     <para>
///         The seeds take the three retention factors in turn, none, six tenths and all of it. An alarm is far likelier
///         while a noise is still recent, so Investigate and Alarm often hold rank 5 together and the roll settles the tie.
///     </para>
/// </remarks>
internal static class Program
{
    private const int SeedCount = 24;
    private const int CycleCount = 240;

    private static readonly float[] RankRetentionFactors = { 0f, 0.6f, 1f };

    /// <summary>The cycle lengths the script picks among, with one second the likeliest.</summary>
    private static readonly double[] CycleTimes = { 0.25, 0.5, 1, 1, 1, 1.5, 2 };

    private static int Main(string[] args)
    {
        if (args.Length != 1)
        {
            Console.Error.WriteLine("Usage: GuardTraces <directory to write the traces to>");
            return 1;
        }

        string directory = args[0];
        Directory.CreateDirectory(directory);

        for (int seed = 1; seed <= SeedCount; seed++)
        {
            string path = Path.Combine(directory, $"guard_seed_{seed:D2}.txt");
            File.WriteAllText(path, TraceSeed(seed), new UTF8Encoding(false));
        }

        return 0;
    }

    /// <summary>Runs the scripted day for one seed and returns its trace.</summary>
    private static string TraceSeed(int seed)
    {
        float rankRetentionFactor = RankRetentionFactors[(seed - 1) % RankRetentionFactors.Length];

        GuardTrace trace = new(seed, rankRetentionFactor);
        Xoshiro128RandomSource script = new(seed + 1000);

        StringBuilder text = new();
        text.Append("# Guard trace for seed ").Append(seed.ToString(CultureInfo.InvariantCulture));
        text.Append(", rank retention factor ").Append(rankRetentionFactor.ToString(CultureInfo.InvariantCulture));
        text.Append(", written by cpp/Reference/GuardTraces.\n");
        text.Append("# cycle, seconds, events, selected, lifecycle calls, then name:rank:weight for each option.\n");

        for (int cycle = 1; cycle <= CycleCount; cycle++)
        {
            List<string> events = ChooseEvents(script, trace);

            foreach (string guardEvent in events)
            {
                trace.Apply(guardEvent);
            }

            Seconds delta = new(CycleTimes[script.NextInt(CycleTimes.Length)]);
            trace.Cycle(delta);

            text.Append(trace.Describe(cycle, delta, events)).Append('\n');
        }

        return text.ToString();
    }

    /// <summary>Rolls which events happen before the next cycle, in the order they are applied.</summary>
    /// <remarks>Every chance is rolled every cycle, whether or not it can apply, so the script's rolls stay in step.</remarks>
    private static List<string> ChooseEvents(Xoshiro128RandomSource script, GuardTrace trace)
    {
        List<string> events = new();

        float noiseRoll = script.NextFloat();
        float alarmRoll = script.NextFloat();
        float appearRoll = script.NextFloat();
        float vanishRoll = script.NextFloat();
        float clearRoll = script.NextFloat();
        float arriveRoll = script.NextFloat();

        Seconds? timeSinceNoise = trace.TimeSinceNoise;
        bool noiseIsRecent = timeSinceNoise.HasValue && timeSinceNoise.Value.Value <= 3.0;

        if (noiseRoll < 0.08f)
        {
            events.Add("noise");
        }

        if (alarmRoll < (noiseIsRecent ? 0.3f : 0.04f))
        {
            events.Add("alarm");
        }

        if (appearRoll < 0.03f && trace.ValidThreatCount < 2)
        {
            events.Add("appear");
        }

        if (vanishRoll < 0.12f && trace.ValidThreatCount > 0)
        {
            events.Add("vanish");
        }

        if (clearRoll < 0.25f && trace.InvalidThreatCount > 0)
        {
            events.Add("clear");
        }

        if (arriveRoll < 0.15f && trace.IsWalking)
        {
            events.Add("arrive");
        }

        return events;
    }
}

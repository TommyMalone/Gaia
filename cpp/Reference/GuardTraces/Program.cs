using System.Globalization;
using System.Reflection;
using System.Text;
using Gaia.Core.Services.Diagnostics;
using Gaia.Core.Services.Random;
using Gaia.Core.Services.Time;

namespace Gaia.Core.Reference.GuardTraces;

/// <summary>
///     Writes one trace per seed of the guard GuardSpec builds, through a scripted day of noises, alarms, threats that
///     appear and vanish, and walks that arrive, for the C++ port to match line for line. Then does the same for the guard
///     loaded from guard.xml and the sniper loaded from sniper.xml, writing beside each trace the text
///     <see cref="DecisionHistoryWriter" /> writes for the run.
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
///     <para>
///         The loaded brains go into the LoadedGuard and LoadedSniper folders under the same directory, two files per
///         seed: the trace, and the history the brain's monitor recorded. Each brain rolls its own
///         Xoshiro128RandomSource of the seed, and its script rolls one of the seed plus 2000 for the guard and 3000 for
///         the sniper. cpp/notes/traces_calls.md describes the format.
///     </para>
/// </remarks>
internal static class Program
{
    private const int SeedCount = 24;
    private const int CycleCount = 240;

    private static readonly float[] RankRetentionFactors = { 0f, 0.6f, 1f };

    /// <summary>The cycle lengths the script picks among, with one second the likeliest.</summary>
    private static readonly double[] CycleTimes = { 0.25, 0.5, 1, 1, 1, 1.5, 2 };

    private const int LoadedSeedCount = 20;
    private const int LoadedCycleCount = 200;
    private const int LoadedGuardScriptSeedOffset = 2000;
    private const int LoadedSniperScriptSeedOffset = 3000;

    /// <summary>The settings the loaded brains are watched under, the defaults, whose 256 cycles hold a whole run.</summary>
    private static readonly MonitorSettings LoadedMonitorSettings = new();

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

        string integrationDirectory = typeof(Program).Assembly.GetCustomAttributes<AssemblyMetadataAttribute>()
            .Single(attribute => attribute.Key == "IntegrationDirectory").Value!;

        WinCounts guardWins = new();
        string guardText = File.ReadAllText(Path.Combine(integrationDirectory, "guard.xml"));
        string guardDirectory = Path.Combine(directory, "LoadedGuard");
        Directory.CreateDirectory(guardDirectory);

        for (int seed = 1; seed <= LoadedSeedCount; seed++)
        {
            (string trace, string history) = TraceLoadedGuard(guardText, seed, guardWins);
            WriteText(Path.Combine(guardDirectory, $"loaded_guard_seed_{seed:D2}.txt"), trace);
            WriteText(Path.Combine(guardDirectory, $"loaded_guard_seed_{seed:D2}_history.txt"), history);
        }

        WinCounts sniperWins = new();
        string sniperText = File.ReadAllText(Path.Combine(integrationDirectory, "sniper.xml"));
        string sniperDirectory = Path.Combine(directory, "LoadedSniper");
        Directory.CreateDirectory(sniperDirectory);

        for (int seed = 1; seed <= LoadedSeedCount; seed++)
        {
            (string trace, string history) = TraceLoadedSniper(sniperText, seed, sniperWins);
            WriteText(Path.Combine(sniperDirectory, $"loaded_sniper_seed_{seed:D2}.txt"), trace);
            WriteText(Path.Combine(sniperDirectory, $"loaded_sniper_seed_{seed:D2}_history.txt"), history);
        }

        Console.WriteLine("Loaded guard selections: " + guardWins);
        Console.WriteLine("Loaded sniper selections: " + sniperWins);
        return 0;
    }

    private static void WriteText(string path, string text)
    {
        File.WriteAllText(path, text, new UTF8Encoding(false));
    }

    /// <summary>Counts how many cycles each name was selected on, and in how many seeds.</summary>
    private sealed class WinCounts
    {
        private readonly SortedDictionary<string, int> _counts = new(StringComparer.Ordinal);
        private readonly SortedDictionary<string, SortedSet<int>> _seeds = new(StringComparer.Ordinal);

        internal void Add(string name, int seed)
        {
            _counts[name] = _counts.GetValueOrDefault(name) + 1;

            if (!_seeds.TryGetValue(name, out SortedSet<int>? seeds))
            {
                seeds = new SortedSet<int>();
                _seeds[name] = seeds;
            }

            seeds.Add(seed);
        }

        public override string ToString()
        {
            return string.Join(", ", _counts.Select(pair => $"{pair.Key} {pair.Value} (in {_seeds[pair.Key].Count} seeds)"));
        }
    }

    /// <summary>Runs the scripted day of the loaded guard for one seed and returns its trace and its history.</summary>
    private static (string Trace, string History) TraceLoadedGuard(string configurationText, int seed, WinCounts wins)
    {
        LoadedGuardTrace trace = new(configurationText, seed, LoadedMonitorSettings);
        int scriptSeed = seed + LoadedGuardScriptSeedOffset;
        Xoshiro128RandomSource script = new(scriptSeed);

        StringBuilder text = new();
        TraceText.AppendHeader(text, "guard.xml", seed, scriptSeed, LoadedCycleCount, LoadedGuardTrace.CharacterName,
            trace.ActorPosition, LoadedMonitorSettings);
        TraceText.AppendLegend(text);

        for (int cycle = 1; cycle <= LoadedCycleCount; cycle++)
        {
            List<string> events = ChooseGuardEvents(script, trace.TimeSinceNoise, trace.ValidThreatCount,
                trace.InvalidThreatCount, trace.IsWalking);

            foreach (string guardEvent in events)
            {
                trace.Apply(guardEvent);
            }

            Seconds delta = new(CycleTimes[script.NextInt(CycleTimes.Length)]);
            trace.Cycle(delta);

            text.Append(trace.Describe(cycle, delta, events)).Append('\n');
            wins.Add(trace.SelectedName, seed);
        }

        return (text.ToString(), History(trace.Monitor));
    }

    /// <summary>Runs the scripted day of the loaded sniper for one seed and returns its trace and its history.</summary>
    private static (string Trace, string History) TraceLoadedSniper(string configurationText, int seed, WinCounts wins)
    {
        LoadedSniperTrace trace = new(configurationText, seed, LoadedMonitorSettings);
        int scriptSeed = seed + LoadedSniperScriptSeedOffset;
        Xoshiro128RandomSource script = new(scriptSeed);

        StringBuilder text = new();
        TraceText.AppendHeader(text, "sniper.xml", seed, scriptSeed, LoadedCycleCount, LoadedSniperTrace.CharacterName,
            trace.ActorPosition, LoadedMonitorSettings);
        LoadedSniperTrace.AppendSpots(text);
        TraceText.AppendLegend(text);

        for (int cycle = 1; cycle <= LoadedCycleCount; cycle++)
        {
            List<string> events = ChooseSniperEvents(script, trace);

            foreach (string sniperEvent in events)
            {
                trace.Apply(sniperEvent);
            }

            Seconds delta = new(CycleTimes[script.NextInt(CycleTimes.Length)]);
            trace.Cycle(delta);

            text.Append(trace.Describe(cycle, delta, events)).Append('\n');
            wins.Add(trace.SelectedName, seed);
        }

        return (text.ToString(), History(trace.Monitor));
    }

    /// <summary>The text DecisionHistoryWriter writes for the brain monitor.</summary>
    private static string History(BrainMonitor monitor)
    {
        using StringWriter writer = new(CultureInfo.InvariantCulture);
        new DecisionHistoryWriter().Write(monitor, writer);
        return writer.ToString();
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
        return ChooseGuardEvents(script, trace.TimeSinceNoise, trace.ValidThreatCount, trace.InvalidThreatCount,
            trace.IsWalking);
    }

    /// <summary>Rolls which events happen to a guard in the given state before its next cycle, in the order they are applied.</summary>
    /// <remarks>Every chance is rolled every cycle, whether or not it can apply, so the script's rolls stay in step.</remarks>
    private static List<string> ChooseGuardEvents(
        Xoshiro128RandomSource script,
        Seconds? timeSinceNoise,
        int validThreatCount,
        int invalidThreatCount,
        bool isWalking)
    {
        List<string> events = new();

        float noiseRoll = script.NextFloat();
        float alarmRoll = script.NextFloat();
        float appearRoll = script.NextFloat();
        float vanishRoll = script.NextFloat();
        float clearRoll = script.NextFloat();
        float arriveRoll = script.NextFloat();

        bool noiseIsRecent = timeSinceNoise.HasValue && timeSinceNoise.Value.Value <= 3.0;

        if (noiseRoll < 0.08f)
        {
            events.Add("noise");
        }

        if (alarmRoll < (noiseIsRecent ? 0.3f : 0.04f))
        {
            events.Add("alarm");
        }

        if (appearRoll < 0.03f && validThreatCount < 2)
        {
            events.Add("appear");
        }

        if (vanishRoll < 0.12f && validThreatCount > 0)
        {
            events.Add("vanish");
        }

        if (clearRoll < 0.25f && invalidThreatCount > 0)
        {
            events.Add("clear");
        }

        if (arriveRoll < 0.15f && isWalking)
        {
            events.Add("arrive");
        }

        return events;
    }

    /// <summary>Rolls which events happen to the sniper before its next cycle, in the order they are applied.</summary>
    /// <remarks>
    ///     Every chance and every pick is rolled every cycle, whether or not it can apply, so the script's rolls stay in
    ///     step. A move or a vanish picks among the contacts there before this cycle's appear.
    /// </remarks>
    private static List<string> ChooseSniperEvents(Xoshiro128RandomSource script, LoadedSniperTrace trace)
    {
        List<string> events = new();

        float appearRoll = script.NextFloat();
        int appearSpot = script.NextInt(LoadedSniperTrace.ContactSpots.Length);
        float moveRoll = script.NextFloat();
        float movePick = script.NextFloat();
        int moveSpotStep = script.NextInt(1, LoadedSniperTrace.ContactSpots.Length);
        float vanishRoll = script.NextFloat();
        float vanishPick = script.NextFloat();
        float fireRoll = script.NextFloat();
        float relocateRoll = script.NextFloat();
        int relocateSpot = script.NextInt(1, LoadedSniperTrace.SniperSpots.Length);

        IReadOnlyList<string> contacts = trace.ContactNames;

        if (appearRoll < 0.08f && contacts.Count < 2)
        {
            string name = $"Contact{trace.ContactsAppeared + 1}";
            events.Add($"appear:{name}@{LoadedSniperTrace.ContactSpots[appearSpot].Name}");
        }

        if (moveRoll < 0.06f && contacts.Count > 0)
        {
            string name = contacts[Pick(movePick, contacts.Count)];
            int from = Array.FindIndex(LoadedSniperTrace.ContactSpots, spot => spot.Name == trace.ContactSpot(name));
            int to = (from + moveSpotStep) % LoadedSniperTrace.ContactSpots.Length;
            events.Add($"move:{name}@{LoadedSniperTrace.ContactSpots[to].Name}");
        }

        if (vanishRoll < 0.05f && contacts.Count > 0)
        {
            events.Add($"vanish:{contacts[Pick(vanishPick, contacts.Count)]}");
        }

        if (trace.IsUnderFire ? fireRoll < 0.2f : fireRoll < 0.04f)
        {
            events.Add(trace.IsUnderFire ? "ceasefire" : "fire");
        }

        bool isAtNest = trace.SniperSpot == LoadedSniperTrace.SniperSpots[0].Name;

        if (relocateRoll < (isAtNest ? 0.02f : 0.15f))
        {
            string spot = LoadedSniperTrace.SniperSpots[isAtNest ? relocateSpot : 0].Name;
            events.Add($"relocate@{spot}");
        }

        return events;
    }

    /// <summary>The index a roll in [0, 1) picks among the given number of things.</summary>
    private static int Pick(float roll, int count)
    {
        return Math.Min((int)(roll * count), count - 1);
    }
}

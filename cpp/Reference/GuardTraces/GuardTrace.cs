using System.Globalization;
using System.Text;
using Gaia.Core.Brains;
using Gaia.Core.Considerations;
using Gaia.Core.Entities;
using Gaia.Core.Options;
using Gaia.Core.Reasoners;
using Gaia.Core.Services.Random;
using Gaia.Core.Services.Time;
using Gaia.Core.Tests.Helpers;
using Gaia.Core.WeightFunctions;

namespace Gaia.Core.Reference.GuardTraces;

/// <summary>
///     The guard GuardSpec builds, rolling a seeded <see cref="Xoshiro128RandomSource" /> rather than a fixed 0, with
///     the events a scripted day applies to it and a one-line description of each cycle.
/// </summary>
/// <remarks>
///     <para>
///         BuildGuard and the option builders are GuardSpec's, line for line, apart from the random source and the
///         retention factor, which the constructor takes. The C++ twin, cpp/Gaia.Core.Tests/Integration/GuardTrace, is a
///         port of this file, so the two build the same guard.
///     </para>
///     <para>
///         The events are noise and alarm, which the guard hears at the current time, appear, which adds a new valid
///         threat to the list, vanish, which invalidates the first valid one, clear, which takes the invalid ones out of
///         the list, and arrive, which marks the investigate action done. A noise also marks it not done, since a new noise
///         is a new place to walk to.
///     </para>
/// </remarks>
internal sealed class GuardTrace
{
    private const string CharacterName = "Guard";

    private static readonly Seconds StaysRecentTime = new(3f);

    private readonly ManualTimeSource _timeSource;
    private readonly List<string> _executed;
    private readonly RecordingLogSink _logSink;
    private readonly RecordActionFactory _recordActionFactory;
    private readonly List<EntityBase> _threats;

    /// <summary>When the noise happened, or null while none has.</summary>
    private Seconds? _noiseHeardTime;

    /// <summary>When the alarm happened, or null while none has.</summary>
    private Seconds? _alarmHeardTime;

    private readonly Brain _brain;
    private readonly Actor _guard;

    private readonly RecordAction _investigateAction;
    private readonly ExecutionHistoryConsideration _investigateHistory;

    private readonly DualUtilityReasoner _reasoner;

    /// <summary>How many threats have appeared, which numbers the next one's name.</summary>
    private int _threatsAppeared;

    /// <summary>Builds the guard as GuardSpec does, rolling the given seed and keeping the given share of its rank.</summary>
    internal GuardTrace(int seed, float rankRetentionFactor)
    {
        _timeSource = new ManualTimeSource();
        _executed = new List<string>();
        _logSink = new RecordingLogSink();
        _threats = new List<EntityBase>();

        _noiseHeardTime = null;
        _alarmHeardTime = null;

        _brain = new Brain
        {
            LogSink = _logSink,
            LogChannel = CharacterName,
        };
        _brain.Blackboard.SetEntityList("Threats", _threats);

        _guard = new Actor
        {
            Name = CharacterName,
            Brain = _brain,
        };

        _recordActionFactory = new RecordActionFactory(_executed, _logSink, CharacterName);

        _investigateAction = _recordActionFactory.Build("Investigate", false);

        _investigateHistory = new ExecutionHistoryConsideration
        {
            TimeSource = _timeSource,
            FinishedWeightFunction = VetoWhenFinished(),
            RankRetentionFactor = rankRetentionFactor,
        };

        _reasoner = new DualUtilityReasoner
        {
            RandomSource = new Xoshiro128RandomSource(seed),
            LogSink = _logSink,
            LogChannel = CharacterName,
        };
        _reasoner.AddOption(BuildFightOption());
        _reasoner.AddOption(BuildInvestigateOption());
        _reasoner.AddOption(BuildAlarmOption());
        _reasoner.AddOption(BuildPatrolOption());

        _brain.RootReasoner = _reasoner;
        _brain.Enable();
    }

    /// <summary>How long ago the noise happened, or null while none has.</summary>
    internal Seconds? TimeSinceNoise => _noiseHeardTime.HasValue ? _timeSource.CurrentTime - _noiseHeardTime.Value : null;

    /// <summary>How many threats in the list are still valid.</summary>
    internal int ValidThreatCount => _threats.Count(threat => threat.IsValid);

    /// <summary>How many threats in the list are no longer valid.</summary>
    internal int InvalidThreatCount => _threats.Count(threat => !threat.IsValid);

    /// <summary>True while the guard is walking to a noise it has not reached.</summary>
    internal bool IsWalking => _reasoner.SelectedOption?.Name.Text == "Investigate" && !_investigateAction.IsDone;

    /// <summary>Applies one scripted event, before the cycle it is listed on runs.</summary>
    internal void Apply(string guardEvent)
    {
        switch (guardEvent)
        {
            case "noise":
                _noiseHeardTime = _timeSource.CurrentTime;
                _investigateAction.SetDone(false);
                break;
            case "alarm":
                _alarmHeardTime = _timeSource.CurrentTime;
                break;
            case "appear":
                _threatsAppeared++;
                _threats.Add(new StubEntity($"Intruder{_threatsAppeared}"));
                break;
            case "vanish":
                _threats.First(threat => threat.IsValid).IsValid = false;
                break;
            case "clear":
                _threats.RemoveAll(threat => !threat.IsValid);
                break;
            case "arrive":
                _investigateAction.SetDone(true);
                break;
            default:
                throw new ArgumentException($"No such event as {guardEvent}.", nameof(guardEvent));
        }
    }

    /// <summary>Advances the clock, writes how long ago each event happened as a sensor would, and runs one cycle.</summary>
    internal void Cycle(Seconds delta)
    {
        _timeSource.Advance(delta);

        Sense("SecondsSinceNoise", _noiseHeardTime);
        Sense("SecondsSinceAlarm", _alarmHeardTime);

        _guard.Update();
    }

    /// <summary>
    ///     Describes the cycle just run on one line, and forgets its lifecycle calls so the next line holds only its own.
    /// </summary>
    /// <remarks>
    ///     Tab-separated: the cycle's number, its length in seconds, the events applied before it or "-", the option
    ///     selected or "None", the lifecycle calls the actions received or "-", then name:rank:weight for each option in
    ///     the order the reasoner holds them. Numbers are written in the invariant culture's shortest round-trip form.
    /// </remarks>
    internal string Describe(int cycle, Seconds delta, IReadOnlyList<string> events)
    {
        StringBuilder line = new();

        line.Append(cycle.ToString(CultureInfo.InvariantCulture));
        line.Append('\t').Append(delta.Value.ToString(CultureInfo.InvariantCulture));
        line.Append('\t').Append(events.Count == 0 ? "-" : string.Join(",", events));
        line.Append('\t').Append(_reasoner.SelectedOption?.Name.Text ?? "None");
        line.Append('\t').Append(_executed.Count == 0 ? "-" : string.Join(",", _executed));

        foreach (OptionBase option in _reasoner.Options)
        {
            line.Append('\t').Append(option.Name.Text);
            line.Append(':').Append(option.Rank.ToString(CultureInfo.InvariantCulture));
            line.Append(':').Append(option.Weight.ToString(CultureInfo.InvariantCulture));
        }

        _executed.Clear();
        return line.ToString();
    }

    private StubOption BuildFightOption()
    {
        WeightValues rankTen = new(0f, 1f, 10f);
        BooleanWeightFunction rankTenWhenFound = new(rankTen, WeightValues.Vetoed);

        EntityExistsConsideration threatExists = new()
        {
            DataStore = _brain.Blackboard,
            VariableName = "Threats",
            WeightFunction = rankTenWhenFound,
        };

        RecordAction fight = _recordActionFactory.Build("Fight", false);

        return new StubOption([threatExists], [fight]) { Name = "Fight" };
    }

    private StubOption BuildInvestigateOption()
    {
        FloatVariableConsideration noiseIsRecent = RecentEvent("SecondsSinceNoise");

        return new StubOption([noiseIsRecent, _investigateHistory], [_investigateAction]) { Name = "Investigate" };
    }

    private StubOption BuildAlarmOption()
    {
        FloatVariableConsideration alarmIsRecent = RecentEvent("SecondsSinceAlarm");
        RecordAction alarm = _recordActionFactory.Build("Alarm", false);

        return new StubOption([alarmIsRecent], [alarm]) { Name = "Alarm" };
    }

    private StubOption BuildPatrolOption()
    {
        WeightValues rankZero = new(1f, 1f, 0f);
        TuningConsideration alwaysRankZero = new(rankZero);
        RecordAction patrol = _recordActionFactory.Build("Patrol", false);

        return new StubOption([alwaysRankZero], [patrol]) { Name = "Patrol" };
    }

    /// <summary>Rank 5 while the named event happened recently, nothing once it has faded, and vetoed if it never happened.</summary>
    private FloatVariableConsideration RecentEvent(string secondsSinceVariable)
    {
        WeightValues rankFive = new(0f, 1f, 5f);
        FloatSequenceWeightFunction recentOnly = new(WeightValues.Neutral);
        FloatSequenceEntry recent = new((float)StaysRecentTime.Value, rankFive);
        recentOnly.AddEntry(recent);

        return new FloatVariableConsideration
        {
            DataStore = _brain.Blackboard,
            VariableName = secondsSinceVariable,
            WeightFunction = recentOnly,
            MissingVariableWeights = WeightValues.Vetoed,
        };
    }

    private static ConstantWeightFunction VetoWhenFinished()
    {
        return new ConstantWeightFunction { Weights = WeightValues.Vetoed };
    }

    /// <summary>Writes how long ago the event happened onto the blackboard, or nothing if it never happened.</summary>
    private void Sense(string secondsSinceVariable, Seconds? heardTime)
    {
        if (heardTime.HasValue)
        {
            Seconds timeSince = _timeSource.CurrentTime - heardTime.Value;
            _brain.Blackboard.SetFloat(secondsSinceVariable, (float)timeSince.Value);
        }
    }
}

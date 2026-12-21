using System.Text;
using Gaia.Core.Brains;
using Gaia.Core.Entities;
using Gaia.Core.Factories;
using Gaia.Core.Reasoners;
using Gaia.Core.Services.Diagnostics;
using Gaia.Core.Services.Random;
using Gaia.Core.Services.Time;
using Gaia.Core.Specifications;
using Gaia.Core.Tests.Helpers;

namespace Gaia.Core.Reference.GuardTraces;

/// <summary>
///     The guard loaded from guard.xml as LoadedGuardSpec loads it, rolling a seeded
///     <see cref="Xoshiro128RandomSource" /> of its own and watched by a monitor, with the events a scripted day applies to
///     it and a one-line description of each cycle.
/// </summary>
/// <remarks>
///     <para>
///         The host's part is LoadedGuardSpec's: an actor named Guard, the Record action registered on the factory set,
///         and the Threats list written on the brain's blackboard after the load and before Enable. Before each cycle it
///         writes SecondsSinceNoise and SecondsSinceAlarm as a sensor would, once each event has happened, as
///         <see cref="GuardTrace" /> does for the guard built in code.
///     </para>
///     <para>
///         The events are GuardTrace's: noise, alarm, appear, vanish, clear and arrive. The Investigate option's Record
///         action is the one the loader built; the factory hands each Record action it makes to this class as well, which
///         is how arrive and noise reach it.
///     </para>
/// </remarks>
internal sealed class LoadedGuardTrace
{
    internal const string CharacterName = "Guard";

    private readonly ManualTimeSource _timeSource;
    private readonly List<string> _executed;
    private readonly RecordingLogSink _logSink;
    private readonly List<RecordAction> _recordActions;
    private readonly List<EntityBase> _threats;

    /// <summary>When the noise happened, or null while none has.</summary>
    private Seconds? _noiseHeardTime;

    /// <summary>When the alarm happened, or null while none has.</summary>
    private Seconds? _alarmHeardTime;

    private readonly Actor _guard;
    private readonly Brain _brain;
    private readonly ReasonerBase _reasoner;
    private readonly RecordAction _investigateAction;

    /// <summary>How many threats have appeared, which numbers the next one's name.</summary>
    private int _threatsAppeared;

    /// <summary>Loads the guard from the file's text, rolling the given seed and watched under the given settings.</summary>
    /// <exception cref="InvalidOperationException">The file did not load cleanly.</exception>
    internal LoadedGuardTrace(string configurationText, int seed, MonitorSettings settings)
    {
        _timeSource = new ManualTimeSource();
        _executed = new List<string>();
        _logSink = new RecordingLogSink();
        _recordActions = new List<RecordAction>();
        _threats = new List<EntityBase>();
        _noiseHeardTime = null;
        _alarmHeardTime = null;

        _guard = new Actor { Name = CharacterName };

        FactorySet factories = new();
        factories.Actions.Register("Record", () =>
        {
            RecordAction action = new(_executed);
            _recordActions.Add(action);
            return action;
        }, RecordAction.Description);

        // The brain is handed a source of its own, so the loader's master source is never drawn from.
        GaiaLoader loader = new(factories, _timeSource, new Xoshiro128RandomSource(seed), _logSink);

        Brain? brain = null;
        bool loaded = loader.TryParse(configurationText, "guard.xml", out SpecificationNode? root) &&
                      loader.TryLoadBrain(root!, out brain, self: _guard,
                          randomSource: new Xoshiro128RandomSource(seed), diagnostics: settings);

        if (!loaded || _logSink.Entries.Any(entry => entry.StartsWith("Error")))
        {
            throw new InvalidOperationException("guard.xml did not load cleanly:\n" + string.Join("\n", _logSink.Entries));
        }

        _brain = brain!;
        _guard.Brain = _brain;

        _brain.Blackboard.SetEntityList("Threats", _threats);

        _brain.Enable();

        _reasoner = _brain.RootReasoner!;
        _investigateAction = _recordActions.Single(action => action.Name.Text == "Investigate");
    }

    /// <summary>Where the actor stands.</summary>
    internal Spatial.Vector3 ActorPosition => _guard.Position;

    /// <summary>The monitor the loader attached.</summary>
    internal BrainMonitor Monitor => _brain.Monitor!;

    /// <summary>The option selected in the cycle just run, or "None".</summary>
    internal string SelectedName => _reasoner.SelectedOption?.Name.Text ?? "None";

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
    /// <remarks>The guard has nothing to observe beyond its calls, so its observed column is "-".</remarks>
    internal string Describe(int cycle, Seconds delta, IReadOnlyList<string> events)
    {
        StringBuilder line = new();

        TraceText.AppendCycle(line, cycle, delta, events, SelectedName, _executed);
        line.Append('\t').Append('-');
        TraceText.AppendOptions(line, _reasoner, string.Empty);

        _executed.Clear();
        return line.ToString();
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

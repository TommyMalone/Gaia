using System.Text;
using Gaia.Core.Actions;
using Gaia.Core.Brains;
using Gaia.Core.Entities;
using Gaia.Core.Factories;
using Gaia.Core.Options;
using Gaia.Core.Reasoners;
using Gaia.Core.Regions;
using Gaia.Core.Services.Diagnostics;
using Gaia.Core.Services.Random;
using Gaia.Core.Services.Time;
using Gaia.Core.Spatial;
using Gaia.Core.Specifications;
using Gaia.Core.Tests.Helpers;

namespace Gaia.Core.Reference.GuardTraces;

/// <summary>
///     The sniper loaded from sniper.xml as LoadedSniperSpec loads it, rolling a seeded
///     <see cref="Xoshiro128RandomSource" /> of its own and watched by a monitor, with the events a scripted day applies to
///     it and a one-line description of each cycle.
/// </summary>
/// <remarks>
///     <para>
///         The host's part is LoadedSniperSpec's: an actor named Sniper at the nest, the kill zone and the line of retreat
///         as regions of the host's own, the Record action registered on the factory set, and IsUnderFire,
///         TargetsInKillZone and ThreatsOnRetreatRoute written on the brain's blackboard after the load and before Enable.
///         Before each cycle it sorts the valid contacts into the two lists as a sensor would.
///     </para>
///     <para>
///         The events are appear, a new contact at a named spot; move, a contact going to another spot; vanish, a contact
///         lost, which is marked invalid and taken out of the contacts; fire and ceasefire, which set IsUnderFire; and
///         relocate, the sniper going to another spot. The spots are fixed, and the trace's header lists them.
///     </para>
/// </remarks>
internal sealed class LoadedSniperTrace
{
    internal const string CharacterName = "Sniper";

    /// <summary>The spots contacts appear at and move to, in the order the script picks among them.</summary>
    internal static readonly (string Name, Vector3 Position)[] ContactSpots =
    {
        ("KillZoneNear", new Vector3(10f, 0f, 140f)),
        ("KillZoneFar", new Vector3(-20f, 0f, 165f)),
        ("RouteNear", new Vector3(0f, 0f, -50f)),
        ("RouteFar", new Vector3(2f, 0f, -160f)),
        ("Field", new Vector3(60f, 0f, 40f)),
    };

    /// <summary>
    ///     The spots the sniper stands at. The nest is 150 meters from the kill zone, inside the 50 to 300 the Snipe
    ///     option allows; the ridge is 450 meters off, beyond it, and the ledge 32 meters off, short of it.
    /// </summary>
    internal static readonly (string Name, Vector3 Position)[] SniperSpots =
    {
        ("Nest", new Vector3(0f, 10f, 0f)),
        ("Ridge", new Vector3(0f, 10f, -300f)),
        ("Ledge", new Vector3(0f, 10f, 120f)),
    };

    private static readonly Vector3 KillZoneOrigin = new(0f, 0f, 150f);
    private const float KillZoneRadius = 40f;
    private static readonly Vector3 RetreatRouteOrigin = new(0f, 0f, -105f);
    private static readonly Vector2 RetreatRouteExtents = new(5f, 95f);

    private readonly ManualTimeSource _timeSource;
    private readonly List<string> _executed;
    private readonly RecordingLogSink _logSink;
    private readonly List<StubEntity> _contacts;
    private readonly List<EntityBase> _targetsInKillZone;
    private readonly List<EntityBase> _threatsOnRetreatRoute;

    private readonly Actor _sniper;
    private readonly Brain _brain;
    private readonly ReasonerBase _reasoner;

    private readonly CircleRegion _killZone;
    private readonly RectangleRegion _retreatRoute;

    private readonly SubreasonerAction _takeTheShot;
    private readonly PauseAction _aim;

    /// <summary>The spot each contact stands at, by the contact's name, for the script to read.</summary>
    private readonly Dictionary<string, string> _contactSpots = new();

    /// <summary>Loads the sniper from the file's text, rolling the given seed and watched under the given settings.</summary>
    /// <exception cref="InvalidOperationException">The file did not load cleanly.</exception>
    internal LoadedSniperTrace(string configurationText, int seed, MonitorSettings settings)
    {
        _timeSource = new ManualTimeSource();
        _executed = new List<string>();
        _logSink = new RecordingLogSink();
        _contacts = new List<StubEntity>();

        _sniper = new Actor
        {
            Name = CharacterName,
            Position = SniperSpots[0].Position,
        };

        _killZone = new CircleRegion
        {
            Origin = KillZoneOrigin,
            Radius = KillZoneRadius,
        };

        _retreatRoute = new RectangleRegion
        {
            Origin = RetreatRouteOrigin,
            Extents = RetreatRouteExtents,
        };

        FactorySet factories = new();
        factories.Actions.Register("Record", () => new RecordAction(_executed), RecordAction.Description);

        // The brain is handed a source of its own, so the loader's master source is never drawn from.
        GaiaLoader loader = new(factories, _timeSource, new Xoshiro128RandomSource(seed), _logSink);

        Brain? brain = null;
        bool loaded = loader.TryParse(configurationText, "sniper.xml", out SpecificationNode? root) &&
                      loader.TryLoadBrain(root!, out brain, self: _sniper,
                          randomSource: new Xoshiro128RandomSource(seed), diagnostics: settings);

        if (!loaded || _logSink.Entries.Any(entry => entry.StartsWith("Error")))
        {
            throw new InvalidOperationException("sniper.xml did not load cleanly:\n" + string.Join("\n", _logSink.Entries));
        }

        _brain = brain!;
        _sniper.Brain = _brain;

        _targetsInKillZone = new List<EntityBase>();
        _threatsOnRetreatRoute = new List<EntityBase>();

        _brain.Blackboard.SetBool("IsUnderFire", false);
        _brain.Blackboard.SetEntityList("TargetsInKillZone", _targetsInKillZone);
        _brain.Blackboard.SetEntityList("ThreatsOnRetreatRoute", _threatsOnRetreatRoute);

        _brain.Enable();

        _reasoner = _brain.RootReasoner!;

        OptionBase snipe = _reasoner.Options.Single(option => option.Name.Text == "Snipe");
        _takeTheShot = (SubreasonerAction)snipe.Actions[0];

        OptionBase aimStep = _takeTheShot.Reasoner!.Options.Single(option => option.Name.Text == "AimStep");
        _aim = (PauseAction)aimStep.Actions[0];
    }

    /// <summary>Where the actor stands.</summary>
    internal Spatial.Vector3 ActorPosition => _sniper.Position;

    /// <summary>The monitor the loader attached.</summary>
    internal BrainMonitor Monitor => _brain.Monitor!;

    /// <summary>The option selected in the cycle just run, or "None".</summary>
    internal string SelectedName => _reasoner.SelectedOption?.Name.Text ?? "None";

    /// <summary>The names of the contacts, in the order they appeared.</summary>
    internal IReadOnlyList<string> ContactNames => _contacts.Select(contact => contact.Name.Text).ToList();

    /// <summary>How many contacts have appeared, which numbers the next one's name.</summary>
    internal int ContactsAppeared { get; private set; }

    /// <summary>The name of the spot the sniper stands at.</summary>
    internal string SniperSpot { get; private set; } = SniperSpots[0].Name;

    /// <summary>True while the sniper is flagged as under fire.</summary>
    internal bool IsUnderFire { get; private set; }

    /// <summary>The name of the spot the named contact stands at.</summary>
    internal string ContactSpot(string contactName)
    {
        return _contactSpots[contactName];
    }

    /// <summary>Writes the spot lines of the header, the contacts' spots first and then the sniper's.</summary>
    internal static void AppendSpots(StringBuilder text)
    {
        foreach ((string name, Vector3 position) in ContactSpots.Concat(SniperSpots))
        {
            text.Append("# spot\t").Append(name);
            TraceText.AppendVector(text, position);
            text.Append('\n');
        }

        text.Append("# region\tKillZone\tcircle");
        TraceText.AppendVector(text, KillZoneOrigin);
        text.Append('\t').Append(TraceText.Number(KillZoneRadius)).Append('\n');

        text.Append("# region\tRetreatRoute\trectangle");
        TraceText.AppendVector(text, RetreatRouteOrigin);
        text.Append('\t').Append(TraceText.Number(RetreatRouteExtents.X));
        text.Append('\t').Append(TraceText.Number(RetreatRouteExtents.Y)).Append('\n');
    }

    /// <summary>Applies one scripted event, before the cycle it is listed on runs.</summary>
    /// <remarks>An event is a kind, then a colon and a contact's name for the kinds that take one, then @ and a spot's name for the kinds that take one.</remarks>
    internal void Apply(string sniperEvent)
    {
        string kind = sniperEvent;
        string? contactName = null;
        string? spotName = null;

        int at = kind.IndexOf('@');
        if (at >= 0)
        {
            spotName = kind.Substring(at + 1);
            kind = kind.Substring(0, at);
        }

        int colon = kind.IndexOf(':');
        if (colon >= 0)
        {
            contactName = kind.Substring(colon + 1);
            kind = kind.Substring(0, colon);
        }

        switch (kind)
        {
            case "appear":
                ContactsAppeared++;
                _contacts.Add(new StubEntity(contactName!) { Position = Spot(ContactSpots, spotName!) });
                _contactSpots[contactName!] = spotName!;
                break;
            case "move":
                Contact(contactName!).Position = Spot(ContactSpots, spotName!);
                _contactSpots[contactName!] = spotName!;
                break;
            case "vanish":
                StubEntity lost = Contact(contactName!);
                lost.IsValid = false;
                _contacts.Remove(lost);
                _contactSpots.Remove(contactName!);
                break;
            case "fire":
                IsUnderFire = true;
                _brain.Blackboard.SetBool("IsUnderFire", true);
                break;
            case "ceasefire":
                IsUnderFire = false;
                _brain.Blackboard.SetBool("IsUnderFire", false);
                break;
            case "relocate":
                _sniper.Position = Spot(SniperSpots, spotName!);
                SniperSpot = spotName!;
                break;
            default:
                throw new ArgumentException($"No such event as {sniperEvent}.", nameof(sniperEvent));
        }
    }

    /// <summary>Advances the clock, sorts the contacts into the two regions as a sensor would, and runs one cycle.</summary>
    internal void Cycle(Seconds delta)
    {
        _timeSource.Advance(delta);
        Sense();
        _sniper.Update();
    }

    /// <summary>
    ///     Describes the cycle just run on one line, and forgets its lifecycle calls so the next line holds only its own.
    /// </summary>
    /// <remarks>
    ///     The observed column holds what the library's own actions show: the shot's subreasoner's selection and whether
    ///     it is done, and whether the aim pause is done. The options are the root's, then the shot's sequence's under the
    ///     path Snipe.
    /// </remarks>
    internal string Describe(int cycle, Seconds delta, IReadOnlyList<string> events)
    {
        StringBuilder line = new();

        TraceText.AppendCycle(line, cycle, delta, events, SelectedName, _executed);

        ReasonerBase sequence = _takeTheShot.Reasoner!;
        line.Append('\t');
        line.Append("TakeTheShot.Selected=").Append(sequence.SelectedOption?.Name.Text ?? "None");
        line.Append(",TakeTheShot.IsDone=").Append(_takeTheShot.IsDone ? "true" : "false");
        line.Append(",Aim.IsDone=").Append(_aim.IsDone ? "true" : "false");

        TraceText.AppendOptions(line, _reasoner, string.Empty);
        TraceText.AppendOptions(line, sequence, "Snipe");

        _executed.Clear();
        return line.ToString();
    }

    private static Vector3 Spot((string Name, Vector3 Position)[] spots, string name)
    {
        foreach ((string spotName, Vector3 position) in spots)
        {
            if (spotName == name)
            {
                return position;
            }
        }

        throw new ArgumentException($"No such spot as {name}.", nameof(name));
    }

    private StubEntity Contact(string name)
    {
        return _contacts.First(contact => contact.Name.Text == name);
    }

    /// <summary>Sorts the valid contacts into the kill zone and retreat route lists, as the game's sensors would.</summary>
    private void Sense()
    {
        _targetsInKillZone.Clear();
        _threatsOnRetreatRoute.Clear();

        foreach (EntityBase contact in _contacts)
        {
            if (!contact.IsValid)
            {
                continue;
            }

            if (_killZone.IsInRegion(contact.Position))
            {
                _targetsInKillZone.Add(contact);
            }

            if (_retreatRoute.IsInRegion(contact.Position))
            {
                _threatsOnRetreatRoute.Add(contact);
            }
        }
    }
}

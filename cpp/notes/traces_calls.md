# Calls made: the matching check for the loaded brains

Entries for `cpp/PORTING.md` "Calls made", under "The matching check", written as that section writes them. The sections
after the entries are the reference the C++ replay is written from: the files, the format, and what the C# does with each
line.

- **The same tool writes the loaded brains.** `cpp/Reference/GuardTraces/` now also loads `guard.xml` and `sniper.xml`
  in place, from `Gaia.Core.Tests/Integration/` (the csproj records that directory's full path in an
  `AssemblyMetadata("IntegrationDirectory", ...)` attribute, as the C++ build defines its own path), through
  `GaiaLoader` with a `ManualTimeSource`. The pilot's guard is untouched: `GuardTrace.cs` is not changed, and its
  `ChooseEvents` now hands the same values to a `ChooseGuardEvents` the loaded guard shares.
- **20 seeds of 200 cycles for each loaded brain.** Each brain is loaded with `randomSource: new
  Xoshiro128RandomSource(seed)`; the loader's master is a `Xoshiro128RandomSource(seed)` as well and is never drawn from,
  since a brain handed a source takes nothing from the master. The script rolls `Xoshiro128RandomSource(seed + 2000)` for
  the guard and `Xoshiro128RandomSource(seed + 3000)` for the sniper. The C++ never rolls the script: it reads the events
  and each cycle's length back from the file.
- **A monitor on each loaded brain, through the per-load settings.** `TryLoadBrain(..., diagnostics: new
  MonitorSettings())`, the defaults: 256 cycles, 8 options, both warning windows 60. 256 cycles hold all 200, so each
  history file is the whole run. At the end of each run the tool writes `new DecisionHistoryWriter().Write(brain.Monitor,
  writer)` into a `StringWriter`, and the text goes into the history file unchanged.
- **The host is the loaded specs' host.** The guard's is `LoadedGuardSpec`'s plus the pilot's alarm sensor (the file
  reads `SecondsSinceAlarm` too), and the sniper's is `LoadedSniperSpec`'s. Nothing is written on a world blackboard,
  since neither file reads one. A load that fails, or logs any entry starting with `Error`, stops the tool.
- **The loaded guard's walk can arrive.** `guard.xml` marks the Investigate Record action `Done="false"`, so on its own
  its Finished veto never fires. The host's Record factory hands every action it makes to the trace as well, and after
  the load the trace keeps the one whose `Name` is `Investigate`, which `arrive` and `noise` set done and not done, as the
  pilot's script does. That is the host's own action type, reached through the host's own factory, not a library
  internal.
- **What the loaded brains' actions show.** The guard's actions are all Record actions, so its calls column is the whole
  story and its observed column is `-`. The sniper's shot is the library's own `SubreasonerAction` and `PauseAction`, so
  its observed column reads the subreasoner's selection and `IsDone`, and the Aim pause's `IsDone`. Its options column
  holds the root's four options and then the shot's sequence's four, under the path `Snipe`.
- **Numbers.** Every number in both files is .NET's text: a trace number is `ToString(CultureInfo.InvariantCulture)`, the
  shortest round-trip form, and a history number is what `DecisionHistoryWriter` writes (`G9` for a float). The C++
  compares everything that is not a number as text and each number by value, bit for bit, under "Number text: the one
  loosened rule". No number in the files is not finite; the only exponent that occurs is `E+38`, in `-3.4028235E+38`,
  which is `WeightValues.NoRank`.
- **Coverage, by root selection over each brain's 4,000 cycles.** Loaded guard: Patrol 2,004, Fight 825, Investigate
  646, Alarm 525, each in all 20 seeds. Loaded sniper: Hide 3,127 (20 seeds), Retreat 441 (20 seeds), FightBack 325 (19
  seeds; seed 8 never has a contact on the route while under fire), Snipe 107 (20 seeds). See "Win counts" below.
- **The pilot's traces regenerate byte for byte.** Running the extended tool into `cpp/Gaia.Core.Tests/Golden` leaves
  all 24 `guard_seed_*.txt` unchanged (`cmp` against a copy taken before, and `git diff` empty). A second run into
  another directory writes the 80 new files identically.
- **Size.** The 80 new files take 3.0 MB: 1.1 MB for the guard and 1.9 MB for the sniper, whose lines carry eight
  options.
- **The reference is green.** `dotnet test Gaia.Core.Tests --filter "LoadedGuardSpec|LoadedSniperSpec"`: 17 passed.

## The files

Under `cpp/Gaia.Core.Tests/Golden/`, beside the pilot's `guard_seed_01.txt` to `guard_seed_24.txt`, which stay where they
are:

| Folder | Trace (seed 01 to 20) | History (seed 01 to 20) |
|---|---|---|
| `LoadedGuard/` | `loaded_guard_seed_NN.txt` | `loaded_guard_seed_NN_history.txt` |
| `LoadedSniper/` | `loaded_sniper_seed_NN.txt` | `loaded_sniper_seed_NN_history.txt` |

`NN` is the seed in two digits. Every file is UTF-8 with no byte order mark, every line ends with `\n` alone, and the last
line ends with `\n` too. Fields are separated by one tab.

## The trace file

### The header

Every header line starts with `# `. Lines in this order, tabs shown as `→`:

```
# gaia loaded trace 1, written by cpp/Reference/GuardTraces.
# brain→guard.xml                     (or sniper.xml)
# seed→1                              (the brain's Xoshiro128RandomSource seed, an int)
# script seed→2001                    (the seed the script rolled: seed + 2000 for the guard, seed + 3000 for the sniper)
# cycles→200                          (how many cycle lines follow)
# actor→Guard→0→0→0                    (the actor's name and starting position, three floats)
# monitor→256→8→60→60                  (MonitorSettings: cycleCapacity, optionCapacity, doneWarningWindow,
                                        nothingEligibleForSelectionWarningWindow)
```

The sniper's file then lists its spots and regions (the guard's has none):

```
# spot→KillZoneNear→10→0→140
# spot→KillZoneFar→-20→0→165
# spot→RouteNear→0→0→-50
# spot→RouteFar→2→0→-160
# spot→Field→60→0→40
# spot→Nest→0→10→0
# spot→Ridge→0→10→-300
# spot→Ledge→0→10→120
# region→KillZone→circle→0→0→150→40                 (Origin x, y, z, then Radius)
# region→RetreatRoute→rectangle→0→0→-105→5→95       (Origin x, y, z, then Extents x, y)
```

A spot line is a name and a position, three floats. The first five are where contacts stand, the last three where the
sniper stands. Then, the last header line of both brains:

```
# cycle→seconds→events→selected→calls→observed→then name:rank:weight for each option
```

The guard's actor is `Guard` at (0, 0, 0), the sniper's `Sniper` at the `Nest`, (0, 10, 0). The actor's name is the
brain's log channel, which the history's `brain` line carries.

### A cycle line

One line per cycle, numbered from 1, holding these fields:

1. **cycle**: an int, 1 to 200.
2. **seconds**: the cycle's length, a double, one of 0.25, 0.5, 1, 1.5 and 2.
3. **events**: the events applied before the cycle, in order, joined by `,`, or `-` when there are none.
4. **selected**: the root reasoner's `SelectedOption` name after the cycle, or `None`.
5. **calls**: every Record action call made during the cycle, in order, as `Name.Select`, `Name.Update` and
   `Name.Deselect`, joined by `,`, or `-`. The list is cleared after each line, so it holds that cycle's calls only.
6. **observed**: the guard writes `-`. The sniper writes exactly
   `TakeTheShot.Selected=<name>,TakeTheShot.IsDone=<bool>,Aim.IsDone=<bool>`, where `<name>` is the shot's sequence
   reasoner's `SelectedOption` name or `None`, the first bool is the Snipe option's `SubreasonerAction`'s `IsDone`, the
   second the AimStep option's `PauseAction`'s `IsDone`, each `true` or `false`, read after the cycle.
7. **options**, one field each: `name:rank:weight` for each option of the root reasoner, in the order it holds them
   (`Options`), with `Rank` and `Weight` as floats. The guard has four: Fight, Investigate, Alarm, Patrol. The sniper's
   root has four, Retreat, FightBack, Snipe, Hide, followed by the four of the shot's sequence, each name written as
   `Snipe/` and the option's name: `Snipe/SetPoseStep`, `Snipe/RaiseWeaponStep`, `Snipe/AimStep`, `Snipe/FireStep`. So a
   guard line has 10 fields and a sniper line 14. A name holds no colon, so the last two colons of a field mark off its
   numbers, as in the pilot.

The sequence's options are read whether or not the shot is running, so while it is not they show the values of its last
calculation, which start at rank `-3.4028235E+38` and weight 0 before the first shot.

### Numbers

Every number is .NET's `ToString(CultureInfo.InvariantCulture)`, the shortest text that reads back as the same value: an
int for the cycle and the header's ints, a double for the seconds, a float for each rank, weight, position, radius and
extent. Read them with `std::from_chars` and compare by value, bit for bit. `-3.4028235E+38` is `WeightValues.NoRank`
(the lowest float); a rank of 0 is written `0`.

## The events and how the C# applies them

### The guard

The events are the pilot's, spelled the same: `noise`, `alarm`, `appear`, `vanish`, `clear`, `arrive`. On a line they
are in the order the script lists them, which is always that order, each at most once.

| Event | What the C# does, in order |
|---|---|
| `noise` | `_noiseHeardTime = _timeSource.CurrentTime;` then `_investigateAction.SetDone(false);` |
| `alarm` | `_alarmHeardTime = _timeSource.CurrentTime;` |
| `appear` | `_threatsAppeared++;` then `_threats.Add(new StubEntity($"Intruder{_threatsAppeared}"));` (Intruder1, Intruder2, ... in the order they appear) |
| `vanish` | the first threat in the list whose `IsValid` is true gets `IsValid = false` |
| `clear` | every threat whose `IsValid` is false is taken out of the list, the rest keeping their order |
| `arrive` | `_investigateAction.SetDone(true);` |

The event is applied before the clock is advanced, so a noise or an alarm is heard at the time the previous cycle ran
at (0 before the first cycle).

**Setting up the guard, in order:**

1. A `ManualTimeSource` at 0, a `RecordingLogSink`, an empty call list, an empty list of Record actions, an empty threat
   list (`List<EntityBase>`), no noise or alarm heard.
2. `Actor { Name = "Guard" }`, at its default position.
3. A `FactorySet` with `Actions.Register("Record", creator, RecordAction.Description)`, where the creator makes
   `new RecordAction(callList)` (the loading constructor, `Done` defaulting to true until the file's `Done` is read),
   adds it to the list of Record actions, and returns it.
4. `GaiaLoader(factories, timeSource, new Xoshiro128RandomSource(seed), logSink)`.
5. `TryParse(text of guard.xml, "guard.xml", out root)`, then `TryLoadBrain(root, out brain, self: guard, randomSource:
   new Xoshiro128RandomSource(seed), diagnostics: new MonitorSettings())`. Both must succeed and the sink must hold no
   entry starting with `Error`.
6. `guard.Brain = brain;`
7. `brain.Blackboard.SetEntityList("Threats", threats);`
8. `brain.Enable();`
9. The investigate action is the one Record action whose `Name` is `Investigate`.

**Each cycle, in order:** apply the line's events; `timeSource.Advance(new Seconds(seconds))`; if a noise has been heard,
`brain.Blackboard.SetFloat("SecondsSinceNoise", (float)(timeSource.CurrentTime - noiseHeardTime).Value)`; if an alarm has
been heard, the same for `"SecondsSinceAlarm"` with the alarm's time; `guard.Update()`; then describe the cycle and clear
the call list. A variable is not written until its event has happened, so the file's `Missing Veto="true"` applies until
then. The subtraction is of two `Seconds`, a double, cast to float only when written.

### The sniper

An event is a kind, then `:` and a contact's name for the kinds that take one, then `@` and a spot's name for the kinds
that take one:

| Event | What the C# does |
|---|---|
| `appear:<Contact>@<spot>` | adds `new StubEntity(<Contact>) { Position = <spot's position> }` to the end of the contacts |
| `move:<Contact>@<spot>` | sets the named contact's `Position` to the spot's position |
| `vanish:<Contact>` | sets the named contact's `IsValid` to false, then takes it out of the contacts |
| `fire` | `brain.Blackboard.SetBool("IsUnderFire", true)` |
| `ceasefire` | `brain.Blackboard.SetBool("IsUnderFire", false)` |
| `relocate@<spot>` | sets the sniper actor's `Position` to the spot's position |

Contacts are named `Contact1`, `Contact2`, ... in the order they appear, never reused, so a name always finds one
contact. A move or a vanish always names a contact that is there. On a line the events come in the order appear, move,
vanish, fire or ceasefire, relocate, each kind at most once; a move and a vanish in one cycle may name the same contact.

**Setting up the sniper, in order:**

1. A `ManualTimeSource` at 0, a `RecordingLogSink`, an empty call list, an empty contact list.
2. `Actor { Name = "Sniper", Position = (0, 10, 0) }`.
3. `CircleRegion { Origin = (0, 0, 150), Radius = 40 }` for the kill zone and `RectangleRegion { Origin = (0, 0, -105),
   Extents = (5, 95) }` for the line of retreat, both unturned, both the host's own, not loaded.
4. A `FactorySet` with `Actions.Register("Record", () => new RecordAction(callList), RecordAction.Description)`.
5. `GaiaLoader(factories, timeSource, new Xoshiro128RandomSource(seed), logSink)`.
6. `TryParse(text of sniper.xml, "sniper.xml", out root)`, then `TryLoadBrain(root, out brain, self: sniper,
   randomSource: new Xoshiro128RandomSource(seed), diagnostics: new MonitorSettings())`. Both must succeed and the sink
   must hold no entry starting with `Error`.
7. `sniper.Brain = brain;`
8. Two empty lists, targets in the kill zone and threats on the retreat route.
9. `brain.Blackboard.SetBool("IsUnderFire", false);` then `SetEntityList("TargetsInKillZone", targets);` then
   `SetEntityList("ThreatsOnRetreatRoute", threats);`
10. `brain.Enable();`
11. The shot is the root option named `Snipe`, its `Actions[0]`, a `SubreasonerAction`; the aim is that action's
    reasoner's option named `AimStep`, its `Actions[0]`, a `PauseAction`.

**Each cycle, in order:** apply the line's events; `timeSource.Advance(new Seconds(seconds))`; sense: clear both lists,
then for each contact in the contact list's order, skip it if not `IsValid`, add it to the targets if
`killZone.IsInRegion(contact.Position)`, then add it to the threats if `retreatRoute.IsInRegion(contact.Position)`;
`sniper.Update()`; then describe the cycle and clear the call list.

The Snipe option's cooldown, 60 to 120 seconds, is rolled from the brain's own `Xoshiro128RandomSource(seed)`, the
source handed to the load, which the C++ must hand its load the same way.

## The history file

The text `DecisionHistoryWriter.Write(BrainMonitor, TextWriter)` writes for the brain's monitor after cycle 200, and
nothing else. It starts with the writer's five legend lines (`# gaia decision history 1` and the four column lines),
then `brain→<channel>→200`, then one `reasoner` line per monitored reasoner, root first, each followed by its
`cycle` and `record` lines. The guard has one reasoner, path empty, 200 cycles. The sniper has the root, path empty, 200
cycles, then the shot's sequence under path `Snipe`, holding only the cycles it ran in (between 1 and 10 per seed).

Numbers in it are the writer's: the brain's cycle count and each cycle index as a long, the counts and capacities as
ints, and each roll, rank and weight as a float written `G9`. A rank of `WeightValues.NoRank` is written `none`, which is
text, not a number. The guard's rolls are the dual utility reasoner's, in [0, 1); the sniper's reasoners roll nothing,
so every sniper roll is `0`. Compare the lines that are not numbers as text, and each number by value.

## How the C# script rolls (for reference only; the C++ reads the events)

Each cycle the script rolls every chance and every pick, whether or not it can apply, then picks the cycle's length
with `NextInt(7)` among 0.25, 0.5, 1, 1, 1, 1.5 and 2.

- The guard: the pilot's script unchanged. Noise 8%; alarm 30% within three seconds of a noise and 4% otherwise; appear
  3% while fewer than two threats are valid; vanish 12% while one is; clear 25% while one is not valid; arrive 15% while
  Investigate is selected and its action not done.
- The sniper, rolled in this order: appear (`NextFloat`, then the spot with `NextInt(5)`), 8% while fewer than two
  contacts are there; move (`NextFloat`, the contact with `NextFloat`, the step with `NextInt(1, 5)`), 6% while any
  contact is there, to the spot that many places on from its own in the spot list; vanish (`NextFloat`, the contact with
  `NextFloat`), 5% while any is there; fire 4% while not under fire, or ceasefire 20% while under fire (one `NextFloat`);
  relocate (`NextFloat`, then `NextInt(1, 3)`), 2% at the nest to the ridge or the ledge, and 15% elsewhere back to the
  nest.

Over the 20 sniper seeds: 176 appear, 193 move, 157 vanish, 147 fire, 144 ceasefire, 160 relocate. Over the 20 guard
seeds: 321 noise, 361 alarm, 120 appear, 112 vanish, 103 clear, 92 arrive.

## Win counts

The root reasoner's selection on each cycle, from the trace's selected column (the history's root `cycle` lines agree):

| Brain | Option | Cycles selected | Seeds it won in |
|---|---|---|---|
| Loaded guard | Patrol | 2,004 | 20 |
| Loaded guard | Fight | 825 | 20 |
| Loaded guard | Investigate | 646 | 20 |
| Loaded guard | Alarm | 525 | 20 |
| Loaded sniper | Hide | 3,127 | 20 |
| Loaded sniper | Retreat | 441 | 20 |
| Loaded sniper | FightBack | 325 | 19 (not seed 8) |
| Loaded sniper | Snipe | 107 | 20 |

- The guard: Investigate and Alarm held rank 5 together on 314 cycles. On 247 of them they were the top rank and the
  weighted roll picked Alarm 137 times and Investigate 110; on the other 67 Fight's rank 10 outranked both. Investigate
  was selected on its retained rank 3 (six tenths of 5) on 197 cycles. The walk arrived 92 times, which the Finished veto
  ends.
- The sniper: 38 shots were started (SetPoseStep and RaiseWeaponStep each selected 38 times, as `SetPose.Select` and
  `RaiseWeapon.Select`), and 27 fired (`Fire.Select`). The other 11 were cut short: 3 by fire (to Retreat), 5 by a contact appearing on or moving onto the route, 2 by the sniper relocating, and 1 by the target vanishing (each to Hide). The sequence's history
  records AimStep as its cycle's selection 80 times, and nothing 27 times, on the cycles the sequence finished.

Per seed, root selections:

| Seed | Guard Patrol / Fight / Investigate / Alarm | Sniper Hide / Retreat / FightBack / Snipe |
|---|---|---|
| 1 | 78 / 47 / 35 / 40 | 146 / 30 / 22 / 2 |
| 2 | 113 / 20 / 28 / 39 | 166 / 17 / 7 / 10 |
| 3 | 99 / 22 / 43 / 36 | 169 / 15 / 13 / 3 |
| 4 | 96 / 59 / 26 / 19 | 165 / 19 / 12 / 4 |
| 5 | 105 / 44 / 36 / 15 | 167 / 16 / 7 / 10 |
| 6 | 110 / 36 / 34 / 20 | 161 / 11 / 25 / 3 |
| 7 | 161 / 16 / 8 / 15 | 191 / 2 / 1 / 6 |
| 8 | 102 / 42 / 25 / 31 | 140 / 55 / 0 / 5 |
| 9 | 97 / 49 / 39 / 15 | 111 / 59 / 29 / 1 |
| 10 | 75 / 77 / 28 / 20 | 152 / 16 / 28 / 4 |
| 11 | 100 / 37 / 41 / 22 | 171 / 19 / 7 / 3 |
| 12 | 96 / 23 / 41 / 40 | 140 / 40 / 13 / 7 |
| 13 | 112 / 45 / 14 / 29 | 177 / 10 / 7 / 6 |
| 14 | 102 / 35 / 30 / 33 | 119 / 25 / 48 / 8 |
| 15 | 89 / 44 / 38 / 29 | 165 / 10 / 19 / 6 |
| 16 | 92 / 50 / 40 / 18 | 168 / 4 / 21 / 7 |
| 17 | 100 / 74 / 17 / 9 | 158 / 23 / 12 / 7 |
| 18 | 99 / 9 / 46 / 46 | 155 / 15 / 25 / 5 |
| 19 | 89 / 39 / 42 / 30 | 155 / 33 / 8 / 4 |
| 20 | 89 / 57 / 35 / 19 | 151 / 22 / 21 / 6 |

No cycle of either brain selected nothing.

## Regenerating

From the repository root:

```
dotnet run --project cpp/Reference/GuardTraces -- cpp/Gaia.Core.Tests/Golden
```

It writes the pilot's 24 traces, then `LoadedGuard/` and `LoadedSniper/`, and prints the root selection counts of each
loaded brain. The output is the same on every run. After regenerating, `git status` must show no change to
`guard_seed_*.txt`.

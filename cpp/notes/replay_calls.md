# Calls made: the C++ replay of the loaded brains' traces, and the CI workflow

Entries for `cpp/PORTING.md` "Calls made", under "The matching check", written as that section writes them. The
format and the C# the replay is written from are in `cpp/notes/traces_calls.md`.

### The matching check

- **The loaded brains' replay ports the reference tool's C# files**, as the pilot's `Integration/GuardTrace` ports
  `GuardTrace.cs`: `Integration/LoadedGuardTrace`, `Integration/LoadedSniperTrace` and `Integration/TraceText` are the
  ports of `cpp/Reference/GuardTraces/LoadedGuardTrace.cs`, `LoadedSniperTrace.cs` and `TraceText.cs`, member for member
  and statement for statement, each with a `// Port only:` first line naming its twin. The members only the C# script
  reads (`TimeSinceNoise`, `ValidThreatCount`, `IsWalking`, `ContactNames`, `ContactSpot` and the rest) are ported too,
  as the pilot's are. Why: the replay must make the same calls in the same order as the tool did, and a port is how the
  same C# keeps becoming the same C++.
- **The spec is `Integration/LoadedTraceSpec`**, with no C# twin, four tests: the guard's traces, the guard's histories,
  the sniper's traces, the sniper's histories. Each test loads the file in place through `Helpers/IntegrationFiles`
  (`GAIA_INTEGRATION_DIRECTORY`), and for each seed 1 to 20 builds the trace, reads the golden file, applies each
  line's events in the order the line lists them, advances the clock by the line's seconds, senses, updates, describes
  and compares. A history test runs the same replay and compares what `DecisionHistoryWriter::Write(BrainMonitor&,
  std::ostream&)` writes after cycle 200. Why two tests per brain: a trace and a history fail apart, so each failure
  says which; the four tests take about a second together.
- **How each trace is loaded, as the tool loads it.** A `ManualTimeSource` at 0, a `RecordingLogSink`, a `FactorySet`
  with `Record` registered to make `RecordAction(*_executed)` (the guard's creator also keeps a pointer to each action it
  makes, for `Single(Name == "Investigate")`), `GaiaLoader(factories, timeSource, &master, &logSink)` with `master` a
  `Xoshiro128RandomSource(seed)`, `TryParse` then `TryLoadBrain(*root, brain, nullptr, &actor, nullptr, &brainSource,
  MonitorSettings())` with `brainSource` a second `Xoshiro128RandomSource(seed)`; then the blackboard writes and
  `Enable()` in the tool's order. The settings are the defaults, 256, 8, 60 and 60, as the tool's.
- **What the C# makes with `new` and the collector keeps alive, the trace owns**, in port-only members declared before
  the actor and the brain, so the brain is destroyed first: the factory set, the master source, the brain's own
  source, and every threat or contact that has appeared (a vanished contact included, since the C# drops it from the
  list but the object lives on). The contacts list is `std::vector<StubEntity*>` over them, and the two sensed lists
  are owned `std::vector<EntityBase*>`, since the blackboard keeps a reference to each.
- **The string table's sink is put back** by each trace's destructor. `GaiaLoader`'s constructor points
  `AiStringTable`'s process-wide sink at the trace's own `RecordingLogSink`, which the trace frees; each trace keeps the
  sink the table held when it was made and restores it, as the `GaiaLoaderSpec` fixture and the host specs'
  `StandingStringTableSink` do.
- **A load that does not succeed cleanly** is where the C# constructor throws `InvalidOperationException`. The C++
  constructor returns early and a port-only `IsLoaded()` answers false; the spec reports the load's log entries, which
  the C# puts in the exception. It is also false when the loaded tree lacks what the C# `Single` and casts expect
  (exactly one Investigate action; one Snipe option whose first action is a `SubreasonerAction`; one `AimStep` whose
  first action is a `PauseAction`).
- **The casts to `SubreasonerAction` and `PauseAction`** are `AsSubreasonerAction()` and a test of
  `GetTypeName() == "PauseAction"` before a `static_cast`, since the port has no RTTI and `ActionBase` has no
  `AsPauseAction`. Adding one to the library for a test tool was not worth a new port-only virtual.
- **`Apply` returns `bool`**, false for an event that does not exist, or that names a spot, a contact or a valid threat
  that is not there, where the C# throws; the spec folds it into the line's result, so the line is reported with both
  texts. Why: the pilot's `GuardTrace::Apply` call, kept after the fresh read (F1, F2).
- **`ContactSpots` and `SniperSpots`** are `static constexpr std::array<TraceSpot, N>`, with a port-only `TraceSpot
  { std::string_view Name; Vector3 Position; }` for the C# tuple; the region constants are `static constexpr`, since
  `Vector3` and `Vector2` have `constexpr` constructors. `Spot` takes a `std::span<const TraceSpot>` and answers a pointer,
  null where the C# throws; `Contact` answers null where `First` throws. `_contactSpots` is an `std::unordered_map`,
  since nothing walks it. The `SniperSpot` property's backing field is a `std::string_view` into the spot table.
- **`ContactSpots.Concat(SniperSpots)`** in `AppendSpots` is two loops in the same order.
- **The header is checked line by line** against the header the C++ writes from its own world, with
  `TraceText::AppendHeader`, `LoadedSniperTrace::AppendSpots` and `AppendLegend`: the file's name, the seed (also checked
  alone, `IsSeedMatched`), the script's seed (seed + 2000 for the guard, + 3000 for the sniper), the cycle count, the
  actor's name and position, the monitor's settings, and the sniper's spots and regions. A header with a line more or
  fewer is reported. Why: the replay's events mean something only in the world the tool ran.
- **Shared comparison helpers are in one place**, `Helpers/TraceComparison.h/.cpp` (port-only): `Split`, `SplitOption`,
  `Parse`, `SameNumber` moved unchanged from `GuardTraceSpec.cpp`, and `SameLine` moved with one parameter added,
  `firstOptionField`, defaulting to 5, the pilot's layout, so `GuardTraceSpec` makes the same comparison as before; the
  loaded traces pass 6, since their observed column comes before the options. Added beside them: `SameFloat`,
  `SameDouble`, `SameInteger` (a C# int or long, read as `long long`), `SameFields` (a tab-separated line against a list
  of field kinds) and `SameHistoryLine`.
- **What is compared as a number, and how.** Each number is read with `std::from_chars` from the .NET text and from
  the C++ text, and must be the same value, bit for bit; a golden number that is not finite fails the line (none
  occurs). In a trace line: the cycle (int), the seconds (double), each option's rank and weight (float). In the
  header: the seeds, the cycle count and the monitor's settings (ints), the actor's position, the spots' positions and
  the regions' origins, radius and extents (floats). In a history line: the brain's cycle count, a reasoner's cycle
  count and two capacities, a cycle's index and record count (whole numbers); a cycle's roll and a record's rank and
  weight (floats). A rank written `none` is text. Everything else is compared as text: the events, the selection, the
  calls, the observed column, every name and path, `true`/`false`, and the legend lines.
- **Proved not blind**, by planting each change in a golden file, running, and restoring it: a weight one ulp above
  (`1` to `1.0000001`) in a guard trace, a guard history roll one ulp off (`0.394672453` to `0.394672483`), a sniper
  history weight one ulp below (`1` to `0.99999994`), the seed in a sniper header (4 to 5), and a spot's position in a
  sniper header (60 to 61). Each was reported with both lines.
- **Result.** Every line of every seed matches on g++ 13 (Debug and Release, and with `GAIA_ASSERTS=OFF`), on clang++ 18
  and on clang++ 18 with AddressSanitizer and UndefinedBehaviorSanitizer. No value differed, in the last bit or
  anywhere, so nothing was loosened and no sine, cosine, arc tangent or arc sine difference was recorded.

| Brain | Seeds | Cycles each | Cycle lines | Header lines | History lines | Numbers compared by value (trace / header / history) | Differences |
| --- | ---: | ---: | ---: | ---: | ---: | --- | ---: |
| Loaded guard (`guard.xml`) | 20 | 200 | 4,000 | 160 | 20,140 | 40,000 / 200 / 34,757 | 0 |
| Loaded sniper (`sniper.xml`) | 20 | 200 | 4,000 | 360 | 20,695 | 72,000 / 860 / 28,889 | 0 |

The guard's histories hold 4,000 `cycle` and 16,000 `record` lines (9,323 ranks written `none`); the sniper's 4,107
`cycle` lines (4,000 for the root, 107 for the shot's sequence under the path `Snipe`) and 16,428 `record` lines, every
rank written `none`, since neither of its reasoners ranks. The pilot's check is unchanged: 24 seeds, 240 cycles, 5,760
lines, all matching.

### Number text

- **The checks that compare a number by value** under "Number text: the one loosened rule" now include the loaded
  guard's and sniper's traces and their `DecisionHistoryWriter` text, through `Helpers/TraceComparison`, which is the
  only code that applies the loosening to golden files. No expected value in any spec changed, so no row is added to
  "Number text differences".

### The CI workflow

- **`.github/workflows/cpp.yml` runs both spec programs on every job**: `GaiaCoreTests` then `GaiaCoreHostSpecs`, each
  its own step, so a failure says which. The Linux matrix gains two jobs: g++ Release, and g++ Debug with
  `-DGAIA_ASSERTS=OFF`; every Linux job passes `CMAKE_BUILD_TYPE`, `GAIA_SANITIZE` and `GAIA_ASSERTS` from the matrix.
  Windows stays MSVC Debug. Release keeps asserts on, since `GAIA_ASSERTS` defaults to on and the build defines
  `GAIA_ASSERTS_ENABLED` from it whatever `NDEBUG` says. The asserts-off job is on Linux because the spec programs find
  the tests that expect an assert in a forked process, which `Main.cpp` allows on POSIX only.
- **Not run here:** the Windows job, since there is no Windows machine in the cloud. If MSVC's UCRT gives a sine, cosine,
  arc tangent or arc sine a last bit .NET's does not, the values check's trigonometry items and any replay line that
  reaches one would show it there.

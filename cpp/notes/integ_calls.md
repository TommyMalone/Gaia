# Calls made: the loaded integration specs (DeterminismSpec, LoadedGuardSpec, LoadedSniperSpec, MalformedConfigurationSpec)

Written as PORTING.md's "Calls made" entries, for the lead to merge there, under "The integration specs".

- **The four loaded integration specs are ported whole**, in `cpp/Gaia.Core.Tests/Integration/`. They read `guard.xml`
  and `sniper.xml` in place through `Helpers/IntegrationFiles` (`ConfigurationPath` is a `static inline const std::string`
  holding `IntegrationFiles::PathOf(...)`, which reads no other file's static). No library defect showed: every test
  passed against the library as merged. The C# reference passes the same 24 tests (`dotnet test Gaia.Core.Tests --filter`
  over the four fixtures).
- **Each fixture puts the string table's sink back when it ends**, in a port-only destructor reading a port-only member
  `_standingStringTableSink` taken at construction, as `GaiaLoaderSpec` does. Every loader a test makes points the
  process-wide table at a sink the fixture or the test frees; in C# the collector keeps it alive.
- **`DeterminismSpec.RunOnce` and `RunFleetOnce` are fixture members, not static.** A brain owns the monitor the loader
  makes for it, so handing back the monitor alone would free it with the brain. Each run's clock and sink go into
  port-only fixture lists (`_timeSources`, `_logSinks`) and its brains into `_brains`, declared last so they are freed
  first; `RunOnce` returns `BrainMonitor&` and `RunFleetOnce` a `std::tuple<BrainMonitor&, BrainMonitor&>`, unpacked with
  a structured binding under the C# names. The master source and the factory set are locals, since only the load reads
  them. Why: in C# the monitor is collected only when nothing names it; the C++ brain must outlive the test's reads.
- **`DeterminismSpec`'s asserts outside `Assert.Multiple`**: the tree-count asserts (`Has.Count.EqualTo(2)` in the first
  test, and the first assert of `AssertRunsMatch`) are `REQUIRE`, since the reads after them index the lists they count.
  The cycle-count assert in `AssertRunsMatch` is a `CHECK`: a shorter second history answers out-of-range reads with an
  assert and an empty cycle, which does not crash. `Roll.Equals(...)` is `Porting::Equals(float, float)`.
- **The master source each loader is given** (`new Xoshiro128RandomSource(1)` inline in the C#) is a named local `master`
  in the scope that makes the loader, since the loader holds it by address and only loads read it. **The fixed cooldown
  rolls** `LoadedSniperSpec` hands the sniper's load are a port-only fixture member `_cooldownRolls`, named in `SetUp` by a
  reference local `cooldownRolls`, since the brain reads them as long as it lives (the same call as `SniperSpec`'s
  `_halfwayRoll`). The contacts are owned by a port-only `_ownedContacts`, as in `SniperSpec`.
- **The factory set each `SetUp` and test makes is a local**, as in the C#: no loaded component keeps the set or the
  parsed root past `Init`, which the sanitizer run confirms. The `Record` creator captures `this` and reads `*_executed`
  when it runs, as the C# lambda reads the field.
- **`MalformedConfigurationSpec`'s tuples** are port-only structs with the C# field names: `Change { holds, error, make }`
  (`make` a `std::function<void(SpecificationNode&)>`, since the change is stored in the list), deconstructed with a
  structured binding; and `Element { element, description }`, where `element` is the `std::shared_ptr<SpecificationNode>`
  holding the node, so the list keeps its parsed tree alive as the C# list does, and `description` is a copy, since the
  port copies descriptions and the factory set that keeps a registered one is freed when `ElementsOf` returns.
  `Collect` takes the element as that `std::shared_ptr`. The snippet cases of
  `RefusesEachWeightsElementHoldingAnUnreadableValue` are `std::pair`s.
- **`AssertEveryChangeFailsTheLoad`'s `addChanges`** is a template parameter, the brief's rule for a delegate passed in
  and called at once; the tests pass lambdas with the C# parameter names, the discard `_` an unnamed parameter.
- **`BuildFactories`** returns `std::unique_ptr<FactorySet>`, since a `FactorySet` is neither copied nor moved. The
  list the C# makes with `new List<string>()` for each `RecordAction` is one list every action shares, a local static in
  the creator: an action holds its list by reference, and no brain these tests load is run, so nothing writes to it.
- **`Loads(text, fileName, new RecordingLogSink())`** takes a named local `asWrittenSink`, since `Loads` takes the sink
  by reference. `ElementsOf`'s reader, made inline in the C#, is a named local `reader` beside its sink `readerSink`.
- **`string.Replace`** in `LoadedGuardSpec.RefusesARankSpelledWrongOnATrueElement` is a port-only fixture helper
  `Replace`, the same as `CurveWeightFunctionSpec`'s; its `std::size_t start = 0` is the one `0` the counter shows only in
  C++ outside that fixture's tests.
- **Script artifacts left**: the names script reports `DeterminismSpec` "fixture member `static`" (C# line 203,
  `private static (BrainMonitor, BrainMonitor) RunFleetOnce()`) and `MalformedConfigurationSpec` "fixture member `List`"
  (line 200, `private static List<(SpecificationNode element, ComponentDescription description)> ElementsOf(`): it does
  not parse a tuple return type, and leaves that member's doc comment unmatched (6 of 6 blocks become 5 matched, 16 of 16
  become 15), the same artifact the loader slice recorded for tuple-typed fields. Both members and their comments are
  ported in order. `count_specs.py` reports only the multi-line XML snippets and the C# `"Integration"` path piece, the
  differences PORTING.md already explains, plus the `0` above.

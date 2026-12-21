# Calls made: hostgeo (GameDefinedConsiderationHostSpec and GeometryHostSpec)

Written as PORTING.md's "Calls made" entries, for the lead to merge under "The integration specs" or a host specs
heading beside the loader slice's.

### GameDefinedConsiderationHostSpec

- **The fixture** is a class `GameDefinedConsiderationHostSpec` whose constructor runs `AssembleReasoner`, with the C#
  nested classes inside it under `protected:`, above the fields that name them, as `HandAssembledBrainHostSpec` holds
  `HostGateConsideration`. Why: a `TEST_CASE_FIXTURE` can only reach what its fixture class declares, and a field's type
  must be declared before it.
- **`_distance`** is a plain pointer: the option owns the consideration the fixture made (`ownedDistance`), as
  `HandAssembledBrainHostSpec` keeps `_patrolGate`. `_selections` is declared before `_reasoner`, as in C#, so the
  actions that append to it are freed first.
- **`HostDistanceConsideration` and `HostRangeWeightFunction` own what they are given.** The constructor takes
  `std::unique_ptr<WeightFunctionBase>` and hands it to `SetWeightFunction`, since a consideration owns its weight
  function. `HostGroupConsideration`'s `ConsiderationBase[] _held` is a `std::vector<std::unique_ptr<ConsiderationBase>>`
  set in the constructor's body, as the C# assigns it, since a group owns what it holds.
- **Groups the C# builds inline** (`new([firstHeld, secondHeld])`) take a named list filled in the written order
  (`heldList`, `innerList`, `outerList`), since a braced list cannot hold `std::unique_ptr`; the held considerations the
  test reads afterwards are `owned<Name>` with the C# name a reference, as the brief's rule for a local read after
  handing over says. The host spec program does not build the tests' `MakeOwnedList`.
- **Every nested class's static readonly fields use the StaticFields form**, one struct per class defined after the
  fixture in the C# order, as `LoadedBrainHostSpec::HostDashAction` does. A description the C# builds in one chain
  (`new DescriptionBuilder(...).Add(...).Build()`) is built from a temporary builder; `HostAnyOfConsideration`'s kept
  `Builder` is moved out of its chain.
- **`HostAnyOfConsideration.VetoWhenNoneAllow`**, an `internal` auto-property of the host spec project with a private
  setter, is a public `GetVetoWhenNoneAllow()` and a private `SetVetoWhenNoneAllow`; the name does not read as a
  question, so it takes `Get` and `Set`. `internal static readonly ComponentDescription Description` and
  `internal HostStepAction(...)` are public, as `HostRecordAction`'s and `HostDashAction`'s are. Why: C++ has no assembly
  to keep them in, and none is the library's.
- **`MathF.Max` in `CombineWeights`** is `Porting::Max`; the `int` index over `Considerations.Count` is kept and
  converted at each use of the vector, as the brief's int-index call says. `HostRangeConsideration.OnInit`'s loop over
  `node.Children` keeps its `int index` the same way.
- **The loaders' time source and master.** `new ManualTimeSource()` and `new FixedRandomSource(0f)` passed inline are
  named locals (`timeSource`, `masterSource`) declared before the loader, since the loader and the brains it makes refer
  to them. A named argument `logSink:` is written positionally after the default before it.
- **Every test that builds a loader holds a `StandingStringTableSink`** (the loader slice's port-only helper) declared
  before the loader, so the string table's sink is put back before the test's `ListLogSink` is freed.
- **`out Brain? _`** is a named local `discarded`. An assert outside `Assert.Multiple` followed by a use of what it
  checked (`brain!.Enable()`) is `REQUIRE`, as the loader slice did.
- **`(HostRangeConsideration)brain!.RootReasoner!.Options[0].Considerations[0]` inside `Assert.Multiple`** is a
  `static_cast` taken only when there is a brain, null otherwise, and the `Is.InstanceOf<ConstantWeightFunction>` check
  reads through that pointer and the weight function's in the same check (`GetTypeName() == "ConstantWeightFunction"`).
  Why: the C# fails the test with a `NullReferenceException` there; the C++ fails the check rather than ending the run,
  as the brief's rule for a read through `!` says. In `LoadsAGameGroupThatDerivesTheGroupBase`, where the two
  preceding asserts are outside `Assert.Multiple`, they are `REQUIRE` and the cast is a plain `static_cast` of a
  reference.
- **`Is.SameAs(patrol)`** on a consideration's `Option` is an address check against the option, `== &patrol`.
- **The internal-call check** (`compare_names_and_comments.py`, "Host specs calling internal members") lists 43 entries
  for `GameDefinedConsiderationHostSpec.cpp`. Each was checked by hand, and none is a host reaching a member C# keeps
  internal:
  - `Description()` (19 entries): each nested class's own `Description`, internal to the host spec project in C#; the
    script matched the library's internal descriptions of the same name.
  - `Register` (7): `ComponentFactory::Register`, public; the script matched `AiStringTable::Register`.
  - `ConsiderationAndActionOption("Approach")`, `("Idle")` (2): the public named constructor; the script saw the
    internal default constructor.
  - `Add` (3): `DescriptionBuilder::Add`, public; the script matched `ConsiderationSet::Add`.
  - `Calculate`, `SetWeights` (2 each): the nested considerations' own `Calculate` override and `ConsiderationBase`'s
    protected `SetWeights`.
  - `GetConsiderations` (6): `OptionBase` and `GroupConsiderationBase`'s public getters; the script matched
    `ConsiderationSet`'s internal one.
  - `SetWeightFunction` (1, in `HostDistanceConsideration`'s constructor) and `TryLoadWeightFunction` (1, in
    `HostRangeConsideration.OnInit`): both are `protected internal` in C# (`WeightFunction { get; protected internal
    set; }`, `protected internal bool TryLoadWeightFunction`), which the brief places public under `// Internal to the
    library.`. The C# host reaches each from a derived class, as protected, the way `HostRecordAction` reaches
    `ActionBase.Name`'s setter. Neither is public in C#, so the port's placement stands.

### GeometryHostSpec

- **The fixture is a class**, `GeometryHostSpec`, where the C# fixture has no set-up and no state, and every test is a
  `TEST_CASE_FIXTURE`. Why: `LoadThroughAGameConsideration` loads a brain and hands back the region one of its
  considerations owns, which the test reads after the helper returns; in C# the collector keeps the brain, the sink, the
  list, the factories and the time source alive through the region, and in C++ something must own them. The helper is
  therefore not `static`: it makes each into a port-only fixture member (`_logSink`, `_selections`, `_factories`,
  `_timeSource`, `_brain`) and names it with a local of the C# name (`ListLogSink& logSink = *_logSink;`, `std::unique_ptr<Brain>&
  brain = _brain;`), and returns `RegionBase&`. The brain is declared last, so it is freed before what it refers to, and
  the fixture's `StandingStringTableSink` is declared after `_logSink`, so the string table's sink is put back before
  the sink the loader pointed it at is freed. The nested classes and the helper sit in the fixture above the tests,
  under `protected:`, as the brief's fixture-helper call says.
- **The interpolated configuration** is the C# raw string's text in pieces joined by `+` around `regionElement`, which
  the C# writes at the closing quotes' column and so with no indent. The master (`new FixedRandomSource(0f)`) is a
  local `masterSource`, since the loader only reads it during the load.
- **Regions, targets and sources a test builds.** An object initializer is the constructor followed by the same setters
  in the same order. A region owns its target: `SelfTarget self = new() { Self = actor }` is a
  `std::unique_ptr<SelfTarget> self` handed over with `SetOriginTarget(std::move(self))` at the spot the initializer
  sets `OriginTarget`; the actor, the world blackboard and the contact are locals declared before the region, so the
  region is freed first. `RandomSource = new Xoshiro128RandomSource(7)` is a local `randomSource` declared before the
  region and set at the initializer's spot, since the game owns a region's source. `world.SetEntityList("Contacts",
  [sentry])` takes a named local `contacts`, as `AllocationSpec` does, since the store refers to the list.
- **`HostRegionConsideration.Region { get; private set; }`** is a public `GetRegion()` returning `RegionBase*` and a
  private `SetRegion(std::unique_ptr<RegionBase>)`: the consideration owns the region it builds. `OnInit`'s `foreach`
  over `creationData.Node.Children` builds each child through a named `childData` and an `std::unique_ptr<RegionBase>
  region`, as `RegionBase::LoadOriginTarget` does.
- **`HostWaypointTarget`'s `Vector3? _waypoint`** is a `std::optional<Vector3>`, set in the constructor's body as the C#
  assigns it; `_waypoint ?? Vector3.Zero` is `value_or(Vector3::Zero)` and `HasValue` is `has_value()`. `new(null)` is
  `std::nullopt`.
- **`out _` and `out` locals inside `Assert.Multiple`** are locals declared before the checks: `Vector3 position`,
  `Vector3 sample` (inside the loop, before its two checks), `Transform transform`, `Vector3 discarded`, and
  `discardedPosition` and `discardedTransform` where one test discards two of different types. In `HostFootprintRegion`
  the discarded height is `float height`, as `PolygonRegion` names it.
- **`Is.EqualTo(x).Within(0.0001f)`** is `std::fabs(actual - x) <= 0.0001f`, written in the test, since the host spec
  program does not build the tests' `Helpers::IsWithin` and both values are finite. `Has.Count.EqualTo(2)` is
  `GetKeyframes().size() == 2`. `Is.InstanceOf<HostFootprintRegion>()` is `GetTypeName() == "HostFootprintRegion"`.
- **The `[TestCase]` rows of `HoldsAMillimeterPastItsBoundaryOnAScaledTarget`** are a loop over a local `Row` array
  with the C# parameter names, each row read into locals of those names and `CAPTURE`d, as `BoxRegionSpec` does.
- **The two asserts in `LoadThroughAGameConsideration`** are `REQUIRE`, since they stand outside `Assert.Multiple` and
  the helper then reads the brain.
- **A failure message that prints a vector.** `TurnsAHullAfterItsPlanesAreAdded`'s `$"sample {sampleIndex} at {sample}
  landed outside"` is `"sample " + std::to_string(sampleIndex) + " at " + sample.ToString() + " landed outside"`, so its
  numbers are `std::to_chars` text under "Number text: the one loosened rule". It is a failure message, not an expected
  value, so it adds no row to "Number text differences"; it belongs beside `RegionSpecHelpers.AssertEverySampleLandsInside`
  in the list of spec messages that print a float.
- **The internal-call check** lists 17 entries for `GeometryHostSpec.cpp`, each a misread: `Description()` (10, the
  nested classes' own and `HostRecordAction`'s), `Register` (4, `ComponentFactory::Register`), and one each of
  `GetConsiderations` (`OptionBase`'s public getter), `Calculate` (the consideration's own override) and `SetWeights`
  (`ConsiderationBase`'s protected setter). The geometry spec reaches regions, targets, curves and entities only through
  members C# makes public, and none of them is under `// Internal to the library.` in C++.

### Library defects

None. Both specs pass against the library as merged, on g++ and on clang with the sanitizers, and no member the C#
makes public sits under `// Internal to the library.` in the port.

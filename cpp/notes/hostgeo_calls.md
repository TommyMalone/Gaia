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

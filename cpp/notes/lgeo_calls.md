# Calls made: lgeo (loading of Targets and Regions, round 4)

Written as PORTING.md's "Calls made" entries, for the lead to merge there. They cover filling in the loading members of
`Targets/` (`ByNameTarget`, `PositionTarget`, `SelfTarget`) and of every derived region in `Regions/`, their `FactorySet`
registrations, the loading tests of `TargetSpec` and the region specs, and `RegionLoadingSpec`. Nothing was left in
`TargetBase`, `RegionBase`, `PlanarRegionBase` or `PolygonRegionBase`: the factories slice had already ported their
loading members. These entries supersede the "Pending loading" sentences about the derived regions and targets in
`regions_calls.md` ("`IAiComponent` and loading") and in `geometry_calls.md`.

### Library

- **StaticFields everywhere, as the factories slice set out.** Each derived region and target declares the private
  `struct StaticFields;` and `GetStaticFields()`, and each C# static readonly field (`Builder`, every attribute, a slot,
  `Description`) is a static function of the same name at the field's place, returning a const reference, defined in
  the C# order. `SelfTarget` and `PolygonRegion`, whose only static field is `Description`, keep the same form with a
  struct of one member, so every component reads its description the same way.
- **`ConvexHullRegion.PlaneSlot`** is `Builder.Slot("Plane", PlaneBuilder.Build(), MinPlaneCount, Unbounded)` in C#.
  The slot points at the description it is given, so a port-only `PlaneDescription = PlaneBuilder.Build()` member stands
  in `StaticFields` just before `PlaneSlot`, after `Builder`, so the plane description is built at the moment the C#
  builds it, as `PolygonRegionBase` holds `CornerDescription`.
- **`OnInit` is protected**, as in C#. In the three targets the pending line stood among public members, so the C++
  opens a `protected:` block for `OnInit` and returns to `public:` after it, keeping the C# member order.
- **`out` locals** the C# declares inside a read (`out Vector3 position`, `out float radius`, `out string listName`,
  `out DataStoreBase? store` and the like) are locals declared just before the `if`, marked `// Port only:`, as
  `RegionBase.Init` does. `SectorRegion.OnInit` declares its three floats before the reads in C# already, and keeps
  them; its `out string angleText` and `out string rangeText` are `std::string` locals before `TryGetString`, as
  `WeightValues` does.
- **`ConvexHullRegion.OnInit`'s messages** print `child.LineNumber`, `node.LineNumber` and `MinPlaneCount` through
  `Porting::FormatInvariant(int)`, as `RegionBase.Init` prints its line. These are ints, so the number-text section does
  not reach them, and the text is .NET's.
- **`normal / normal.Magnitude`** is `normal / normal.GetMagnitude()` through `Vector3`'s `operator/`, in the C# order.
- **`FactorySet` registrations.** The ten region and three target lines are filled in at their `// Pending loading:`
  spots, each `GetRegions().Register("Box", []() -> std::unique_ptr<RegionBase> { return
  std::make_unique<Regions::BoxRegion>(); }, Regions::BoxRegion::Description());` and the like, in the layout of the
  `ConsiderationAndAction` line. The type names are qualified (`Regions::BoxRegion`, `Targets::ByNameTarget`) rather
  than brought in with using-declarations, so the only other lines touched are the thirteen `#include`s the
  registrations need, placed in order after `Porting/GaiaAssert.h`. A merge with the other slices' registrations will
  meet theirs in that include block.

### Specs

- **`LoadingSpecHelpers.ParseForLoad`**, which hands back a `LoadedSnippet`, is held in a local named `parsed`, and
  the test's `creationData` is a reference to `parsed.CreationData`, under one line, `// Port: the parsed snippet holds
  the creation data and the node and factory set it points at.` The factories notes suggest the name `loaded`, but
  these specs already name the loaded component `loaded`, as the C# does. In `RefusesAnAngleOutsideItsLimit` the second
  snippet's holder is `parsedWholeDisc`, beside the C# `wholeDisc`.
- **`TryCreate(creationData, out RegionBase? loaded)`** declares `std::unique_ptr<RegionBase> loaded;` just before the
  call, under a `// Port:` line, and `out _` is a `discarded` local under `// Port only:`, as `ComponentFactorySpec` does.
- **`loaded?.Member` under `Is.True` or `Is.False`.** NUnit fails both when `loaded` is null (null is neither true nor
  false). The C++ writes `CHECK((loaded != nullptr && loaded->IsInRegion(...)) == true)` for `Is.True` and
  `CHECK((loaded != nullptr && loaded->GetAbsoluteScale() == false))` for `Is.False`, so a null fails each, as in C#.
  `loaded?.Angle, Is.EqualTo(60f)` is `(loaded != nullptr && loaded->GetAngle() == 60.0f)`.
- **`Is.InstanceOf<PositionTarget>()`** on a loaded origin target is `GetOriginTarget() != nullptr &&
  GetOriginTarget()->GetTypeName() == "PositionTarget"`, as the factories notes direct.
- **`created as SectorRegion`** (`SectorRegionSpec.LoadsAFieldOfViewThatFollowsItsTarget`) is a `static_cast` taken
  only when `created->GetTypeName() == "SectorRegion"`, and null otherwise, as `as` gives, under a `// Port:` line.
  **`(PositionTarget)loaded.OriginTarget!`** (`SphereRegionSpec.FollowsItsOriginTargetAsItMoves`) is a `static_cast`,
  under `// Port: the cast is static, since the port has no RTTI and the factory made a PositionTarget.`, as
  `ComponentFactorySpec` writes its cast.
- **A lone `Assert.That` outside `Assert.Multiple`**, followed by a dereference of what it checked
  (`Assert.That(loaded.Init(creationData), Is.True)` in `FollowsItsOriginTargetAsItMoves`), is `REQUIRE`, since NUnit
  stops the test there and the cast below it reads the loaded target.
- **`creationData.Self = new Actor { Position = ..., Rotation = ... }`** (`LoadsAFieldOfViewThatFollowsItsTarget`,
  `LoadsAWedgeThatFollowsItsTarget`) is a named local `Actor self;` set member by member and handed over with
  `SetSelf(&self)`, under a `// Port:` line, since the creation data names an actor the game owns. It is declared after
  the parsed snippet and before the region, so the region and its `SelfTarget` are freed first.
  `LoadsSelfFromTheCreationData` and the `TargetSpec` blackboard tests name theirs already (`sniper`, `worldBlackboard`).
- **Tuple arrays.** `SphereRegionSpec.RefusesAMalformedScaleFlagOrTarget`'s `(string snippet, string[] reports)[]` is a
  `std::vector<std::pair<std::string, StringList>>`, and `RegionLoadingSpec`'s four-string tuple a
  `std::vector<std::tuple<...>>`, each under a `// Port:` line; the `foreach` deconstruction is a structured binding with
  the C# names. `foreach (string angle in new[] { ... })` is a range-for over a braced list into `std::string angle`.
- **`Has.Count.EqualTo(n)`** is `.size() == n`. **`Is.EqualTo(10f).Within(0.001f)`** is `Helpers::IsWithin`.
- **`FirstOrDefault()` and `LastOrDefault()`** in `RegionLoadingSpec` read `front()` and `back()` behind an
  `!empty()` test, under a `// Port:` line: on an empty list the C# reads null, which fails both asserts, and so does the
  C++.
- **`RegionLoadingSpec`'s `private const string` snippets** are `static constexpr std::string_view` members of the
  fixture class, the strings joined as the C# joins them with `+`, and a case copies one into its `std::string` with
  `std::string(...)`. The fixture has no `[SetUp]`, so it is a class holding only the constants, and the test a
  `TEST_CASE_FIXTURE`.
- **Multi-line XML snippets** are adjacent literals joined by `\n`, as the factories slice writes them, which keeps
  every line number the specs assert (`Line 2`, `Line 3`, `Line 4`, `Line 7`).
- **Everything passes in this worktree.** Every loading spec in the slice needs only the region and target
  registrations, which this slice fills, so no test waits on another slice's merge.

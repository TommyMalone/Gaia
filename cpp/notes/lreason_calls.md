# Calls made: loading for the reasoners, the pause and subreasoner actions, and the brain

Entries for "Calls made" in `cpp/PORTING.md`, from round 4's `lreason` slice: `DualUtilityReasoner`'s `OnInit` and
description, `RuleBasedReasoner`, `SequenceReasoner`, `PauseAction`, `SubreasonerAction`, `Brain`'s description, slot,
`Init` and blackboard setter, `FactorySet::GetRoot`, and the `RecordAction` spec helper. Each follows the patterns in
`factories_calls.md` (StaticFields, a static function per C# field, `OnInit` reading through the node, children built
through `creationData.GetFactories()` with `ForChild`, ownership passing from `TryCreate`); only what those patterns
left open is listed here.

### The brain

- **The brain's blackboard is shared, not held by value.** The pilot's call ("a brain owns ... its blackboard (by
  value)") is replaced, and the bullet in `cpp/PORTING.md` is updated in place. In C#, `GaiaLoader.TryLoadBrain` takes a
  `brainBlackboard` and sets it on the new brain, and `BrainSwapHostSpec` passes `original.Blackboard`, so two brains can
  hold one blackboard and either may be dropped first. A value member cannot express that, and a plain pointer would
  dangle when the old brain goes. So `Brain` holds `std::shared_ptr<BrainBlackboard> _blackboard`, made with
  `std::make_shared` as the C# makes it with `new()`; `GetBlackboard()` still returns `BrainBlackboard&`, so every
  existing caller is unchanged; the C# internal setter is `SetBlackboard(std::shared_ptr<BrainBlackboard>)` under
  `// Internal to the library.`; and a port-only public `GetBlackboardShare()` hands back the
  `const std::shared_ptr<BrainBlackboard>&`, which a host passes to the load of the next brain where the C# passes
  `original.Blackboard`. It is public because a host makes that call (the host specs may not call internal members).
  `SetBlackboard(nullptr)` asserts and keeps the blackboard the brain holds, under `// Port only:`, since the C# takes a
  null there and fails at the first use.
- **The brain keeps a share of the creation data's default sources.** `Init` copies
  `creationData.GetDefaultSources()` into a port-only private `std::shared_ptr<AiCreationData::DefaultSources>
  _defaultSources`, right after reading the node and before anything below the brain loads, so a reasoner that took the
  default random source or a pause or history that took the default clock reads it for as long as the brain lives. A
  port-only test, `BrainSpec.KeepsTheDefaultSourcesItsLoadedComponentsRead`, loads a dual-utility reasoner over a pause,
  lets every copy of the creation data go, then runs two cycles; under the sanitizers it fails with a
  heap-use-after-free if the share is taken out. The `Init` declaration carries a `// Port:` line saying so; the C# doc
  comment is unchanged.
- **What the share does not cover.** `GaiaLoader.TryLoadBrain` (not in this slice) sets
  `RandomSource = randomSource ?? DeriveBrainSource(self)`, a new `Xoshiro128RandomSource` per load that is not one of
  the creation data's default sources. Whoever ports `GaiaLoader` needs that source kept alive with the brain too, for
  example by building the creation data's default sources around it or by a second share the brain keeps; `Brain` has
  no member for it yet.
- **`Brain.Init`** is a plain public member, as in C#, since `Brain` is not an `IAiComponent`. `creationData.Self?.Name ??
  creationData.LogChannel` is a conditional on `GetSelf() != nullptr`, since `Name` is never null. The reasoner the C#
  declares inside `TryCreate` is a named `std::unique_ptr` local, moved into `SetRootReasoner`, which frees a reasoner
  held before, as the C# replaces it.
- **`Brain.Description`, `Builder` and `ReasonerSlot`** follow the StaticFields pattern. `DescriptionBuilder(std::string_view)`
  is the C# `new("The decisions of one character.")`.
- **`FactorySet.Root`** is `const ComponentDescription& GetRoot() const`, by the property rule, returning
  `Brains::Brain::Description()`. `Brain.h` is included only in `FactorySet.cpp`. Brain's doc `cref` to
  `FactorySet.Root` points at `FactorySet.GetRoot`.
- **`FaultPolicy`, `Fault`, `Contain` and the catch in `Update`** stay out, now marked `// Not in C++:` in `Brain.h`
  and `Brain.cpp`. **`Brains/FaultPolicy.cs` is not ported**: nothing in C++ reads the enum. The only other C# user is
  `GaiaLoader.FaultPolicy`, which exists only to set `Brain.FaultPolicy` on each brain it loads, so it stays out with
  it. `BrainSpec`'s four fault tests stay `// Skipped:`, reworded "not in C++" for "not in the pilot", and
  `BuildThrowingBrain` is `// Not in C++:`.

### The reasoners and actions

- **A description with no builder field** (`RuleBasedReasoner`, `SequenceReasoner`: `new DescriptionBuilder(...).Add(OptionSlot).Build()`)
  is built in one StaticFields member from a temporary builder, so the class has the same StaticFields form as the
  others, with one member.
- **`DualUtilityReasoner.OnInit`** sets `RandomSource` to the creation data's, which is the game's or the data's
  default; the brain's share above keeps the default alive.
- **`PauseAction.OnInit`** sets `TimeSource` to the creation data's in the same way.
- **`SubreasonerAction.DoneWhenAttribute`**: `nameof(SubreasonerCompletion.SelectedOptionDone)` is
  `ToString(SubreasonerCompletion::SelectedOptionDone)`, with a `// Port:` line, as the factories slice did in specs.
  The `{DoneWhen}` in the refusal message is `ToString(GetDoneWhen())`, and `{node.LineNumber}` is
  `Porting::FormatInvariant(int)`, as `RegionBase` writes it; an int's text is not touched by the number-text rule.
- **Registrations.** `FactorySet()` registers `Pause`, `Subreasoner`, `DualUtility`, `RuleBased` and `Sequence` as the
  existing `ConsiderationAndAction` line does: a lambda returning `std::unique_ptr<Base>` and the type's
  `Description()`. The includes and `using` lines for the five types are added at the top of `FactorySet.cpp`, which a
  merge with the other round 4 slices may meet in the same block.
- **`RecordAction`'s loading members** (`Builder`, `DoneAttribute`, `Description`, `OnInit`) follow the StaticFields
  pattern inside the spec helper. `RecordActionFactory` had nothing pending. The pilot's bullet in `cpp/PORTING.md`
  that `RecordAction(List<string> log)` "is not ported" is stale: the reasoners slice ported it.

### Specs

- **`LoadingSpecHelpers.ParseForLoad`.** Every C# test that writes `AiCreationData creationData = ParseForLoad(...)` and
  names its component `loaded` keeps both names: the C++ writes
  `LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);` then
  `AiCreationData& creationData = parsed.CreationData;`, with one `// Port:` line per file. Where a C# test parses two
  snippets, the two holders are `noScreeningParsed` and `bestAloneParsed`.
- **Snippets** are `const std::string_view` of adjacent literals joined by `\n`, as the factories slice wrote them; the
  C# interpolated snippet in `LoadsEachCompletionRuleByName` is a `std::string` built with `+`.
- **A read through a pointer the C# dereferences with `!`** (`loaded.RootReasoner!.LogChannel`,
  `loaded.SelectedOption!.Name`) and `Is.InstanceOf<T>` become one check that the pointer is not null and then what
  is read (`GetTypeName() == "RuleBasedReasoner"` for `Is.InstanceOf`), so a failed load fails the check rather than
  ending the run on a null read. C# fails the assertion with a `NullReferenceException` there.
- **`CHECK_MESSAGE` of a list comparison** wraps the comparison in parentheses, since the braced list holds commas.
- **`TryCreate(creationData, out ActionBase? loaded)`** in `SubreasonerActionSpec.RefusesANodeWithNoReasoner` is a
  named `std::unique_ptr<ActionBase> loaded` declared before the call, under `// Port only:`.
- **`[TestCase]` rows** of `LoadsEachCompletionRuleByName` are a loop over a local `Row` array, as `TransformSpec` writes
  them.

### Tests that pass only once the other round 4 slices merge

Ported, and failing in this worktree alone because `FactorySet` does not yet register a type another slice fills:

- `RuleBasedReasonerSpec.LoadsItsOptionsAndRunsTheFirstValidOne`: loads a `Tuning` consideration.
- `BrainSpec.GivesItsOwnBlackboardToWhatItLoads`: loads a `BooleanVariable` consideration over a `Boolean` weight function.

Checked on a scratch merge with `port-lcons` (since deleted): the merge conflicts only in `FactorySet.cpp`'s include
block, resolved by keeping both sides; `LoadsItsOptionsAndRunsTheFirstValidOne` then passes, and
`GivesItsOwnBlackboardToWhatItLoads` fails only with "the WeightFunction element's type Boolean is not registered",
which the weight functions slice fills.

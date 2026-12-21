# Calls made: lcons (loading of the considerations)

Entries for "Calls made" in `cpp/PORTING.md`, from the slice that fills in the loading members of `Gaia.Core/Considerations/`, `RecordingGroupConsideration.OnGroupInit`, the considerations' `FactorySet` registrations, and the loading tests of the considerations' specs and `ConsiderationAndActionOptionSpec`.

### Library

- **Every class follows the lead's StaticFields pattern** (`factories_calls.md`): `TuningConsideration`, `VariableConsiderationBase`, the four variable considerations, `EntityExistsConsideration`, `ExecutionHistoryConsideration`, `DistanceConsideration`, `GroupConsiderationBase` and `GroupConsideration` each declare a private `struct StaticFields` and `GetStaticFields()`, and each C# static readonly field is a static function of the same name at the field's place. A class with one field (`Description` of a variable consideration, `ConsiderationSlot`) uses the same pattern, so every class reads alike. `TuningConsideration::Default` stays `constinit`, as a static value type; the `Description` built from it reads it through `DescribeAttributes(Default)`.
- **`ExecutionHistoryConsideration::RoleSlot`** takes the builder as a first parameter, `RoleSlot(DescriptionBuilder& builder, std::string_view spelling)`, and the StaticFields call it as `RoleSlot(Builder, "WhileRunning")`. Why: the C# static method reads the static field `Builder`; in C++ that field is a member of the StaticFields still being made, and reading it through `Builder()` would enter `GetStaticFields` again during its own initialization. Passing the member keeps the method at its C# place, with its doc comment and body, and records into the same builder in the same order. Marked `// Port:` at the declaration.
- **`GroupConsideration`'s builder** is moved out of its chain, `std::move(DescriptionBuilder(...).Add(ConsiderationSlot()))`, with the lead's `// Port:` line. `nameof(BooleanOperator.And)` and `nameof(RankOperator.Max)` are `ToString(BooleanOperator::And)` and `ToString(RankOperator::Max)`, as the specifications slice writes `nameof` of an enum member.
- **`DistanceConsideration`'s `MissingSlot`** keeps the C# chain `Builder.Add(WeightFunctionSlot()).Slot("Missing", WeightValues::Description(), 0, 1)`; the inline slot points at `WeightValues`' own StaticFields description, which lives for the program.
- **Out parameters of the loading helpers.** `TryLoadTarget(..., out TargetBase? target)` and `TryLoadRoleWeightFunction(..., out WeightFunctionBase? weightFunction)` take `std::unique_ptr<TargetBase>&` and `std::unique_ptr<WeightFunctionBase>&`, which `TryCreate` fills; the caller moves it into the setter. `weightFunction = null` after a refused conversion is `weightFunction = nullptr`, which frees the function the factory made. `ExecutionHistoryConsideration::OnInit`'s `WeightFunctionBase? weightFunction;` declared in the loop is a `std::unique_ptr<WeightFunctionBase>` declared there, moved into whichever role setter the branch reaches.
- **Creation data passed only to be read** (`VariableConsiderationBase::TryReadStore`, `GroupConsideration::ReportNotHoldingOtherThanOne` and `WarnWhenATuningFixesTheAnswer`) is `const AiCreationData&`, as the lead's `OptionBase::WarnWhenFixedValuesCannotSelect` takes it. The two `GroupConsideration` helpers are `const`. Overrides of `OnInit` and `OnGroupInit` and the helpers that build children take `AiCreationData&`, since `TryCreate` takes it so.
- **`Considerations.Count` in the Not-group error** is `Porting::FormatInvariant(static_cast<int>(GetConsiderations().size()))`, the C# `int`. It is an integer, so the number-text rule does not reach it.
- **`{BooleanOperator}` in the Tuning warning** is `ToString(GetBooleanOperator())`, the name C# prints.
- **`held[index] is not TuningConsideration tuning`** in `WarnWhenATuningFixesTheAnswer` is `const TuningConsideration* tuning = held[index]->AsTuningConsideration();` and a null test, with the same `// Port:` line `OptionBase` carries.
- **`GroupConsiderationBase::OnInit`** (C# `protected sealed override`) is `final`; `OnGroupInit` is a protected virtual returning true, its parameter `[[maybe_unused]]`.
- **`FactorySet.cpp`**: the nine `// Pending loading: <Consideration> registration.` lines are the nine registrations, in the C# order, each a lambda returning `std::unique_ptr<ConsiderationBase>` as `ConsiderationAndAction`'s is, written over several lines to stay in width and with no blank line between them, as the C# groups them. The file also gains nine `#include "Considerations/<Type>.h"` lines beside the existing includes, which the registrations need; no other line changed. Type names are qualified (`Considerations::TuningConsideration`) rather than given `using` lines, so no existing line moves.
- **`RecordAction`'s loading members** (`Builder`, `DoneAttribute`, `Description`, `OnInit`) are not filled here: it is an action helper, and no spec of this slice loads it.

### Specs

- **A loading test's creation data.** `AiCreationData creationData = LoadingSpecHelpers.ParseForLoad(snippet, _logSink);` is
  ```cpp
  // Port: parsed holds the root and the factory set the creation data points at.
  LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);
  AiCreationData& creationData = parsed.CreationData;
  ```
  so the C# local keeps its name, and a test's own `loaded` does not clash with the lead's suggested `auto loaded`. Two snippets in one test are `noneKeptParsed` and `allKeptParsed`, with `noneKeptData` and `allKeptData` as the C# names them.
- **`const string snippet = """..."""`** is `constexpr std::string_view snippet`, written as adjacent literals joined by `\n` as the lead's specs write multi-line XML, with the raw string's common indentation removed as C# removes it. An interpolated snippet is a `std::string` built with `+`.
- **`Is.InstanceOf<T>()` on a loaded component** is `GetTypeName() == "T"`. Where the component is a nullable property that a failed load leaves null (`WeightFunction`, the four role functions), the check is `(x != nullptr && x->GetTypeName() == "T")`, since NUnit reports a null as no instance and the C++ must not read through it. `// Port:` line above.
- **`Is.SameAs` on a data store** is an address comparison with the blackboard the test owns, as the lead's specs compare held references.
- **`(GroupConsideration)loaded.Considerations[0]`** is a `static_cast` of `.get()`, with the lead's `// Port:` line for a cast with no RTTI. `Considerations[^1]` is `.back()`. `Has.Count.EqualTo(n)` is `size() == nu`.
- **An assert outside `Assert.Multiple` followed by a use that would crash** (`LoadsAnOrGroupThroughTheFactory`'s `created`, the `Init` of `AddsTheDefaultBesideAnEmptyGroup` and `AddsTheDefaultBesideAGroupThatHoldsNoTuning`) is a `REQUIRE`, since the NUnit assert ends the test there; marked `// Port:`. Every other assertion is a `CHECK`.
- **`[TestCase]` rows that read the fixture** (`RefusesANotGroupThatHoldsOtherThanOneConsideration`, `WarnsWhenAHeldTuningFixesTheGroupsAnswer`, `LoadsEachBooleanOperatorInAnyCasing`, `LoadsEachRankOperatorInAnyCasing`, `RefusesABooleanOperatorThatNamesNoOperator`) use the considerations slice's lambda `test`, capturing `this`, and the lambda first calls `BuildGroup()`, as NUnit runs `[SetUp]` before each row, so each row starts with an empty sink. `CAPTURE` names the row.
- **`string.Concat(Enumerable.Repeat(text, heldCount))`** is a loop appending the text `heldCount` times to `std::string held`, its counter named `repeat`, under a `// Port:` line.
- **`string[] roles = { ... }`** is `const std::string roles[] = { ... }`, as the specifications slice writes a row array; `Assert.That(..., role)` is `CHECK_MESSAGE(..., role)`.
- **`List<float> addends`** is `std::vector<float>`, compared whole with `std::vector<float>{1.0f, 2.0f}`.
- **An object initializer** (`new() { GroupInitAnswer = false }` in `GroupConsiderationBaseSpec.RefusesWhenItsOwnConfigurationFails`) is the constructor, then the setter, as the brief writes one.

### Tests that need another slice's registrations

These are ported and fail in this worktree only because the type they load is registered by another slice; they pass once the slices merge.

- Weight functions (`Constant`, `Boolean`, `FloatSequence`, the weight functions slice): `VariableConsiderationSpec.LoadsItsConfigurationFromANode`, `ReadsTheWorldStoreWhenAsked`, `ReadsTheBrainStoreWhenNamedExplicitly`, `StaysQuietWhenMissingWasConfiguredExplicitly`, `RefusesAWeightFunctionThatCannotConvertItsValue`, `NamesTheWeightFunctionElementAsTheDocumentSpellsIt`; `EntityExistsConsiderationSpec.LoadsItsListNameAndWeightFunction`; `ExecutionHistoryConsiderationSpec.LoadsItsRoleWeightFunctionsAndRetention`, `RefusesARoleFunctionThatCannotConvertAnElapsedTime`, `RefusesARoleFunctionThatFailsToLoad`.
- Targets (`Position`) and weight functions: `DistanceConsiderationSpec.LoadsItsEndsAndWeightFunction`, `RefusesANodeMissingAnEnd`.
- Actions (`Pause`): `ConsiderationAndActionOptionSpec.LoadsItsConsiderationsAndActions`.

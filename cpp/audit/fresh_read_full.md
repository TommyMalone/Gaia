# Fresh read of the full port: findings and answers

Thirty readers on Opus at high effort, each with a fresh context, read the C# and C++ side by side, one group of files each, following `/home/user/reader_brief.md` (kept below as the reader's brief). Each group's findings are copied below unedited. Under each, the answers say what was done: fixed, with the commit; recorded, with the commit that changed the doc comment and Calls made; or not a defect, with the reason.

## The reader's brief

# Fresh read: what to do

You are a fresh reader of a C# to C++ port of the Gaia game AI library. You never saw the porting work. The
repository is at /home/user/gaia (read only: do not edit, build, commit or run git commands that change anything).

Read, and only read:
1. `cpp/PORTING.md`: the brief at the top (the rules the port follows, down to "## Spec table") and the "Calls made"
   section (the decisions the porters took). The spec table between them you may skip.
2. `cpp/PORTING_COMMENTS.md`: every comment the porters reworded or dropped, with why.
3. The file pairs you are given: each C# file and its C++ twin (`.h`, `.cpp`, `.inl` of the same name under `cpp/`).
   You may open other C++ or C# files only to check a declaration a pair depends on.

Do not read `cpp/audit/`, git history, or any notes. Do not look for the porters' reasoning.

**Files the pilot ported.** Some of your C++ files existed at commit `dce4a3f` (the reviewed pilot). For each of your
C++ files, run `git -C /home/user/gaia cat-file -e dce4a3f:<path>` (read-only). If it existed, read the pair whole for
context, but report only on what changed since then: `git -C /home/user/gaia diff dce4a3f -- <path>`.

Read each pair side by side, member by member and statement by statement, and report every place the C++ does
something the C# does not, or leaves out something the C# does: a changed condition, a changed order (of members, of
statements, of arithmetic, of evaluation of arguments with side effects such as random draws), a lost edge case, a
lifetime that can dangle (the C# has a garbage collector; the C++ uses unique_ptr, shared_ptr and plain pointers per
the rules), a use after a move, a missing assert where the C# throws, a safe value after an assert that is not safe, a
comment that no longer matches its code or is not the C#'s words (unless listed in PORTING_COMMENTS.md), a member
missing or extra (unless marked `// Not in C++:`, `// Port only:` or `// Port:` and allowed by the rules or Calls
made), an assertion in a spec that no longer tests what the C# assertion tests (weakened, always true, changed
expected value — the one allowed change is number text per "Number text: the one loosened rule"), a skipped test not
allowed by the brief, allocation inside a steady cycle (Update, Calculate, Think) where the C# allocates none, and any
breach of the brief's language rules (exceptions, RTTI, names like min/max, static initialization order).

A decision recorded under "Calls made" is not a finding by itself, but say so if the C++ does not do what the call
says, or if the call itself breaks a rule of the brief.

**Output.** Write your findings to the file path you are given, in Markdown: a heading with your group's name, then a
numbered list, each finding with the C# file and line, the C++ file and line, what differs, and why it matters (or
"minor" if it changes nothing observable). Then a line "Read: <the pairs you read>". If you find nothing in a pair,
say so for that pair. Be precise and do not pad. Then reply with exactly the same text.

## Group 01

### Findings

### Actions and blackboards

1. **Out local without its marker.** `Gaia.Core/Actions/ActionBase.cs:48` declares `out string name` inside the `ReadString` call. `cpp/Gaia.Core/Actions/ActionBase.cpp:74` declares `std::string name;` before the call but leaves out the `// Port only: the local the C# declares inside the call as out string name.` line that "Calls made" ("`out` locals") asks for. `PauseAction.cpp:99` and `SubreasonerAction.cpp:156,166` carry the marker. Minor: behaviour is the same. The same omission is in `Options/OptionBase.cpp:138`, which is outside this group.

2. **`[TestCase]` rows do not rerun the set-up.** `Gaia.Core.Tests/Actions/SubreasonerActionSpec.cs:517-537` (`LoadsEachCompletionRuleByName`): NUnit runs `BuildReasoners` before each of the three rows, so each row's `Assert.That(_logSink.Entries, Is.Empty)` reads a fresh sink. `cpp/Gaia.Core.Tests/Actions/SubreasonerActionSpec.cpp:591-610` loops over the rows without calling `BuildReasoners()`, so all three rows share one `_logSink`. "Calls made" (Specs, "`[TestCase]` rows") says a row that reads the fixture first calls the fixture's set-up again. The assertion is never weaker: every row expects empty, so sharing the sink can only make it stricter. But an entry logged in one row would also fail the rows after it. Minor.

3. **The default clock and random source can outlive their owner when an action is loaded outside a brain.** `Gaia.Core/Actions/PauseAction.cs:63`: `TimeSource = creationData.TimeSource`, which the C# garbage collector keeps alive. `cpp/Gaia.Core/Actions/PauseAction.cpp:97` keeps a plain pointer to `creationData.GetTimeSource()`. When the game set no clock, that is `DefaultSources::TimeSource` inside the creation data's `shared_ptr<DefaultSources>`. The same holds for the default random source of a reasoner that `SubreasonerAction::OnInit` loads (`SubreasonerAction.cpp:183-191`). "Calls made" covers this only for loads under a brain: `Brain::Init` keeps a share in `_defaultSources`. A `PauseAction` or `SubreasonerAction` loaded on its own, through `GetFactories().GetActions().TryCreate` as `SubreasonerActionSpec.RefusesANodeWithNoReasoner` does, keeps a dangling pointer once the last copy of the `AiCreationData` is gone. A later `Select` or `IsDone` would then read freed memory. No spec reaches this, because each declares `loaded` after `parsed`. It is a latent use-after-free that the C# cannot have, and nothing in "Calls made" records the case where no brain is involved.

4. **Owned locals in tests lack the `// Port:` line.** `cpp/Gaia.Core.Tests/Actions/SubreasonerActionSpec.cpp:344-347` (`IsNotDoneWhileItsSequenceHasStepsLeft`: `ownedFirstStepAction`/`firstStepAction`, `ownedSecondStepAction`/`secondStepAction`) and `:413-421` (`PropagatesThroughMoreThanTwoLevels`: `ownedChildReasoner`, `ownedGrandchildReasoner`, `ownedRootConsideration` and the references with the C# names). These hand an object over and keep a reference to read it afterwards, with no `// Port:` comment. "Calls made" (Specs, "Owned objects a test hands over") says that pattern sits under one. The C# twins are lines 284-285 and 356-359. Minor: the assertions and the order are the C#'s.

Nothing else differs. Every member, statement order, condition, comment and assertion matches. Specifically:

- `ActionBase` (changed since `dce4a3f`): `NameAttribute`, `Init`, `OnInit`, `IAiComponent` base and `AsSubreasonerAction` are as the C# has them or as "Calls made" says.
- `PauseAction`: complete.
- `SubreasonerAction`: complete. The error text uses `FormatInvariant(int)` only, so the number-text loosening is not used anywhere in this group.
- `SubreasonerCompletion`: complete.
- `PauseActionSpec`: 11 of 11 tests, with every expected value unchanged.
- `SubreasonerActionSpec`: 28 of 28 tests, with every expected value unchanged. The raw-string snippets keep the C# indentation and line breaks.
- No allocation in `OnUpdate` or `IsDone`.
- No exceptions, RTTI or clashing names.
- The fixture members are destroyed in a safe order: the tree before `_executed`, and the actions before the time source.

`BrainBlackboard.h`, `WorldBlackboard.h` and `BlackboardSpec.cpp` existed at the pilot (`dce4a3f`) and have no changes since. Their C# twins have not changed either. Nothing to report for those pairs.

Read: Actions/ActionBase (.cs, .h, .cpp; diff since dce4a3f), Actions/PauseAction (.cs, .h, .cpp), Actions/SubreasonerAction (.cs, .h, .cpp), Actions/SubreasonerCompletion (.cs, .h, .cpp), Blackboards/BrainBlackboard (.cs, .h; unchanged since dce4a3f), Blackboards/WorldBlackboard (.cs, .h; unchanged since dce4a3f), Tests Actions/PauseActionSpec (.cs, .cpp), Tests Actions/SubreasonerActionSpec (.cs, .cpp), Tests Blackboards/BlackboardSpec (.cs, .cpp; unchanged since dce4a3f).

### Answers

#### 01: Actions and blackboards
1. Fixed in 3c410ab: `ActionBase::Init` (and `OptionBase::Init`, named in the finding) carries `// Port only: the local the C# declares inside the call as out string name.`
2. Fixed in 3c410ab: each row of `SubreasonerActionSpec.LoadsEachCompletionRuleByName` calls `BuildReasoners()` first, and the row loop's `// Port:` line says so, as NUnit runs SetUp before each row.
3. Recorded in 3c410ab: Calls made ("The reasoner, the brain and the actor") has a new entry: a PauseAction, SubreasonerAction and the reasoner it loads, DualUtilityReasoner, region, ExecutionHistoryConsideration or FloatSequenceWeightFunction loaded on its own through the factories reads the creation data's default sources only while a copy of that creation data lives, so whoever loads one outside a brain keeps a copy; a game cannot reach this (the AiCreationData constructor is internal, GaiaLoader loads only brains). `PauseAction::SetTimeSource`'s Port remark now says the source is the game's or the one Init sets from the creation data, whose default lives while a copy of the data or the brain loaded with it lives; PORTING_COMMENTS.md row updated.
4. Fixed in 3c410ab: `IsNotDoneWhileItsSequenceHasStepsLeft` and `PropagatesThroughMoreThanTwoLevels` each carry a `// Port:` line above their `owned<Name>` locals saying who owns them and why the test keeps a reference.

## Group 02

### Findings

### Brains, entities and options

Every C++ file in this group existed at `dce4a3f`. The findings below cover only what has changed since then.

1. **A second `Init` can leave the loaded reasoner reading freed default sources.** C#: `Gaia.Core/Brains/Brain.cs` 109-141. C++: `cpp/Gaia.Core/Brains/Brain.cpp` 167-168.
   - `Init` replaces `_defaultSources` with the new creation data's share at the start of every call, before any root reasoner is replaced.
   - Suppose a brain that already holds a loaded reasoner is given `Init` again, and that second call either loads a `<Brain/>` with no Reasoner child or fails at `TryCreate`. In both cases the old reasoner stays as `RootReasoner`, as in C#. That reasoner, and the pause or history beneath it, still read the earlier creation data's default random source or clock, but the brain no longer holds a share of them. Once the caller's copy of that creation data is gone, the next `Update` reads freed memory. In C# the collector keeps those sources alive.
   - So the Calls made entry ("reads it for as long as the brain lives") does not hold in this case.
   - Only a re-`Init` of a brain that was already loaded reaches this. `GaiaLoader` always loads into a new brain, so it is latent.

2. **`SetOwnedMonitor` with a null value frees reasoner monitors that are still in use.** C#: `Brain.cs` 84-92. C++: `cpp/Gaia.Core/Brains/Brain.cpp` 144-151.
   - The previous owned monitor is freed when the function returns.
   - When the new value is null, `SetMonitor(nullptr)` attaches nothing, so every reasoner still points at a `ReasonerMonitor` owned by the freed monitor. `ReasonerBase::Update` calls `OnCycle` on it.
   - In C#, `Monitor = null` leaves the old monitors alive and recording.
   - The comment "so no reasoner names a freed monitor meanwhile" is true only for a non-null value.
   - The only caller, `GaiaLoader`, passes a monitor that is never null. Latent.

3. **`EnablesOnlyOnce` does not follow the naming rule for an owned object.** C#: `Gaia.Core.Tests/Brains/BrainSpec.cs` 182 and 201. C++: `cpp/Gaia.Core.Tests/Brains/BrainSpec.cpp` 215-216 and 239.
   - `thirdAction` is the `std::unique_ptr`, and the test reads through a new local, `thirdActionRead`, with no `// Port:` line.
   - Calls made ("Owned objects a test hands over") says the `std::unique_ptr` is `ownedThirdAction` and the C# name `thirdAction` stays on the object. `OptionBaseSpec` and `ConsiderationAndActionOptionSpec` follow that rule.
   - Minor.

4. **`CountsNoCyclesWhileDisabled` destroys the monitor before the brain.** C#: `BrainSpec.cs` 145-155. C++: `cpp/Gaia.Core.Tests/Brains/BrainSpec.cpp` 180-190.
   - The `BrainMonitor` is a local in the test, attached to the fixture's `_brain`. It is destroyed, together with the `ReasonerMonitor` that `_reasoner` points at, before the fixture's brain is.
   - This breaks the rule in the `Brain::SetMonitor` doc comment ("keeps it alive longer than the brain") and in Calls made ("a local declared before the brain").
   - Nothing reads the dangling pointer while the fixture is torn down. Minor.

5. **Out locals do not use the marker Calls made sets for them.**
   - `cpp/Gaia.Core/Options/OptionBase.cpp` 138 declares `std::string name;` with no `// Port only: the local the C# declares inside the call as out string name.` line. C#: `Gaia.Core/Options/OptionBase.cs` 143.
   - `cpp/Gaia.Core/Brains/Brain.cpp` 186 and `cpp/Gaia.Core/Options/ConsiderationAndActionOption.cpp` 80-81 and 94 write a `// Port:` line in their own words instead of the fixed `// Port only:` form, which the library's other files use. C#: `Brain.cs` 133 and `ConsiderationAndActionOption.cs` 56-57 and 66.
   - Minor, but the audit scripts read these markers.

6. **The builder is moved without its `// Port:` line.** C#: `Gaia.Core/Options/ConsiderationAndActionOption.cs` 18-20. C++: `cpp/Gaia.Core/Options/ConsiderationAndActionOption.cpp` 23-27.
   - The `DescriptionBuilder` is moved out of the chain with `std::move` but without the line `// Port: the builder is moved out of the chain, since it is never copied.`
   - Calls made gives that line as part of this pattern, and `GroupConsideration`, `PauseAction` and `SubreasonerAction` carry it.
   - Minor.

7. **Index reads in two specs crash where the C# fails the test.** C#: `Gaia.Core.Tests/Options/ConsiderationAndActionOptionSpec.cs` 205, 210, 234, 238 and 240. C++: `cpp/Gaia.Core.Tests/Options/ConsiderationAndActionOptionSpec.cpp` 223, 227, 252, 255 and 258.
   - `GetConsiderations()[0]`, `.back()` and `group->GetConsiderations()[0]` are read with no size check.
   - In C#, an empty list makes `[0]` and `[^1]` throw, and NUnit reports that as a failure (inside `Assert.Multiple` for 210, 238 and 240). In C++ it is undefined behavior or a crash.
   - Calls made covers a pointer read and the static cast, but not an index.
   - The specs pass, so only a regression would reach this. Minor.

**No findings:**
- `Entities/Actor`, `Entities/Contact`, `Entities/EntityBase` and `Entities/Threat` (`.h` and `.cpp`): no change since `dce4a3f`.
- `EntitySpec`: the only change puts `RuleBasedReasoner` back in place of the pilot's `DualUtilityReasoner`, as the C# builds it, and removes the pilot's note about it.
- `OptionBase.h`, `ConsiderationAndActionOption.h` and `OptionBaseSpec`: the new `TellsTheConsiderationsInsideAGroupWhichOptionTheyBelongTo` and the new `GetTypeName` match the C#.
- `Brain.h`: no finding of its own.
- `Brains/FaultPolicy.cs`: has no twin, as Calls made and the brief allow. The four fault tests and `BuildThrowingBrain` are skipped as the brief allows.
- No allocation was found in `Update` or `Calculate`, and no breach of the language rules.

**Pilot code, outside the diff:** `cpp/Gaia.Core/Options/OptionBase.cpp` 164-170. The comment on `AddAction` says the C# fails on a null action with a `NullReferenceException`. In fact `_actions.Add(null)` succeeds in C# (`OptionBase.cs` 173), and the failure comes later, in `IsDone`, `Select`, `Deselect` or `Update`. The brief's "Null arguments" rule names this exact case.

Read: Brains/Brain (`Brain.cs` with `Brain.h` and `Brain.cpp`), Brains/FaultPolicy (C# only), Entities/Actor, Entities/Contact, Entities/EntityBase, Entities/Threat (no change since the pilot), Options/OptionBase, Options/ConsiderationAndActionOption, Tests Brains/BrainSpec, Tests Entities/EntitySpec (the change since the pilot), Tests Options/OptionBaseSpec, Tests Options/ConsiderationAndActionOptionSpec.

### Answers

#### 02: Brains, entities and options
1. Fixed in 3c410ab: `Brain::Init` replaces `_defaultSources` only just after `SetRootReasoner` takes a loaded reasoner, so a second Init that loads no reasoner or fails keeps the earlier reasoner's share. The port-only `BrainSpec.KeepsTheDefaultSourcesItsLoadedComponentsRead` now loads `<Brain/>` over the loaded brain and runs it again; with the old placement it fails under ASan with a heap-use-after-free (checked). Brain.h comments, Calls made and the PORTING_COMMENTS.md row on Init updated.
2. Fixed in 3c410ab: `SetOwnedMonitor(nullptr)` detaches but keeps the previous owned monitor until a non-null one replaces it or the brain dies, so attached reasoner monitors stay alive as in C#; the comments in Brain.h/.cpp and Calls made say so.
3. Fixed in 3c410ab: `EnablesOnlyOnce` names the pointer `ownedThirdAction` and keeps the C# name `thirdAction` on a reference, under a `// Port:` line.
4. Fixed in 3c410ab: the monitor of `CountsNoCyclesWhileDisabled` is a port-only fixture member `_monitor` declared before `_brain`, read through a reference named `monitor`.
5. Fixed in 3c410ab: `OptionBase.cpp` and `Brain.cpp` use the fixed `// Port only: the local the C# declares inside the call as out ...` form. `ConsiderationAndActionOption.cpp` 80-81 keep the "Building a child" form Calls made records for a child's creation data together with its out local (as `ConsiderationSet`, `ReasonerBase`, `SubreasonerAction` write it); line 94 now spells that form out instead of "as above".
6. Fixed in 3c410ab: the builder in `ConsiderationAndActionOption`'s StaticFields carries `// Port: the builder is moved out of the chain, since it is never copied.`
7. Fixed in 3c410ab: both `ConsiderationAndActionOptionSpec` tests `REQUIRE` a non-empty list before the `[0]` cast (the C# throws there outside Assert.Multiple), under a `// Port only:` line; `group->GetConsiderations()[0]` checks `!empty() &&` in the same check. Listed under "Differences the audit reports, explained".
Note: Fixed in 3c410ab: the `OptionBase::AddAction` comment now says the C# adds the null action and fails later in IsDone, Select, Deselect or Update; the assert and the refusal stay.

## Group 03

### Findings

### Considerations: bases, set, tuning and groups

1. **A null consideration handed to a group: the `// Port only:` comment misstates what the C# does on the new call path (minor).**
   C#: `Gaia.Core/Considerations/GroupConsiderationBase.cs:41-47` (constructor), which calls `ConsiderationSet.Add`, `Gaia.Core/Considerations/ConsiderationSet.cs:108-121`.
   C++: `cpp/Gaia.Core/Considerations/GroupConsiderationBase.cpp:33-39` (new), which calls `cpp/Gaia.Core/Considerations/ConsiderationSet.cpp:123-129` (pilot code, unchanged).
   What differs: the comment on the null test in `ConsiderationSet::Add` says "C# fails on a null consideration with a NullReferenceException." That holds only when the set already has an option. The new group constructor is the first caller whose set never has one. There, `_set.Add(null)` in C# adds the null to the list (`_option` is null, so `AttachTo` is skipped, and `null is TuningConsideration or ...` is false). The group's `Considerations.Count` counts it, and the C# fails only later, with a NullReferenceException in `Calculate`, `Select`, `Deselect` or `AttachTo`. The C++ asserts and drops the null, so `GetConsiderations().size()` is one less than the C# `Count`. For example, a Not group built in code over `[null]` holds one consideration in C# and none in C++. The brief's null-argument rule says the comment must state what the C# really does at that call, and it gives `List.Add(null)` as the example. This only matters for misuse, and no spec reaches it.

No other differences found. Per pair:

- **ConsiderationBase** (pilot, diff only): `IAiComponent` base, `Init` (made `final`, as Calls made records), `OnInit`, and the `AsTuningConsideration` and `AsGroupConsiderationBase` virtuals that replace `HoldsTuning`. Bodies, order and doc comments match the C#. Nothing found.
- **ConsiderationSet** (pilot, diff only): `Init` matches the C# statement for statement. The child's creation data and the `out` consideration are named locals, per Calls made. The type test in `Add` is `AsTuningConsideration() != nullptr || (AsGroupConsiderationBase() != nullptr && ...->HasTuning())`, which is the C# pattern exactly. Nothing found apart from finding 1.
- **WeightedConsiderationBase** (pilot, diff only): `WeightFunctionSlot` (StaticFields, same arguments), `TryLoadWeightFunction` (same test order and same error text, with the line number an int), and the `protected internal` setter's marker line. The remark reworded from "throw" to "assert" is listed in PORTING_COMMENTS.md. Nothing found.
- **TuningConsideration** (pilot, diff only): `Description` (StaticFields reads `Default`, which is `constinit` in the same file), `OnInit` (the out local is marked), `AsTuningConsideration` and `GetTypeName`. Nothing found.
- **RankOperator**, **BooleanOperator** (new): values, order and doc comments match. The names tables, `DescribeEnumeration` and `ToString` are port-only and marked. Nothing found.
- **GroupConsiderationBase** (new): member order, `sealed` to `final`, `OnInit` (set first, then `OnGroupInit`), `Calculate` (set, then `CombineWeights`), and `Totals` from the set's addend, multiplier and rank all match. The `Considerations` remark is reworded as listed. No allocation in `Calculate`. Nothing found apart from finding 1.
- **GroupConsideration** (new): the StaticFields order (Builder, BooleanOperatorAttribute, RankOperatorAttribute, Description), attribute texts and defaults (`ToString(...)` for `nameof`) match. In `OnGroupInit`, the read order, the `HasAttribute && !ReadEnumeration` conditions, the Not-count test and the warning call match. In `CombineWeights`, the early return under And with Max, `leavesOutVetoes`, the start values, the skip test, the order of `Porting::Max` and multiply, the `NoRank` test, the `hasRank` logic and the Not flip all match. The loop uses a `size_t` index per Calls made, and nothing in it allocates. `AnyAllows`, `CombineRanks` (the switch and its default), and both messages (int counts, enum name through `ToString`) match. The Stryker comments are reworded as listed. Nothing found.
- **TuningConsiderationSpec** (pilot, diff only): the three loading tests are now ported, with the same snippets, assertions and expected log line. Nothing found.
- **WeightedConsiderationBaseSpec** (pilot): unchanged since `dce4a3f`. Nothing to report.
- **GroupConsiderationBaseSpec** (new): 6 of 6 tests, in order, with the same assertions, messages and expected values. `CountingConsideration` sits above the tests per Calls made. Nothing found.
- **GroupConsiderationSpec** (new): 32 of 32 tests, in the C# order. Every assertion, expected value and message is kept. The `[TestCase]` rows are lambdas called in the C# row order. Rows that read the fixture call `BuildGroup` again, and the others don't need to. The three tests that hand the fixture's stubs to a second group use copies reporting the same weights, as Calls made records. `LoadsAnOrGroupThroughTheFactory` uses `REQUIRE` where the C# assert stands outside `Assert.Multiple`. Lifetimes are sound: the parsed snippet outlives `loaded`, and a re-run `BuildGroup` replaces the sink only after the previous row's `parsed` is destroyed, with no global pointing at it. Nothing found.

Read: ConsiderationBase, ConsiderationSet, WeightedConsiderationBase, TuningConsideration, RankOperator, BooleanOperator, GroupConsiderationBase, GroupConsideration; TuningConsiderationSpec, WeightedConsiderationBaseSpec, GroupConsiderationBaseSpec, GroupConsiderationSpec.

### Answers

#### 03: Considerations: bases, set, tuning and groups
1. Fixed in 3c410ab: the comment in `ConsiderationSet::Add` now says the C# adds the null, then fails at AttachTo when the set has an option, or later in Calculate, Select, Deselect or AttachTo when it has none, as in a group built in code; the assert and the refusal stay.

## Group 04

### Findings

### Considerations: variables, entities, history, distance

1. **DistanceConsiderationSpec.cs:146-168 / cpp/Gaia.Core.Tests/Considerations/DistanceConsiderationSpec.cpp:185-206 (`WorksWithAByNameTargetAtEitherEnd`).** `lookout`, `contacts` and `store` are locals of the test body. The `ByNameTarget` pointing at `&store` is moved into the fixture's `_consideration`, which lives until the fixture is destroyed. Between the end of the test body and that point, the fixture's consideration holds a target whose store, list and entity are gone. Nothing reads them after the body ends (`TargetBase` has only a virtual destructor), so nothing goes wrong today. It is the reverse of the order "Calls made" uses elsewhere ("declared before the region, so the region is freed first"). In C#, the garbage collector keeps all three alive. The same kind of leftover pointer stays in the fixture after `SetToTarget(nullptr)` (`_positionTarget`, line 159) and after `SetWeightFunction(std::move(rangeBand))` (`_weightFunction`, line 219). Neither is read afterwards. Minor.

No other differences found. Per pair:

- **VariableConsiderationBase** (pilot file; read the diff since `dce4a3f`): the `StaticFields` (`MissingSlot`, `VariableAttribute`), `OnInit`, `Describe` and `TryReadStore` follow the C# statement by statement, in the same order. The out locals are marked, and the `protected internal` setters carry the internal-and-protected line. Nothing else changed.
- **BooleanVariableConsideration, FloatVariableConsideration** (pilot files; read the diff): only `Description` through `StaticFields` and `GetTypeName` were added. The summaries and kinds match the C#.
- **IntVariableConsideration, StringVariableConsideration** (new): these match the C# member for member. The query phrases are "an int" and "a string". `CanConvert` calls `ConvertsInt` and `ConvertsString`. `CalculateWeights` uses `TryGetInt` and `TryGetString`, and falls back to `GetMissingVariableWeightsOrWarn()`. The `using` line and `GetTypeName` follow "Calls made". Nothing allocates in the cycle.
- **EntityExistsConsideration** (pilot file; read the diff): only `Description` and `GetTypeName` were added. They match the C#.
- **ExecutionHistoryConsideration** (pilot file; read the diff): the `StaticFields` are in the C# order, and `RoleSlot(Builder, ...)` follows the recorded call. `OnInit` sets the time source before the retention attribute is read. It checks the 0-to-1 range with the same `<`/`>` tests, reads `factorText` and reports it, and walks the four role children in the C# order. `TryLoadRoleWeightFunction` uses a named `childData`, refuses with the same message text (`FormatInvariant(int)`, so number text is not involved) and sets the function to null on a refused conversion. `Calculate`, `OnSelect`, `OnDeselect`, `RetainRank` and `Convert` were already in the pilot and did not change.
- **DistanceConsideration** (new): the `StaticFields` are in the C# order, including `Builder.Add(WeightFunctionSlot()).Slot("Missing", ...)` (`Add` returns a reference, so the slot is recorded on the same builder). `OnInit`, the From/To refusal message, `CanConvert` and `CalculateWeights` match the C#. `CalculateWeights` keeps the short circuit, so `ToTarget` is not asked when `FromTarget` fails, and it keeps the ignore-height rebuild. `TryLoadTarget` matches too. The targets are owned per "Calls made", and the members and doc comments are in the C# order.
- **VariableConsiderationSpec** (pilot file; read the diff): the four tests the pilot skipped (`ReadsAnIntAndHandsItAlong`, `ReadsAStringAndHandsItAlong`, `LoadsItsConfigurationFromANode`, `ReadsTheWorldStoreWhenAsked`) and the other loading tests are ported in the C# order, with every assertion and expected text unchanged. Count: 18/18.
- **EntityExistsConsiderationSpec** (pilot file; read the diff): `LoadsItsListNameAndWeightFunction` is ported with both messages and both expected values. The locals are declared so that `loaded` is freed first.
- **ExecutionHistoryConsiderationSpec** (pilot file; read the diff): the five loading tests are ported in the C# order. The expected messages are unchanged, `Is.InstanceOf` is the type name with a null check per "Calls made", and the `[roles]` loop keeps both assertions with the role as the message. The test order matches the C# (27/27).
- **DistanceConsiderationSpec** (new): all 12 tests are ported in order, with the same expected values. `ReportsNeutralValuesForAMissingTargetByDefault` gives the second consideration its own target and weight function, as listed in PORTING_COMMENTS.md and "Calls made". It still tests "From valid, To null → Neutral". The fixture's members are in the C# order, so `_consideration` is freed before `_self`.

Read: VariableConsiderationBase, BooleanVariableConsideration, FloatVariableConsideration, IntVariableConsideration, StringVariableConsideration, EntityExistsConsideration, ExecutionHistoryConsideration, DistanceConsideration (Gaia.Core/Considerations); VariableConsiderationSpec, EntityExistsConsiderationSpec, ExecutionHistoryConsiderationSpec, DistanceConsiderationSpec (Gaia.Core.Tests/Considerations).

### Answers

#### 04: Considerations: variables, entities, history, distance
1. Fixed in 446f6d5: `WorksWithAByNameTargetAtEitherEnd`'s entity, list and store are now port-only fixture members (`_lookout`, `_contacts`, `_store`) declared before `_consideration`, named in the test by references with the C# local names, so the target the consideration owns never outlives what it points at; PORTING_COMMENTS.md has a row. The leftover `_positionTarget` and `_weightFunction` observer pointers the finding also mentions are never read after the consideration frees their objects, so they were left as they are.

## Group 05

### Findings

### Curves and targets

None of these C++ files existed at `dce4a3f` (`git cat-file -e` failed for all 14), so every pair was read whole.

1. **A one-keyframe curve read past its end where the C# throws.**
   C# `Gaia.Core/Curves/Curve.cs:139-144`; C++ `cpp/Gaia.Core/Curves/Curve.cpp:108-113`.
   If the curve holds exactly one keyframe and either the input or that keyframe's `Input` is NaN, both clamps in `Evaluate` are false (`input <= first` and `input >= last` are false for NaN). The segment search then reads `_keyframes[segment + 1]`, which is index 1 of a list of one. In C#, `List<T>`'s indexer throws `ArgumentOutOfRangeException`, a fault `Brain.Update` would meet. In C++, `std::vector::operator[]` reads past the end of the buffer: undefined behavior, with no assert.
   This can happen in a real game. `ValueParsing` accepts `NaN`, `CurveWeightFunction.TryLoadCurve` keys keyframes by `float.Equals` precisely so that NaN inputs are handled, loading accepts one-keyframe curves (it refuses only empty ones), and a float variable a game writes can be NaN.
   The brief asks the C++ to assert where the C# would fail. Here it has no guard. `CurveSpec.ReportsNotANumberForAnInputThatIsNotANumber` covers only a two-keyframe curve, where the search stops safely at segment 0, so no spec sees this.
   Why it matters: memory unsafety on the decision path, where the C# gives a clean exception. The sanitizer run would catch it only if a spec reached this case, and none does.

2. **A `cref` not updated for a renamed property.**
   C# `Gaia.Core/Targets/SelfTarget.cs:8`; C++ `cpp/Gaia.Core/Targets/SelfTarget.h:15`.
   The class remarks keep `<see cref="AiCreationData.Self" />`. In C++ that property is `AiCreationData::GetSelf()` (`Factories/AiCreationData.h:151`). The comment rules say a `cref` changes where the name it points at changed under the property rule, and this port does that elsewhere: `Curve.h:42` writes `CurveKeyframe.GetInput`. The C++ `cref` points at a name that does not exist. `Entities/Actor.h:15` has the same stale `Factories.AiCreationData.Self`, outside this group.
   Minor: a doc comment only.

**Pairs with no other findings:**
- **`CurveKeyframe`:** members, order and doc comments match. The port-only zero default constructor is allowed.
- **`Curve`:** apart from finding 1, every condition, index, statement order and arithmetic order matches. Both throws are asserts with the safe values and message changes recorded under "Calls made" and in `PORTING_COMMENTS.md`.
- **`TargetBase`:** the port-only constructor, destructor and deleted copy are marked and allowed. `Init` is `final` as "Calls made" records.
- **`PositionTarget`:** the StaticFields order matches the C#.
- **`SelfTarget`:** nothing beyond finding 2.
- **`ByNameTarget`:** `Find` keeps the C# short circuit, the validity test before the name test, and the first match. It allocates nothing per ask (an `AiString` is one `uint64_t`). Reading a null entity in the list is recorded under "Calls made".
- **`CurveSpec`:** 18 of 18 tests, in order. Every assertion and expected value is kept. `Within` is `IsWithin`, matching NUnit, and `float.NaN` is `quiet_NaN()` as recorded.
- **`TargetSpec`:** 25 of 25 tests, in order. Every assertion, expected value and log text is unchanged. The fixture builds the same objects with the same setters in the same order, and the blackboard holds the fixture's `_contacts` by address, so `Add` and `Clear` reach it as the shared C# list does. The test-local `Contact` and `StubEntity` outlive every read of the list. The pointers left behind are never read in teardown.

Read: `Curves/Curve` (`.cs` / `.h`, `.cpp`), `Curves/CurveKeyframe` (`.cs` / `.h`, `.cpp`), `Targets/TargetBase`, `Targets/PositionTarget`, `Targets/SelfTarget`, `Targets/ByNameTarget` (each `.cs` / `.h`, `.cpp`), `Gaia.Core.Tests/Curves/CurveSpec` (`.cs` / `.cpp`), `Gaia.Core.Tests/Targets/TargetSpec` (`.cs` / `.cpp`).

### Answers

#### 05: Curves and targets
1. Fixed in 3c410ab: `Curve::Evaluate` tests the index before the segment search and, where only a one-keyframe curve with a NaN reaches it, asserts with .NET's list-index message ("Index was out of range. Must be non-negative and less than the size of the collection.") and returns the only keyframe's value. Added to "After an assert, a safe value" and to "Spatial and curves" in Calls made; a port-only test `CurveSpec.AssertsWhereTheSearchWouldReadPastACurveOfOneKeyframe` covers it (spec table: CurveSpec 18/19, total 1067).
2. Fixed in 3c410ab: `SelfTarget.h` and `Actor.h` (the same stale cref, outside the group) point at `AiCreationData.GetSelf`.

## Group 06

### Findings

### Data stores, strings, log, random and time

Every C++ file in this group existed at the pilot commit `dce4a3f`, and none of the group's C# files (library or specs) changed since then. Per the brief, only the changes since `dce4a3f` are reported. The changed pairs were read for context. The unchanged pairs were confirmed unchanged by an empty diff, so there was nothing in them to report, and they were not read again line by line. Changes since the pilot touch ten files: `DataStoreValueType.h/.cpp`, `LogSeverity.h/.cpp`, `IRandomSource.h`, `Xoshiro128RandomSource.h/.cpp`, `Seconds.h`, `AiString.h` and `AiStringTable.cpp`. The other 31 files (all eight spec files included) are unchanged since the pilot.

1. **The data store spec's hand-written kind list and its comment are now out of date.**
   C#: `Gaia.Core.Tests/DataStores/DataStoreBaseSpec.cs:34` (`ValueTypes = Enum.GetValues<DataStoreValueType>()`).
   C++: `cpp/Gaia.Core.Tests/DataStores/DataStoreBaseSpec.cpp:60-68`, read together with the new `DataStoreValueTypeNames` in `cpp/Gaia.Core/DataStores/DataStoreValueType.h:24-35`.
   This run added `DataStoreValueTypeNames`, a constexpr table that lists every kind in declaration order and calls itself "the one place a new value is added". The spec still keeps its own list of the eight kinds. Its doc comment says the list is "written out since C++ cannot read the kinds from the enumeration" and that a new kind fails the walking tests "until all three learn it". The first part is no longer true, because the table can be read. The PORTING_COMMENTS.md row for `ValueTypes` gives the same reason, which is now stale too. On behaviour: in C#, a kind added to the enum joins `ValueTypes` by itself, so `AddsToATableAlreadyMade` and `ReportsTheKindOfANameOfEveryKind` fail until `Write` and `TryRead` handle it. In C++, adding the kind to the enum and its table, as the header asks, does not add it to `ValueTypes`. The walking tests then pass without covering the new kind, which is the safeguard the C# list exists for. If the spec read `DataStoreValueTypeNames`, both the C# behaviour and the comment would be true again. Minor today, since all eight kinds are listed.

2. **Calls made gives the wrong local name for the random-source type test.**
   C#: `Gaia.Core/Factories/GaiaLoader.cs:94` (`randomSource is Xoshiro128RandomSource seedKnown`).
   C++: `cpp/Gaia.Core/Factories/GaiaLoader.cpp:77-79` (`seedKnown`, correct). The new members are at `cpp/Gaia.Core/Services/Random/IRandomSource.h:43-49` and `Xoshiro128RandomSource.h:100-103` / `.cpp:170-173`.
   The "Calls made" entry for `IRandomSource::AsXoshiro128RandomSource()` (`cpp/PORTING.md`, Factories and loading) describes the pattern as `randomSource is Xoshiro128RandomSource seeded`. Both the C# and the C++ name the local `seedKnown`. The code does what the call says. Only the call's text is wrong. Minor.

No other differences in the changed code:
- `DataStoreValueType` and `LogSeverity`: the new `<Enum>Names` tables list every member in the C# declaration order with the C# names. `DescribeEnumeration` has the right type name and `IsFlags` false (neither enum is `[Flags]`). `ToString` now walks the table and returns the same text the old switch did, with `""` for a value outside the table, as recorded under Calls made.
- `IRandomSource` / `Xoshiro128RandomSource`: `AsXoshiro128RandomSource` sits under `// Internal to the library.` and is marked `// Port only:`. It returns null in the base and `this` in the `final` class, which matches C# `is` on a sealed class. Its only caller tests it only on a non-null source, as the C# does.
- `Seconds.h`, `AiString.h`: the marker before the missing `Equals(object)` changed from `// Port:` to `// Not in C++:`, as the brief asks. The specs keep their `// Skipped:` lines for the boxed-equality tests, which the brief allows.
- `AiStringTable.cpp`: `GetText` and `Register` now use `Porting::TryGetValue` with `const std::string*` locals named `text` and `registeredText`, as the C# names them. The pointer overload is the one chosen, so nothing is copied. The logic, the order, the lock scope and the collision report outside the lock are unchanged. `collidingText` points into a table node that is never erased, so it cannot dangle when read after the lock is released.
- `Seconds.ToString` now formats through the plain `to_chars` `FormatInvariant`. For the spec's value it still gives `2.5s`, and the spec's expected text is unchanged.

Read: DataStores/DataStoreBase, DataStoreEntry, DataStoreEntryEnumerator, DataStoreValueType; Strings/AiString, AiStringTable; Services/Log/ILogSink, LogSeverity, LogSinkExtensions, NullLogSink, TraceLogSink; Services/Random/FixedRandomSource, IRandomSource, Xoshiro128RandomSource; Services/Time/ITimeSource, ManualTimeSource, Seconds, SystemTimeSource; Tests DataStores/DataStoreBaseSpec; Strings/AiStringSpec, AiStringTableSpec; Services/Log/LogSinkSpec; Services/Random/FixedRandomSourceSpec, Xoshiro128RandomSourceSpec; Services/Time/SecondsSpec, SystemTimeSourceSpec. All unchanged since `dce4a3f` (empty diff) except the ten files listed above. Nothing found in any pair other than findings 1 and 2.

### Answers

#### 06: Data stores, strings, log, random and time
1. Fixed in 446f6d5: `DataStoreBaseSpec.ValueTypes` is now `Porting::GetEnumValues(DescribeEnumeration(DataStoreValueType()))`, read from `DataStoreValueTypeNames` in .NET's order, so a kind added to the enum and its table joins the walking tests as in C#. Its summary is the C# text again, under a `// Port:` line, and the stale PORTING_COMMENTS.md row is removed.
2. Fixed in 446f6d5: the Calls made entry for `IRandomSource::AsXoshiro128RandomSource()` now names the local `seedKnown`, as the C# and the C++ do.

## Group 07

### Findings

### Factories: descriptions

None of these C++ files existed at `dce4a3f` (`git cat-file -e` failed for each), so every pair was read whole.

1. **A failed read crashes the run where the recorded call says REQUIRE.** C#: `Gaia.Core.Tests/Factories/DescriptionSpec.cs:106-108`. C++: `cpp/Gaia.Core.Tests/Factories/DescriptionSpec.cpp:613-615`. The C# test has a lone `Assert.That(reader.TryRead(...), Is.True)` outside `Assert.Multiple`, then uses `root!`. "Calls made" (Specs) says this form becomes `REQUIRE`. The C++ uses `CHECK(reader.TryRead(...) == true)` and then dereferences `*root` anyway. If the read fails, NUnit stops that one test. The C++ dereferences a null `shared_ptr`, which is undefined behavior and would likely end the whole spec run. It only matters on a regression.

2. **Null pointers are dereferenced without the check the recorded call asks for.** "Calls made" says a read through a pointer the C# dereferences with `!` "checks the pointer first in the same check", so a failed lookup fails a check, as in NUnit, and does not end the run. `DescribesEveryTypeItsFactoriesRegister` follows that call (C++ 569-571). The rest of `DescriptionSpec.cpp` dereferences the result of `DescriptionOf`, `AttributeOf`, `SlotOf` or `GetAddendCurve()` with no check:
   - C++ 581 and 587 (C# 84, 90)
   - 621, 636, 658-659, 669-671 and 678 (C# 114, 123, 142-143, 157-159, 168)
   - 684-685, 701-702, 711-712, 721-726, 738 and 755 (C# 176-177, 189-190, 203-204, 217-221, 237, 260)
   - 773 (C# 280)
   - 307, inside `AssertAssignsItsDefault` (C# 531)
   - 858, 861 and 935, the Curve rows' `GetAddendCurve()->...` (C# 349, 351, 402)

   In C#, a missing description, slot, attribute or curve throws a `NullReferenceException`, and NUnit reports it as one failed test. In C++ it is undefined behavior. This changes nothing while the specs pass, but a regression would crash the run instead of reporting which test failed.

3. **`Single` became an unchecked `find_if`.** C#: `DescriptionSpec.cs:550-553`. C++: `DescriptionSpec.cpp:333-342`. `Enumerable.Single` throws when no entry, or more than one, matches. The C++ takes the first match and dereferences the result without testing it against `end()`. So a missing type is undefined behavior, and a duplicated type goes unnoticed. Minor, since `BareRegions` is fixed in the spec.

4. **A port-only comment misstates what NUnit does.** C#: `DescriptionSpec.cs:545` (`Is.EqualTo` on two boxed `object`s). C++: `DescriptionSpec.cpp:144-147`. The comment says NUnit's `Is.EqualTo` on boxed values requires "the same type and an equal value", and that the variant compares the same way. That is not NUnit's rule. NUnit compares numbers by value across numeric types (an int 1 equals a float 1f), and it treats NaN as equal to NaN. A `std::variant` requires the same alternative and uses `float ==`. So the C++ is stricter (no row weakened), but the comment is not true of the C#. Minor.

5. **Components keep pointers to locals that are already gone.** C#: `DescriptionSpec.cs:309-321, 405, 540-542, 638-644`. C++: `DescriptionSpec.cpp:316-319, 486-494, 799-823, 936-940`.
   - `RerollsOnSelect` points `loaded` at the local `FixedRandomSource highRoll` and returns. From then on `floatSequence` holds a dangling random source.
   - `lowRoll` is declared after `floatSequence` (823 against 810), so it is destroyed first.
   - Each `AssertAssignsItsDefault` call destroys its `RecordingLogSink logSink` and the `parsed` snippet, along with the creation data's shared default sources. Meanwhile the test's components (`constant`, `curve`, `subreasoner`, `group`, `circle`, `sphere`, `capsule`) keep whatever `Init` stored, and several of them are loaded again by later rows.

   In C#, the garbage collector keeps all of these alive. Nothing in these pairs reads them after they die, but whether no later `Init` reads a stale sink or source before replacing it depends on files outside this group. Minor, unless the memory checker run says otherwise.

6. **The `Record` creator outlives the list it refers to.** C#: `DescriptionSpec.cs:100`. C++: `DescriptionSpec.cpp:601-605`. The creator captures `&log`, a local of the loop body. After each row ends, the fixture's `FactorySet` holds a creator referring to a destroyed list, until the next `BuildSet` or the end of the fixture. Also, the C# makes a new list for each action, where the C++ shares one. The creator is never called, so this is minor.

7. **A statement moved.** C#: `DescriptionBuilderSpec.cs:44-45`. C++: `DescriptionBuilderSpec.cpp:68-73`. The C# builds the inline "One corner." description inside the second `Slot` call, after the first `Slot` call. The C++ builds `corner` before the first `Slot` call. The `// Port:` line explains why it is a named local, but not why it moved ahead of the first call. Declaring it between the two calls would keep the C# order. Minor: nothing observable.

8. **The expected names come from a different source than the library's.** C#: `DescriptionSpec.cs:50` (`Enum.GetValues`) and `:182` (`Enum.GetNames`). C++: `DescriptionSpec.cpp:157-171` and `:687-696`. Both expectations are built from the enum's declaration-order table (`ConceptualAbstractionNames`, `SubreasonerCompletionNames`). .NET orders by value, and the library's own stand-in (`Porting::GetEnumNames`, which `AttributeDescription::Enumeration<TEnum>` reads) sorts by value too. The two orders agree for these enums. But an enum with values written out of order would make the spec expect a different order from the one .NET and the library give. Minor.

9. **One kept-after-assert value is missing from "Calls made".** C#: `AttributeDescription.cs:31-37` and `SlotDescription.cs:45-51`. C++: `AttributeDescription.cpp:179-187` and `SlotDescription.cpp:122-130`. With asserts compiled out, both constructors keep a description whose spelling does not spell its name, where the C# makes none. The spot is marked `// Port only:`. But the "After an assert, a safe value" entry under "Calls made" lists every other such value (the builder's unrecorded call included) and not this one. Minor; this is documentation.

No findings in these pairs:
- AttributeKind, StoreKind, ConceptualAbstraction: values, order, names tables and comments match, and the crefs follow the renamed getters.
- AttributeDescription, apart from 9.
- SlotDescription, apart from 9. The inline slot's lifetime is guarded by the deleted `const ComponentDescription&&` overloads, as "Calls made" records.
- ComponentDescription: conditions, report texts, walk order, `Unbounded` and `MinCount` skips, and the pattern match each match the C#.
- DescriptionBuilder: field order, the refusals, `Build`'s two branches, and the safe values match "Calls made".
- AttributeDescriptionSpec, SlotDescriptionSpec.
- DescriptionBuilderSpec, apart from 7.

The test counts are DescriptionBuilderSpec 11 of 11 and DescriptionSpec 15 of 15. No test is skipped, no expected value was changed, and no number-text loosening reaches any file in this group.

Read: Gaia.Core/Factories AttributeKind, StoreKind, ConceptualAbstraction, AttributeDescription (.h/.inl/.cpp), SlotDescription, ComponentDescription, DescriptionBuilder (.h/.inl/.cpp); Gaia.Core.Tests/Factories AttributeDescriptionSpec, SlotDescriptionSpec, DescriptionBuilderSpec, DescriptionSpec. Also checked for declarations: EnumerationTable.inl `Readable`, Porting/EnumerationNames.inl `GetEnumNames`, Actions/SubreasonerCompletion, Tests Helpers/SameDescription.

### Answers

#### 07: Factories: descriptions
1. Fixed in 6bf045e: the shipped-configuration read in `NamesEveryAttributeTheShippedConfigurationsCarry` is a `REQUIRE`, as Calls made says, so a failed read stops the test before `*root`.
2. Fixed in 6bf045e: every `DescriptionOf`, `SlotOf` and `AttributeOf` the C# reads with `!` goes through a port-only fixture helper `Required`, which `REQUIRE`s the pointer and ends the test where the C# throws a NullReferenceException (`AssertAssignsItsDefault` included). `trueSlot.GetInline()` is checked in the same check, and each Curve row's read `REQUIRE`s the curve and a first keyframe before reading it.
3. Fixed in 6bf045e: `BareRegionSnippet` `REQUIRE`s that an entry has the type and that no second one does, as `Single` throws for none or several.
4. Fixed in 6bf045e: the `DefaultValue` comment now says NUnit compares boxed numbers by value across numeric types and counts NaN equal to NaN, and that the variant, which asks for the same type and compares with `==`, is as strict or stricter.
5. Fixed in 6bf045e: `RerollsOnSelect`'s `highRoll` is a local static, `lowRoll` is declared before the components, and each `AssertAssignsItsDefault` call's sink and parsed snippet are kept in port-only fixture members (`_keptLogSinks`, `_keptSnippets`) until the fixture ends. The components therefore never hold pointers to freed objects. PORTING_COMMENTS.md has a row.
6. Fixed in 6bf045e: the `Record` creator's list is a port-only fixture member, `_recordLog`, declared before `_factories`. The `// Port:` line now says that one list stands in for the list the C# makes for each action, since the creator is never called.
7. Fixed in 6bf045e: `DescriptionBuilderSpec` makes `corner` between the two `Slot` calls, where the C# builds it, and the `// Port:` line says so.
8. Fixed in 6bf045e: `Abstractions()` is `Porting::GetEnumValues` and the DoneWhen choices are `Porting::GetEnumNames`, each over the enum's `DescribeEnumeration`, so both are in .NET's order, as the library's `AttributeDescription::Enumeration` reads them.
9. Recorded in 6bf045e: the "After an assert, a safe value" entry under Calls made now lists an attribute or slot description whose spelling does not spell its name. That description is kept as given where the C# makes none.

## Group 08

### Findings

### Factories: component factories, creation data, factory set

None of these C++ files existed at `dce4a3f`, so every pair was read whole.

1. **An empty creator throws in a library that must not throw.** C# `Gaia.Core/Factories/ComponentFactory.cs:52` (`Register`) and `:107` (`creator()`). C++ `cpp/Gaia.Core/Factories/ComponentFactory.inl:34-55` and `:91` (`(*creator)()`).
   - **What differs:** `Register("X", nullptr, description)` compiles and stores an empty `std::function`. `TryCreate` then calls it. That throws `std::bad_function_call`, which ends the run under `-fno-exceptions`. The C# fails with a `NullReferenceException` at the same call.
   - **Why it matters:** the "Null arguments" rule says to assert and return without using the null. The port guards a creator that *returns* null (`:93-100`) but not a creator that *is* null. This is misuse, so no spec reaches it. But it leaves a throwing path in the library where the brief asks for an assert and a safe return.

2. **References into the factory's maps survive a re-registration and pick up the new contents.** C# `ComponentFactory.cs:93-121` copies the delegate into the local `creator` and the description object into `description`. C++ `ComponentFactory.inl:72-74`, `:84`, `:91` and `:110` hold a pointer to the map's `std::function` and a reference to the map's `ComponentDescription`.
   - **What differs:** if the component's `Init` (or the creator) registers the same type name again on this factory, `insert_or_assign` (`:53-54`) overwrites those entries in place. `RefuseShortSlots` (`:110`) then checks the element against the *new* description, not the one `RefuseUndescribed` used. If the creator itself is replaced while it is running, it is destroyed mid-call, which is undefined behavior. The C# keeps the old delegate and the old description.
   - **Same issue in `TryGetDescription`:** `cpp/Gaia.Core/Factories/IComponentFactory.h:38-40` and `ComponentFactory.inl:27-30`. A caller holding the pointer reads the replacement's contents after the name is registered again. A C# caller keeps the old description. The Port comment ("holds it until the name is registered again") suggests the pointer goes stale. In fact it stays valid and silently changes meaning.
   - **Minor:** this needs a registration during a load, or a description held across one. No library code or spec does either.

3. **`component = nullptr` frees what the caller's pointer already owned.** C# `ComponentFactory.cs:83`. C++ `ComponentFactory.inl:60`.
   - **What differs:** C# `component = null` only drops a reference. The C++ assignment destroys any component the caller's `unique_ptr` already held. The Port note at `ComponentFactory.h:84` covers handing out and freeing a refused component, but not this.
   - **Minor:** every caller in these files passes an empty pointer or one that only ever receives failures, such as the reused `discarded` in `ComponentFactorySpec.cpp:692-695`.

4. **`Dictionary.TryGetValue` is not written with the port's fixed substitute.** C# `ComponentFactory.cs:42` and `:93`. C++ `ComponentFactory.inl:27-30` and `:71-76`.
   - **What differs:** both lookups are a `find` plus a conditional, with an extra local `foundCreator` and a separate `if (creator == nullptr)`. "Calls made" names `Porting::TryGetValue` as the substitute that keeps each `TryGetValue` one statement, and its pointer overload fits both lookups. `DataStoreBase`, `AiStringTable`, `StringWeightFunction` and `CurveWeightFunction` use it.
   - **Minor:** the logic is the same. This only breaks "the same C# always becomes the same C++".

5. **`_descriptions.at(node.GetType())` is a throwing standard call in the library.** C# `ComponentFactory.cs:100` (the indexer, which throws `KeyNotFoundException`). C++ `ComponentFactory.inl:84`.
   - **Minor:** it can't be reached, because `Register` writes both maps together and `TryCreate` has just found the creator.

6. **The message for an unknown abstraction never carries the value.** C# `Gaia.Core/Factories/FactorySet.cs:127-129`. C++ `cpp/Gaia.Core/Factories/FactorySet.cpp:285-287`.
   - **What differs:** the default branch runs only for a value outside the enum. For such a value `ToString(abstraction)` gives empty text ("Calls made", "Enums"). So the C++ message always reads "The value  names no conceptual abstraction, so no factory on the set builds it.", where the C# reads "The value 7 names ...".
   - **Why it matters:** "Calls made" says assert messages are the C# exception's text. `Porting::FormatInvariant(static_cast<int>(abstraction))` would print the C# text. Minor: no spec reads this message.

7. **`ForChild` makes no default sources, so the C# seed counter is not advanced.** C# `Gaia.Core/Factories/AiCreationData.cs:77-89` (a `new AiCreationData` whose initializers construct a `SystemTimeSource` and a `Xoshiro128RandomSource`). C++ `cpp/Gaia.Core/Factories/AiCreationData.cpp:136-149`.
   - **What differs:** the C++ child shares the parent's `DefaultSources` and constructs none. The C# default `Xoshiro128RandomSource()` does `Interlocked.Increment(ref _defaultSeedCount)` (`Gaia.Core/Services/Random/Xoshiro128RandomSource.cs:41-42`). So every C# `ForChild` advances the count that later default-seeded sources mix into their seed, and the C++ does not. The Port comment at `:138-139` records that the C# makes sources the setters replace, but not this side effect.
   - **Minor:** default seeds also mix in the tick count, so no deterministic result depends on it.

8. **`SpellsTheElementAsTheDocumentDoesInItsOwnThreeLines` changes the statement order.** C# `Gaia.Core.Tests/Factories/ComponentFactorySpec.cs:518-520`. C++ `cpp/Gaia.Core.Tests/Factories/ComponentFactorySpec.cpp:688-695`.
   - **What differs:** the C# goes parse, create, parse, create, parse, create. The C++ parses all three snippets first, then calls `TryCreate` three times. The Port comment explains the named locals ("since TryCreate takes it by reference"). That reason does not need the reorder: each local could be declared just before its own `TryCreate`.
   - **Minor:** the three documents are well formed, and every spelling reported comes from its node. The log and the string table end the same.

9. **A null description would crash the spec program instead of failing one test.** C# `Gaia.Core.Tests/Factories/FactorySetSpec.cs:485-487`. C++ `cpp/Gaia.Core.Tests/Factories/FactorySetSpec.cpp:741-744`.
   - **What differs:** `description->GetSlots()` dereferences a pointer that `TryGetDescription` may leave null. That would end the whole spec program. In C#, `description!.Slots` throws a `NullReferenceException` that fails only this test.
   - **Minor:** every swept name comes from the same factory's `TypeSpellings`, so the lookup always succeeds.

10. **`Enum.GetValues` is a raw walk of the names table.** C# `FactorySetSpec.cs:156` and `:556` (`Enum.GetValues<ConceptualAbstraction>()`, sorted by value). C++ `FactorySetSpec.cpp:251` and `:434`, with the Port note at `:66-67`.
    - **What differs:** the C++ walks `ConceptualAbstractionNames` in declaration order. "Calls made" ("Specifications and XML") says `Enum.GetValues` is `Porting::GetEnumValues`, which orders as .NET does.
    - **Minor:** the values are 0 to 6 in declaration order, so the walk is the same today.

11. **`region is PolygonRegionBase footprint` becomes a fixed list of two type names.** C# `FactorySetSpec.cs:654-657`. C++ `FactorySetSpec.cpp:358-363` (`"PolygonRegion"` or `"ExtrudedPolygonRegion"`).
    - **What differs:** C# checks the corners of any region derived from `PolygonRegionBase`. The C++ checks only the two named types.
    - **Minor:** those are the only two subclasses in `Gaia.Core/Regions`, so it is the same today. A later footprint region would be passed over silently.

Noted, not findings, because each is recorded under "Calls made":
- `Is.SameAs` on a description is field-by-field equality (`ComponentFactorySpec.cpp:409` and `:421`). `ReportsTheDescriptionATypeWasRegisteredWith` would therefore pass for any copy equal to `WidgetDescription`.
- `AiCreationDataSpec.StartsWithTheProperDefaults` checks the default sink by what it writes to `std::clog`, and the default sources by address.
- `LoadableStandIn` stands in for `() => loadable`.
- `Is.InstanceOf` is an exact `GetTypeName()` match, which is stricter than C#.

No findings in these pairs:
- `IAiComponent`: only the allowed port-only destructor, `GetTypeName` and protected copy are added.
- `AiCreationDataSpec`: all 3 tests port with the same assertions and expected values.

Test counts match: `ComponentFactorySpec` 35/35, `FactorySetSpec` 21/21, `AiCreationDataSpec` 3/3. No expected value changed, no test is skipped, and no number text is involved: every number printed is an int line number.

Read: Gaia.Core/Factories/IAiComponent.cs ↔ cpp/Gaia.Core/Factories/IAiComponent.h; Gaia.Core/Factories/IComponentFactory.cs ↔ cpp/Gaia.Core/Factories/IComponentFactory.h; Gaia.Core/Factories/ComponentFactory.cs ↔ cpp/Gaia.Core/Factories/ComponentFactory.h/.inl; Gaia.Core/Factories/AiCreationData.cs ↔ cpp/Gaia.Core/Factories/AiCreationData.h/.cpp; Gaia.Core/Factories/FactorySet.cs ↔ cpp/Gaia.Core/Factories/FactorySet.h/.cpp; Gaia.Core.Tests/Factories/ComponentFactorySpec.cs ↔ cpp/Gaia.Core.Tests/Factories/ComponentFactorySpec.cpp; Gaia.Core.Tests/Factories/AiCreationDataSpec.cs ↔ cpp/Gaia.Core.Tests/Factories/AiCreationDataSpec.cpp; Gaia.Core.Tests/Factories/FactorySetSpec.cs ↔ cpp/Gaia.Core.Tests/Factories/FactorySetSpec.cpp.

### Answers

#### 08: Factories: component factories, creation data, factory set
1. Fixed in 3c410ab: `TryCreate` asserts "The creator registered for X is null." where the C# calls the null creator, and refuses the element without a report rather than call an empty std::function; recorded in Calls made.
2. Fixed in 3c410ab: `TryCreate` copies the creator (through `Porting::TryGetValue`) and the description into locals, as the C# does. The `TryGetDescription` Port remark in IComponentFactory.h now says a later registration of the same name overwrites the copy in place, so a kept pointer reads the new description where a C# caller keeps the old one; Calls made says the same.
3. Recorded in 3c410ab: the Port note on `TryCreate` in ComponentFactory.h and Calls made say `component = nullptr` frees what the caller's pointer held, where the C# only drops the reference.
4. Fixed in 3c410ab: both lookups use `Porting::TryGetValue` (the pointer overload in `TryGetDescription`, the copying one for the creator, under the fixed out-local line).
5. Fixed in 3c410ab: the `.at` is a `find`, under a `// Port:` line saying it cannot miss since Register writes both maps together.
6. Fixed in 3c410ab: the default branch writes the value with `Porting::FormatInvariant(static_cast<int>(abstraction))`, under a `// Port:` line; recorded in Calls made.
7. Recorded in 3c410ab: the `ForChild` Port comment and Calls made ("AiCreationData") say the C++ does not advance the count of default-seeded sources each C# ForChild advances, and that no deterministic result reads it.
8. Fixed in 3c410ab: `SpellsTheElementAsTheDocumentDoesInItsOwnThreeLines` parses and creates each snippet in turn, each creation data declared just before its TryCreate.
9. Fixed in 3c410ab: `RefusesASecondChildInEverySlotThatTakesOne` `REQUIRE`s the description before reading its slots (the C# `description!` throws there, ending the test inside Assert.Multiple), under a `// Port only:` line.
10. Fixed in 3c410ab: both walks use `Porting::GetEnumValues(DescribeEnumeration(ConceptualAbstraction{}))`, and the fixture's Port line says so.
11. Fixed in 3c410ab: a port-only internal virtual `RegionBase::AsPolygonRegionBase()` (null in the base, `this` in `PolygonRegionBase`, final) stands in for `region is PolygonRegionBase footprint`, in the form of `AsSubreasonerAction`; listed under "Type tests" in Calls made. This touches RegionBase.h/.cpp and PolygonRegionBase.h/.cpp, which are the regions slice's files (small additions at the end of each class).

## Group 09

### Findings

### The loader and the loading spec helpers

None of the nine C++ files existed at `dce4a3f`, so each pair was read whole.

1. **A load frees the brain the caller already held.** C# `Gaia.Core/Factories/GaiaLoader.cs:145` and `:188` (`brain = null;`). C++ `cpp/Gaia.Core/Factories/GaiaLoader.cpp:108` and `:131` (`brain = nullptr;` on a `std::unique_ptr<Brain>&`).
   - In C#, setting the `out` to null only clears the caller's variable. The old brain lives on while anything else names it, such as `Actor.Brain`, even if the load then fails.
   - In C++, the first statement destroys the old brain. A host that swaps a character's brain in place, which is the case the `brainBlackboard` parameter is documented for, would reuse the same holder. That host is left with `Actor::GetBrain()` and any other pointer to the old brain dangling. If the load fails, the character has no brain at all.
   - The old brain's blackboard is safe: `GetBlackboardShare()` is copied into the by-value parameter before the reset.
   - The new `<remarks>` on both `TryLoadBrain` (`GaiaLoader.h:152-156`, `:191-195`) say the caller owns the brain handed out. They do not say that a brain already held in `brain` is freed.

2. **The loader-made monitor (and derived source) die with the brain, where C# lets a holder keep them.** C# `GaiaLoader.cs:224` (`loaded.Monitor = new BrainMonitor(settings)`). C++ `GaiaLoader.cpp:178` (`SetOwnedMonitor`), with `Brain.h:202`.
   - In C#, a host that keeps `brain.Monitor`, for example to write the decision history after the character is removed, keeps the monitor and its history alive.
   - In C++, the pointer from `GetMonitor()` dangles once the brain is destroyed. The same goes for a source reached through `DualUtilityReasoner::GetRandomSource()`.
   - Calls made ("The brain owns what the loader makes for it") says "nothing else outlives the brain to own them". That is not true of a held monitor.
   - `Brain::GetMonitor`'s doc comment gives no warning. Ownership is otherwise as recorded.

3. **A port-only comment names a member that does not exist.** C++ `GaiaLoader.h:222` says "the sink LogSink starts at". `GaiaLoader` has no `LogSink`. The C# is `_logSink = logSink ?? new TraceLogSink()` (`GaiaLoader.cs:74`). The wording was copied from `Brain.h`. Minor.

4. **Fixture members the loader points at are declared after it.** C++ `cpp/Gaia.Core.Tests/Factories/GaiaLoaderSpec.cpp:89-95`: `_master` and `_factories` come after `_loader`, so they are destroyed before the loader that holds their addresses. Calls made ("Owned objects a test hands over") puts such a member before the object. This is harmless today because `~GaiaLoader` reads neither. Minor.

5. **`SeedOf`'s comments no longer match the C++.** C# `GaiaLoaderSpec.cs:419`. C++ `GaiaLoaderSpec.cpp:99-100`.
   - The kept remark "A brain holds no source of its own" is false in C++. The brain owns the derived source (`Brain::_ownedRandomSource`, through `SetOwnedRandomSource`). `PORTING_COMMENTS.md` does not list this.
   - The added `// Port:` line says the casts are made safe by "the loads above them", but this helper has no loads above it.
   - Minor.

6. **Null dereferences where the C# fails one test.** C++ `GaiaLoaderSpec.cpp:307`, `:309`, `:356`, `:358`, `:361-362`, `:383`, `:385`, `:421-428`, `:430`, `:452-456`.
   - These lines use `*root`, `first->`, `second->`, `brain->`, `*asterLoadedFirst`, `*firstBrain` and similar with no check.
   - The C# (`root!`, `first!.RootReasoner!`, `SeedOf(asterLoadedFirst!)`) throws a `NullReferenceException` and fails that one test. The C++ has undefined behavior and ends the whole spec run.
   - Calls made checks the pointer only for reads inside an assertion. These reads are outside any assertion, and a `REQUIRE` before each would match NUnit.
   - This only matters when a load fails. Minor.

7. **`ParseForLoad` dereferences a refused root at once, and its remark misstates the C#.** C# `LoadingSpecHelpers.cs:19` with `Gaia.Core/Factories/AiCreationData.cs:32-36`. C++ `cpp/Gaia.Core.Tests/Helpers/LoadingSpecHelpers.cpp:20`, remark at `LoadingSpecHelpers.h:38-39`.
   - The C++ does `AiCreationData creationData(*root, *factories)` with no check, which is undefined behavior if the reader refused the snippet.
   - The remark says the C# "null root fails at once". It does not: the C# `AiCreationData` constructor stores the null without a check. The C# fails later, at the first `Node` read inside the spec's `Init` or `TryCreate`, failing only that test.
   - Minor (a spec mistake only), but the remark is inaccurate.

8. **`LoadableComponent` departs from the recorded form for auto-properties.** C# `Gaia.Core.Tests/Helpers/LoadableComponent.cs:9`, `:12`, `:17-18`. C++ `cpp/Gaia.Core.Tests/Helpers/LoadableComponent.h:13-16`, `LoadableComponent.cpp:17-18`.
   - The backing fields sit at the top of the class under "Backing fields of the auto-properties below." Calls made ("Auto-property backing fields") puts them in a `private:` block at the end, under "...above."
   - The C# `private set` setters are not declared, so `Init` writes the fields directly (`_initCount++` where the C# writes `InitCount++` through the setter). Elsewhere the port keeps private setters, such as `SetToleranceAlongAxes` and `Brain::SetIsEnabled`.
   - Minor; nothing observable changes.

9. **Two random draws are compared in an unspecified order.** C# `GaiaLoaderSpec.cs:323`. C++ `GaiaLoaderSpec.cpp:369`: `firstReasoner...NextFloat() != secondReasoner...NextFloat()`. C# draws the first source, then the second; C++ leaves the order of the operands of `!=` open. The two sources are independent, so the compared values are the same either way. Minor; nothing observable changes.

10. **Ownership audit: no other way for a loaded brain to outlive what it points at.**
    - **Derived source.** It is made before the root-name check, so the master draw is spent on a refused root, as in C#. It is held in `derivedSource`, then moved into the brain before `Init`. `_ownedRandomSource` is declared before `_rootReasoner` (`Brain.h:206`, `:212`), so every reader is freed first. On refusal it is freed with the local or the brain, and nothing keeps it.
    - **Monitor.** `_ownedMonitor` is declared before `_rootReasoner`, so the reasoner monitors it owns outlive the reasoners that name them. `SetOwnedMonitor` keeps the previous monitor until the new one is attached. Neither monitor class points back at the brain.
    - **Master source.** `_defaultRandomSource` is owned by the loader and never handed to a brain (`DeriveBrainSource` only draws from it or derives from it), so a brain may outlive its loader.
    - **Blackboard.** It is held through a `shared_ptr` and set before `Init`, so components bind to the final blackboard.
    - **Default sources.** The creation data's default sources are shared into `Brain::_defaultSources`.
    - **Parsed tree.** In the text overload the parsed root dies at return. No library class stores a node, creation data, factory or description pointer beyond the load. Only `AiCreationData` and `GaiaLoader` hold them, plus static inline slot descriptions. No component member is a view into node text.
    - **Default sink.** The loader's default sink is a static, so `AiStringTable` cannot dangle through it.
    - **Game-owned objects.** The factories, time source, game sink, world blackboard, actor and any source the game hands in belong to the game, and the new remarks say so.
    - **Specs.** In every `GaiaLoaderSpec` test the brains are declared after the actors, sources, sinks and loaders they point at. The fixture destructor puts the string table's sink back.
    - Everything else in `GaiaLoader` matches the C# statement by statement: member order, the order of the creation-data setters, conditions, messages, the `FaultPolicy` lines marked `// Not in C++:`, and `diagnostics ?? Diagnostics`.
    - `GaiaLoaderSpec` ports all 17 tests but one. The skipped `SetsItsFaultPolicyOnEveryBrainItLoads` is allowed. No expected value is changed. `Is.SameAs` on settings becomes `IsSameSettings`, per Calls made.
    - Nothing found in `UnloadableComponent`.

Read: `Gaia.Core/Factories/GaiaLoader` (.cs / .h, .cpp); `Gaia.Core.Tests/Factories/GaiaLoaderSpec` (.cs / .cpp); `Gaia.Core.Tests/Helpers/LoadableComponent` (.cs / .h, .cpp); `Gaia.Core.Tests/Helpers/UnloadableComponent` (.cs / .h, .cpp); `Gaia.Core.Tests/Helpers/LoadingSpecHelpers` (.cs / .h, .cpp). For declarations only: `Brains/Brain.h/.cpp`, `Services/Diagnostics/BrainMonitor`, `ReasonerMonitor.h`, `ReasonerBase`, `IRandomSource.h`, `TraceLogSink.h`, `FactorySet.h`, `AiCreationData.cs/.h`, `MonitorSettings.cs`, `ComponentFactory.inl`.

### Answers

#### 09: The loader and the loading spec helpers
1. Recorded in 3c410ab: both `TryLoadBrain` remarks say a brain the caller's pointer already holds is freed at the start, whether or not the load succeeds, and that a host swapping a brain loads into a new pointer; Calls made has a new entry beside "The brain owns what the loader makes for it".
2. Recorded in 3c410ab: `Brain::GetMonitor`'s remarks gain a Port paragraph that a loader-made monitor is freed with the brain, so a kept pointer is read (and its history written) only while the brain lives; Calls made no longer says nothing else outlives the brain, and names the monitor and the derived source; PORTING_COMMENTS.md row added.
3. Fixed in 3c410ab: the comment names `_logSink`, the member the default sink stands in for, instead of a non-existent LogSink.
4. Fixed in 3c410ab: `_master`, `_factories` and the standing sink are declared before `_loader`, with the Port only line saying why.
5. Fixed in 3c410ab: the remark says "A brain hands out no source of its own" (listed in PORTING_COMMENTS.md), and the Port line says the casts are static since the port has no RTTI and each test hands SeedOf a brain loaded over a DualUtility reasoner with a derived Xoshiro128 source.
6. Fixed in 3c410ab: each test that reads through `root`, a loaded brain or its root reasoner outside an assertion now `REQUIRE`s it first, under a `// Port only:` line (LoadsManyBrainsFromOneParsedTree, GivesEachBrainAStreamOfItsOwn, ScriptsABrainThroughASourceHandedToItsLoad, GivesANamedBrainTheSameStreamInAnyLoadOrder, GivesUnnamedActorsBrainsStreamsOfTheirOwn); listed under "Differences the audit reports, explained".
7. Fixed in 3c410ab: `ParseForLoad` `REQUIRE`s the root under a `// Port only:` line, and its remark (and the PORTING_COMMENTS.md row) now says the C# stores the null root and fails the test at the first read through it.
8. Fixed in 3c410ab: `LoadableComponent` declares the C# private setters, `Init` writes through them (`SetInitCount(GetInitCount() + 1)`, as SphereRegionSpec's CountingTarget does), and the backing fields sit in a `private:` block at the end under "Backing fields of the auto-properties above."
9. Fixed in 3c410ab: the two draws are taken into locals in the C# order before the check, under a `// Port:` line.
10. Not a defect: an ownership audit that found nothing beyond findings 1 and 2.

## Group 10

### Findings

### Reasoner base and dual utility

All five C++ files existed at `dce4a3f`, so this covers only what changed since then. That is: in `ReasonerBase`, `OptionSlot`, `Monitor`, `Init`, `OnInit`, `LoadOptions`, `WarnWhenAnEarlierOptionSharesTheName`, the `IAiComponent` base, the const `GetMutableOptions` overload, the access-line changes and the `OnCycle` call in `Update`; in `DualUtilityReasoner`, the StaticFields, `OnInit` and `GetTypeName`; and the six spec tests the pilot skipped.

1. **Spec helper not used as the notes say (minor).** C# `Gaia.Core.Tests/Reasoners/DualUtilityReasonerSpec.cs:417` (`Has.One.Contains(...)`). C++ `cpp/Gaia.Core.Tests/Reasoners/DualUtilityReasonerSpec.cpp:477`. `cpp/PORTING.md:343` says `Has.One` becomes `CountContaining(...) == 1` in `DualUtilityReasonerSpec.WarnsOnceWhenItHoldsMoreOptionsThanItsMonitorRecords`. The C++ test writes an inline `std::count_if` with `find` instead. `CountContaining` exists only in `ReasonerMonitorSpec.cpp`. The check is equivalent: exactly one entry contains the text. So nothing observable changes, but the recorded note does not match the code.

2. **`SetRandomSource`'s Port remark no longer always holds (minor).** C# `Gaia.Core/Reasoners/DualUtilityReasoner.cs:27,46`. C++ `cpp/Gaia.Core/Reasoners/DualUtilityReasoner.h:46` and `cpp/Gaia.Core/Reasoners/DualUtilityReasoner.cpp:85`. The setter's remark says "Port: the game owns the source, and keeps it alive longer than the reasoner." `OnInit`, newly ported, now calls `SetRandomSource(creationData.GetRandomSource())`. Unless the loader set its own source, that is the `Xoshiro128RandomSource` in the creation data's shared `DefaultSources`. The library owns that source, not the game, and it stays alive only while a copy of the creation data or a brain's share of it lives. This matches the "Calls made" entries on default sources, so it is not a defect. But the remark now describes only the hand-set case.

3. **Locals in two new tests are destroyed while the fixture's reasoner still points at them (minor).** C# `DualUtilityReasonerSpec.cs:370-376,412`. C++ `DualUtilityReasonerSpec.cpp:430,436,471`. In `RecordsEachCyclesDecisionWhenAMonitorIsAttached`, the `ReasonerMonitor monitor` and the `FixedRandomSource threeQuartersRoll` are test locals. In `WarnsOnceWhenItHoldsMoreOptionsThanItsMonitorRecords`, the `monitor` the C# makes inline with `new` is a test local too. The reasoner is a fixture member and outlives all of them. So `_monitor` and `_randomSource` point at dead objects from the end of the test until the fixture is destroyed. Nothing reads them in that window: teardown only destroys the reasoner, and neither destructor touches the monitor or the source. The pilot's tests do the same with their roll locals. The "Calls made" rule says such a local is "declared before the object", which a fixture-owned reasoner cannot satisfy, and there is no `// Port:` line saying so for the inline-made monitor.

No other differences. Checked and found faithful to the C#:
- **`ReasonerBase`:** statement order in `Init`, `OnInit` and `LoadOptions`. The log sink and channel are set before the loop. Child creation data and the option are named locals, and `TryCreate` failure returns false with earlier options kept. The duplicate-name warning keeps its guard, loop, message text and early return. The monitor call sits between `Think` and `Act`. Doc comments are word for word. Members are in C# order and access matches, with `Init` `final` per "Calls made".
- **`DualUtilityReasoner`:** StaticFields in C# order. `OptionSlot()` is reached through a function and no other file's static is read directly. `OnInit` sets the random source before reading the attribute. Out locals are marked. The range check, the `TryGetString` and `ReportMalformed` call, and the return values match. `Think` and `GetWeightedRandomOption` are unchanged since the pilot.
- **Spec:** 20 tests against 20, in C# order. All six newly ported tests keep every assertion and expected value, and no number-text loosening is used. Loading tests hold the parsed snippet before the reasoner, so the reasoner is destroyed first.

Read: `Gaia.Core/Reasoners/ReasonerBase` (.cs / .h, .cpp), `Gaia.Core/Reasoners/DualUtilityReasoner` (.cs / .h, .cpp), `Gaia.Core.Tests/Reasoners/DualUtilityReasonerSpec` (.cs / .cpp), each read whole and reported on the diff since `dce4a3f`.

### Answers

#### 10: Reasoner base and dual utility
1. Fixed in 3c410ab: `WarnsOnceWhenItHoldsMoreOptionsThanItsMonitorRecords` uses a port-only fixture helper `CountContaining(...) == 1`, as Calls made and the audit note say.
2. Fixed in 3c410ab: `DualUtilityReasoner::SetRandomSource`'s Port remark now says the source is the game's, or the one Init sets from the creation data (a source the loader made for the brain, which the brain owns, or the creation data's default, which lives while a copy of that data or the brain loaded with it lives); PORTING_COMMENTS.md row updated.
3. Fixed in 3c410ab: the monitor and the 0.75 roll of the two new tests are port-only fixture members `_monitor` and `_threeQuartersRoll`, declared before `_dualUtilityReasoner`; `monitor` keeps its C# name as a reference. The pilot's tests with roll locals (middleRoll, highRoll, seededSource and the like), which the finding names only as context, are unchanged: nothing reads them after the test body.

## Group 11

### Findings

### Rule-based and sequence reasoners

No findings. None of the six C++ files existed at `dce4a3f` (`git cat-file -e` failed for each), so I read every pair whole.

- **`Gaia.Core/Reasoners/RuleBasedReasoner`** (`.cs` / `.h`, `.cpp`): nothing found. The members are in the C# order: `Description` (StaticFields form, per "Calls made"), then `Think`. The port-only constructor and `GetTypeName` are marked and allowed by "Calls made". `Think` matches statement for statement: the first `IsValid()` option in `MutableOptions` order, `break`, then `SelectOption(chosenOption)`. It allocates nothing in the cycle. The doc comments match. No `PORTING_COMMENTS.md` entry is needed, and none exists.
- **`Gaia.Core/Reasoners/SequenceReasoner`** (`.cs` / `.h`, `.cpp`): nothing found. The C++ keeps the members in the C# order: `Description`, `_currentIndex`, `IsDone`, `IsSelectionDone` (internal, under `// Internal to the library.` as in `ReasonerBase.h`), `OnEnable`, `Think`. `IsDone` reads the const `GetMutableOptions()` overload, which "Calls made" records. `Think` is the same, condition by condition:
  - the early return when the selected option is not done;
  - the `do`/`while`, which increments only when something is selected;
  - the bounds test, which selects null at the end;
  - the loop condition `SelectedOption is { IsDone: true }`, written as `!= nullptr && ->IsDone()`.
  
  The C++ keeps every inline comment word for word at the same spot, and nothing allocates. I checked the case where `Clear` runs while an option is selected (the option kept by `_clearedSelectedOption`). `Think` follows the same path as the C#, and every read of `GetSelectedOption()` comes after the `SelectOption` call, so nothing dangles.
- **`Gaia.Core.Tests/Reasoners/RuleBasedReasonerSpec`** (`.cs` / `.cpp`): nothing found. It has 15 tests in C# and 15 in C++, with nothing skipped. The assertion count is the same in every test, and every expected list and log string is unchanged. No number text is involved. The set-up order is the same, including `Enable` before `AddOption`. The fixture pointers and the moved `_instantlyDoneAction` are marked `// Port:`. `DisableRecordingReasoner` sits inside the fixture above the tests, which the "Fixture helpers" call allows. It is `final` for `sealed`. I checked lifetimes: the fixture members are destroyed in reverse order, so `_executed` and `_logSink` outlive the reasoner and the actions. `timeSource` and `parsed` are declared before the reasoners that read them. `SelectedOption!.Name` is checked through the pointer in the same check, as "Calls made" says. The raw-string XML snippets are byte-identical, line numbers included.
- **`Gaia.Core.Tests/Reasoners/SequenceReasonerSpec`** (`.cs` / `.cpp`): nothing found. It has 11 tests in C# and 11 in C++, with nothing skipped. The assertions and expected values are the same, with no number text. `RunTheWholeSequence` keeps its statement order. The port-only `GetRange` helper stands in for `List.GetRange` and is used with the same arguments, after the same `Update` calls. `countAfterFinishing` stays an `int`. In `HoldsItsStepThroughATransientVeto` the construction order is the C# order. `nested` is not used after the move. `ownedNestedGate`/`nestedGate` follow the `owned<Name>` call, and the gate stays alive through `sequence` for the whole test. `Has.None.EqualTo` is `std::none_of` and `Count(...) == 2` is `std::count_if(...) == 2`.

Read: `Gaia.Core/Reasoners/RuleBasedReasoner` (.cs / .h, .cpp), `Gaia.Core/Reasoners/SequenceReasoner` (.cs / .h, .cpp), `Gaia.Core.Tests/Reasoners/RuleBasedReasonerSpec` (.cs / .cpp), `Gaia.Core.Tests/Reasoners/SequenceReasonerSpec` (.cs / .cpp); plus declarations checked in `ReasonerBase.h/.cs`, `DualUtilityReasoner.h`, `Helpers/RecordAction`, `Helpers/StubOption.h`, `Helpers/OwnedList.h`, and the spec table rows for both specs (15/15, 11/11, none skipped).

### Answers

#### 11: Rule-based and sequence reasoners
No findings, so nothing to fix.

## Group 12

### Findings

### Regions: bases and polygons

None of these C++ files existed at `dce4a3f`, so I read each pair in full.

1. **Library: a region loaded outside a brain can be left pointing at a freed random source.** C#: `Gaia.Core/Regions/RegionBase.cs:206` (`RandomSource = creationData.RandomSource;`). C++: `cpp/Gaia.Core/Regions/RegionBase.cpp:192` (`SetRandomSource(creationData.GetRandomSource());`). When nothing sets a source on the creation data, `GetRandomSource()` points into the data's `DefaultSources`. That object is held by a `shared_ptr` in the data and its `ForChild` copies (`cpp/Gaia.Core/Factories/AiCreationData.cpp:42-53,140`). The only thing outside the data that keeps a share is `Brain` (`Brain.cpp:168`). So a region loaded through `Init`, or through `Factories.Regions.TryCreate`, with creation data that is not part of a brain load keeps a plain pointer that dangles once the last copy of the data is freed. After that, `TryGetRandomPosition`, `TryRejectionSample` and `TryGetRandomFootprintPoint` read freed memory. In C# the garbage collector keeps the source alive. "Calls made" covers only the brain ("Init also keeps in the brain a share..."), not a region loaded on its own. Today this can only happen through the internal `AiCreationData` constructor, since `GaiaLoader` loads only brains. Every spec in this group frees the region before the data: in `PolygonRegionSpec.LoadsItsCornersFromCornerElements`, `loaded` is declared after `parsed`. So nothing fails now, and the memory checkers would not see it. Latent, but it is a lifetime that can dangle and that the rules do not record.

2. **Spec: an inline source becomes an unmarked local declared after the object that points at it.** C#: `Gaia.Core.Tests/Regions/PolygonRegionSpec.cs:414` (`_polygon.RandomSource = new FixedRandomSource(0.9f);`). C++: `cpp/Gaia.Core.Tests/Regions/PolygonRegionSpec.cpp:443-444` (`FixedRandomSource highRoll(0.9f); _polygon->SetRandomSource(highRoll);`). The local `highRoll` has no C# twin and no `// Port only:` line. `SectorRegionSpec` marks the same pattern ("Port only: the source the C# makes with new in the initializer...") and lists it in `PORTING_COMMENTS.md`. "Calls made" also says such a source is "a named local or a port-only fixture member declared before the object". Here it is declared after the fixture's `_polygon`, so `_polygon` holds a dangling pointer from the end of the test body until the fixture is destroyed. Nothing reads through it in that window. Minor.

3. **Spec: `[TestCase]` rows run on one fixture without the set-up again.** C#: `Gaia.Core.Tests/Regions/PolygonRegionSpec.cs:252-272` and `Gaia.Core.Tests/Regions/ExtrudedPolygonRegionSpec.cs:124-142`. C++: `cpp/Gaia.Core.Tests/Regions/PolygonRegionSpec.cpp:274-307` and `cpp/Gaia.Core.Tests/Regions/ExtrudedPolygonRegionSpec.cpp:133-164`. NUnit runs `BuildRegion` before each row. The C++ loop runs all three rows on the same `_polygon` or `_extrudedPolygon` and does not call `BuildRegion()` again. That departs from the recorded call: "Where a row reads the fixture, ... first calls the fixture's set-up again ... as NUnit runs `[SetUp]` before each row". The results do not change: each row sets the rotation and the scale it reads, `SetScale` resets both tolerances, and `IsInRegion` draws nothing. Minor.

4. **Spec: an inline comment moved below added lines.** C#: `Gaia.Core.Tests/Regions/PolygonRegionSpec.cs:257-258`, the method's first line ("A distance from an edge mixes the plane's two axes..."). C++: `cpp/Gaia.Core.Tests/Regions/PolygonRegionSpec.cpp:294-295`, which is inside the row loop after the port-only row locals and the `CAPTURE`s. It still comes before the same statements, so it is still true of its code. Minor.

Pairs with nothing to report:
- `RegionBase` (`.cs` / `.h` + `.cpp`): no findings beyond item 1. Members are in the C# order, and the statements of `Init`, `LoadOriginTarget`, `IsInRegion`, `TryGetRandomPosition`, `TryRejectionSample`, `TryGetWorldTransform`, `TolerancesFor` and `ToleranceAlong` match. `world = default` is `Transform()`, which is all zeros. `MathF.Max` is `Porting::Max`. The error message has the same words. Every added comment is listed in `PORTING_COMMENTS.md` or covered by "Calls made" (`final` on `Init`, the builder moved out of the chain, the child's creation data as a named local).
- `PlanarRegionBase`: nothing found.
- `PolygonRegionBase`: nothing found. `CornerDescription` is the recorded port-only StaticFields member. The two random draws are taken into locals in C# order, as recorded. The chained `!=` is parenthesized as recorded. `Math.Clamp` is `std::clamp`, which gives the same result for NaN. The `int` counters and the comments are kept.
- `PolygonRegion`: nothing found.
- `ExtrudedPolygonRegion`: nothing found.
- `RegionSpecHelpers`: nothing found. `AwkwardTurn` as a function and the deleted constructor are both listed. The asserts outside `Assert.Multiple` are `CHECK`, which is right under the `REQUIRE` rule because nothing would crash after a failure. `IsWithin` matches `Within`.
- `PolygonRegionSpec`: only items 2–4. There are 23 of 23 tests, in order, and every expected value is unchanged, including `firstGuess` 5.3889074 and the "fewer than 3 Corner elements" entry. `MathF.BitIncrement` is `std::nextafter` toward infinity, and `Is.InRange` is checked inclusively.
- `ExtrudedPolygonRegionSpec`: only item 3. There are 12 of 12 tests, in order, and every expected value is unchanged.

No allocation in a steady path, no exceptions, RTTI or `min`/`max` names, and no static that reads another file's static at start-up in any of these files.

Read: RegionBase, PlanarRegionBase, PolygonRegionBase, PolygonRegion, ExtrudedPolygonRegion (Gaia.Core/Regions); RegionSpecHelpers, PolygonRegionSpec, ExtrudedPolygonRegionSpec (Gaia.Core.Tests/Regions).

### Answers

#### 12: Regions: bases and polygons (finding 1 only)
1. Recorded in 3c410ab: the same Calls made entry as 01-3 names regions; `RegionBase::SetRandomSource`'s Port remark now says the source is the game's, or the one Init sets from the creation data (a source the loader made for the brain, which the brain owns, or the creation data's default, which lives while a copy of that creation data or the brain loaded with it lives); PORTING_COMMENTS.md row updated.

#### 12: Regions: bases and polygons
1. Recorded on branch fix-lib.
2. Fixed in 4ab6be3: the 0.9 source in `ReportsNoPositionWhenEveryGuessMisses` is a port-only fixture member `_highRoll`, declared before `_polygon`, with `// Port only:` lines and a PORTING_COMMENTS.md row, as in SectorRegionSpec.
3. Fixed in 4ab6be3: each row of `PolygonRegionSpec` and `ExtrudedPolygonRegionSpec` calls `BuildRegion()` first, and so does every other `[TestCase]` row loop in the region specs (15 tests in 10 files). Each loop's `// Port:` line says so, and PORTING_COMMENTS.md has a row.
4. Not a defect: the row locals and `CAPTURE`s stand for the C# method's parameter list, which comes before the method body in C# too. The comment is still the first line of the ported body, directly before the same statements. The new `BuildRegion()` call also comes before it, as the C# `[SetUp]` does.

## Group 13

### Findings

### Regions: box, rectangle, circle, cylinder

None of the eight C++ files existed at `dce4a3f`, so each pair was read whole.

1. **Rows of a `[TestCase]` test do not run the set-up again.** The C++ does not do what "Calls made" says it does.
   - Where: `BoxRegionSpec.HoldsItsFacesWithinAMillimeterInTheWorldAtAnyScale` (C# `Gaia.Core.Tests/Regions/BoxRegionSpec.cs:83-107`, C++ `cpp/Gaia.Core.Tests/Regions/BoxRegionSpec.cpp:104-141`) and `HoldsAPositionExactlyTheTolerancePastAFace` (C# 109-122, C++ 143-172). `RectangleRegionSpec.HoldsAPositionExactlyTheTolerancePastAnEdge` (C# 94-104, C++ 115-139) and `HoldsItsEdgesWithinAMillimeterInTheWorldAtAnyScale` (C# 106-129, C++ 141-177). `CircleRegionSpec.HoldsItsEdgeWithinAMillimeterInTheWorldAtAnyScale` (C# 109-127, C++ 129-160). `CylinderRegionSpec.HoldsAPositionExactlyTheTolerancePastItsSideOrAnEnd` (C# 107-119, C++ 126-152) and `HoldsItsSurfaceWithinAMillimeterInTheWorldAtAnyScale` (C# 121-142, C++ 154-188).
   - What differs: each of these tests reads the fixture's region, and most of them write to it (`SetRotation`, `SetScale`, `SetOrigin`). NUnit runs `[SetUp] BuildRegion` before each row. The C++ loops over the rows in one fixture and never calls `BuildRegion()`, so every row after the first starts from the region the previous row left behind. "Calls made" > "Specs" > "`[TestCase]` rows" says: "Where a row reads the fixture, the lambda first calls the fixture's set-up again".
   - Why it matters: minor here, with no visible effect. Every row sets the same members to its own values. The helpers these rows call (`AssertItHoldsHalfAMillimeterOut...`) do not change the region or draw from its random source. `AssertItsBoundaryHoldsFarFromTheWorldsOrigin`, the only helper that changes the region, is not called from a row. A later edit that adds a row-dependent change or a random pick would see leftover state that the C# never sees.

2. **The marker on the `out RegionBase? loaded` local differs from the recorded form.**
   - Where: C++ `BoxRegionSpec.cpp:274, 292`, `RectangleRegionSpec.cpp:297`, `CircleRegionSpec.cpp:341, 382` and `CylinderRegionSpec.cpp:311`. The C# lines are `BoxRegionSpec.cs:229, 247`, `RectangleRegionSpec.cs:268`, `CircleRegionSpec.cs:323, 368` and `CylinderRegionSpec.cs:279`.
   - What differs: these lines read `// Port: the region the C# declares inside the call as out RegionBase? loaded.`. Every other `out` local in the same files uses the form "Calls made" records: `// Port only: the local the C# declares inside the call as out <Type> <name>.`
   - Why it matters: minor. The code is right. But the audit scripts read `// Port only` and `// Port:` differently, so one kind of statement carries two markers.

**Library pairs:** `BoxRegion`, `RectangleRegion`, `CircleRegion` and `CylinderRegion` (`.h`/`.cpp` against `.cs`): nothing found. Specifically:
- Member order, the StaticFields order (Builder, then attributes, then Description) and every doc comment match the C#.
- Each setter repeats only its property's summary.
- Each `MathF.Abs` is `std::fabs`, and each condition and its order of arithmetic is unchanged.
- In `CylinderRegion.OnInit`, the `||` still short-circuits as in the C#.
- The `out` locals and `out _` locals are marked as "Calls made" describes.
- In `RectangleRegion::TryGetRandomLocalPosition`, the two random picks are taken into locals X first, then Y. This matches C#'s left-to-right argument order, and the `Port:` comment for it is listed in `PORTING_COMMENTS.md`.
- In `CylinderRegion`, the disc pick still comes before the height pick.
- Nothing allocates in `IsInShape` or in the random pick. There is no exception, RTTI or clashing name.

**Spec pairs:** apart from findings 1 and 2, nothing found.
- Test counts: Box 14/14, Rectangle 17/17, Circle 19/19, Cylinder 15/15. No test is skipped.
- Every assertion and expected value is unchanged. No number text appears in an expected value.
- `loaded?.X, Is.True/False` becomes a null-guarded check that fails on null, as NUnit does.
- `Is.InstanceOf` becomes `GetTypeName()`, as "Calls made" says.
- The raw strings keep their text and line numbers.
- Lifetimes are safe: the random source is declared before the region, and the parsed snippet before the loaded region.

Read: BoxRegion, RectangleRegion, CircleRegion, CylinderRegion (C# `.cs` against C++ `.h`/`.cpp`); BoxRegionSpec, RectangleRegionSpec, CircleRegionSpec, CylinderRegionSpec (C# against C++ `.cpp`).

### Answers

#### 13: Regions: box, rectangle, circle, cylinder
1. Fixed in 4ab6be3: all seven row loops in Box, Rectangle, Circle and Cylinder RegionSpec now call `BuildRegion()` before each row, as do all the other region specs' row loops. Each loop's `// Port:` line says so.
2. Fixed in 4ab6be3: every `out RegionBase? loaded` (and `created`) local in the region specs now carries the recorded form, `// Port only: the local the C# declares inside the call as out RegionBase? loaded.`. The same change covers Sphere, Sector, Polygon, ConvexHull and RegionLoading, and DescriptionSpec's `out SpecificationNode? root`.

## Group 14

### Findings

### Regions: sphere, capsule, sector

None of the six C++ files existed at `dce4a3f`, so each pair was read whole. The three library pairs match their C# member by member and statement by statement. The three spec pairs have two minor findings, both in how the specs are written. Neither changes what any assertion tests.

1. **SphereRegionSpec, `ReportsNoPositionWhenEveryGuessMisses`.** C#: `Gaia.Core.Tests/Regions/SphereRegionSpec.cs:238`. C++: `cpp/Gaia.Core.Tests/Regions/SphereRegionSpec.cpp:349-350`.
   - **What the C# does:** `_sphere.RandomSource = new FixedRandomSource(0f);`
   - **What the C++ does:** it makes a stack local, `FixedRandomSource zeroRoll(0.0f);`, inside the test body and points the fixture's `_sphere` at it.
   - **Lifetime:** `zeroRoll` dies when the test body ends. `_sphere` dies later, in the fixture's destructor, so the sphere holds a dangling `_randomSource` pointer in between. Nothing reads it in that window: `RegionBase`'s destructor does not touch the source. So the run is not affected.
   - **Rule breached:** "Calls made" (Specs, "Owned objects a test hands over") says a source the C# makes inline, which the object under test only refers to, is "a named local or a port-only fixture member declared before the object". Here it is declared after the object.
   - **Missing marker:** the local has no `// Port only:` line, and `PORTING_COMMENTS.md` has no row for it. `SectorRegionSpec` marks its equivalent source on both counts (C++ :59-61 and :336-338).
   - Minor. `PolygonRegionSpec.cpp:443` (`highRoll`, outside this group) follows the same pattern.

2. **`[TestCase]` rows reuse one fixture without running set-up again.** Each test below loops over its rows inside one doctest case. NUnit runs `[SetUp]` (`BuildRegion`) before each row. The C++ calls `BuildRegion()` only once, in the fixture constructor. "Calls made" (Specs, "`[TestCase]` rows") says: "Where a row reads the fixture, the lambda first calls the fixture's set-up again". These rows read and change the fixture's region:
   - `SphereRegionSpec.HoldsItsSurfaceWithinAMillimeterInTheWorldAtAnyScale`: C# :110-128, C++ :195-226. Sets Rotation and Scale.
   - `SphereRegionSpec.HoldsItsSurfaceWithinAMillimeterAlongWhicheverAxisIsScaledLeast`: C# :130-153, C++ :228-268. Sets Rotation and Scale.
   - `CapsuleRegionSpec.HoldsItsTipsWithinAMillimeterInTheWorldAtAnyScale`: C# :117-135, C++ :125-156. Sets Rotation and Scale.
   - `SectorRegionSpec.HoldsItsBoundaryWithinAMillimeterInTheWorldAtAnyScale`: C# :234-261, C++ :278-318. Sets Range, Rotation and Scale.

   `SectorRegionSpec.HoldsAPositionExactlyTheTolerancePastItsArcOrAFace` (C# :221-232, C++ :249-276) reads the fixture but changes nothing.

   **Why it changes nothing today:** each row sets every property it touches. `AssertItHoldsHalfAMillimeterOutInTheWorldButNotTwo` changes nothing (`RegionSpecHelpers.cs:101`). So a later row starts from the same state a fresh fixture would give it. Minor, but it does not follow the recorded call. It would matter if a row were added that changes something only some rows set.

**Pairs with nothing to report:**
- `SphereRegion` (.cs / .h / .cpp)
- `CapsuleRegion` (.cs / .h / .cpp). `Math.Clamp` → `std::clamp` and `MathF.Max` → `Porting::Max` agree for NaN and signed zeros here, and `-segmentReach <= segmentReach` always holds.
- `SectorRegion` (.cs / .h / .cpp). Checked the order of the three random draws, the cosine and sine of the half angle in the `Angle` setter, the `TryGetString` locals before `ReportMalformed`, and the `const` on `IsNearAStraightSide` (allowed by Calls made).
- `CapsuleRegionSpec`, apart from finding 2.
- `SectorRegionSpec`, apart from finding 2.

Across all three spec pairs:
- Test counts match: 24/24, 14/14, 16/16.
- No assertion was weakened and no expected value changed.
- The specs check no number text.
- No test is skipped.

Read: Gaia.Core/Regions/SphereRegion.cs ↔ cpp/Gaia.Core/Regions/SphereRegion.h/.cpp; Gaia.Core/Regions/CapsuleRegion.cs ↔ cpp/Gaia.Core/Regions/CapsuleRegion.h/.cpp; Gaia.Core/Regions/SectorRegion.cs ↔ cpp/Gaia.Core/Regions/SectorRegion.h/.cpp; Gaia.Core.Tests/Regions/SphereRegionSpec.cs ↔ cpp/Gaia.Core.Tests/Regions/SphereRegionSpec.cpp; Gaia.Core.Tests/Regions/CapsuleRegionSpec.cs ↔ cpp/Gaia.Core.Tests/Regions/CapsuleRegionSpec.cpp; Gaia.Core.Tests/Regions/SectorRegionSpec.cs ↔ cpp/Gaia.Core.Tests/Regions/SectorRegionSpec.cpp.

### Answers

#### 14: Regions: sphere, capsule, sector
1. Fixed in 4ab6be3: the 0 source in `ReportsNoPositionWhenEveryGuessMisses` is a port-only fixture member `_zeroRoll`, declared before `_sphere`, with `// Port only:` lines and a PORTING_COMMENTS.md row. PolygonRegionSpec's `highRoll` got the same treatment.
2. Fixed in 4ab6be3: the rows of Sphere's two tests, Capsule's test and Sector's two tests (including `HoldsAPositionExactlyTheTolerancePastItsArcOrAFace`) now call `BuildRegion()` first.

## Group 15

### Findings

### Regions: convex hull, tolerance, loading

None of the five C++ files existed at `dce4a3f`, so I read every pair whole. The library pair is a faithful port. Its member order, statement order, arithmetic order (`TryIntersect`'s sum and divide, `IncludeInBounds`'s `Porting::Min`/`Max`), conditions, messages and comments all match the C#, as do the `StaticFields` order (PlaneBuilder, Normal, Distance, Builder, then `PlaneBuilder.Build()` just before the slot, then Description). Every test, assertion, expected value, snippet and data table in the three specs matches the C#, in the same order. No number-text loosening is used in an expected value. What I found is minor.

1. **Set-up is not run again before each `[TestCase]` row.** C# `Gaia.Core.Tests/Regions/ConvexHullRegionSpec.cs:152-172` (`HoldsItsPlanesWithinAMillimeterInTheWorldAtAnyScale`). C++ `cpp/Gaia.Core.Tests/Regions/ConvexHullRegionSpec.cpp:178-211`. NUnit runs `[SetUp]` (`BuildRegions`) before each of the three rows, so each row starts with a fresh, unturned, unscaled `_hullBox` and a fresh random source. The C++ loop runs all three rows on one fixture, so rows 2 and 3 start on the hull the row before left turned and scaled. "Calls made" (Specs, `[TestCase]` rows) says: "Where a row reads the fixture, the lambda first calls the fixture's set-up again". Here it does not call `BuildRegions()`. Minor: each row sets both `Rotation` and `Scale` before it reads anything, and the helper draws no random numbers, so the outcome is the same. Still, the C++ does not do what the call says. While comparing, I saw the same loop form without a set-up call in the other region specs' scale rows.

2. **Unguarded index into the loaded planes.** C# `ConvexHullRegionSpec.cs:473`. C++ `ConvexHullRegionSpec.cpp:511`: `loaded.GetLocalPlanes()[0].GetDistance()`. If `Init` refuses the first plane (say a regression in `ReadVector3`), the list is empty. The C# then throws `ArgumentOutOfRangeException` inside `Assert.Multiple`, which NUnit reports as a failed test. The C++ reads past the end of an empty `std::vector`, which is undefined behavior and can crash the run. "Calls made" (Specs) has a read through a pointer check the pointer first, in the same check, so a failed load fails the check rather than ending the run. This index is the same kind of read. Writing `!loaded.GetLocalPlanes().empty() && IsWithin(...)` would match. Minor: it is only reached when the spec is already failing.

3. **`std::max` and `std::min` drop a NaN that `double.Max` and `double.Min` keep.** C# `BoundaryToleranceOverDistanceSpec.cs:403` (`worst = double.Max(...)`) and `:342` (`nearest = double.Min(...)`). C++ `BoundaryToleranceOverDistanceSpec.cpp:401` and `:342`. In C#, a NaN from `pastItsBoundary` makes `worst` NaN, and `worst * 1000.0 <= limit` then fails. `std::max(worst, NaN)` returns `worst`, so a NaN is ignored and the limit check still passes. So the check is weaker than the C#'s for a regression that produces NaN. "Calls made" records this substitution with "no NaN or signed zero reaches them", which holds today, so this is not a defect now. Minor: the `IsInRegion` check before it would most likely also fail on such a point. `Porting::Max` and `Porting::Min`, or a NaN check, would keep the C# meaning.

4. **Names `min` and `max`.** C# `Gaia.Core/Regions/ConvexHullRegion.cs:122,167`. C++ `cpp/Gaia.Core/Regions/ConvexHullRegion.h:93` (the parameters of `TryGetLocalBounds`) and `ConvexHullRegion.cpp:147,180-181` (locals). The spec has locals named `min` and `max` too (`ConvexHullRegionSpec.cpp:273-274, 294-295, 318-319, 341-342, 398-399`). The brief says "Do not define anything called ... min or max". "Calls made" keeps the C# names for `MathHelpers.RandomInBox`'s parameters only, on the grounds that the Windows macros expand only before `(`. That reasoning holds here as well, since neither name is ever followed by `(`, but the call does not name these places, and it departs from the brief's literal rule. Minor: nothing breaks.

**No finding in:** `ConvexHullRegion` (`.h` and `.cpp`) apart from item 4; `RegionLoadingSpec` (all 13 cases, the snippet text, the line numbers, the two `OrDefault` reads guarded with a `// Port:` line, and the log sink declared before the parsed snippet); and `BoundaryToleranceOverDistanceSpec` apart from item 3. In that spec every table, origin, limit and widening to double matches, the helpers move above the tests and the local statics are as "Calls made" and `PORTING_COMMENTS.md` record, and the F3 message text is listed there. Object lifetimes are sound in all three specs: the fixture's source outlives its hulls, a loaded region is declared after its parsed snippet and after `Actor self`, and each temporary region and `Concat` vector lives through its full call. Nothing allocates in `IsInShape`, `EnsureBounds` or `TryIntersect`, which matches the C#.

Read: `Gaia.Core/Regions/ConvexHullRegion.cs` ↔ `cpp/Gaia.Core/Regions/ConvexHullRegion.h` / `.cpp`; `Gaia.Core.Tests/Regions/ConvexHullRegionSpec.cs` ↔ `cpp/Gaia.Core.Tests/Regions/ConvexHullRegionSpec.cpp`; `Gaia.Core.Tests/Regions/BoundaryToleranceOverDistanceSpec.cs` ↔ `cpp/Gaia.Core.Tests/Regions/BoundaryToleranceOverDistanceSpec.cpp`; `Gaia.Core.Tests/Regions/RegionLoadingSpec.cs` ↔ `cpp/Gaia.Core.Tests/Regions/RegionLoadingSpec.cpp`.

### Answers

#### 15: Regions: convex hull, tolerance, loading
1. Fixed in 4ab6be3: each row of `HoldsItsPlanesWithinAMillimeterInTheWorldAtAnyScale` calls `BuildRegions()` first, and so does every other region spec's row loop.
2. Fixed in 4ab6be3: the read of `GetLocalPlanes()[0]` checks `!GetLocalPlanes().empty() &&` in the same check.
3. Fixed in 4ab6be3: `double.Max` and `double.Min` are now the port-only fixture helpers `DoubleMax` and `DoubleMin`, at all five sites. They are written out in .NET's order of tests, as `Porting::Max` and `Min` are for floats, so a NaN reaches `worst` and fails the limit check as in the C#. Calls made says so, and adds that `std::clamp` keeps a NaN as `Math.Clamp` does.
4. Recorded in 4ab6be3: the C# names stay. The Calls made entry under "Layout and form" now covers every parameter and local named `min` or `max`: `MathHelpers::RandomInBox`, `RegionBase::TryRejectionSample`, `ConvexHullRegion::TryGetLocalBounds` and `TryGetRandomLocalPosition`, and five tests in `ConvexHullRegionSpec.cpp`. It says that no `(` follows either name anywhere, so the function-like Windows macros never expand.

## Group 16

### Findings

### Diagnostics: decision records, history and writer

None of these C++ files existed at `dce4a3f`, so every pair was read whole.

1. **The assert messages leave out .NET's actual value.** C#: `Gaia.Core/Services/Diagnostics/DecisionHistory.cs` lines 40-41, 46-47, 75-76 and 93-94. C++: `cpp/Gaia.Core/Services/Diagnostics/DecisionHistory.cpp` lines 110, 118, 156-158 and 180-182.
   - The C# throws `ArgumentOutOfRangeException(paramName, actualValue, message)`. .NET prints that as `<message> (Parameter '<name>')`, then a line break, then `Actual value was <n>.`
   - The C++ message stops after ` (Parameter '<name>')`. So the rejected `cycleCapacity`, `optionCapacity`, `cyclesBack` or `optionIndex` value is lost from the message.
   - "Calls made" > Errors says these asserts use the message "as .NET prints the exception". That is not quite true.
   - No spec reads the actual value. Minor.

2. **Using the history before `BeginCycle` loses the C# bounds check.** C#: `DecisionHistory.cs` lines 115-132. C++: `DecisionHistory.cpp` lines 204-221.
   - Before the first `BeginCycle`, `_newestCycle` is -1.
   - In C#, calling `Record` or `EndCycle` then indexes `_records[-OptionCapacity]` or `_cycles[-1]`. That throws `IndexOutOfRangeException`.
   - In C++, `static_cast<std::size_t>` of a negative index writes or reads far outside the vector. That is undefined behaviour, and there is no assert.
   - Very large capacities fail differently too:
     - C# computes `cycleCapacity * optionCapacity` in `int`, which can wrap. It then throws on a negative array size, or gets a short array that throws when indexed.
     - The C++ multiplies in `size_t` (line 128-129). It makes one huge allocation, which ends the run in a build without exceptions.
   - Library callers never hit the first case: `ReasonerMonitor::OnCycle` always calls `BeginCycle` first. Minor and latent.

3. **`DecisionHistory` can be copied.** C#: `DecisionHistory.cs` line 26 (a `sealed class`, copied nowhere). C++: `DecisionHistory.h` line 31.
   - "Calls made" > Layout says a C# reference type that is copied nowhere deletes its copy. `DecisionHistory` keeps the implicit copy constructor and copy assignment.
   - A host that writes `auto history = monitor.GetHistory();` silently copies 56 KiB and gets a snapshot that stops updating. In C# the same line shares the live history.
   - No code in `cpp/` does this today. `DecisionHistorySpec`'s fixture relies on move assignment (`_history = DecisionHistory(...)`, spec line 37), so a fix would delete copy and keep move.
   - Minor, latent.

4. **Two safe values are missing from the list in "Calls made".** C++: `DecisionHistory.cpp` lines 111-113, 119-121 and 159-161.
   - "Calls made" > Errors > "After an assert, a safe value" lists each safe value, and includes "an empty record after a `cyclesBack` out of range".
   - It does not list the capacity of 1 that the constructor keeps after its two asserts.
   - It does not list the empty `DecisionCycle` that `GetCycleFromNewest` returns.
   - Both are marked `// Port only:` in the code and are safe. This is a documentation gap only. Minor.

5. **`DecisionRecord::PassedScreening()` keeps the bare property name.** C#: `DecisionRecord.cs` line 42. C++: `cpp/Gaia.Core/Services/Diagnostics/DecisionRecord.h` line 44 and `.cpp` line 85.
   - The naming rule keeps a bare name only for a yes-or-no property that "already reads as a question" (`IsEnabled`, `IsDone`, `HasTuning`, `HasArea`).
   - "Calls made" gives `IgnoreHeight` a `Get` because it does not read as one. `PassedScreening` is a statement in the past tense, not an `Is`/`Has` question.
   - No call records the choice. Minor (naming only).

6. **An out-of-range line in the writer spec is undefined behaviour, where the C# fails the test.** C#: `DecisionHistoryWriterSpec.cs` lines 65, 79, 105-106 and 141. C++: `cpp/Gaia.Core.Tests/Services/Diagnostics/DecisionHistoryWriterSpec.cpp` lines 165, 176, 210-211, 244 and 248.
   - These checks index `Lines(text)[7]`, `[5]` and `[6]`, `lines[5]` and `[6]`, and `fields[2]` with `std::vector::operator[]`, without checking the size first.
   - In C#, a short dump throws `IndexOutOfRangeException`, and NUnit reports that test as failed. In C++, a regression that writes fewer lines or fields reads past the vector: the run crashes, ASan aborts, or the check compares garbage.
   - Line 176 follows `CHECK(Lines(text).size() == 6)`, which does not stop the test.
   - Elsewhere, "Calls made" > Specs has a read through a pointer check the pointer in the same check, so a failure fails like NUnit. These indexed reads get no such guard.
   - The specs pass today. Minor.

7. **`WritesAFloatThatReadsBackAsTheSameFloat` is a little weaker than the C#.** C#: `DecisionHistoryWriterSpec.cs` line 143. C++: `DecisionHistoryWriterSpec.cpp` lines 247-250.
   - `float.Parse` refuses any field that is not wholly a number.
   - The C++ calls `std::from_chars` and ignores both its error code and its end pointer. So a field holding a valid float followed by other characters, such as `0.33333334x`, passes. A failed parse is still caught, since `parsed` stays 0.
   - Checking `ptr == end` and `ec == std::errc()` would make it as strict as the C#. Minor.

No other differences found:

- `DecisionCycle` (`.cs` / `.h` / `.cpp`): nothing besides the default constructor, which is recorded under "Calls made". The member order, doc comments, field layout (32 bytes) and the `AiString` default (Empty) match the C#.
- `DecisionRecord`: nothing besides finding 5. The constructor, getters, comments and `cref`s, which point at `GetScreeningRank` and `GetScreeningWeight` as the cref rule asks, match. The layout is 24 bytes.
- `DecisionHistoryWriter`: nothing besides what "Calls made" and `PORTING_COMMENTS.md` already record. That is the `std::ostream`, the non-const `ReasonerMonitor&`, the `string_view` `FormatName`, `Number` using `FormatInvariant` in place of G9, the reworded fourth remarks paragraph and the added Windows text-mode paragraph. Every line, field, order, loop bound and the `NoRank` → `none` test match the C#.
- `DecisionHistorySpec`: nothing besides what is recorded:
  - Every test and assertion is present with unchanged expected values.
  - Each `ParamName` check is a `CHECK_ASSERTS` plus `ParamNameOfLastAssert`, as recorded.
  - The `GetRecordFromNewest` early return keeps one assert, with `cyclesBack`, as the C# has one exception.
  - The fixture's helpers sit above the tests, as "Calls made" allows.

Read: `DecisionCycle.cs` ↔ `DecisionCycle.h/.cpp`; `DecisionRecord.cs` ↔ `DecisionRecord.h/.cpp`; `DecisionHistory.cs` ↔ `DecisionHistory.h/.cpp`; `DecisionHistoryWriter.cs` ↔ `DecisionHistoryWriter.h/.cpp`; `DecisionHistorySpec.cs` ↔ `DecisionHistorySpec.cpp`; `DecisionHistoryWriterSpec.cs` ↔ `DecisionHistoryWriterSpec.cpp`.

### Answers

#### 16: Diagnostics: decision records, history and writer
1. Fixed in 82aa7c1: each DecisionHistory assert now carries .NET's whole ArgumentOutOfRangeException text, "<message> (Parameter '<name>')", a line feed, then "Actual value was <n>." (checked with dotnet fsi on .NET 10). ParamNameOfLastAssert still reads the name. The Calls made wording ("Assert messages") is corrected in dc84e07. It also says .NET breaks the line with Environment.NewLine, while the C++ always writes a line feed.
2. Fixed in 82aa7c1: Record and EndCycle before the first BeginCycle now GAIA_ASSERT with .NET's IndexOutOfRangeException text and return without writing or reading the vectors. Recorded in dc84e07: Calls made > Diagnostics covers this, and also the huge-capacity case. There the C# int product can wrap (OverflowException or a short array), and the C++ size_t product makes one allocation, which ends a build without exceptions.
3. Fixed in 82aa7c1: DecisionHistory deletes its copy and keeps a defaulted move, which DecisionHistorySpec's set-up uses. Calls made > Layout lists it among the reference types copied nowhere (dc84e07).
4. Recorded in dc84e07: "After an assert, a safe value" now lists the capacity of 1 (DecisionHistory, MonitorSettings), the empty cycle from GetCycleFromNewest, the empty record, and the new nothing-recorded case before BeginCycle.
5. Recorded in dc84e07: Calls made > Diagnostics keeps PassedScreening() bare. The naming rule does not clearly ask for IsPassedScreening; a property that does not read as a question would take Get, as GetIgnoreHeight does. Read as a question of the record, the bare name is closest to the C#.
6. Fixed in 82aa7c1: each indexed read in DecisionHistoryWriterSpec checks the size in the same check (size() > i &&). WritesAFloatThatReadsBackAsTheSameFloat REQUIREs the line and the field first, since the C# throw there stops the test.
7. Fixed in 82aa7c1: the from_chars result must have read the whole field (ec == std::errc() and ptr at the end), in the same check, as float.Parse throws on anything else. Recorded under Calls made > Diagnostics, "Spec helpers".

## Group 17

### Findings

### Diagnostics: monitors and settings

None of the C++ files in this group existed at `dce4a3f`, so each pair was read whole.

1. **The rule that the brain monitor outlives the brain is broken in every BrainMonitorSpec test.** C# `Gaia.Core.Tests/Services/Diagnostics/BrainMonitorSpec.cs:50,68,97,120` / C++ `cpp/Gaia.Core.Tests/Services/Diagnostics/BrainMonitorSpec.cpp:95,109,134,152` with `:88`. Each test makes `BrainMonitor monitor` as a local in the test body and attaches it to the fixture's `_brain`, which is a fixture member. The local is destroyed when the test body ends, before the fixture's destructor runs. Destroying it also frees every `ReasonerMonitor` it made (`_madeReasonerMonitors`). For the rest of the teardown, `Brain::_monitor` and each reasoner's `_monitor` point at freed memory. `BrainMonitor.h:40-43` and "Calls made / Diagnostics" say the game keeps the brain monitor alive longer than the brain, and "Calls made / Diagnostics" (PORTING.md:557) says "A monitor made inline in other specs is a local declared before the brain". `~Brain` and `~ReasonerBase` are `= default` and read neither pointer, so nothing fails today, under the sanitizers included. It becomes a use after free as soon as a destructor or a `Disable` at teardown touches the monitor. Latent; nothing observable today.

2. **`ReasonerMonitor::_doneOption` can be a stale pointer, where C# holds a reference that keeps the option alive.** C# `ReasonerMonitor.cs:39,122` / C++ `cpp/Gaia.Core/Services/Diagnostics/ReasonerMonitor.h:53`, `ReasonerMonitor.cpp:105`. C# `ReferenceEquals(selected, _doneOption)` compares object identity, and the field keeps the old option alive, so a new option can never compare equal to it. The C++ compares a raw address that may already be freed. Under `ReasonerBase`'s own lifecycle this cannot misfire: the field is refreshed on every `OnCycle`, and `_clearedSelectedOption` keeps the old selection alive until the next selection is made. A host can still trigger it. Suppose a hand-attached monitor is moved with `SetMonitor` from a reasoner that is then destroyed to a new reasoner whose option is allocated at the old option's address. The done count then carries over instead of starting again, so the warning can fire early. Comparing an invalid pointer value is also implementation-defined in C++. Minor.

3. **Indexing into the monitor list can read out of bounds where C# fails the test.** C# `BrainMonitorSpec.cs:57-61,80-81,102-103,135-136` / C++ `BrainMonitorSpec.cpp:100-104,121-122,139-140,166-167`. Under `Assert.Multiple`, a C# `ReasonerMonitors[1]` on a shorter list throws, and NUnit reports a failure. In C++, `GetReasonerMonitors()[i]` on a shorter vector is undefined behavior, followed by `->GetPath()` or `->GetHistory()` through whatever pointer is read. This is the pattern "After the fresh read" accepts for `EntitySpec`. Here it is not recorded, and the "Calls made / Specs" rule (check the pointer in the same check, or `REQUIRE`) is not applied. A regression would crash the run instead of failing the test. Minor.

4. **The `[TestCase]` rows do not re-run the set-up, as the call says they should.** C# `ReasonerMonitorSpec.cs:149-180` / C++ `ReasonerMonitorSpec.cpp:207-240`. "Calls made / Specs" (PORTING.md:477) says rows are a `Row` array or a lambda named `test`, and "Where a row reads the fixture, the lambda first calls the fixture's set-up again". The C++ is a bare `for (int window : {1, 60})`, and the row reads the fixture's `_executed` without calling `BuildReasoner()` again. So the second row starts with the first row's entries in `_executed`, where NUnit gives each case a fresh list. No assertion reads `_executed`, so nothing observable changes. Also, the C# body's opening comment now stands after `CAPTURE(window);` (line 211), not first in the body. Minor.

5. **The capacity asserts in `MonitorSettings` have no entry under "After an assert, a safe value".** C# `MonitorSettings.cs:36-46,86-89` / C++ `cpp/Gaia.Core/Services/Diagnostics/MonitorSettings.cpp:12-26,57-65`. After the capacity asserts, the C++ continues with a capacity of 1, and after a negative window it keeps the negative value and constructs the object, where C# throws. Each spot carries a `// Port only:` comment, and the claim that "a monitor reads a window of 0 or less as off" is true (`ReasonerMonitor.cpp:98,125` test `<= 0`). But the list in "Calls made / Errors" (PORTING.md:414), which names each place a safe value follows an assert, does not include them. There is also one more difference. C# stops at the first throw, but with a counting handler `MonitorSettings(0, 0, -1, -1)` records four asserts. No spec reaches this. Minor, documentation only.

6. **"Calls made / Errors" says a spec reads the ParamName for `MonitorSettings`, and none does.** PORTING.md:415 lists `MonitorSettings` beside `DecisionHistory` as an `ArgumentOutOfRangeException` "whose `ParamName` a spec reads". `MonitorSettingsSpec.cs:63-64,74-76` checks only `Throws.TypeOf<ArgumentOutOfRangeException>()`. No C# spec reads a `MonitorSettings` parameter name, and the C++ spec has no `ParamNameOfLastAssert`. The call still says the message is formed "as .NET prints the exception". It is not quite that: .NET's `ArgumentOutOfRangeException(paramName, actualValue, message)` also appends a line `Actual value was N.`, which the C++ messages (`MonitorSettings.cpp:14,22,63`) leave out. Minor: a message text, and the call's wording.

7. **`BrainMonitor::Walk` departs slightly from the type-test call.** C# `BrainMonitor.cs:83-88,97` / C++ `cpp/Gaia.Core/Services/Diagnostics/BrainMonitor.cpp:76-82,92`. "Calls made / Layout and form" (PORTING.md:401) says `is T name` becomes `const T* name = x.AsT();`. The C++ local is a non-const `SubreasonerAction*` named `subreasonerAction`, a name the C# does not have, since the C# pattern names only `nested`. The object initializer is also routed through a new local, `madeMonitor`, whose declaration has no `// Port only:` marker. The marker is two lines below, on the `push_back`. Behavior is the same, and the statement order matches the C#. Minor.

No other differences were found:
- `MonitorSettings`: members, order, defaults, conditions and doc comments match, and the exception tags are listed in PORTING_COMMENTS.md.
- `ReasonerMonitor`: `OnCycle`, the two warnings, `Located`, the message texts, the stamping with the brain's cycle, and member order match. `OnCycle` allocates nothing outside the warnings, as in C#.
- `BrainMonitor`: `Attach`, `BeginCycle`, the reuse of the monitors it made on a re-walk, and the path joining match.
- `MonitorSettingsSpec`: all 6 tests are ported with their assertions intact. The positional arguments carry `// Port:` lines.
- `ReasonerMonitorSpec`: apart from finding 4, all 9 tests and their expected texts match.
- `BrainMonitorSpec`: apart from findings 1 and 3, all 4 tests match.

Read: Gaia.Core/Services/Diagnostics/MonitorSettings.cs ↔ cpp/Gaia.Core/Services/Diagnostics/MonitorSettings.h/.cpp; ReasonerMonitor.cs ↔ ReasonerMonitor.h/.cpp; BrainMonitor.cs ↔ BrainMonitor.h/.cpp; Gaia.Core.Tests/Services/Diagnostics/MonitorSettingsSpec.cs ↔ cpp/Gaia.Core.Tests/Services/Diagnostics/MonitorSettingsSpec.cpp; ReasonerMonitorSpec.cs ↔ ReasonerMonitorSpec.cpp; BrainMonitorSpec.cs ↔ BrainMonitorSpec.cpp. (Declarations checked in Brain.h/.cpp, ReasonerBase.h/.cpp, ActionBase.h, Helpers/AssertRecorder.h.)

### Answers

#### 17: Diagnostics: monitors and settings
1. Fixed in 82aa7c1: BrainMonitorSpec holds the monitor in a port-only std::optional<BrainMonitor> _monitor, declared before _brain and named by a local reference monitor, as HandAssembledBrainHostSpec does. Calls made > Diagnostics names both (dc84e07).
2. Recorded in dc84e07: Calls made > Diagnostics says the pointer is compared and never read. It cannot misfire under ReasonerBase's own lifecycle: the field is refreshed every OnCycle, and _clearedSelectedOption keeps the old selection alive. It can misfire when a host moves a monitor with SetMonitor to a new reasoner whose done option lands at the freed option's address; the count then carries over and the warning fires early. A Port line on _doneOption says the same (82aa7c1), with a PORTING_COMMENTS row.
3. Fixed in 82aa7c1: each GetReasonerMonitors()[i] inside the Assert.Multiple checks size() > i in the same check. Where the C# indexes outside it (StampsEveryHistory..., KeepsTheMonitorsAlreadyInPlace...), a REQUIRE on the size comes first.
4. Fixed in 82aa7c1: StaysQuietWhileItsSelectionIsRunning is a lambda named test that calls BuildReasoner() first, then CAPTURE, then the C# body with its opening comment, called with 1 and 60 (the same order as GroupConsiderationSpec's rows).
5. Recorded in dc84e07: the safe-value list now names MonitorSettings' capacity of 1 and its kept negative window, which a monitor reads as off. It also notes that MonitorSettings(0, 0, -1, -1) records four asserts where the C# throws once.
6. Fixed in 82aa7c1: MonitorSettings' three asserts carry "Actual value was <n>." as .NET does. Recorded in dc84e07: the Calls made wording no longer says a spec reads a MonitorSettings parameter name (none does).
7. Fixed in 82aa7c1: the type-test pointer is now const SubreasonerAction*, and madeMonitor carries a Port only line on its declaration. Recorded in dc84e07: Calls made > Layout ("Type tests") says that where a C# property pattern names only the property, the pointer takes its type's name (subreasonerAction).

## Group 18

### Findings

### Spatial: vectors, plane and math helpers

1. **`Vector2.Zero` is `constinit`, not `constexpr` as the brief says.** C#: `Gaia.Core/Spatial/Vector2.cs:26` (`public static readonly Vector2 Zero`). C++: `cpp/Gaia.Core/Spatial/Vector2.h:28` declares `static const Vector2 Zero;`, and `cpp/Gaia.Core/Spatial/Vector2.cpp:24` defines it `constinit const`. The brief ("Values set at start-up") says a static value type such as `Vector3::Zero` "is `constexpr`, with its constructor defined in the header". Calls made ("Spatial and curves") records `constinit` "as `Vector3.Zero` is", so the recorded call departs from the brief's wording. Minor: `constinit` still gives constant initialization, so there is no start-up order problem. The only loss is that `Zero` cannot be used in a constant expression in another file. (`Vector3::Zero` has the same form, but it is unchanged since the pilot.)

2. **`IEquatable<T>` is dropped with no marker in the new files.** C#: `Vector2.cs:10` (`readonly struct Vector2 : IEquatable<Vector2>`) and `Plane.cs:11` (`: IEquatable<Plane>`). C++: `cpp/Gaia.Core/Spatial/Vector2.h:12` and `cpp/Gaia.Core/Spatial/Plane.h:15` declare plain classes and say nothing about the interface. `cpp/Gaia.Core/WeightFunctions/WeightValues.h:22` marks the same drop with "Port: IEquatable<WeightValues>, which C++ has no interface for...", a marker added after the pilot's fresh read, and `PORTING_COMMENTS.md` lists it. Vector2 and Plane are new in this run and were not given that marker. Minor: `Equals(T)` and the operators are ported, so behavior is unchanged. (Vector3 has the same gap, unchanged since the pilot.)

3. **The `PORTING_COMMENTS.md` entries for the Equals(object) spec markers do not match the code.** For `Vector2Spec.HoldsTheEqualityContract` (C# `Gaia.Core.Tests/Spatial/Vector2Spec.cs:74`), the list (row at `cpp/PORTING_COMMENTS.md:198`) gives the C++ text as "Not in C++: the Equals(object) assert, "equality survives boxing", since ...". The code at `cpp/Gaia.Core.Tests/Spatial/Vector2Spec.cpp:63-64` reads "Not in C++: Equals(object), the assert "equality survives boxing", since ...". In `Vector3Spec`, the two markers rewritten since the pilot (`cpp/Gaia.Core.Tests/Spatial/Vector3Spec.cpp:35-36` and `:43`, for C# `Vector3Spec.cs:35` and `:42`) have the same form as Vector2Spec's but get no row in the list. Minor: these are lines the port added, not reworded C# comments. Still, the list is meant to be complete and exact, and it is inconsistent here.

4. **The call keeping the parameters `min` and `max` breaks the brief's wording.** C#: `Gaia.Core/Spatial/MathHelpers.cs:60` (`RandomInBox(IRandomSource randomSource, Vector3 min, Vector3 max)`). C++: `cpp/Gaia.Core/Spatial/MathHelpers.h:56` (added since `dce4a3f`) and `cpp/Gaia.Core/Spatial/MathHelpers.cpp:29`. The brief says "Do not define anything called `check`, `verify`, `ensure`, `TEXT`, `PI`, `min` or `max`". Calls made ("Layout and form") keeps the C# names because the Windows macros are function-like and expand only before `(`, and no `(` follows either name here. That reasoning holds for `<windows.h>`'s `min` and `max` macros, so nothing breaks today. But the call sets aside a rule the brief states without exceptions, which the brief asks this read to report. Minor in effect.

No other differences found:
- **Vector2** (`Vector2.cs` against `Vector2.h`/`.cpp`, new): members, order, doc comments, arithmetic order, `float.Equals` semantics through `Porting::Equals`, and the hash are faithful. The port-only default constructor and the `Not in C++: Equals(object)` marker are allowed.
- **Vector3** (pilot): since `dce4a3f`, only the `Equals(object)` note changed, from `// Port:` to `// Not in C++:`, which is correct.
- **MathHelpers** (header from the pilot, `.cpp` new): the members added since the pilot match the C# word for word. `SquaredReach`, `RandomInRange` and `RandomInDisc` keep the C# draw order and arithmetic order. `RandomInBox` draws X, then Y, then Z into locals, as the call says.
- **Plane** (new): the condition `length <= 0` is kept, with the assert, the safe default and the NaN behavior as Calls made describes. The exception tag and the assert message are listed in `PORTING_COMMENTS.md`.
- **Vector2Spec** (new): every assertion and message is kept except the Equals(object) one, which is allowed.
- **Vector3Spec** (pilot): only the marker lines changed.
- **PlaneSpec** (new): all assertions and expected values are kept. `EqualsTheSamePlaneArrivingBoxed` is skipped as Equals(object)-only, which the brief allows, and it is listed in the spec table (6 against 5).

Read: Gaia.Core/Spatial/Vector2.cs with cpp/Gaia.Core/Spatial/Vector2.h and .cpp; Vector3.cs with Vector3.h and .cpp (diff since dce4a3f); MathHelpers.cs with MathHelpers.h (diff since dce4a3f) and .cpp; Plane.cs with Plane.h and .cpp; Gaia.Core.Tests/Spatial/Vector2Spec.cs with cpp/Gaia.Core.Tests/Spatial/Vector2Spec.cpp; Vector3Spec.cs with Vector3Spec.cpp (diff since dce4a3f); PlaneSpec.cs with PlaneSpec.cpp.

### Answers

#### 18: Spatial: vectors, plane and math helpers
1. Not a defect: `Vector2::Zero` has the form of the brief's own examples, `WeightValues::Neutral` and `Vector3::Zero`: both are `constinit const`, with the constructor `constexpr` and defined in the header. `constinit` makes the compiler refuse anything but constant initialization, so the value is set before any code runs, which is what the start-up rule is for. A static member of the class's own type cannot be declared `constexpr` inside its incomplete class, so the brief's word "constexpr" is met by the header's `constexpr` constructor. Calls made ("Spatial and curves") records this form.
2. Fixed in 582d64e: Vector2, Vector3 and Plane now carry `// Port: IEquatable<T>, which C++ has no interface for. Equals(T) and the operators are ported.`, as WeightValues does. Rotation, Transform, AiString and Seconds also implement `IEquatable<T>` in C#, so they got the same line. One PORTING_COMMENTS.md row lists all seven.
3. Fixed in 582d64e: the Vector2Spec row now gives the code's text, and a new Vector3Spec row lists both of its `// Not in C++: Equals(object)` lines.
4. Recorded in 4ab6be3: the C# names stay. The "Layout and form" call now lists every parameter and local named `min` or `max` (in `MathHelpers`, `RegionBase`, `ConvexHullRegion` and `ConvexHullRegionSpec`), says that none is ever followed by `(`, and says `std::min`/`std::max` are always written in parentheses.

## Group 19

### Findings

### Spatial: rotation and transform

No findings. Every difference found in these pairs is allowed by the brief, "Calls made" or `PORTING_COMMENTS.md`.

Rotation pair (pilot files, so only the changes since `dce4a3f` were read):
- `cpp/Gaia.Core/Spatial/Rotation.h`: the only change since the pilot is at lines 104-105. The note on `Equals(object)` changed from `// Port:` to `// Not in C++: Equals(object), ...`, as the brief and "Calls made" (the markers the scripts read in the cleanup) ask. Nothing to report.
- `cpp/Gaia.Core/Spatial/Rotation.cpp`: unchanged since the pilot. Nothing to report.
- `cpp/Gaia.Core.Tests/Spatial/RotationSpec.cpp`: unchanged since the pilot. Nothing to report.

Transform pair (new since the pilot, read whole), `Gaia.Core/Spatial/Transform.cs` against `cpp/Gaia.Core/Spatial/Transform.h` and `Transform.cpp`. Nothing to report. Checked:
- **Members:** all present, in the C# order. The private constructor is in a `private:` block at its C# position. `ToWorldRotation` and `ToWorldScale` are under `// Internal to the library.`
- **Additions and omissions:** the port-only default constructor is allowed (a C# struct's default, every part zero, matching `default(Transform)`). `Equals(object)` is marked `// Not in C++:`.
- **`Identity`:** it is a function holding a local static, as "Calls made" records. The remark is listed in `PORTING_COMMENTS.md`. It reads `Vector3::Zero` and `Rotation::Identity`, both `constinit`, at run time.
- **Statements and arithmetic:**
  - The constructors assign the fields in the C# order (Origin, Rotation, Scale, Right, Forward, Up).
  - In `ToLocal`, `ToWorld(Vector3)`, `ToWorldRotation` (the sign condition, the sign products `turn.X * signY * signZ` and the others, and `Rotation * turn`) and `ToWorldScale`, the arithmetic order and the conditions match.
  - `Equals` keeps the same short circuit. `GetHashCode` combines pairwise, as "Calls made" says. `ToString` concatenates the three `ToString`s with the C# separators.
- **Comments:** every doc comment matches the C#.
- **Steady cycle:** nothing allocates in a conversion.

TransformSpec pair (new since the pilot, read whole), `Gaia.Core.Tests/Spatial/TransformSpec.cs` against `cpp/Gaia.Core.Tests/Spatial/TransformSpec.cpp`. Nothing to report. Checked:
- **Tests:** 13 of the 14 C# tests are ported, under their own names. `EqualsTheSameTransformArrivingBoxed` is skipped as covering only `Equals(object)`, as the spec table lists.
- **Inputs, expected values and comments:** every local, expected value and comment is the same. The `HashesEqualTransformsAlike` comment rewording is listed in `PORTING_COMMENTS.md`.
- **`[TestCase]` rows:** they are a `Row` loop in the C# row order, with `CAPTURE`, under the listed `// Port:` line.
- **Assertions:**
  - `Is.True` and `Is.False` are `== true` and `== false`. `Is.EqualTo` on a `Vector3` is `operator==`, which calls `Equals` as the C# does.
  - `AssertNearly` is moved above the tests, as the fixture-helper rule says. It uses `Helpers::IsWithin`, which matches NUnit's `Within` for these values.
  - Lone asserts outside `Assert.Multiple` stay `CHECK`, since no later statement would crash on a failure, as "Calls made" allows.

Read: Gaia.Core/Spatial/Rotation.cs with cpp/Gaia.Core/Spatial/Rotation.h and Rotation.cpp (diff since dce4a3f); Gaia.Core/Spatial/Transform.cs with cpp/Gaia.Core/Spatial/Transform.h and Transform.cpp; Gaia.Core.Tests/Spatial/RotationSpec.cs with cpp/Gaia.Core.Tests/Spatial/RotationSpec.cpp (diff since dce4a3f); Gaia.Core.Tests/Spatial/TransformSpec.cs with cpp/Gaia.Core.Tests/Spatial/TransformSpec.cpp.

### Answers

#### 19: Spatial: rotation and transform
No findings. (Rotation and Transform now carry the `IEquatable` marker added for finding 18-2, in 582d64e.)

## Group 20

### Findings

### Specifications: enumeration table and value parsing

None of the C++ files in this group existed at `dce4a3f` (each `git cat-file -e` failed), so I read every pair in full.

1. `Gaia.Core.Tests/Specifications/ValueParsingSpec.cs:16` / `cpp/Gaia.Core.Tests/Specifications/ValueParsingSpec.cpp:27-32`. The C# `private static readonly string[] PaceChoices` becomes a function, `PaceChoices()`, that holds the list as a local static. "Calls made" (Specs, `static readonly` fields of a spec fixture) says to use `static inline const` when the initializer calls a constructor and reads no other file's static, and to use a function with a local static only otherwise. This initializer is a `std::vector<std::string>` built from literals, so the call's rule asks for `static inline const`. The `// Port:` line says the field became a function but does not say why. Minor: it changes nothing observable, but it does not follow the recorded call.

2. `Gaia.Core.Tests/Specifications/EnumerationTableSpec.cs:34-48` / `cpp/Gaia.Core.Tests/Specifications/EnumerationTableSpec.cpp:235-242`. `FindsWhatAFileCannotReadInAType` loops over its four rows without a `CAPTURE`. "Calls made" (Specs, `[TestCase]` rows) says the rows are run "with `CAPTURE` naming the row", and the sibling test `ListsTheNamesValuesAndReportOfAType` (line 208) does capture its row. When a row fails, the output does not say which enum (Pace, Mask, Empty or Twins) failed, where NUnit names the case. Minor: the assertions are unchanged.

3. `Gaia.Core/Specifications/EnumerationTable.cs:111` / `cpp/Gaia.Core/Specifications/EnumerationTable.inl:123`. `string.Equals(..., StringComparison.OrdinalIgnoreCase)` becomes `Porting::EqualsOrdinalIgnoreCase`. That function has the recorded limit on capital letters outside ASCII and Latin-1. Because of it, an enum with two member names that differ only in such a capital (Greek or Cyrillic, say) gets no `Problem` in C++, so `Readable()` does not assert. The C# throws for the same enum. "Calls made" records the limit, and the values check lists the lines it reaches through `TryMatchChoice` (`match_choice`), but neither mentions `FindProblem`. No enum in the library or its specs has such names. Minor: the limit is recorded, but this is one more place it reaches.

No other differences:
- **`EnumerationTable.cs` / `.h` + `.inl`:** the members are in the C# order. `Shared` is a local static, `Readable` asserts and then returns the shared table, and the `Port only:` safe-value note is present. `Build`, `JoinNames` and `FindProblem` follow the C# statement by statement, and their messages are word for word. The Stryker comment and the exception `cref` are listed in `PORTING_COMMENTS.md`.
- **`ValueParsing.cs` / `.h` + `.cpp`:** every function is one call per C# call. Each default on failure is the C# `default`. `TryParseTuple` keeps its trim, its parenthesis test, `Split` (which keeps empty pieces), its count test and its parse loop in the same order, so the texts accepted and refused are exactly .NET's. Reading numbers is not loosened anywhere. The `std::size_t` counters are the ones the int-index call allows. `TryMatchChoice` copies the choice it matched, which allocates, but it is called only while loading, never in a steady cycle.
- **The two specs:** the test counts match (2/2 and 8/8). Every assertion and every expected value matches the C#, with no number-text changes, and every comment stands at its C# spot.

Read: `Gaia.Core/Specifications/EnumerationTable.cs` ↔ `cpp/Gaia.Core/Specifications/EnumerationTable.h`, `EnumerationTable.inl`; `Gaia.Core/Specifications/ValueParsing.cs` ↔ `cpp/Gaia.Core/Specifications/ValueParsing.h`, `ValueParsing.cpp`; `Gaia.Core.Tests/Specifications/EnumerationTableSpec.cs` ↔ `cpp/Gaia.Core.Tests/Specifications/EnumerationTableSpec.cpp`; `Gaia.Core.Tests/Specifications/ValueParsingSpec.cs` ↔ `cpp/Gaia.Core.Tests/Specifications/ValueParsingSpec.cpp`.

### Answers

#### 20: Specifications: enumeration table and value parsing
3. Fixed in bbc7564: `Porting::EqualsOrdinalIgnoreCase` now matches `StringComparison.OrdinalIgnoreCase` for every code point, from case tables generated from .NET 10. So `FindProblem` finds two member names that differ only in Greek or Cyrillic casing, as the C# does. The `enum_names` item adds two enums. `GreekTwins` (σοφίας, ΣΟΦΊΑΣ) has a Problem in both. `Apart` (Kelvin and the Kelvin sign + elvin, Int and dotless-i + nt) has none in either, since .NET's ordinal casing keeps those apart. Both lines match.

#### 20: Specifications: enumeration table and value parsing
1. Fixed in fc71f73: `PaceChoices` is an `inline const std::vector<std::string>` in `ValueParsingSpecHelpers`, as the call for a fixture field built from literals asks, with no `Port:` line; the names script now reads an inline variable at namespace scope as the field it stands for, and Calls made lists that form.
2. Fixed in fc71f73: the loop of `FindsWhatAFileCannotReadInAType` captures each row's `problem`, which `SpecSupport` now prints (the text in quotes, or null for Pace), so a failing row is named.
3. This belongs to the case-mapping agent: see /home/user/answers/20-22-casemap.md (fixed on branch fix-casemap).

## Group 21

### Findings

### Specifications: the specification node

None of these C++ files existed at `dce4a3f`, so I read every pair in full. I found no change in any decision, condition or order of statements on a path that runs without a misuse. Every finding below is about comments, markers, lifetime at the edges, or a spec failing in a different way.

1. **The class remarks still say the members throw.** C# `Gaia.Core/Specifications/SpecificationNode.cs:18-20`, C++ `cpp/Gaia.Core/Specifications/SpecificationNode.h:28-30`. The text "Each member that changes the node throws rather than hold what XmlSpecificationWriter could not write ..., and its exception tag says what it refuses" was copied word for word. In C++ no member throws: each one asserts and leaves the node unchanged. The port reworded the same kind of text elsewhere ("converts rather than asserts" in `WeightFunctionBase`) and listed it. This one is neither reworded nor in `PORTING_COMMENTS.md`. Minor: comment only.

2. **The node's exception tags are missing from `PORTING_COMMENTS.md`.** C++ `SpecificationNode.h:79, 87, 151, 163, 164, 182, 190, 191, 202, 212, 309, 326, 385, 390, 395`. That is 15 `<exception cref="GAIA_ASSERT">` tags, each rewritten from `ArgumentException` or `ArgumentOutOfRangeException` (C# `SpecificationNode.cs:54, 63, 145, 160, 161, 218, 238, 239, 284, 298, 524, 545, 693, 714, 726`). The file's own heading says every such tag is listed under "Exception tags". That table lists none for `SpecificationNode`; its only Specifications row is `EnumerationTable.Readable`. The brief says the list must be complete. Minor: the list is incomplete.

3. **The `Parent` doc no longer matches the code.** C# `SpecificationNode.cs:110-111`, C++ `SpecificationNode.h:116-117` and `SpecificationNode.cpp:62-69`. The doc says Parent is "null for a root and for a node not yet added" and is "Set by AddChild, InsertChild and RemoveChild and by no other member". In C++ the port-only destructor also sets it, to null, in every child still held elsewhere. So a node whose parent was freed also reports null. In that state C++ lets `AddChild` take the node under a new parent, where C# refuses it as "already a child of". The ownership is a recorded call, and the class's `Port:` paragraph mentions the destructor, but this member's doc was not changed. Minor: comment, plus a recorded behaviour difference.

4. **`RemoveChild` can free the child while the caller still points at it.** C# `SpecificationNode.cs:199-211`, C++ `SpecificationNode.cpp:176-195`. If the parent held the last `shared_ptr`, the child is destroyed when `removed` goes out of scope at the return. The caller passed the child by reference. A caller who reached the node through `GetParent()` holds only a raw pointer and has no way to get a `shared_ptr` (there is no `enable_shared_from_this`). That caller is left with a dangling pointer, and cannot put the node back at the returned index, which is what the doc says the index is for. In C# the removed node "lives on in the caller's hand", which is the reason Calls made gives for `shared_ptr`. That holds only for a caller who already holds a `shared_ptr`. The doc says nothing about it. Minor: only a host editing through `GetParent()` is affected.

5. **Out locals lack the `// Port only:` marker that Calls made prescribes.** C# `SpecificationNode.cs:362-560` (`out string? text`), `:629` (`out float pitch, yaw, roll`), `:650` (`out string choice`). C++ `SpecificationNode.cpp:354, 361, 375, 382, 396, 403, 416, 442, 449, 463, 470, 484, 491, 559-561` and `SpecificationNode.inl:16, 25, 40`. Calls made ("`out` locals") says each local the C# declares inside a call is declared just before it under `// Port only: the local the C# declares inside the call as out <Type> <name>.` None of the Specifications files carries the marker, though Considerations, WeightFunctions, Regions and others do. Minor: form only.

6. **`TextProblem` no longer names the first wrong character.** C# `SpecificationNode.cs:780-807`, C++ `SpecificationNode.h:416-421` and `SpecificationNode.cpp:690-695`. The port-only check for ill-formed UTF-8 runs before the walk. Take text whose C# twin holds a refused character before a lone surrogate, such as `"a\u0001\uD800"`, written in C++ as `"a\x01\xED\xA0\x80"`. C# reports "holds U+0001, a character XML cannot carry". C++ reports "holds bytes that are not UTF-8". The `<returns>` text ("naming the first character that is wrong") was not adjusted for the case where no character is named. Calls made records the check itself, not this change of order. Minor: only the assert or reader message differs.

7. **The comment on `IsTypeName` overstates when the C# initializes its static.** C# `SpecificationNode.cs:37, 738-742`, C++ `SpecificationNode.cpp:645-649`. The comment says the C# static field is initialized "before any member of the class runs". `TypeAttribute` is a `beforefieldinit` static, so the constructor, which registers the name and the type, can run first. That holds in C++ too. The C++ guarantees only that "Type" is registered before the name `IsTypeName` is asked about. Minor: comment only.

8. **`DefaultLogSink` is not declared `constinit`.** C++ `SpecificationNode.cpp:19` and `SpecificationNode.h:69`. The brief says a static object that cannot be `constexpr` is `constinit` or held in a function. The sink is constant-initialized only because `TraceLogSink`'s implicit constructor happens to be `constexpr`, and nothing makes the compiler check it. Every other `DefaultLogSink` in the port has the same form. Minor.

9. **Spec: reads through a parsed root or probe do not check the pointer first, as Calls made requires.** C# `SpecificationNodeSpec.cs:265, 267` (`root!.ReadBool` under `Is.True`), and `:282, 304, 320, 322, 334, 336, 338`, reading through `probe`, which `ParseProbe` returns as `probe!`. C++ `cpp/Gaia.Core.Tests/Specifications/SpecificationNodeSpec.cpp:481, 484, 513, 534, 548, 551, 560, 563, 566`. Host spec: C# `Gaia.Core.HostSpecs/SpecificationNodeHostSpec.cs:74-77`, C++ `cpp/Gaia.Core.HostSpecs/SpecificationNodeHostSpec.cpp:145-148`. There `readBack->GetChildren()[0]->GetChildren()[0]` also indexes vectors that may be empty. Calls made says such a read checks the pointer in the same check, so a failed load fails the check rather than ending the run. Here a failed parse ends the run, or is undefined behaviour, where NUnit fails one test. Minor: matters only on a failure.

10. **Spec: `string.Replace` is written inline.** C# `SpecificationNodeSpec.cs:548`, C++ `SpecificationNodeSpec.cpp:782-787`. Calls made says `string.Replace` becomes a port-only fixture helper of the same name. Here it is a `find`/`replace` loop with no helper and no `// Port:` line. The behaviour is the same. Minor.

11. **Spec enums are moved out of the fixture, and Calls made does not record it.** C# `SpecificationNodeSpec.cs:783-824` (private enums nested in the fixture, after its helpers) and `SpecificationNodeHostSpec.cs:220-225` (public `SpecificationNodeHostSpec.Stance`). C++ `SpecificationNodeSpec.cpp:139-262` puts them in a namespace `SpecificationNodeSpecHelpers` after the fixture class, and line 264 pulls it in with a `using namespace` at namespace scope. C++ `SpecificationNodeHostSpec.cpp:104-124` does the same with `SpecificationNodeHostSpecHelpers`. Nested enums would still find `DescribeEnumeration` through ADL if it were a hidden friend in the fixture class. `EnumerationTableSpec` and `ValueParsingSpec` use the same pattern, also unrecorded. Minor.

12. **Host spec comments still say "assembly".** C# `SpecificationNodeHostSpec.cs:7, 220`, C++ `SpecificationNodeHostSpec.cpp:28` ("code outside the assembly") and `:106` ("public in the game's assembly"). The port changes "assembly" to "library" elsewhere because C++ has no assemblies (`EntityBase`, `XmlSpecificationReader`, `WeightedConsiderationBase`, all listed). These two lines are unchanged and unlisted. Minor: comment only.

**What matches.** In `SpecificationNode` the members, their order, the conditions, the assert texts and the order of checks match the C#. The safe values after asserts and the null-child assert are as Calls made records. Both spec files have all their tests (43 and 9), in the C# order, with the same expected values. Each `Throws` is a `CHECK_ASSERTS`, and each check on a message is a separate `GetLastMessage` check, as recorded. No spec allocates in a steady cycle, and the node is not on one.

Read: `Gaia.Core/Specifications/SpecificationNode.cs` with `cpp/Gaia.Core/Specifications/SpecificationNode.h`, `.cpp` and `.inl`; `Gaia.Core.Tests/Specifications/SpecificationNodeSpec.cs` with `cpp/Gaia.Core.Tests/Specifications/SpecificationNodeSpec.cpp`; `Gaia.Core.HostSpecs/SpecificationNodeHostSpec.cs` with `cpp/Gaia.Core.HostSpecs/SpecificationNodeHostSpec.cpp`. None of these C++ files existed at `dce4a3f`.

### Answers

#### 21: Specifications: the specification node
1. Fixed in 72da97b: the class remarks say each member that changes the node asserts and leaves it unchanged, and the change is listed in PORTING_COMMENTS.md.
2. Fixed in 72da97b: the 15 `GAIA_ASSERT` exception tags of `SpecificationNode` are listed under "Exception tags" in PORTING_COMMENTS.md, each with the C# exception it replaces.
3. Fixed in 72da97b: `GetParent`'s remarks add a Port sentence: a parent's destructor sets it to null in each child still held elsewhere, so such a node reports null and can be added under another parent, where the C# refuses it. The same is recorded in the node bullet of Calls made, and the comment is listed.
4. Recorded in 72da97b: `RemoveChild` has Port remarks saying the node lets go of its `std::shared_ptr`, so a child nothing else holds is freed before the call returns, and a caller that means to put it back holds a `std::shared_ptr` first rather than a reference reached through `GetParent`; the node bullet in Calls made says the same.
5. Fixed in 72da97b: every out local in `SpecificationNode.cpp` and `.inl` carries `// Port only: the local the C# declares inside the call as out <Type> <name>.` (the 15 text locals, pitch, yaw and roll, and choice).
6. Fixed in 72da97b: `TextProblem` reads the characters before the first ill-formed bytes first, so a character XML cannot carry that stands earlier is named, as the C# names the first wrong character (`"a\x01\xED\xA0\x80"` now reports U+0001); a remark on `TextProblem` and the "Text that is not well-formed UTF-8" record say so.
7. Fixed in 72da97b: the `IsTypeName` comment says only that the C# static field is set before `IsTypeName` runs, which a constructor registering a name may precede, and that the C++ promises no more.
8. Fixed in 20a00c1: `SpecificationNode::DefaultLogSink` and every other static `TraceLogSink` in the library are `constinit`.
9. Fixed in 72da97b: the reads through `root` and `probe` in `SpecificationNodeSpec` check the pointer in the same check, and `ReadsBackTheTreeItWrote` in the host spec checks the pointer and each child list's size before indexing; `NamesTheElementAsTheDocumentSpellsIt` also requires its root first.
10. Fixed in 72da97b: `string.Replace` is a port-only fixture helper `Replace`, marked `// Port only:`, as Calls made says.
11. Recorded in 72da97b: Calls made (Specs) now says the enums a spec declares stand in a `<Fixture>Helpers` namespace beside the fixture, pulled in by a `using namespace` directive, so the `DescribeEnumeration` hook is a free function found by argument-dependent lookup, and names `SpecificationNodeSpec`, `SpecificationNodeHostSpec.Stance`, `EnumerationTableSpec` and `ValueParsingSpec`'s helpers.
12. Fixed in 72da97b: the host spec says "code outside the library" and "public in the game's own code as a host's types are", and both lines are listed in PORTING_COMMENTS.md.

## Group 22

### Findings

### Specifications: XML reader and writer

None of these C++ files existed at `dce4a3f`, so I read every pair whole. To check how well the C++ matches .NET in what it accepts and refuses, I compiled two probes outside the repository, in `/tmp`. The repository itself was not built or changed. The first probe is a .NET 10 console program that compiles `Gaia.Core/**/*.cs` and calls the real C# `XmlSpecificationReader` and `XmlSpecificationWriter`. The second links an out-of-tree build of `GaiaCore` and pugixml. Both probes received the same documents:

- every BMP character in 30 shapes, including all 18 of `SweepShapes`;
- about 400 hand-written edge cases;
- 400,000 randomly mutated documents.

For each document I compared whether it was accepted, the tree read, every report up to the parser's own sentence, and the writer's output for each accepted tree.

Outside the findings below, the two agree everywhere: on documents accepted and refused, on the line of each report, on the trees read, and on the text written. That includes namespaces, duplicate attributes, the XML declaration, BOM, NUL, CR/LF/CR-only line counting, comments, CDATA, stray text and character references.

1. **Exponential time on nested entity references (C++ hangs where .NET refuses at once).**
   - C#: `XmlSpecificationReader.cs:61` (`XDocument.Parse`). Its reader settings cap entity expansion with `MaxCharactersFromEntities` = 10^7.
   - C++: `XmlSpecificationReader.cpp:1536-1607` (`RefusedInEntityValue`), called from `CheckReferences` at 1515-1524.
   - What differs: the C++ walks into each referenced entity every time the reference appears. It has no memoization and no expansion limit. For a "billion laughs" document with 7 levels of 10 references, .NET refuses in 0.5 s with "The document could not be parsed. The input document has exceeded a limit set by MaxCharactersFromEntities." That report has no line. The C++ takes 10.5 s and then reports "Line 1, the document declares a document type". Each further level multiplies the C++ time by 10: about 100 s at 8 levels and about 17 min at 9.
   - Why it matters: a malformed or hostile brain file freezes the loader in C++, while the C# refuses it at once. The report also differs, in both kind and line.
2. **The line is wrong when the text ends inside a start tag that spans lines.**
   - C#: `XmlSpecificationReader.cs:61-70`.
   - C++: `XmlSpecificationReader.cpp:1897-1996` (`OffsetOfOpenStartTag`). It returns `tagStart` at 1934-1937 and 1976-1979. Its summary at 1891-1896 says .NET names "the tag's opening bracket when the text ends inside the tag otherwise".
   - What differs: .NET does not name the opening bracket once line breaks have been read inside the tag. Examples (.NET line, then C++ line):
     - `"<a>\n<b\nc='1' "`: 3, then 2.
     - `"<a>\n<b c=\n"`: 3, then 2.
     - `"<a b=\n\n "`: 3, then 1.
     - `"<b\n c='1'\n d='2'\n"`: 3, then 1.
     - `"<a>\r\n  <b c='\n1' "`: 3, then 2.
   - Why it matters: the brief requires the reported line to equal .NET's ("Line numbers ... must equal .NET's"). Both refuse these documents; only the line differs.
3. **The line is wrong for an end tag cut off before a line break.**
   - C#: `XmlSpecificationReader.cs:61-70`.
   - C++: `XmlSpecificationReader.cpp:2011-2019`.
   - What differs: for an unfinished end tag the C++ returns pugixml's offset. .NET reports the end of the text, counting the line breaks after the name. Examples (.NET line, then C++ line):
     - `"<a></a\n"`: 2, then 1.
     - `"<a></a \n\n"`: 3, then 2.
     - `"<a>\n<b/></a\n"`: 3, then 2.
   - Why it matters: the same rule as finding 2.
4. **Processing instructions are mapped to the wrong place.**
   - C#: `XmlSpecificationReader.cs:61-70`.
   - C++: `XmlSpecificationReader.cpp:2069-2084` (the `status_bad_pi` branch).
   - (a) When a target is followed by `?` but not `>`, and no `?>` follows later, the C++ treats the instruction as unclosed and names the end of the text. .NET names the `?` ("cannot be included in a name"). Examples (.NET line, then C++ line):
     - `"<?p?\n<a/>"`: 1, then 2.
     - `"<a>\n<?p?\n</a>\n"`: 2, then 4.
   - (b) When an unclosed instruction holds only its target and then a line break, `hasTarget` is false (`offset > targetEnd` fails), so pugixml's offset is used. .NET names the end of the text. Examples:
     - `"<?pi\n"`: 2, then 1.
     - `"<?x\n"`: 2, then 1.
     - `"<?xml version=\"1.0\"\r"`: 2, then 1.
   - Why it matters: the same rule as finding 2.
5. **A comment does not match .NET's behavior, and the code it describes accepts what .NET refuses.**
   - C++: `XmlSpecificationReader.cpp:620-624` and the code at 633-670 (`ReadExternalId`). The comment says ".NET takes the system identifier after a public one with no white space between them". The code skips optional white space before the second literal.
   - What .NET does: .NET 10 refuses `PUBLIC 'p''x'` with "''' is an unexpected token. Expecting whitespace." It does so in a DOCTYPE, an ENTITY and a NOTATION alike. (The "lets it name a fragment" half of the comment is true.)
   - Result: for `"<!DOCTYPE a PUBLIC\n'p''x'><a/>"` .NET reports a parse error at line 2, and the C++ reports "declares a document type" at line 1.
6. **Documents with a document type: the C++ checks less than .NET, or something different, so the report and the line differ.**
   - C#: `XmlSpecificationReader.cs:61-82`.
   - C++: `DocumentTypeChecker` (417-1240), `CheckReferences` (1495-1528) and `RefusedInEntityValue` (1536-1607).
   - Both always refuse these documents. Examples (.NET report, then C++ report):
     - An entity whose replacement text is not balanced. `"<!DOCTYPE a [\n<!ENTITY e '<b>'>\n]>\n<a>\n\n&e;</a>"`: .NET "Incomplete entity contents", line 2; C++ "declares a document type", line 1. The same happens for `'</b>'`, `'<b/><c>'` and `'x</a>'`.
     - A character reference inside an entity value that expands to `<` or to an invalid character (`'&#60;'` in an attribute or in content, `'&#38;#1;'`): .NET parse error at the entity's line; C++ "declares a document type".
     - A reference to an unparsed (NDATA) entity in content: .NET parse error at the reference's line (7 in the probe); C++ line 1.
     - Markup inside an entity, such as a duplicate attribute in `'<b c="1" c="2"/>'`: .NET parse error; C++ "declares a document type".
     - The ATTLIST attribute name `:`: .NET refuses at line 0, so the C# report has no line. The C++ takes it, because `NameRule::DtdQualified` allows a leading colon (203, 944, 964).
     - Running the other way, a general entity declared through a parameter entity (`<!ENTITY % p '<!ENTITY e "y">'>%p;`): .NET accepts the parse and reports the document type at line 1. The C++ does not expand parameter entities, so it reports `&e;` as undeclared at its own line (7).
     - A redeclared predefined entity (`<!ENTITY lt '<'>`): .NET keeps the built-in meaning and reports the document type. The C++ uses the declared value and reports a parse error.
     - A CDATA section in an entity value: the `]]>` check at 1576 refuses it. .NET accepts it and reports the document type.
   - Why it matters: the brief asks for the same line wherever .NET refuses. These are document-type documents, which are refused either way, so the effect is limited to the line and the kind of report.
7. **Case-blind duplicates outside Latin-1: the reader accepts what the C#'s refuses, and the writer writes text the C# cannot load.**
   - C#: `XmlSpecificationReader.cs:134` and 255. These are `IsTypeName` and `IndexOfAttribute`, which go through `AiString`.
   - C++: `XmlSpecificationReader.cpp:2524` and 2691.
   - Examples: the C# refuses `<a K="1" k="2"/>` (where K is U+212A KELVIN SIGN) and `<a Σ="1" σ="2"/>` with "carries … twice". The C++ accepts both and writes them back unchanged, so a tree the C++ reads or builds can write text that the C# refuses.
   - This follows from the recorded `AiString` limit under "Strings" in "Calls made", which is not a finding by itself. That call says "No name in the library or its specs uses them". It does not say that the reader then accepts documents .NET refuses, which breaks the brief's "Wherever .NET refuses a document, the C++ must refuse it too", or that written text may then fail to load in the C#. Of the BMP characters, the sweep's `"<a {c}=\"1\" k=\"2\"/>"` shape turns up only U+212A.
8. **The reader specs read through a pointer that may be null without checking it.**
   - C#: `XmlSpecificationReaderSpec.cs:82-86, 95, 112-114, 132, 150-151, 165, 181, 196-197, 289-290, 303-305, 316-318, 462-463`. These are `root!.…` inside `Assert.Multiple` or after `TryRead`.
   - C++: `XmlSpecificationReaderSpec.cpp:51-55, 63, 77-79, 94, 108-109, 120, 132, 144-145, 230-231, 240-242, 250-252, 392-393`. These are `CHECK(root->…)` and `root->GetChildren()[0]` with no `root != nullptr &&` check.
   - What differs: "Calls made" under Specs says a read through a pointer the C# dereferences with `!` checks the pointer first in the same check, "so a failed load fails the check as NUnit fails it, rather than ending the run". These checks do not, and indexing `[0]` on an empty child list is undefined behavior where NUnit fails the test.
   - Why it matters: a regression in the reader crashes the spec program instead of failing one test.
9. **Minor: `TryRead` on one reader is no longer re-entrant.**
   - C#: the C# reader holds no mutable state.
   - C++: `XmlSpecificationReader.h:106`, `XmlSpecificationReader.cpp:2469-2492`. The port-only `_buildProblem` member makes the reader stateful, so two threads calling `TryRead` on one reader, for example through one `GaiaLoader`, would race.
   - Nothing in the C# promises that concurrent use is safe, and the specs use one reader per thread, so this is minor. It is not recorded under "Calls made" ("The catch in `TryRead`" describes `_buildProblem` but not this consequence).
10. **Minor: a static sink without `constinit`.**
    - C++: `XmlSpecificationReader.h:101` and `XmlSpecificationReader.cpp:2417` (`static TraceLogSink DefaultLogSink`).
    - This is a namespace-scope static object, neither `constexpr` nor marked `constinit`. It is constant-initialized in practice, because `TraceLogSink` has only an implicit constructor. The "Values set at start-up" rule asks for `constinit` or a function-local static. The same pattern is used for `ActionBase`, `Brain` and `VariableConsiderationBase`.

`XmlSpecificationWriter.cs` / `.h` / `.cpp`: no findings. The port is statement for statement, and its added `// Port:` comment is accurate. For every tree both readers built from the corpus above, the C++ and C# writers produced identical text.

`XmlSpecificationWriterSpec.cs` / `.cpp`: no findings beyond the recorded calls. These cover the start-up rule for `BuildAttempts`, asserts standing in for exceptions in the sweep, sequential sweeps, and the `ReplaceLineEndings` and `Describe` bool spelling helpers. Every assertion tests what the C# tests.

`XmlSpecificationReaderSpec.cs` / `.h` / `.cpp`: finding 8 only. The dropped `XDocument.Parse` assertions and the prefix-only checks of the parser sentence are covered by "Calls made".

Read: Gaia.Core/Specifications/XmlSpecificationReader.cs with cpp/Gaia.Core/Specifications/XmlSpecificationReader.h/.cpp; Gaia.Core/Specifications/XmlSpecificationWriter.cs with cpp/Gaia.Core/Specifications/XmlSpecificationWriter.h/.cpp; Gaia.Core.Tests/Specifications/XmlSpecificationReaderSpec.cs with cpp/Gaia.Core.Tests/Specifications/XmlSpecificationReaderSpec.h/.cpp; Gaia.Core.Tests/Specifications/XmlSpecificationWriterSpec.cs with cpp/Gaia.Core.Tests/Specifications/XmlSpecificationWriterSpec.cpp.

### Answers

#### 22: Specifications: XML reader and writer
7. Fixed in bbc7564: `AiString` now lowers every code unit as `char.ToLowerInvariant` does, from the generated table. So `IndexOfAttribute` and `IsTypeName` treat names as the C# does, and the reader refuses `<a K="1" k="2"/>` (U+212A) and `<a Σ="1" σ="2"/>` with "carries … twice", as the C# does. Twelve hand documents were added to `xml_read` and `xml_write`, and all match .NET. Kelvin/k, Σ/σ, Ā/ā, А/а, and ā/Ā on an element nested under a Greek one are refused as duplicates. ς/σ and İ/i are read, because lowering keeps them apart, as in .NET. ẞ/ß, µ/μ, Cherokee, Mtavruli and Deseret names are refused as names by both parsers. The "Strings" call no longer records a limit.

#### 22: Specifications: XML reader and writer
1. Fixed in 928acee: the reader expands each internal entity's replacement text once and remembers what it found, so the walk is linear, and counts the characters every reference brings in as .NET does; past MaxCharactersFromEntities (10,000,000) it refuses with .NET's report, "The input document has exceeded a limit set by MaxCharactersFromEntities.", and no line. Billion-laughs documents of 9, 20 and 30 levels now give .NET's report in about 1.7 seconds for the three, and documents at and around the limit agree with a .NET 10 probe that calls the C# reader.
2. Fixed in 928acee: `OffsetOfOpenStartTag` names the start of the white space a start tag ends in (since .NET takes that white space's line breaks back), or the end of the text when the tag ends in a name, a value or after an equals sign. All five examples, and 360 prefixes of multi-line start tags, now report .NET's line.
3. Fixed in 928acee: an end tag cut off at the end of the text is named at the end of the text, counting the line breaks after its name except a last lone CR, as .NET does. The three examples and more of the same shape (CR, CR LF, spaces) match .NET.
4. Fixed in 928acee: a processing instruction is named at the first character after its target that is neither white space nor `?>`, and one never closed is named at the end of the text, whatever follows its target. The five examples match .NET, as do unclosed instructions with inner `<?`, empty targets and the XML declaration.
5. Fixed in 928acee: a `PUBLIC` identifier now needs white space before its system literal, in a document type, an entity and a notation, as .NET requires, and the comment says so and keeps the fragment half. The example and its ENTITY and NOTATION forms report .NET's line.
6. Fixed in 928acee: replacement texts are now checked as .NET reads them: balance and end tags (including .NET's rule on the depth an entity must end at), character references that bring in `<` or a character XML cannot carry, references to undeclared, recursive, unparsed and (in attributes) external entities, comments, processing instructions and CDATA, with the line counted through the replacement text; a general entity declared inside a parameter entity is honoured, a redeclared predefined entity keeps its meaning, and a colon may start the local name of a document type's qualified name (`<!DOCTYPE a::>`). Every example in the finding now gets .NET's report kind and line, and about 2,000,000 generated documents (some 160,000 of them with a document type, 11,000 of those built around nested entities) show no other difference. Recorded in 928acee: three shapes still differ and are listed exactly under "The XML parser" in Calls made: an entity that leaves an element open that the next end tag closes, followed by a later mismatched end tag (.NET reports the mismatch at its line, the C++ "declares a document type" at line 1); an ATTLIST default attribute whose name has an undeclared prefix or a lone leading colon (.NET "undeclared prefix" at the declaration's line, or "Name cannot begin with the ':' character" with no line; C++ "declares a document type", line 1); and markup in a replacement text wrong in another way, such as a repeated attribute (same line 1, different kind).
7. Fixed by the case-mapping change on branch fix-casemap.
8. Fixed in 928acee: every read through `root` in `XmlSpecificationReaderSpec` checks the pointer in the same check, indexed reads check the size first, and `SeparatesTheTypeFromTheOtherAttributes` requires the root and a child before reading on.
9. Recorded in 928acee: the reader's header remarks and the `_buildProblem` comment say a reader holds the state of one read, so one reader serves one thread at a time, and "The catch in TryRead" in Calls made says so, adding that a loader reading on several threads gives each its own reader.
10. Fixed in 20a00c1: `XmlSpecificationReader::DefaultLogSink` and the nine other static `TraceLogSink` objects in the library are `constinit`, which compiles with g++ and clang; the "static default sinks" record says so.

## Group 23

### Findings

### Weight functions: values, base, constant, boolean, string

1. **Gaia.Core.Tests/WeightFunctions/WeightFunctionConversionSpec.cs:30-37, C++ cpp/Gaia.Core.Tests/WeightFunctions/WeightFunctionConversionSpec.cpp:67-77.** The C++ calls `function->ConvertsBool()` and the other three flags, and builds lambdas that call `function->Calculate...`, without first checking that `function` is not null. In C#, `function!` sits inside `Assert.Multiple`, so if `TryCreate` fails, NUnit reports the `NullReferenceException` as a failure and the run continues. In C++ a failed `TryCreate` leaves `function` null, and the next line dereferences it. That is undefined behavior and in practice ends the run. This breaks the Calls made rule under "Specs": a read through a pointer the C# dereferences with `!` checks the pointer in the same check (`(loaded != nullptr && loaded->...)`), so a failed load fails the check instead of ending the run. It only matters when a registered weight function fails to load from a bare element, but that failure is exactly what this test exists to catch.

2. **WeightFunctionConversionSpec.cs:43-54, C++ WeightFunctionConversionSpec.cpp:36-44 (`Converts`).** The C# catches only `NotSupportedException`. Any other exception from a calculation escapes and fails the test. The C++ counts every assert the calculation fails, of any kind, as "does not convert". Suppose a function's `Calculate...` asserted for some other reason (for example, a misuse assert inside a calculation that does convert) while its flag says false. The C++ test would pass where the C# test fails. The C++ test is weaker: it never checks that the assert was the "<Type> cannot convert a ..." assert, although `AssertRecorder::GetLastMessage()` is available for that check. Calls made records the counting approach, but not this loss of precision.

3. **Gaia.Core.Tests/WeightFunctions/WeightValuesSpec.cs:141, C++ cpp/Gaia.Core.Tests/WeightFunctions/WeightValuesSpec.cpp:39-47 (`RankAttributeOver`).** C# `Single(attribute => attribute.Spelling == "Rank")` throws when no attribute or more than one attribute is spelled "Rank", so the helper also checks that exactly one Rank attribute exists. The C++ dereferences the result of `std::find_if` without comparing it with `end()`:
   - If no attribute matches, that is undefined behavior (a read past the vector) instead of a test failure.
   - If two attributes match, the C++ quietly takes the first.

   The `// Port:` comment says DescribeAttributes names Rank once, which assumes the property that `Single` checks. This is minor while `DescribeAttributes` stays as it is, but the test no longer guards against a regression in that property.

No finding in these pairs, for the lines changed since `dce4a3f` (or the whole file for the new ones):
- `WeightValues` (`.h`, `.cpp`): the attributes, `Attributes`, `Description`, `DescribeAttributes`, `Number` and both `TryRead` are statement for statement, in the C# order. The `Equals(object)` marker is now `// Not in C++:`.
- `WeightFunctionBase` (`.h`, `.cpp`): `Init` (`final`, per Calls made) and `OnInit` are ported. The three assert messages now use `GetTypeName()`, as the brief asks.
- `ConstantWeightFunction` (`.h`, `.cpp`): `Description`, `OnInit` and `GetTypeName` are ported.
- `BooleanWeightFunction` (`.h`, `.cpp`): `Builder`, `TrueSlot`, `FalseSlot`, `Description`, `OnInit` and `GetTypeName` are ported. Each inline slot points at `WeightValues::Description()`, a function-local static built first, so it outlives the slot.
- `StringWeightFunction` (`.h`, `.cpp`, new): members are in the C# order. `EntryDescription` is a port-only StaticFields member placed just before `EntrySlot`, per Calls made. `OnInit` keeps the `||` short circuit. `CalculateString` goes through `Porting::TryGetValue` on an `unordered_map` and allocates nothing.
- `ConstantWeightFunctionSpec`, `BooleanWeightFunctionSpec` (changed parts) and `StringWeightFunctionSpec` (new): every test and assertion is present with the same expected values and messages. No number text differs.

Read: WeightValues.cs / WeightValues.h+.cpp; WeightFunctionBase.cs / .h+.cpp; ConstantWeightFunction.cs / .h+.cpp; BooleanWeightFunction.cs / .h+.cpp; StringWeightFunction.cs / .h+.cpp; WeightValuesSpec.cs / .cpp; ConstantWeightFunctionSpec.cs / .cpp; BooleanWeightFunctionSpec.cs / .cpp; StringWeightFunctionSpec.cs / .cpp; WeightFunctionConversionSpec.cs / .cpp. For the pilot files (all but StringWeightFunction, StringWeightFunctionSpec and WeightFunctionConversionSpec), only the diff against dce4a3f was reviewed.

### Answers

#### 23: Weight functions: values, base, constant, boolean, string
1. Fixed in 97cc696: each of the four checks reads `function` as `(function != nullptr && function->Converts...() == Converts(...))`, so a failed `TryCreate` fails the check and does not read through null.
2. Fixed in 97cc696: `Converts` now requires that an assert it counts is the single "cannot convert" assert, checking `AssertRecorder::GetCount()` rose by one and `AssertRecorder::GetLastMessage()` holds " cannot convert a ". Any other assert fails the test, as any exception but `NotSupportedException` gets past the C# catch. Its summary, the PORTING_COMMENTS.md row and the Calls made entry say so.
3. Fixed in 8e7feef: `RankAttributeOver` `REQUIRE`s that an attribute is spelled Rank and that no second one is, as `Single` throws for none or several, before it reads the one found.

## Group 24

### Findings

### Weight functions: float sequence and curve

1. **A pointer the C# dereferences with `!` is read without a null check, against the "Specs" rule in Calls made.** C#: `Gaia.Core.Tests/WeightFunctions/CurveWeightFunctionSpec.cs:202-203` (`loaded.AddendCurve!.Keyframes[0].OutTangent`, `loaded.AddendCurve.Keyframes[1].InTangent`, inside `Assert.Multiple`). C++: `cpp/Gaia.Core.Tests/WeightFunctions/CurveWeightFunctionSpec.cpp:241-242` (`CHECK(loaded.GetAddendCurve()->GetKeyframes()[0].GetOutTangent() == 1.0f)` and the `[1]` line). Calls made says such a read "checks the pointer first in the same check (`(loaded != nullptr && ...)`), so a failed load fails the check as NUnit fails it, rather than ending the run". Here it does not. If `Init` fails, or loads no AddendCurve, `GetAddendCurve()` is null and the spec program crashes on a null dereference. In C# that test would just fail. If the curve holds fewer than two keyframes, `[0]` or `[1]` is an unchecked `std::vector` index, which is undefined behavior; the C# indexer throws and fails the one test. The test still checks the same thing when the load succeeds, but a regression would crash the run (or misbehave under the sanitizers) and the other tests' results would be lost.

2. **A copied comment says "throws", which is not true of the C++, and it is not listed in PORTING_COMMENTS.md.** C#: `CurveWeightFunctionSpec.cs:357-360` ("...A MultiplierCurve is read again for negative keyframes, and a malformed piece let through there throws in that read instead."). C++: `CurveWeightFunctionSpec.cpp:397-400`, the same words. In C++ a curve left null and then read in `WarnAboutNegativeKeyframes(*child, *loadedMultiplierCurve, ...)` (`cpp/Gaia.Core/WeightFunctions/CurveWeightFunction.cpp:253`) is a null dereference, not a throw. Other spec comments that said "throws" were reworded and listed, for example `FloatSequenceWeightFunctionSpec`'s "which asserts" (PORTING_COMMENTS.md row 202). This one was missed. Minor.

3. **Note on a recorded call, not a finding by itself: the loaded random source can dangle outside a brain.** C#: `FloatSequenceWeightFunction.cs:82` (`RandomSource = creationData.RandomSource;`). C++: `cpp/Gaia.Core/WeightFunctions/FloatSequenceWeightFunction.cpp:147` (`SetRandomSource(creationData.GetRandomSource())`). Unless the game set its own source, this points into the creation data's shared `DefaultSources`. Calls made says the brain keeps a share of them. A function loaded through the factories outside a brain, which outlives every copy of its creation data, would read a freed source on its next `OnSelect` or `AddEntry`. The C# collector keeps the source alive. The C++ follows "Weight functions" and "The reasoner, the brain and the actor" in Calls made as written, and no spec in this group hits the case: each `loaded` is declared after `parsed` and freed first.

Pairs with nothing to report:
- `FloatSequenceEntry.cs` / `cpp/Gaia.Core/WeightFunctions/FloatSequenceEntry.h`, `.cpp`: unchanged since `dce4a3f`, so nothing to report.
- `FloatSequenceWeightFunction.cs` / `.h`, `.cpp` (changed since the pilot: StaticFields, `Description`, `OnInit`, `TryLoadEntry`, `GetTypeName`): nothing beyond note 3. The StaticFields are built in the C# order. `OnInit` and `TryLoadEntry` match statement for statement, including the order of the three checks, the `<=` in the RerollOnSelect check, the construct-then-set-then-`AddEntry` order, and the report texts. The reworded remarks and the Stryker lines are listed in PORTING_COMMENTS.md.
- `CurveWeightFunction.cs` / `.h`, `.cpp`: nothing to report. Members and StaticFields are in the C# order. `linesByInput` compares keys by `float.Equals` and `float.GetHashCode` as the C# dictionary does. `CalculateFloat` keeps `?. ?? 0f / 1f`, the clamp and `Rank`, and allocates nothing. The setters' ownership remarks are listed.
- `FloatSequenceWeightFunctionSpec.cs` / `.cpp` (changed since the pilot: the 12 loading tests, which the pilot skipped): every assertion and expected value matches. The test count is 27 in both, and no test is skipped.
- `CurveWeightFunctionSpec.cs` / `.cpp`: 16 tests in both. The 8 `[TestCase]` rows are in the C# order, with `BuildCurves()` run again for each row. Expected values are unchanged. Findings 1 and 2 only.

Read: FloatSequenceEntry (.cs / .h, .cpp; pilot, diff empty), FloatSequenceWeightFunction (.cs / .h, .cpp; pilot, diff read), CurveWeightFunction (.cs / .h, .cpp), FloatSequenceWeightFunctionSpec (.cs / .cpp; pilot, diff read), CurveWeightFunctionSpec (.cs / .cpp).

### Answers

#### 24: Weight functions: float sequence and curve (finding 3 only)
3. Recorded in 3c410ab: the same Calls made entry as 01-3 names FloatSequenceWeightFunction, and "Weight functions" says a function loaded outside a brain relies on a copy of the creation data; the `RandomSource` remarks now say the same as the region's (as a Port note), with its PORTING_COMMENTS.md row updated.

#### 24: Weight functions: float sequence and curve
1. Fixed in 97cc696: both tangent reads check `GetAddendCurve() != nullptr` and the keyframe count (`!empty()` for `[0]`, `size() > 1` for `[1]`) in the same check.
2. Fixed in 97cc696: the comment now says a malformed piece let through in the MultiplierCurve "leaves that read a null curve to read through instead", and a PORTING_COMMENTS.md row lists the rewording.
3. Recorded on branch fix-lib.

## Group 25

### Findings

### Integration: guard, allocation, determinism, cooldown

1. **DeterminismSpec: a failed load or a missing monitor ends the whole run instead of failing one test.** C# `Gaia.Core.Tests/Integration/DeterminismSpec.cs` lines 185, 193, 216-220 and 229 (`brain!.Enable()`, `brain.Monitor!`, `root!`, `firstBrain!`, `secondBrain!`). C++ `cpp/Gaia.Core.Tests/Integration/DeterminismSpec.cpp` lines 187, 195, 224-229 and 238 (`brain->Enable()`, `*brain->GetMonitor()`, `*root`, `firstBrain->Enable()`, `secondBrain->Enable()`, `*firstBrain->GetMonitor()`). In C# a null there throws a `NullReferenceException` (or, for `Monitor!`, hands back null and throws at the first read), and NUnit fails that one test and goes on. In C++ the same null is dereferenced, which is undefined behavior and in practice ends the spec program. The C++ never checks the pointer first. Calls made asks for that check only for reads inside an assertion ("so a failed load fails the check as NUnit fails it, rather than ending the run"), so the rule is not broken. But these helpers lose the same C# behavior. It matters only if the snippet stops loading. Then every later test goes unreported, where the C# reports one failure.

2. **DeterminismSpec: the comment on the fixture's lists does not match the code.** C++ `DeterminismSpec.cpp` lines 106-115. The port-only comment says "The brains are declared last, so they are freed first", and Calls made says `_brains` is "declared last". But `_standingStringTableSink` (line 115) is declared after `_brains`. It is a reference, so nothing is destroyed out of order, and `_brains` is still freed before `_logSinks` and `_timeSources`. The comment's wording is the only problem. Minor.

3. **DeterminismSpec: `==` stands in for NUnit's `Is.EqualTo` on floats.** C# lines 109-110, 147, 159 and 160 compare `Roll`, `Rank` and `Weight` with `Is.EqualTo`. NUnit counts NaN equal to NaN there. C++ lines 146, 158, 159 and 291 use plain `==`, which does not. No NaN reaches these values: a roll is in [0, 1), and an unranked record holds `WeightValues::NoRank`, which is `float.MinValue` and not NaN. So no result changes. Minor.

4. **AllocationSpec: `BuildMonitoredBrain` makes the monitor before the brain.** C# `Gaia.Core.Tests/Integration/AllocationSpec.cs` line 91 builds the brain with `new Brain(reasoner)` and then the monitor in the object initializer. C++ `cpp/Gaia.Core.Tests/Integration/AllocationSpec.cpp` lines 191-193 makes `_brainMonitor` first, then the brain, then calls `SetMonitor`. Neither constructor has a side effect that depends on the other, so the swap is minor. Related: each call replaces the fixture's single `_brainMonitor` and frees the previous monitor. A second call in one test would leave the first brain naming a freed monitor. No test makes a second call today. Minor, but it is a hazard for later edits.

5. **RandomizedCooldownSpec: the second roll is a test-body local that the fixture's option still points at after the local is gone.** C# `Gaia.Core.Tests/Integration/RandomizedCooldownSpec.cs` line 87 (`_cooldownWeightFunction.RandomSource = new FixedRandomSource(0.75f)`). C++ `cpp/Gaia.Core.Tests/Integration/RandomizedCooldownSpec.cpp` lines 139-140 (`FixedRandomSource threeQuartersRoll(0.75f); _cooldownWeightFunction->SetRandomSource(threeQuartersRoll);`). `threeQuartersRoll` is destroyed when the test body ends. The weight function points at it until the fixture's `_option` is destroyed afterwards. Calls made says such a source is a named local "declared before the function that points at it". That rule is not met here, because the function belongs to the fixture. A port-only member, as `_quarterRoll` is, would meet it. Nothing reads the source after the body ends, so no test is affected. Minor, but it is a dangling pointer.

6. **RandomizedCooldownSpec: the port-only members are declared after the option that refers to them.** C++ `RandomizedCooldownSpec.cpp` lines 94-98: `_option` is declared before `_quarterRoll` and `_executed`, so both are freed first. During `_option`'s destruction, the weight function's random source and the `RecordAction`'s list (held by reference) already dangle. The "Teardown order in the integration specs" call explains such an order as "in the C# order". These two members have no C# twin, though, so that reason does not cover them, and they could sit before `_option`. No destructor in the library or `RecordAction` reads either one, so this is minor.

GuardSpec: `cpp/Gaia.Core.Tests/Integration/GuardSpec.cpp` existed at `dce4a3f` and is unchanged since then (empty diff). The C# `GuardSpec.cs` is also unchanged since `dce4a3f`. I found nothing to report in this pair.

AllocationSpec, apart from item 4: the changes since `dce4a3f` are the monitor, `MeasureRegionQueries`, `MeasureGroupCalculations` and five tests that had been skipped. They match the C#: member order, statement order, setter order in each initializer, every assertion and expected value, and the messages. The lifetimes hold: the sources, lists and stores the C# makes inline are named locals declared before the objects that refer to them. The pilot's port-only guard test is unchanged.

Read: Gaia.Core.Tests/Integration/GuardSpec.cs with cpp/Gaia.Core.Tests/Integration/GuardSpec.cpp (pilot file, diff since dce4a3f is empty); Gaia.Core.Tests/Integration/AllocationSpec.cs with cpp/Gaia.Core.Tests/Integration/AllocationSpec.cpp (pilot file, diff since dce4a3f read); Gaia.Core.Tests/Integration/DeterminismSpec.cs with cpp/Gaia.Core.Tests/Integration/DeterminismSpec.cpp; Gaia.Core.Tests/Integration/RandomizedCooldownSpec.cs with cpp/Gaia.Core.Tests/Integration/RandomizedCooldownSpec.cpp.

### Answers

#### 25: Integration: guard, allocation, determinism, cooldown
1. Fixed in cd1e643: RunOnce and RunFleetOnce REQUIRE the brain, the root, both brains and each monitor before reading through them. The C# null dereference there stops the test, so a failed load now fails one test instead of ending the run. Their out locals carry the Port only marker.
2. Fixed in cd1e643: the comment now says the brains are declared after the clocks and the sinks, so they are freed before them. Calls made > The integration specs says the same (dc84e07).
3. Recorded in dc84e07: Calls made > Specs says Is.EqualTo between floats is == throughout the specs, which unlike NUnit fails NaN against NaN. DeterminismSpec's rolls, ranks and weights are never NaN: a roll is in [0, 1), and NoRank is float.MinValue. Changing one spec's form would move it away from every other.
4. Fixed in cd1e643: BuildMonitoredBrain builds the brain first and then attaches a monitor, in the C# order. The monitor is added to a port-only list _brainMonitors, so a second call frees no earlier monitor. Recorded in Calls made > Diagnostics (dc84e07).
5. Fixed in cd1e643: the 0.75 roll is a port-only fixture member _threeQuartersRoll, as _quarterRoll is, so the weight function never names a freed source.
6. Fixed in cd1e643: _quarterRoll, _threeQuartersRoll and _executed are declared before _option. GuardSpec's _zeroRoll and its intruder follow the same rule (port-only _ownedThreats before _brain). The old Calls made item "Teardown order in the integration specs" is rewritten to say that what an object names outlives it (dc84e07).
Note: GuardSpec had no finding of its own, but its roll and intruder were the "fixed roll" and "intruder" that the old teardown record excused. They are fixed in cd1e643 so the record could be rewritten.

## Group 26

### Findings

### Integration: loaded guard, loaded sniper, sniper, malformed configuration

None of the four C++ files existed at `dce4a3f`, so each pair was read whole. Test counts match (LoadedGuardSpec 4/4, LoadedSniperSpec 13/13, SniperSpec 13/13, MalformedConfigurationSpec 5/5). No test is skipped. Every assertion tests what the C# tests, with the same expected values, and no number text is involved. Every C# comment is carried across. Object-initializer setter order, statement order and the order of the RecordAction, sink and option names all match.

1. **SniperSpec: fixture members that the brain points at are destroyed before the brain.** C#: `Gaia.Core.Tests/Integration/SniperSpec.cs:104-116` (fields), `:465` (`halfwayRoll`), `:481` (contacts). C++: `cpp/Gaia.Core.Tests/Integration/SniperSpec.cpp:174` (`_brain`), `:180` (`_halfwayRoll`), `:183` (`_ownedContacts`). Both port-only owners are declared after `_brain`, so they are destroyed first. During that window the cooldown weight function still points at the roll, and the blackboard's entity lists still name the contacts. "Calls made" (Specs, "Owned objects a test hands over") says such a member is "declared before the object". Today `~Brain` and the other library destructors are defaulted and read neither pointer, so nothing observable changes. Minor (a latent dangling pointer).

2. **LoadedSniperSpec: the same destruction order for the brain's random source and the contacts.** C#: `LoadedSniperSpec.cs:61` (`cooldownRolls`, passed as `randomSource:`), `:322-323`. C++: `cpp/Gaia.Core.Tests/Integration/LoadedSniperSpec.cpp:168` (`_brain`), `:175` (`_cooldownRolls`), `:178` (`_ownedContacts`). The loaded brain holds `&cooldownRolls` as its own random source, yet `_cooldownRolls` is destroyed before `_brain`. The contacts are freed while the blackboard lists still name them. This is the same breach of the "declared before the object" call as finding 1. Minor (latent).

3. **LoadedGuardSpec.DropsTheWalkForAThreatOnItsAuthoredRetention: the threat is a test-body local that the brain still names after the test ends.** C#: `LoadedGuardSpec.cs:142-143`. C++: `LoadedGuardSpec.cpp:249-250`. `StubEntity intruder` is freed when the test body returns. `_threats`, and through it the brain's blackboard, keep its address until the fixture is destroyed. The two sniper specs use a fixture-owned `_ownedContacts` for the same situation. Nothing reads the pointer in between. Minor (latent).

4. **MalformedConfigurationSpec: the process-wide string table's sink is left pointing at freed sinks during a test.** C#: `MalformedConfigurationSpec.cs:170, 183-187, 240`. C++: `MalformedConfigurationSpec.cpp:137-138, 151-158, 219`.
   - Each `Loads` builds a `GaiaLoader`, which points `AiStringTable`'s sink at `asWrittenSink` or `logSink`. Both are locals: `logSink` is freed at the end of each change, and `asWrittenSink` at the end of each file.
   - The next `ElementsOf` parse, and the next loader, register `AiString`s while the table points at a freed sink. A hash-collision report (`cpp/Gaia.Core/Strings/AiStringTable.cpp:89`) would then write through a dangling reference.
   - The fixture's destructor (`:82-85`) puts the sink back only after the whole test. In C# the garbage collector keeps each sink alive.
   - The same window exists in `LoadedGuardSpec.RefusesARankSpelledWrongOnATrueElement` (`LoadedGuardSpec.cpp:203-206`), but there nothing is registered between the end of the body and the destructor.
   - Minor: it is reached only on a collision.

5. **MalformedConfigurationSpec, the unregistered-Type change: the evaluation order of two arguments is unspecified.** C#: `MalformedConfigurationSpec.cs:49-50`. C++: `MalformedConfigurationSpec.cpp:307-309`. C# evaluates `parent.RemoveChild(changed)` before `new SpecificationNode(changed.NameSpelling, ...)`. In C++ the two arguments of `InsertChild` may be evaluated in either order. "Calls made" puts arguments with side effects into locals only for random draws. Removal does not change `NameSpelling`, and `fresh` keeps `changed` alive, so the result is the same. Minor.

6. **MalformedConfigurationSpec.Collect: dereferences happen where the C# would only pass null along.** C#: `MalformedConfigurationSpec.cs:224-233`. C++: `MalformedConfigurationSpec.cpp:198, 204, 207`.
   - The C# passes a null `childDescription!` into `Collect` and fails only when something reads it. A childless element with an unregistered Type would just be listed.
   - The C++ dereferences `*SlotOf(...)` and `*childDescription` at once (undefined behavior on null), and `slot.GetAbstraction().value()` can throw `bad_optional_access`.
   - This is reachable only if a shipped file names a Type no factory registers, which the "loads as written" check fails first. Minor (spec code only).

7. **PORTING_COMMENTS.md has no rows for the comments LoadedSniperSpec adds.** C++: `LoadedSniperSpec.cpp:113-114, 174, 177, 185`. `PORTING_COMMENTS.md` lists SniperSpec's equivalent added `// Port:` lines (the `_halfwayRoll` and `_ownedContacts` fields, and `AddContact`). LoadedSniperSpec's identical additions (`_cooldownRolls`, `_ownedContacts`, `AddContact`) have no row. Minor (the list is incomplete).

8. **Out-local comments use a different marker from the one "Calls made" fixes.** C++: `LoadedGuardSpec.cpp:98, 208`, `LoadedSniperSpec.cpp:121, 304`, `MalformedConfigurationSpec.cpp:173`. These are written `// Port: the root/brain the C# declares inside the call as out ...`. "Calls made" (Layout and form, "`out` locals") fixes `// Port only: the local the C# declares inside the call as out <Type> <name>.`, and 28 other spec sites use that form. Minor (marker consistency for the audit scripts).

9. **IntegrationFiles::ReadAllText is narrower than File.ReadAllText** (a helper, not one of the pairs, but every pair here reads through it). C++: `cpp/Gaia.Core.Tests/Helpers/IntegrationFiles.cpp:15-29`.
   - It drops a UTF-8 byte order mark and passes every other byte through.
   - `File.ReadAllText` also detects UTF-16 and UTF-32 byte order marks and replaces malformed UTF-8 with U+FFFD.
   - Both shipped files are plain ASCII, with no byte order mark and no CR, so nothing differs today. Minor.

**guard.xml and sniper.xml: the C++ reads the same bytes.**
- The C++ specs read the files through `IntegrationFiles::PathOf`, which is `GAIA_INTEGRATION_DIRECTORY + "/" + name`.
- `cpp/CMakeLists.txt:74-75` (GaiaCoreTests) and `:83-84` (GaiaCoreHostSpecs) define that directory as `${CMAKE_CURRENT_SOURCE_DIR}/../Gaia.Core.Tests/Integration`, which is `/home/user/gaia/Gaia.Core.Tests/Integration/`. These are the C# project's own files, read in place.
- There is no copy of either file under `cpp/`.
- The C# reads the build-output copies (`CopyToOutputDirectory="PreserveNewest"`, `Gaia.Core.Tests.csproj:28-29`). Those copies are byte-identical to the source files:

| File | sha256 | Git blob |
| --- | --- | --- |
| guard.xml | `0fc734ae…a5c8` | `35a42504…` |
| sniper.xml | `a5eae2f8…cd74` | `fe0fd05c…` |

- The working tree, `HEAD` and `dce4a3f` hold the same blobs.
- guard.xml line 11 is `<True Rank="10"/>`, as `RefusesARankSpelledWrongOnATrueElement` expects.

**Per pair:**
- LoadedGuardSpec: findings 3, 4 and 8; nothing else.
- LoadedSniperSpec: findings 2, 7 and 8; nothing else.
- SniperSpec: finding 1; nothing else.
- MalformedConfigurationSpec: findings 4, 5, 6 and 8; nothing else.

Read: Gaia.Core.Tests/Integration/LoadedGuardSpec.cs ↔ cpp/Gaia.Core.Tests/Integration/LoadedGuardSpec.cpp; LoadedSniperSpec.cs ↔ LoadedSniperSpec.cpp; SniperSpec.cs ↔ SniperSpec.cpp; MalformedConfigurationSpec.cs ↔ MalformedConfigurationSpec.cpp (plus, to check declarations, GaiaLoader.h/.cs, SpecificationNode.h, AiStringTable.cpp, Helpers/IntegrationFiles.h/.cpp, cpp/CMakeLists.txt).

### Answers

#### 26: Integration: loaded guard, loaded sniper, sniper, malformed configuration
1. Fixed in cd1e643: SniperSpec declares _halfwayRoll and _ownedContacts before _sniper and _brain.
2. Fixed in cd1e643: LoadedSniperSpec declares _cooldownRolls and _ownedContacts before _sniper and _brain.
3. Fixed in cd1e643: the intruder is owned by a port-only _ownedThreats declared before _brain and named by a reference local intruder. GuardSpec gets the same change.
4. Fixed in cd1e643: a new Tests Helpers/StandingStringTableSink.h, a copy of the host specs' helper, is declared right after asWrittenSink and after each change's logSink in AssertEveryChangeFailsTheLoad, and after logSink in LoadedGuardSpec.RefusesARankSpelledWrongOnATrueElement. The table is put back before each sink is freed. Calls made lists the helper (dc84e07).
5. Fixed in cd1e643: the removal is taken into a local removedIndex before InsertChild, under a Port line, following the left-to-right evaluation call.
6. Fixed in cd1e643: ElementsOf REQUIREs the root, and Collect REQUIREs the slot, its abstraction and the child description before dereferencing them. One difference remains: the C# would list a childless element of an unregistered Type with a null description and fail later, at "loads as written", while the C++ fails the test at the REQUIRE.
7. Fixed in dc84e07: PORTING_COMMENTS.md has LoadedSniperSpec rows for the field lines and AddContact, plus a GuardSpec/LoadedGuardSpec row for _ownedThreats.
8. Fixed in cd1e643: every out local in LoadedGuardSpec, LoadedSniperSpec, MalformedConfigurationSpec and DeterminismSpec now uses "// Port only: the local the C# declares inside the call as out <Type> <name>." The named-argument and REQUIRE notes are split onto their own Port lines. The two "out _" sites use "// Port only: the local the C# discards as out _."
9. Recorded in 996adbf (both IntegrationFiles headers) and dc84e07 (Calls made > Specs): ReadAllText matches File.ReadAllText for UTF-8 files only, which guard.xml and sniper.xml are. It passes other bytes through, where .NET also decodes UTF-16/UTF-32 BOMs and replaces malformed UTF-8. This is not a behavior change.

## Group 27

### Findings

### Spec helpers

1. **A refused snippet dereferences a null root, and the remark about it misdescribes the C#.** C#: `Gaia.Core.Tests/Helpers/LoadingSpecHelpers.cs:17-19`. C++: `cpp/Gaia.Core.Tests/Helpers/LoadingSpecHelpers.cpp:16-20`, `LoadingSpecHelpers.h:37-40`. When the reader refuses the snippet, `root` is null and `AiCreationData creationData(*root, *factories);` binds a reference to `*nullptr`. That is undefined behavior, with no assert in front of it. In C#, `root!` only silences the compiler: `new AiCreationData(null, ...)` succeeds and stores a null `Node`, and the failure is a `NullReferenceException` later, at the first read of `Node`. So the remark "as in the C#, where the null root fails at once" (also the `PORTING_COMMENTS.md` row for `ParseForLoad`) is not accurate. The brief's null-argument rule says to assert, and say what the C# really does. No spec passes a refused snippet (none of the 166 calls expects a reader error), so this is minor: it can only show after a mistake in a spec. A `REQUIRE(root != nullptr)` or `GAIA_ASSERT` before the dereference, plus a corrected remark, would close it.

2. **The backing fields are placed differently from every other file.** C#: `Gaia.Core.Tests/Helpers/LoadableComponent.cs:9,12`. C++: `cpp/Gaia.Core.Tests/Helpers/LoadableComponent.h:13-16`, `LoadableComponent.cpp:17-18`. The two backing fields sit in a `private:` block at the top of the class, under "// Backing fields of the auto-properties below." Calls made ("Auto-property backing fields") puts them in a `private:` block at the end, under "...above.", and this is the only file under `cpp/` that does otherwise. Also, the C# `{ get; private set; }` gets no port-only private setter here: `Init` writes the fields directly. `RecordingGroupConsideration`, `RecordingWeightFunction` and `StubWeightedConsideration` each add `Set...` setters for the same form. Minor.

3. **Template bodies are in the header.** C++: `cpp/Gaia.Core.Tests/Helpers/TraceComparison.h:29-51` (`Parse` and `SameNumber`). The brief's layout rule says the header declares, the `.inl` defines (`template <...> inline`), and the header includes the `.inl` at its end. `OwnedList.h/.inl` follows that rule. Minor: it is form, not behavior.

4. **The new `RecordAction(log)` constructor does not say who keeps the list alive.** C#: `Gaia.Core.Tests/Helpers/RecordAction.cs:28-37`. C++: `cpp/Gaia.Core.Tests/Helpers/RecordAction.h:45-51`. The action keeps a `std::vector<std::string>&` that the C# keeps alive through the collector. The doc comment keeps the C# words, "The spec owns it and reads it back", but adds no `Port:` sentence that the spec keeps the list alive longer than the action. `HostRecordAction`'s twin constructors have that sentence ("Port: the host owns the list, and keeps it alive longer than the action."). This matters because loaded actions outlive the call that registered the creator (`MalformedConfigurationSpec` uses a local static list for exactly this). Minor.

5. **Two cosmetic slips in `CountingAction`.** C++: `cpp/Gaia.Core.Tests/Helpers/CountingAction.h:3-6, 47`. The added `#include <string_view>` stands above the file's lead comment "Port only: this file has no C# twin...", which in every other port-only file is the first thing in the file. The added `GetTypeName` comment calls the value "the C# type name", but the class has no C# type. Minor.

6. **`ReadAllText` matches `File.ReadAllText` only for UTF-8 files.** C++: `cpp/Gaia.Core.Tests/Helpers/IntegrationFiles.cpp:44-58`, `IntegrationFiles.h:21-25`. It drops a UTF-8 byte order mark and nothing else. `File.ReadAllText` also detects UTF-16 and UTF-32 byte order marks and decodes from them, and it replaces malformed UTF-8 with U+FFFD. The doc says "as File.ReadAllText gives it", which holds for the UTF-8 files it reads (`guard.xml`, `sniper.xml`). Minor.

**Pairs with nothing to report:**
- **RecordAction** (changed since the pilot): the loading constructor, the StaticFields for `Builder`, `DoneAttribute` and `Description`, and `OnInit` all follow the C# statement by statement, with the `out bool isDone` local under the usual `// Port only:` line. Only point 4 above.
- **RecordingGroupConsideration** (new): the members, their order, the `-1` and `true` defaults, the `Count > 0` guard, the order of reads in `CombineWeights` and the `Answer ?? Totals` form (`value_or`, per Calls made) all match. `GetTotals` is also evaluated when `Answer` has a value, but it is a const getter, so nothing observable changes.
- **UnloadableComponent** (new): matches.
- **RecordingWeightFunction, StubConsideration, StubOption, StubWeightedConsideration** (changed only by adding `OnInit` and `GetTypeName`): each `OnInit` returns false with the C# comment word for word, at the C# position, and `GetTypeName` is at the end of the class, per Calls made.
- **RecordActionFactory, RecordingLogSink, StubDataStore, StubEntity**: unchanged since `dce4a3f`, so per the brief there is nothing to report.
- **ThrowingAction** ("Not in C++"): its absence is allowed. Its only user is `BrainSpec.BuildThrowingBrain` (`BrainSpec.cs:514-525`), which is `// Not in C++:` at `cpp/Gaia.Core.Tests/Brains/BrainSpec.cpp:437`. The four tests that use it (`LetsAFaultOutByDefault`, `ContainsAFaultWhenAskedTo`, `ReportsAFaultThatThrowsAgainWhileStopping`, `StaysStoppedWhenEnabledAfterAFault`) are skipped at `BrainSpec.cpp:427-435`, as the brief's "BrainSpec's four fault tests stay skipped" requires. They are in the spec table (25 C#, 22 C++, one of them port-only), and the names script's `NOT_IN_CPP_FILES` lists the file with its reason. One small wording note: the skip reason "covers only FaultPolicy" is loose for `LetsAFaultOutByDefault`, which sets no policy and checks that the exception escapes `Update` and that `Fault` is null. Those are still exception and `Fault` behavior, which the brief puts out of the port, so the skip is allowed.

**Port-only files** (all in `cpp/Gaia.Core.Tests/Helpers/`, no C# twin):
- **OwnedList.h/.inl**: unchanged since the pilot. Needed: 19 spec files use `MakeOwnedList` and 2 use `GetPointers`, since C++ cannot brace-initialize a list of `unique_ptr`. Correct: the comma fold pushes the items in parameter order. The order in which the arguments are evaluated at the call site is left open, which Calls made records.
- **TraceComparison.h/.cpp** (new): needed, used by `GuardTraceSpec` and `LoadedTraceSpec` only, so the header's claim that it is the only place the number-text loosening reaches the trace goldens holds. Correct, checked against `DecisionHistoryWriter.cs:51-110`:
  - the field kinds for the brain, reasoner, cycle and record lines match the C# format (`none` ranks are compared as text, legend lines whole);
  - numbers are read with `from_chars` and must match bit for bit, and an expected number that is not finite fails;
  - field counts are enforced.
  
  Only point 3 above.
- **SameDescription.h/.cpp** (new): needed for `Is.SameAs` on descriptions the port copies (Calls made). It compares every public property the C# exposes: 8 on `AttributeDescription`, 6 on `SlotDescription` (`Inline` by address) and 4 on `ComponentDescription`. `IsSameSlot` is reached only through `IsSameDescription`. Correct.
- **IntegrationFiles.h/.cpp** (new): needed to read the C# project's XML in place. Correct for UTF-8 (point 6).
- **AssertRecorder.h/.cpp** (changed): needed. `GetCount` and `GetLastMessage` mark the running test, and `CHECK_NO_ASSERTS` uses the non-marking `GetCountExpectingNone`, as Calls made describes. Correct.
- **CountingAction.h/.cpp** (changed only by adding `GetTypeName`): needed for the C++-only allocation test. Only point 5 above.
- **AllocationCounter.h/.cpp, SpecSupport.h**: unchanged since the pilot. Needed (the allocation specs; `IsWithin` in 13 spec files).

Read: LoadableComponent, LoadingSpecHelpers, RecordAction, RecordActionFactory, RecordingGroupConsideration, RecordingLogSink (diff only), RecordingWeightFunction, StubConsideration, StubDataStore (diff only), StubEntity (diff only), StubOption, StubWeightedConsideration, ThrowingAction (C# only, with BrainSpec's use), UnloadableComponent; port-only OwnedList, TraceComparison, SameDescription, IntegrationFiles, AssertRecorder, CountingAction, AllocationCounter (diff only), SpecSupport.

### Answers

#### 27: Spec helpers
1. Fixed in 996adbf: ParseForLoad REQUIREs the root before AiCreationData reads it, and its out local carries the marker. The remark now says what the C# does: it passes the null root into the data and fails at the first read of Node. The PORTING_COMMENTS row is corrected (dc84e07), and Calls made > Factories ("A loading test's creation data") says the same.
2. Fixed in 996adbf: LoadableComponent's backing fields move to a private block at the end under "Backing fields of the auto-properties above.". Port-only private setters SetReceivedCreationData and SetInitCount sit after the getters, and Init writes through them, as RecordingWeightFunction does. Calls made > Layout ("Auto-property backing fields") records the setter form (dc84e07).
3. Fixed in 996adbf: Parse and SameNumber are declared in TraceComparison.h, defined `template <...> inline` in a new TraceComparison.inl, and the header includes the .inl at its end.
4. Fixed in 996adbf: both RecordAction constructors add "<remarks>Port: the spec owns the list, and keeps it alive longer than the action.</remarks>", with a PORTING_COMMENTS row (dc84e07).
5. Fixed in 996adbf: CountingAction's lead comment is now the first thing after #pragma once. Its GetTypeName comment says "the class's own name, since it has no C# type".
6. Recorded in 996adbf and dc84e07: same as 26-9, ReadAllText's remarks and Calls made say it matches File.ReadAllText for UTF-8 files only.
Note: ThrowingAction skip reason ("covers only FaultPolicy" is loose for LetsAFaultOutByDefault): not changed. The finding allows the skip, and the four tests are still exception and Fault behavior, which the brief keeps out.

## Group 28

### Findings

### Host specs: geometry

Neither C++ file existed at `dce4a3f`, so I read the whole pair.

1. **`out _` local left uninitialized, unlike the recorded call.** C# `Gaia.Core.HostSpecs/GeometryHostSpec.cs:931` (`IsInFootprint(InPlane(local, out _))`). C++ `cpp/Gaia.Core.HostSpecs/GeometryHostSpec.cpp:282` declares `float height;`. Under "Specs", "Out parameters in specs", Calls made says `out _` becomes a value-initialized named local and gives `float height{};` as its example. `PlanarRegionBase::InPlane` always writes `height`, so nothing reads an indeterminate value. Minor.

2. **`readonly` dropped.** C# `GeometryHostSpec.cs:977` declares `private readonly Vector3? _waypoint;`. C++ `GeometryHostSpec.cpp:356` declares a non-const `std::optional<Vector3> _waypoint;`, assigned in the constructor body as the C# assigns it. Nothing writes it afterwards. Minor.

3. **Checked cast and null region become unchecked.** C# `GeometryHostSpec.cs:873` casts with `(HostRegionConsideration)`, which throws `InvalidCastException` on a wrong type. `Region!` can hand back null, which then fails the test with a `NullReferenceException`. C++ `GeometryHostSpec.cpp:176-178` uses `static_cast` (a call in "The host specs" records this) and dereferences `GetRegion()` with no null check. A wrong type or a null region would be undefined behavior rather than a failed test. The REQUIREs before it, plus the slot held to 1..1, rule this out for both loads in the file. Minor.

4. **The helper can be called only once per test.** C# `GeometryHostSpec.cs:840-874` is static, and each call makes fresh objects that the collector keeps alive. C++ `GeometryHostSpec.cpp:121-179` stores them in fixture members `_logSink`, `_selections`, `_factories`, `_timeSource` and `_brain` (lines 382-387), as Calls made describes. A second call in one test would:
   - free the first call's sink while the string table and the first brain still point at it;
   - free the first factories and list while the first brain lives;
   - leave the region handed back by the first call dangling once `_brain` is replaced.

   Today each of the two tests that use the helper calls it once, so nothing shows. It is a lifetime trap for a later test that loads twice. Minor.

**Internal members.** The C++ host spec calls nothing declared under `// Internal to the library.` I checked every library member it reaches against the C++ headers and the C# accessibility:
- RegionBase, PlanarRegionBase and PolygonRegionBase's `DescribeShape`, `DescribeFootprint`, `LoadFootprint`, `IsInFootprint`, `InPlane`, `OutOfPlane`, `TryGetRandomFootprintPoint` and `TryRejectionSample`. These are protected in both languages.
- The region setters, `AddPlane` and `AddCorner`.
- `AiCreationData`'s `GetNode`, `GetFactories` and `ForChild`. All public; only the constructor is internal, and the spec does not call it.
- `ComponentFactory`'s `Register` and `TryCreate`, and `FactorySet`'s getters.
- `GaiaLoader`'s constructor and `TryLoadBrain`.
- `Brain::GetRootReasoner`, `ReasonerBase::GetOptions`, `OptionBase::GetConsiderations` and `SpecificationNode::GetChildren`.
- `ConsiderationBase::SetWeights`, which is protected.
- The target setters and `TryGetPosition` / `TryGetTransform`.
- `Curve`'s `AddKeyframe`, `SetKeyframe`, `RemoveKeyframe`, `SetLinearTangents`, `Evaluate` and `GetKeyframes`.
- `Transform(Vector3, Rotation)` and `Rotation::Identity`.

None of the internal members (`Description()` of the library's regions and targets, the tolerance getters, `Transform::ToWorld*`, the `AiCreationData` constructor and setters, `Brain`'s internal setters, and the rest) is used. The nested classes' own `Description` is internal in the C# but public in the C++. That is the host project's member, made public under the host-specs call.

**What matches.** All 30 tests are present, in C# order and with C# names. The two `[TestCase]` rows of `HoldsAMillimeterPastItsBoundaryOnAScaledTarget` became a `Row` loop with the same values. There are 86 assertions on each side, every expected value unchanged, with `Within(0.0001f)` written as `std::fabs(...) <= 0.0001f`. Object-initializer setters keep their C# order, and every inline and doc comment matches in order. The only extra C++ comments are `// Port:` and `// Port only:` lines and the setter's Port remark listed in `PORTING_COMMENTS.md`. Fixture member order frees the brain before what it refers to, and the string table's sink is put back before the sink it pointed at is freed. The master `FixedRandomSource` is local to the helper and is safe to free when it returns: the loader only draws a seed from it, and the brain owns the source made from that seed.

Read: Gaia.Core.HostSpecs/GeometryHostSpec.cs and cpp/Gaia.Core.HostSpecs/GeometryHostSpec.cpp (no .h or .inl twin exists).

### Answers

#### 28: Host specs: geometry
1. Fixed in dc84e07: the discarded local is float height{};, as Calls made says.
2. Recorded in dc84e07: Calls made > Layout now says a readonly instance field is a plain member, assigned where the C# assigns it (HostWaypointTarget::_waypoint, DecisionHistory's arrays). A const member would move the assignment into the initializer list and delete the assignment operators.
3. Fixed in dc84e07: LoadThroughAGameConsideration REQUIREs the brain, the root reasoner, an option, a consideration, the type name HostRegionConsideration (the C# cast) and a non-null region before reading through each. A failure now fails the test as the C# exception does. Calls made > The host specs says so.
4. Fixed in dc84e07: the helper adds what it makes to port-only fixture lists (_logSinks, _selections, _factories, _timeSources, _brains), with the brains declared last and StandingStringTableSink after _logSinks. A second call in one test frees nothing a first call's region or brain refers to. Calls made updated.

## Group 29

### Findings

### Host specs: brains, considerations, swap

None of these C++ files existed at `dce4a3f`, so each pair was read whole.

**Internal members.** I listed every declaration under a `// Internal to the library` line in `cpp/Gaia.Core/` (186 of them) and searched these files, `Main.cpp` and `Helpers/` for each name. No call reaches a member that is only internal. Three calls reach members marked `// Internal to the library, and protected to a game's derived class.`, each by bare name from inside a host class derived from the member's class. That is the access C# gives a game, and "Calls made" allows it:
- `ActionBase::SetName`, in `HostRecordAction`'s named constructor.
- `WeightedConsiderationBase::SetWeightFunction`, in `HostDistanceConsideration`'s constructor.
- `WeightedConsiderationBase::TryLoadWeightFunction`, in `HostRangeConsideration::OnInit`.

Other library calls that share a name with an internal member reach public overloads. Examples: `ComponentFactory::Register` (not `AiStringTable::Register`), `DescriptionBuilder::Add` (not `ConsiderationSet::Add`), `ActionBase` and `ReasonerBase` `SetLogSink`/`SetLogChannel`, `DualUtilityReasoner::SetRandomSource`, the public `ConsiderationAndActionOption(AiString)` constructor, `Brain::GetBlackboardShare` and `GroupConsiderationBase::GetConsiderations`. The port-only helpers use only `AiStringTable::GetLogSink`/`SetLogSink` and `Porting::SetAssertHandler`, none of them internal.

1. **A comment about a C#-only mechanism was neither reworded nor listed.**
   - Where: `Gaia.Core.HostSpecs/LoadedBrainHostSpec.cs:14-15` against `cpp/Gaia.Core.HostSpecs/LoadedBrainHostSpec.cpp:59-60`, and `Gaia.Core.HostSpecs/HostRecordAction.cs:10-12` against `cpp/Gaia.Core.HostSpecs/HostRecordAction.h:15-18`.
   - What differs: both doc comments keep "This project has no InternalsVisibleTo grant, so anything these specs compile against is reachable from game code" (and the similar "…are the surface a host gets"). C++ has no such grant. Every internal member is public there, so compiling proves nothing. What keeps the C++ host specs on the public surface is the names script's internal-call check.
   - Why it matters: the brief names `InternalsVisibleTo` as an example of a comment that describes C# itself and must be reworded to be true of the C++. `PORTING_COMMENTS.md` lists neither comment. As written, both claim a compile-time guarantee the C++ does not have.

2. **The string table can point at a freed sink in `LoadedBrainHostSpec` (minor).**
   - Where: `LoadedBrainHostSpec.cs:107-108, 134-135, 164-165` against `LoadedBrainHostSpec.cpp:111-113, 279-280, 306-307, 336-337`.
   - What differs: the port-only `_standingSink` is the fixture's first member, so it puts the table's sink back only when the fixture is destroyed. Three tests make a local `ListLogSink logSink` and a `GaiaLoader` that points `AiStringTable` at it. That sink is freed when the test body ends, but the table keeps pointing at it until `_standingSink` runs last in the fixture's destructor. The same happens with `_logSink`, which the loader in `LoadSniper` points the table at and which is freed before `_standingSink`. The other host specs put a local `StandingStringTableSink` after the sink it protects, so there it is put back first.
   - Why it is minor: nothing hashes text during those destructors, so nothing reaches the freed sink. A string-table collision reported there would use freed memory.

3. **Some lists the game owns are freed before the blackboard that names them (minor).**
   - `BrainSwapHostSpec.cpp:85-92` (C# `:45-47`): `targetsInKillZone` and `threatsOnRetreatRoute` are declared after `first`. They are freed before `first`, which is the last holder of the shared blackboard that keeps pointers to them.
   - `LoadedBrainHostSpec.cpp:359-386` (C# `:192-216`): the two lists and the `patrol` actor are test locals, but the fixture's `_brain` outlives them. `patrol` is also freed while `targetsInKillZone` still holds its address.
   - Why it matters: this breaks the ownership rule that the game keeps what it shares alive longer than the brain. No destructor reads the entries, so nothing observable happens.

4. **`HostRecordAction`'s named constructor runs its two statements in the other order (minor).**
   - Where: `HostRecordAction.cs:37-41` against `HostRecordAction.cpp:125-128`.
   - What differs: C# sets `Name`, then `_selections`. C++ binds `_selections` in the initializer list, then calls `SetName`. A reference member forces this, and the effect is not observable.

5. **Failure paths crash instead of failing the test (minor; they only matter when a spec already fails).**
   - `GameDefinedConsiderationHostSpec.cpp:851-854` (C# `:185`): the cast guards only `brain != nullptr`. It then reads through `GetRootReasoner()`, which the C# dereferences with `!`, and indexes `GetOptions()[0]` and `GetConsiderations()[0]`, all unchecked. "Calls made" (Specs) says a pointer the C# dereferences with `!` is checked first, in the same check, so a failure fails the check rather than ending the run. Only the brain is checked here.
   - `LoadedBrainHostSpec.cpp:243-245` (C# `:68-69`): `description->GetAttributes()[1]` is read before any check.
   - `LoadedBrainHostSpec.cpp:255, 261`: `.back()` is called on `GetTypes()` and `GetTypeSpellings()`.
   - `HandAssembledBrainHostSpec.cpp:168` (C# `:78`): `GetReasonerMonitors()[0]` is read.
   - In each case the C# throws, and NUnit reports the test as failed. The C++ dereferences null or reads out of range. Each passes today.

6. **One `// Port:` comment sits at the wrong line (minor).**
   - Where: `GameDefinedConsiderationHostSpec.cpp:781`.
   - What differs: "the named argument logSink: is written positionally" sits above `ManualTimeSource timeSource;`. It belongs one line lower, above the `GaiaLoader` it describes.

**Pairs with nothing further to report:**
- **`ListLogSink`:** nothing found. `nameof(LogSeverity.Error)` and the interpolated severity become `ToString(LogSeverity)`, per "Calls made".
- **`HandAssembledBrainHostSpec`:** nothing beyond findings 5. Members, statements, assertions and messages match. The `std::optional<BrainMonitor> _monitor` is declared before `_brain`, as "Calls made" says.
- **`GameDefinedConsiderationHostSpec`:** nothing beyond findings 5 and 6. All 8 tests, 9 nested classes, member orders, assertions and expected strings match. The StaticFields are in C# order. `_selections` is declared before `_reasoner`. No `std::unique_ptr` is used after it is moved.
- **`BrainSwapHostSpec`:** nothing beyond finding 3.
- **`LoadedBrainHostSpec`:** findings 1, 2, 3 and 5 only. `Is.SameAs` on the description became `IsSameDescription`, which "Calls made" records. It compares every public field.
- **Port-only files:** `Main.cpp`, `Helpers/AssertRecorder`, `Helpers/IntegrationFiles`, `Helpers/StandingStringTableSink` and `Helpers/SameDescription` showed nothing against the brief or "Calls made". `IntegrationFiles` reads the same `Gaia.Core.Tests/Integration/sniper.xml` that the C# project copies beside its assembly.

Test counts match: BrainSwap 1/1, GameDefinedConsideration 8/8, HandAssembledBrain 5/5, LoadedBrain 7/7. No expected value changed, no test is skipped, and no steady cycle allocates where the C# does not.

Read: `BrainSwapHostSpec.cs`/`.cpp`, `GameDefinedConsiderationHostSpec.cs`/`.cpp`, `HandAssembledBrainHostSpec.cs`/`.cpp`, `LoadedBrainHostSpec.cs`/`.cpp`, `HostRecordAction.cs`/`.h`/`.cpp`, `ListLogSink.cs`/`.h`/`.cpp`; port-only `Main.cpp`, `Helpers/AssertRecorder.h`/`.cpp`, `Helpers/IntegrationFiles.h`/`.cpp`, `Helpers/StandingStringTableSink.h`, `Helpers/SameDescription.h`/`.cpp`.

### Answers

#### 29: Host specs: brains, considerations, swap
1. Fixed in dc84e07: LoadedBrainHostSpec's summary and HostRecordAction's remarks now say the names script checks that these specs call no library member a C# host could not reach. That check, not the compiler, keeps the C++ host specs on the public surface. Both rewordings have PORTING_COMMENTS rows (HostSpecs HostRecordAction class remarks, HostSpecs LoadedBrainHostSpec class summary), and Calls made > The host specs says the same.
2. Fixed in dc84e07: _standingSink now sits right after _logSink, so it puts the table back before _logSink is freed. Each of the three tests that make a local logSink and loader declares a StandingStringTableSink standingSink right after logSink.
3. Fixed in dc84e07: BrainSwapHostSpec declares targetsInKillZone and threatsOnRetreatRoute before the brains. LoadedBrainHostSpec.RunsTheLoadedBrain names port-only fixture members _patrol (a std::optional<Actor>, declared first), _targetsInKillZone and _threatsOnRetreatRoute, all declared before _brain, through locals of the C# names.
4. Recorded in dc84e07: a Port line in HostRecordAction's named constructor, and Calls made > The host specs, say _selections is a reference bound in the initializer list, so it is set before SetName where the C# sets Name first. Nothing reads either in between.
5. Fixed in dc84e07: GameDefinedConsiderationHostSpec takes the cast only when the brain, root reasoner, first option, first consideration and type name HostRangeConsideration are all there. LoadedBrainHostSpec REQUIREs the description and its size before reading Attributes()[1] (outside Assert.Multiple in the C#), and checks !empty() with each .back(). HandAssembledBrainHostSpec REQUIREs a reasoner monitor before indexing. Calls made > The host specs is updated for the cast.
6. Fixed in dc84e07: the "named argument logSink:" Port line now sits directly above the GaiaLoader it describes.

## Group 30

### Findings

### Porting helpers and the vendored parser's use

These files have no C# twin. Each finding names the .NET behaviour the helper stands in for, or the C# call site, and the C++ file and line. Pilot-era files (`Dictionary`, `GaiaAssert`, `Invariant`, `Numbers`, `Utf16`, `PortingSpec.cpp`, `CMakeLists.txt`) were read whole, but findings are reported only on what changed since `dce4a3f`.

1. **The reader refuses ill-formed UTF-8, which the C#'s path never sees as an error, and the values check never tests it.** C#: `XmlSpecificationReader.TryRead(string text, …)` (Gaia.Core/Specifications/XmlSpecificationReader.cs:61, `XDocument.Parse(text, …)`) takes text that is already decoded. A game that reads a file with `File.ReadAllText` or `Encoding.UTF8.GetString` gets one U+FFFD for each bad byte sequence, and `XDocument.Parse` accepts U+FFFD. C++: `FindInvalidCharacter` (cpp/Gaia.Core/Specifications/XmlSpecificationReader.cpp:151-168, used at 2249-2253) refuses the whole document with "Invalid character" at the first ill-formed byte.
   - So a brain file with one stray byte in a comment or attribute value loads in C# and is refused in C++.
   - PORTING.md:577 lists "malformed UTF-8" among "what .NET refuses and pugixml takes", but the .NET call the C# makes does not refuse it.
   - The values check cannot see this. `XmlValues.cs` and `ValuesSpec.cpp` `RandomXmlDocument` (166-187) build documents only from well-formed tokens, and move each insertion back to a character start. No golden line holds ill-formed UTF-8, so neither the refusal nor its line was compared with anything.
   - The same holds for a leading UTF-8 byte order mark, refused at 2255-2259. `File.ReadAllText` strips it for the C#. The header (XmlSpecificationReader.h:44) says only "the text is UTF-8". It does not say that a host must strip a BOM, or that ill-formed bytes refuse the document.
   - Why it matters: it is a decision a brain file's loading depends on, and it is neither recorded as a divergence nor checked.

2. **`EqualsOrdinalIgnoreCase`'s comment overstates what it matches.** .NET's `StringComparison.OrdinalIgnoreCase` compares simple upper-case mappings, leaving out U+0131 and U+017F. C++: cpp/Gaia.Core/Porting/Utf16.h:44-48 lowers instead, and claims to match OrdinalIgnoreCase "within the range ToLowerInvariant covers".
   - That is untrue for two letters inside that range. U+00B5 is .NET-equal to U+03BC and U+039C, and U+00FF is .NET-equal to U+0178. Two small letters that share a capital beyond Latin-1, such as µ and μ, are also .NET-equal, and the port calls them different.
   - ValuesSpec lists these lines by name (1068-1078), so the check is tight. The PORTING.md "Strings" call, though, describes the limit only as "capitals … not lowered".
   - The library is not affected. Every library comparison has an ASCII side (true/false, enum names, Infinity/NaN, "xml"), except `AiStringTable.Register`, which compares only after two hashes are equal. Minor (comment and record).

3. **`ArraySort`'s remark is wrong for three keys.** cpp/Gaia.Core/Porting/EnumerationNames.h:19-22 says equal keys keep "their order in the list for 16 keys or fewer". .NET's three-element case is three `SwapIfGreaterWithValues` calls, which the C++ copies (EnumerationNames.inl:160-166). These reverse equal keys: keys [1,1,0] with items [a,b,c] come out c,b,a. The code matches .NET, so this is minor (comment).

4. **The comment on the exponent cap describes another mechanism than .NET's.** cpp/Gaia.Core/Porting/NumberParsing.cpp:157-159 says ".NET stops adding digits to an exponent once it reaches 100000000, and so does this."
   - `Number.TryParseNumber` does something different. At a tenth exponent digit it sets `exp = int.MaxValue` and resets `number.Scale = 0`, which throws away the mantissa's scale.
   - The C++ (177-185) keeps the capped exponent and adds the mantissa's scale. Through `from_chars` the two give the same float for any text whose mantissa has fewer than about 10^8 digits.
   - Minor (comment).

5. **`ArraySort`'s heap-sort fallback is never reached by the values check.** cpp/Gaia.Core/Porting/EnumerationNames.inl:54-96 (`DownHeap`, `HeapSort`) runs only when the introsort depth limit is used up. `array_sort` draws at most 119 random keys, and the median-of-three pivot never degenerates on them. The largest enum (`Crowded`) has 20 members. I compared the two functions step by step with .NET's `GenericArraySortHelper<TKey,TValue>`, and they match. Minor: a path with no test.

6. **The check's `math_abs` item does not call what the library calls.** cpp/Gaia.Core.Tests/Porting/ValuesSpec.cpp:1147 computes `std::abs(float)`. The library and Calls made use `std::fabs` (Regions/CapsuleRegion.cpp:82, SectorRegion.cpp:112 and 174, Rotation.cpp:84). Both are the same function for a float. Minor.

7. **The values check cannot see a golden file that has lost its hand-written lines.** `CompareValues` (cpp/Gaia.Core.Tests/Porting/ValuesGolden.cpp:344-508) checks the header, the count and order of `random.N` lines, and the listed limit lines. It does not check how many other lines there are, and `count_specs.py` does not read golden files.
   - Deleting every `hand.*`, `exponent.*`, `midpoint.*` or `block.*` line from, say, `parse_float.txt` (3415 of its 6415 lines) or `trim.txt` still passes.
   - Those lines carry the edge cases: NaN, infinities, signed zeros, subnormals, midpoints, NUL runs and `1e2147483648`.
   - Minor (robustness of check 7). The writer could print a count in each file's header, and the reader could compare against it.

8. **`ulong.GetHashCode` is not a values-check item**, although PORTING.md:390 says the check covers every stand-in. cpp/Gaia.Core/Strings/AiString.cpp:48-50 writes out `ulong.GetHashCode`. It reaches only hash-map buckets, so nothing observable changes. Minor.

9. **The CMake comment names two files where one includes pugixml.** cpp/CMakeLists.txt:34-36 says "XmlSpecificationReader and XmlSpecificationWriter stand on" pugixml and that "only those two source files include it". Only `XmlSpecificationReader.cpp:3` includes it. Calls made ("The XML parser") says the writer needs no parser. Minor (comment).

10. **The exceptions-off build does not cover pugixml.** cpp/CMakeLists.txt:59-67 builds `GaiaCoreNoExceptions` from the library sources with `-fno-exceptions -fno-rtti`. The `pugixml` target it links (37-47) is always compiled with exceptions on, and only `PUGIXML_NO_EXCEPTIONS` is defined. I checked pugixml.cpp: every `throw` sits behind `#ifndef PUGIXML_NO_EXCEPTIONS`, so it should compile that way, but the build never proves it. That is the configuration Unreal uses.
    - XPath is also compiled in (`PUGIXML_NO_XPATH` is not set), and nothing calls it.
    - Minor.

11. **The bounds test compares pointers into different allocations.** `DocumentChecks::IsInText` (cpp/Gaia.Core/Specifications/XmlSpecificationReader.cpp:1415-1418) uses `>=` and `<=` to ask whether pugixml's attribute or comment value lies in the parse buffer. When pugixml keeps the value elsewhere, comparing pointers into different objects is unspecified in C++. `std::less<const char*>` would make it defined. Every pointer subtraction (`OffsetOf`) is reached only for pointers inside the buffer, or after this test. Minor (works on every flat-memory target).

12. **`DefaultLogSink` is not marked `constinit`.** `XmlSpecificationReader::DefaultLogSink` (XmlSpecificationReader.cpp:2417) is constant-initialized only because `TraceLogSink` happens to have an implicit constexpr constructor. The brief asks for `constinit`, or a function holding a local static, for a static object. Today nothing goes wrong, since a static that reaches it before dynamic initialization still finds it built. Minor.

13. **The file comment and Calls made leave out some of `Numbers`' contents.** cpp/Gaia.Core/Porting/Numbers.h:3-4 lists Equals, GetHashCode and HashCode.Combine, but the file also holds `SaturatingToInt`, `Max` and `Min`. PORTING.md:390 ("Port support files") also leaves out `SaturatingToInt` (the `(int)` of a float). Minor.

14. **Very long inputs make one check slow, though never wrong.** `CheckElement`'s duplicate-attribute test (XmlSpecificationReader.cpp:1753-1783) compares each attribute with every earlier one. For prefixed names it walks the element's ancestors for each pair. That is quadratic in attributes per element, times depth, where .NET hashes. Output is the same. Minor.

**What I checked and found to match .NET 10 (or the loosened rule):**
- **NumberParsing:** float and int against `Number.TryParseNumber`, `TryParseBinaryIntegerStyle`, `TrailingZeros` and `TryParseFloat`'s symbol path. This covers:
  - white space: only space and U+0009-U+000D around the number, all 25 `char.IsWhiteSpace` characters for the symbols;
  - signs: no white space after a sign; `+` then `-` refused;
  - NUL runs at the end only;
  - NaN as bits `0xFFC00000`; `-0` kept as -0;
  - overflow to infinity and underflow to signed zero, chosen by scale, with `from_chars`' `result_out_of_range` leaving the value untouched;
  - int overflow beyond 10 significant digits and at `±2147483648`;
  - the case-insensitive compare of `Infinity` and `NaN`. Only U+0131 and U+017F upper-case to ASCII in .NET, and .NET's ordinal casing excludes both, so lowering gives the same answers.
- **TrimWhiteSpace:** a matched suffix can never be the tail of a longer UTF-8 sequence, because C2, E1, E2 and E3 cannot be continuation bytes.
- **Utf16Reader:** one U+FFFD per maximal ill-formed subpart, and surrogate pairs.
- **Numbers:** `Equals`, both `GetHashCode`s, `SaturatingToInt`, `Max` and `Min` against .NET's source.
- **XmlCharacters:** `IsXmlChar`, and `IsXmlSurrogatePair` with its low-first argument order.
- **Invariant:** `FormatInvariantHex` for negative values (two's complement, like .NET's `X`). `FormatInvariant` is one plain `std::to_chars`, as the loosened rule asks.
- **GaiaAssert:** no throw; with asserts off, `sizeof` evaluates nothing.
- **Dictionary:** both `TryGetValue` overloads.
- **EnumerationNames:** `ArraySort`'s introsort, insertion sort and partition, step by step, including `depthLimit = 2*(Log2(n)+1)`. Values are read as the unsigned type of the enum's width, and sorting happens only when they are out of order.
- **Static initialization in `Porting/`:** all constexpr, plus a constant-initialized `std::atomic`.
- **Exceptions and RTTI:** no `throw`, `try`, `dynamic_cast` or `typeid` in `Porting/` or the reader.
- **pugixml's use:**
  - it is included only in `XmlSpecificationReader.cpp`, never in a header;
  - `PUGIXML_NO_EXCEPTIONS` is a PUBLIC define, so `GaiaCore` sees it;
  - the include path does not reach the spec programs;
  - `load_buffer` copies the text unchanged and in one buffer, so `offset_debug` and the computed base pointer are valid, and in-place compaction keeps offsets;
  - every string built into a node is copied before the `XDocument` dies.
- **ValuesSpec, ValuesGolden and DotNetValues:**
  - the two SplitMix64s, the special values and the field encoding (lower-case hex on both sides) are identical;
  - every random line's inputs are drawn again and compared;
  - limit lines must differ, and only in the recorded way;
  - each item calls the library's own code where the library has it.
- **PortingSpec (changed since the pilot):** the infinity text test was removed as the brief directs. The new `Min` test's expected values are .NET's.

Read: cpp/Gaia.Core/Porting/ (Dictionary.h/.inl, EnumerationEntry.h, EnumerationNames.h/.inl, GaiaAssert.h/.cpp, Invariant.h/.cpp, NumberParsing.h/.cpp, Numbers.h/.cpp, Utf16.h/.cpp, XmlCharacters.h/.cpp); cpp/Gaia.Core.Tests/Porting/ (PortingSpec.cpp, ValuesSpec.cpp, ValuesGolden.h/.cpp); cpp/Reference/DotNetValues/ (Golden.cs, Program.cs, DotNetValues.csproj, XmlValues.cs and NumberReading.cs in part, TextValues.cs and SpecificationValues.cs where they feed items above); golden file line counts; cpp/Gaia.Core/Specifications/XmlSpecificationReader.h and the pugixml-facing parts of XmlSpecificationReader.cpp (parse options, `XDocument::Parse`, `OffsetOfParseFailure`, `DocumentChecks`, `XNode`, `TryRead`, `BuildNode`, `AddAttributes`; the `DocumentTypeChecker` grammar not re-derived beyond the values check); cpp/CMakeLists.txt; cpp/third_party/pugixml (config, version, exception guards). Nothing to report in Dictionary, EnumerationEntry, GaiaAssert, Invariant, Numbers.cpp, XmlCharacters, NumberParsing's code or PortingSpec beyond the items above.

### Answers

#### 30: Porting helpers and the vendored parser's use
2. Fixed in bbc7564: `EqualsOrdinalIgnoreCase` now compares .NET's ordinal upper cases, code unit by code unit and a surrogate pair standing at the same place by its code point, from tables `cpp/Reference/CaseTables` generates from .NET 10 (`Porting/CaseTables.h`). That makes U+00B5 equal to U+03BC and U+039C, U+00FF equal to U+0178, keeps U+0131 and U+017F apart, and matches every case pair of the whole range. The comment in `Utf16.h` and the "Strings" call now say this. The values check lists no limit lines any more, and every line matches.
3. Fixed in 06f8ded: `ArraySort`'s remark now says equal keys keep their order for two keys and for four to 16. Three keys are sorted by three swaps, which can reverse equal keys (keys 1, 1, 0 with items a, b, c come out c, b, a). Beyond 16 keys the order can be any other.
4. Fixed in 06f8ded: the comment now describes .NET's mechanism. At an exponent digit that finds the exponent at 100000000 or more, .NET sets the exponent to int.MaxValue and the scale to 0, then skips the remaining digits. The port stops adding digits and keeps the mantissa's scale. Both give the same float for any mantissa under about 10^8 digits.
5. Not a defect: `array_sort` already has four lines that reach the heap sort: `heap.64`, `heap.64.three`, `heap.100` and `heap.100.three` (`HeapKeys` in SpecificationValues.cs, added with the item in 1099e28). A breakpoint on `HeapSort<unsigned int, int>` stops four times during `SortsKeysAndItemsAsArraySortDoes` (lo 28, counts 36 and 72). I also wrote an independent simulation of .NET's IntroSort, which reaches the heap sort on those keys too. Without the depth limit it gives other item orders than the .NET golden output, so .NET heap-sorts them as well. The values-check description in Calls made now mentions these lines.
6. Fixed in bbc7564: the `math_abs` item calls `std::fabs`, as the library and Calls made do.
7. Fixed in bbc7564: the .NET writer now prints a second header line in every golden file, `# lines: N by hand, M random`. `CompareValues` requires that line and the exact counts, so a file that has lost lines fails. Golden files were regenerated with `dotnet run --project cpp/Reference/DotNetValues -- cpp/Gaia.Core.Tests/Golden/values`. Proved by deleting the `hand.*` lines of `trim.txt`, which was reported: "holds 259 lines by hand and 1000 random, where DotNetValues wrote 272 and 1000".
8. Fixed in bbc7564: the `hash` item now also compares `AiString.GetHashCode`, which is `ulong.GetHashCode` of the hash and is written out in AiString.cpp, on all 5051 lines.
13. Fixed in 06f8ded: the comment at the top of `Numbers.h` now also names `SaturatingToInt` (the `(int)` of a float), `MathF.Max` and `MathF.Min`. "Port support files" in Calls made now names `SaturatingToInt`, and also `CaseTables`.

#### 30: Porting helpers and the vendored parser's use
1. Recorded in 928acee: Calls made ("The reader's text") and the reader's header say the C++ takes UTF-8 bytes with no byte order mark where the C# takes decoded text, that a host reading a file strips the mark as File.ReadAllText does, and that ill-formed bytes are the C++ form of an unpaired surrogate, refused as an invalid character as .NET refuses the surrogate, so a host wanting the C#'s U+FFFD reading replaces them before the read. Checked first with .NET 10: a lone U+D800 in text and a lone U+DC00 in an attribute are refused as invalid characters, and a leading U+FEFF as "Data at the root level is invalid". The line that said .NET refuses malformed UTF-8 now points to this record.
9. Fixed in 20a00c1: the CMake comment says pugixml is the parser XmlSpecificationReader stands on and only that source file includes it.
10. Fixed in 20a00c1: the exceptions-off target links `pugixmlNoExceptions`, pugixml compiled with `-fno-exceptions -fno-rtti`, which builds with g++ and clang; both pugixml targets define `PUGIXML_NO_XPATH`, since nothing in the port uses XPath. The record under "The XML parser" says so.
11. Fixed in 928acee: `DocumentChecks::IsInText` compares with `std::less<const char*>`, which is defined for pointers into different objects.
12. Fixed in 20a00c1: `XmlSpecificationReader::DefaultLogSink` and every other static `TraceLogSink` in the library are `constinit`.
14. Recorded in 928acee: Calls made says the repeated-attribute check compares each attribute with every earlier one, walking the ancestors for a prefixed name, so it is quadratic in an element's attributes times its depth where .NET hashes; the answer is .NET's and only a very long tag is slower.

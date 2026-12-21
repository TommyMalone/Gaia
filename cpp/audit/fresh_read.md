# Fresh read of the pilot port

Thirteen readers with a fresh context, Opus at high effort, one for each folder of the slice and one for the integration specs, the spec helpers and the matching check. Each had only the C# files, their C++ twins, `cpp/PORTING.md` and `cpp/PORTING_COMMENTS.md`, and was told to report every place the C++ does something the C# does not, or leaves out something the C# does.

Each reader's report stands below as it was returned. The only additions are the "Answer" lines under each finding.

**Totals:** 71 findings. 50 fixed, in commit 926631f unless an answer says otherwise. 14 real but kept as the C# has it or as the port must, each recorded in `cpp/PORTING.md`, "After the fresh read". 7 not defects, with the reason. After the fixes every check ran again and passed: g++, clang++, the sanitizer build, a release build and the library with asserts off and with exceptions and RTTI off; 220 tests and 725 assertions; the matching check on all 24 seeds; both audit scripts with nothing reported.

## Reader: Actions

### F1. cpp/Gaia.Core/Actions/ActionBase.h: `IsDone` is a `const` member function, a limit the C# abstract getter does not have
- Where: /home/user/Gaia/Gaia.Core/Actions/ActionBase.cs:42 and /home/user/Gaia/cpp/Gaia.Core/Actions/ActionBase.h:66
- C#: `public abstract bool IsDone { get; }`. An override's getter may change the action's own state (for example, cache a result or advance a counter).
- C++: `virtual bool IsDone() const = 0;`. An override cannot change the action's own fields unless they are marked `mutable`. Neither PORTING.md nor PORTING_COMMENTS.md records this. (PauseAction and SubreasonerAction only read through pointers, so their getters would still compile.)
- Kind: other
- Effect: uncertain. No ported code behaves differently, but a game action whose getter updates its own state compiles in C# and not in C++.

> **Answer:** Real, kept and recorded. Every getter in the port is `const`; a game action whose getter changes its own state marks that state `mutable`. Recorded in PORTING.md, "After the fresh read" (926631f).

### F2. cpp/Gaia.Core/Actions/ActionBase.h: the doc comments carried over name members that the C++ does not have
- Where: /home/user/Gaia/Gaia.Core/Actions/ActionBase.cs:12-15 and 36-41, and /home/user/Gaia/cpp/Gaia.Core/Actions/ActionBase.h:14-17 and 60-65
- C#: the class remarks say "The actions this library ships have internal constructors, so game code makes one by loading it through `<see cref="Factories.GaiaLoader" />`". The `IsDone` remarks explain the Select/Deselect-with-no-Update case through `<see cref="Reasoners.SequenceReasoner" />`. Both types exist in C#.
- C++: both comments are copied word for word. The C++ library has no `GaiaLoader`, no `SequenceReasoner` and no shipped actions. Its `ActionBase` constructor is protected, so game code makes an action by deriving from it, not by loading it. Neither PORTING_COMMENTS.md nor a `// Not in the pilot:` note says the two crefs point at nothing.
- Kind: comment
- Effect: comment only. The remarks describe a way of making actions, and a reasoner, that the C++ build does not contain.

> **Answer:** Not a defect. `GaiaLoader` and `SequenceReasoner` are members of the full library this pilot is a slice of, and the comments are true of it; the brief rewords only comments that are false in C++, and the full port would put these back word for word. The constructor's access follows the `internal` rule, so "internal constructors" still holds by the library's convention.

### F3. cpp/Gaia.Core/Actions/ActionBase.h: the shared static default sink can be used after it is destroyed, which a per-action C# sink cannot be
- Where: /home/user/Gaia/Gaia.Core/Actions/ActionBase.cs:27 and /home/user/Gaia/cpp/Gaia.Core/Actions/ActionBase.h:98-104, /home/user/Gaia/cpp/Gaia.Core/Actions/ActionBase.cpp:12
- C#: `LogSink = new TraceLogSink()`. Each action holds its own sink, and the garbage collector keeps it alive as long as the action exists.
- C++: `_logSink = &DefaultLogSink` points at one static `TraceLogSink` with static storage duration in ActionBase.cpp. That sink is destroyed at program exit, in an order relative to other translation units that nobody controls. An action that still points at it and calls `Select` or `Deselect` during static destruction calls a virtual function on a destroyed object. One example is an action owned by a game object with static lifetime, whose teardown deselects it. The "Calls made" entry ("A TraceLogSink holds no state, so one serves them all") covers sharing but not this lifetime. Construction is not at risk, because the implicit constructor is constant-initialized.
- Kind: lifetime
- Effect: uncertain. It only matters if an action logs during static destruction, which nothing in the slice does.

> **Answer:** Real, kept and recorded. The static sinks exist before any code runs but are destroyed at exit; nothing may log through one from a static destructor. Recorded in PORTING.md (926631f).

Everything else matches. I checked it member by member:
- Member order matches, and the left-out members (`NameAttribute`, `Init`, `OnInit`, `IAiComponent`) each have a "Not in the pilot" note.
- In `Select` and `Deselect`, the `IsEnabled(LogSeverity::Message)` check comes before `LogMessage(channel, "<name> started/stopped")`, then `OnSelect`/`OnDeselect` runs, as in the C#.
- `Update` calls only `OnUpdate`.
- The defaults (`AiString::Empty`, the default sink) match.
- `SetName` is public under "Internal to the library", following the rule for `protected internal`.
- The extra `SetLogSink` comment is recorded in PORTING_COMMENTS.md.
- The port-only constructor, destructor and deleted copy are marked.
- Nothing in memory was used for this report.

## Reader: Blackboards

### F1. cpp/Gaia.Core.Tests/Blackboards/BlackboardSpec.cpp: "Port only" marker used for statements that were removed, not added
- Where: Gaia.Core.Tests/Blackboards/BlackboardSpec.cs:17-23 and cpp/Gaia.Core.Tests/Blackboards/BlackboardSpec.cpp:26-29
- C#: `BuildBlackboards` (the `[SetUp]`) runs three statements. They assign a new `WorldBlackboard` and two new `BrainBlackboard`s to the fixture's fields before each test.
- C++: `BuildBlackboards` is empty except for `// Port only: the blackboards are members made with the fixture, which C# makes anew in SetUp.` The blackboards are by-value members, built when doctest constructs a new fixture for each test. So the behavior matches: every test gets fresh stores. The problem is the marker. Under "Calls made" > "Three comment markers", `// Port only:` marks a member or statement C++ needs that the C# lacks. Here it stands in for three C# statements that C++ expresses another way, which is what `// Port: <member>, <how>.` is for. The text also does not follow the `<member>, <reason>` form. It is not listed in PORTING_COMMENTS.md. The rules may not require that, since port-only comments are not listed, but the names script lets anything under a `// Port only` comment through, so this replacement of the SetUp body is never flagged for review.
- Kind: comment
- Effect: comment only. Each doctest test case builds a new fixture, so each test still starts with three new, empty blackboards, as the C# SetUp gives it.

> **Answer:** Fixed in 926631f: the line is now a `// Port:` comment that says what C++ does instead, and it is listed in PORTING_COMMENTS.md.

### F2. cpp/Gaia.Core.Tests/Blackboards/BlackboardSpec.cpp: Locals for out arguments are left uninitialized, which does not match the convention PORTING.md records
- Where: Gaia.Core.Tests/Blackboards/BlackboardSpec.cs:40,43,65,68,84 and cpp/Gaia.Core.Tests/Blackboards/BlackboardSpec.cpp:47-48,70-71,88
- C#: `out float firstDistance`, `out float secondDistance` and `out bool isRaining` are definitely assigned. The compiler guarantees it, so inside `Assert.Multiple` a failed `TryGet` still leaves a defined value (the default) for the next assertion to compare.
- C++: `float firstDistance;`, `float secondDistance;` and `bool isRaining;` are declared without an initializer. A defined value relies on `DataStoreBase::TryGetFloat` / `TryGetBool` writing `value = {}` on the failure path, which they do today (cpp/Gaia.Core/DataStores/DataStoreBase.cpp:75, 125). PORTING.md ("Differences the audit reports, explained") says the C++ initializes a local declared before an out argument (`int entriesRead = 0;`), but this spec does not. The `AiString` locals are default-constructed through the port-only `AiString()`, so they are fine.
- Kind: lost edge case
- Effect: uncertain. No behavior changes while every `TryGet` path assigns its out value. If that callee ever leaves the value unwritten, the following `CHECK` would read an uninitialized float or bool (undefined behavior), where the C# would compare a defined default.

> **Answer:** Fixed in 926631f: the three locals are value-initialized with `{}`.

Not findings:
- BrainBlackboard.h and WorldBlackboard.h match their C# twins exactly in doc comments, citations and members: `sealed` becomes `final`, and neither class has members.
- They build through DataStoreBase's protected constructor. The base's virtual destructor and deleted copy are both marked port-only.
- The spec keeps all 4 tests, all 9 assertions and every expected value (50, 300, "None", "ThreatNearby", true).
- The C# shared reference `sharedByAnotherComponent` is correctly a `WorldBlackboard&` in C++.
- PORTING_COMMENTS.md has no entry for this folder, and none is needed: no comment was reworded.

## Reader: Brains

### F1. cpp/Gaia.Core/Brains/Brain.cpp: SetRootReasoner frees the old root reasoner immediately, and nothing guards a brain that is running
- Where: Gaia.Core/Brains/Brain.cs:49 (`RootReasoner { get; internal set; }`) and cpp/Gaia.Core/Brains/Brain.h:56-59, cpp/Gaia.Core/Brains/Brain.cpp:31-34
- C#: Assigning RootReasoner only changes a reference. The old reasoner stays alive for as long as anything refers to it: a caller that read RootReasoner earlier, or a stack frame still inside its Update when the swap happens from below (for example, an action). The old reasoner is not disabled, but it is never freed out from under anyone.
- C++: `_rootReasoner = std::move(value);` destroys the old reasoner, with its options and actions, at once. Nothing disables it first. A pointer from an earlier `GetRootReasoner()` dangles (the spec fixture keeps one in `_reasoner`). A swap made while the old reasoner's `Update` is on the stack, which happens when `Brain::RunCycle` reaches the call, is a use-after-free. Unlike `ReasonerBase.Clear`, which got a port-only keep-alive (PORTING.md:304), this case has no recorded call and no guard. Only the remark "frees the one it held before" acknowledges it. Nothing in the slice calls it except the constructor and the spec fixture.
- Kind: lifetime
- Effect: uncertain, because nothing in the pilot replaces a live root reasoner, but the C# allows it safely and the C++ turns it into undefined behavior.

> **Answer:** Real, kept and recorded. The setter is internal and the library calls it only from the constructor; replacing a running brain's reasoner from inside a cycle is not supported. Recorded in PORTING.md (926631f).

### F2. cpp/Gaia.Core/Brains/Brain.h: The constructor's summary says RootReasoner cannot be set afterward, but the C++ setter is public
- Where: Gaia.Core/Brains/Brain.cs:26-29, 49 and cpp/Gaia.Core/Brains/Brain.h:29-33, 56-59
- C#: "A host assembling a brain in code uses the constructor that takes one, since RootReasoner cannot be set afterward." This is true for a host because the setter is `internal`. "until a configuration supplies its reasoner" refers to Init.
- C++: Same words. But `SetRootReasoner` is public, marked only by `// Internal to the library.`, so a host can set it afterward. Init, the "configuration" that supplies a reasoner, is not in the pilot. The comment is not listed in PORTING_COMMENTS.md.
- Kind: comment
- Effect: comment only, because the summary describes a restriction the C++ does not enforce, and a supply path the C++ does not have.

> **Answer:** Not a defect. `SetRootReasoner` is public only under the port's rule for `internal`, with its `// Internal to the library.` mark, so a host still does not set it afterward. The "configuration" is `Init`, which is in the full library.

### F3. cpp/Gaia.Core/Brains/Brain.h: RunCycle's summary still says it advances the monitor's cycle
- Where: Gaia.Core/Brains/Brain.cs:223-228 and cpp/Gaia.Core/Brains/Brain.h:113-114, cpp/Gaia.Core/Brains/Brain.cpp:122-130
- C#: "Advances the monitor's cycle and runs the root reasoner, which is one cycle." The body calls `_monitor?.BeginCycle()`.
- C++: Same summary, but the body only runs the root reasoner. The monitor call is replaced by a `// Not in the pilot:` line. The summary is not reworded and has no entry in PORTING_COMMENTS.md.
- Kind: comment
- Effect: comment only, because the doc comment describes a step the C++ does not take.

> **Answer:** Not a defect, by the same reasoning as Actions F2: the monitor is in the full library, and its call stands as a `// Not in the pilot:` line where the summary's step happens.

### F4. cpp/Gaia.Core.Tests/Brains/BrainSpec.cpp: The reason recorded for skipping EnablesOnlyOnce is wrong, and the guard against a second Enable has no test
- Where: Gaia.Core.Tests/Brains/BrainSpec.cs:173-212 and cpp/Gaia.Core.Tests/Brains/BrainSpec.cpp:181, cpp/PORTING.md:176 and 310
- C#: A test checks that a second `Enable` on a brain that is already enabled does nothing (the `if (IsEnabled) return;` guard, Brain.cs:151-154).
- C++: The test is skipped with the reason "needs a SequenceReasoner, not in the pilot, to make a restart observable". No other C++ spec calls `Enable` twice, so removing the guard at Brain.cpp:68-71 would pass every BrainSpec test. A second Enable without the guard is observable with pilot parts: `Brain::Enable` logs "brain enabled" again to a `RecordingLogSink`, and it calls `ReasonerBase::Enable` again. The skip note is accurate for the C# test's particular observation, but its claim that the restart cannot be observed without a SequenceReasoner is not.
- Kind: spec
- Effect: uncertain, because the C++ code does keep the guard, but this repeated-call case is no longer covered by any spec.

> **Answer:** Fixed in part in 926631f: the skip reason now says the test observes a restart through a `SequenceReasoner`, and PORTING.md says the guard is ported but no C++ spec calls `Enable` twice. No new test was added, since a test with no C# twin would need its own expected values.

### F5. cpp/Gaia.Core.Tests/Brains/BrainSpec.cpp: The not-null blackboard assertion can no longer fail
- Where: Gaia.Core.Tests/Brains/BrainSpec.cs:64 and cpp/Gaia.Core.Tests/Brains/BrainSpec.cpp:95-97
- C#: `Assert.That(_brain.Blackboard, Is.Not.Null)` would fail if the property initializer were removed or the setter cleared it.
- C++: `CHECK(&_brain->GetBlackboard() != nullptr)` takes the address of a reference to a member held by value, so it is true by construction.
- Kind: spec
- Effect: uncertain, because the check stays in place but now always passes. This follows from holding the blackboard by value, which PORTING.md records, but the weakening itself is not noted.

> **Answer:** Real, kept and recorded in PORTING.md (926631f): true by construction since the blackboard is held by value.

## Reader: Considerations

### F1. cpp/Gaia.Core/Considerations/VariableConsiderationBase.h: three setter summaries cut the property summary short
- Where: Gaia.Core/Considerations/VariableConsiderationBase.cs:33-36, :55, :58 and cpp/Gaia.Core/Considerations/VariableConsiderationBase.h:50, :77, :85
- C#: Each property has one summary. `DataStore`: "The store to read from. The brain's or the world's blackboard, which the loaded Store attribute names. The chapter's Listing 8.9 also reads a target's store, which Gaia does not." `LogSink`: "Where the never-written warning goes. Loading pulls this from the creation data." `LogChannel`: "What the never-written warning is filed under, usually the character the option belongs to."
- C++: The getters carry the full summaries. The setters' summaries are cut down to "The store to read from.", "Where the never-written warning goes." and "What the never-written warning is filed under." These cut versions are not repeats of the property summary, which is the only form the names script accepts. PORTING_COMMENTS.md lists only the added `Port:` remarks of `SetDataStore` and `SetLogSink`, and says nothing about the shortened summaries or about `SetLogChannel`. Every other setter in this folder repeats its property's summary in full.
- Kind: comment
- Effect: comment only. The setter doc comments are shortened versions of the C# text, and no entry records it.

> **Answer:** Fixed in 926631f: the three setters repeat the whole summary. The names script now accepts only a whole summary, so a shortened one is reported.

### F2. cpp/Gaia.Core/Considerations/ExecutionHistoryConsideration.h: SetFinishedWeightFunction does not repeat its property's summary, though the record says it does
- Where: Gaia.Core/Considerations/ExecutionHistoryConsideration.cs:91-95 and cpp/Gaia.Core/Considerations/ExecutionHistoryConsideration.h:129
- C#: The `FinishedWeightFunction` summary reads "Converts the time since the option was selected, once its IsDone is true. Falls back to WhileRunningWeightFunction if this is null, so without a Finished element the option is weighed after it finishes exactly as it was while running."
- C++: The setter's summary keeps only the first sentence and drops the fallback sentence. PORTING_COMMENTS.md (ExecutionHistoryConsideration, `SetTimeSource` and the four `Set...WeightFunction`) says these setters "Repeat the summary and add the ownership sentence". The other three weight-function setters do repeat theirs in full.
- Kind: comment
- Effect: comment only. The C++ does not do what the record says.

> **Answer:** Fixed in 926631f: `SetFinishedWeightFunction` repeats the whole summary.

### F3. cpp/Gaia.Core/Considerations/ConsiderationSet.h: an added comment on the owning field is not listed
- Where: Gaia.Core/Considerations/ConsiderationSet.cs:14 and cpp/Gaia.Core/Considerations/ConsiderationSet.h:21
- C#: `private readonly List<ConsiderationBase> _considerations = new();` has no comment.
- C++: A new line `// Port: the set owns its considerations.` sits above the field. PORTING_COMMENTS.md has no entry for it. The same kind of addition on OptionBase's private fields does have one ("Options/OptionBase | the two private fields").
- Kind: comment
- Effect: comment only. An added comment is missing from the list that is supposed to be complete.

> **Answer:** Fixed in 926631f: listed in PORTING_COMMENTS.md.

### F4. cpp/Gaia.Core/Considerations/ConsiderationSet.cpp: Add dereferences a null consideration at once
- Where: Gaia.Core/Considerations/ConsiderationSet.cs:108-122 and cpp/Gaia.Core/Considerations/ConsiderationSet.cpp:92-108
- C#: `Add(null)` stores the null. It throws a NullReferenceException only if the set already has an option, in `AttachTo`. Otherwise the `is TuningConsideration` test is just false and nothing fails until `Calculate`.
- C++: `Add(nullptr)` pushes the null and then runs `ConsiderationBase& added = *_considerations.back();`. That binds a reference through a null pointer and calls `added.HoldsTuning()` right away, which is undefined behavior whether or not an option is attached. There is no `GAIA_ASSERT`, which is the port's substitute for C# misuse checks.
- Kind: lost edge case
- Effect: uncertain. It only matters for misuse, but it turns a deferred, catchable C# failure into immediate undefined behavior with no assert.

> **Answer:** Fixed in 926631f: `ConsiderationSet::Add` asserts on a null and refuses it once the assert is compiled out. `OptionBase::AddAction`, `ReasonerBase::AddOption` and `FloatSequenceWeightFunction::AddEntry` do the same.

### F5. cpp/Gaia.Core/Considerations/TuningConsideration.cpp (also ConsiderationBase.h, VariableConsiderationBase.cpp): defaults read from statics with dynamic initialization
- Where: Gaia.Core/Considerations/TuningConsideration.cs:17, :24; ConsiderationBase.cs:21; VariableConsiderationBase.cs:56. In C++: cpp/Gaia.Core/Considerations/TuningConsideration.cpp:7, :9; ConsiderationBase.h:120; VariableConsiderationBase.h:35, :134 and VariableConsiderationBase.cpp:14.
- C#: `TuningConsideration.Default`, `WeightValues.Neutral` and each consideration's own `new TraceLogSink()` are always initialized before first use, because static readonly fields run before the type is first touched.
- C++: `TuningConsideration::Default` is a namespace-scope `const WeightValues`, and so is `WeightValues::Neutral` (defined in WeightValues.cpp). Each is built with a constructor that is not `constexpr`, so the standard only guarantees dynamic initialization. Any consideration built during static initialization of another translation unit can copy a zero-filled {0, 0, 0} instead of {1, 1, NoRank} or {0, 1, NoRank}: a game-global `TuningConsideration`, or any consideration whose `_weights` starts at `Neutral`. Likewise, a variable consideration that warns before `VariableConsiderationBase::DefaultLogSink` is constructed, or after it is destroyed at exit, calls through a dead object.
- Kind: lifetime
- Effect: uncertain. Nothing in the slice builds a consideration at static-initialization time, but the C# has no such ordering hazard and no note records it.

> **Answer:** Fixed in 926631f for the values: the `WeightValues`, `Rotation` and `Vector3` constructors are `constexpr`, and `Neutral`, `Vetoed`, `TuningConsideration::Default`, `Identity` and `Zero` are `constinit`, so the compiler proves they are set before any code runs. The sinks' lifetime at exit is recorded (see Actions F3).

## Reader: DataStores

### F1. DataStoreEntryEnumerator.cpp: a MoveNext after the walk has ended is undefined behavior
- Where: Gaia.Core/DataStores/DataStoreEntryEnumerator.cs:42-47 and cpp/Gaia.Core/DataStores/DataStoreEntryEnumerator.cpp:25-43
- C#: `_hasIndex && _index.MoveNext()`. Once a `Dictionary` enumerator reaches the end, every later `MoveNext` returns false again.
- C++: after the first call, every call runs `++_index` and then compares with `_end`. When `_index` already equals `_end`, that increments an end iterator. This happens on a second `MoveNext` after one that returned false, and on the second call over an index that was allocated but is now empty (after `Clear` or after removing every name).
- Kind: lost edge case
- Effect: changes behavior. A repeated call that C# answers with false is undefined behavior in C++.

> **Answer:** Fixed in 926631f: a walk that has ended stays ended.

### F2. DataStoreEntryEnumerator.cpp: GetCurrent before the first MoveNext, after the end, or with no index dereferences an invalid iterator
- Where: Gaia.Core/DataStores/DataStoreEntryEnumerator.cs:32 and cpp/Gaia.Core/DataStores/DataStoreEntryEnumerator.cpp:15-18
- C#: `Current` reads `Dictionary.Enumerator.Current`. Before the first `MoveNext`, after the end, and on the default enumerator a store with no index holds, that returns the default pair, so the entry is (Empty, Bool). It does not throw.
- C++: `_index->first` / `_index->second`. Before the first `MoveNext` this returns the first entry instead of a default one. On an empty index or after the end it dereferences `end()`. With no index it dereferences a value-initialized iterator. Those last cases are undefined behavior.
- Kind: lost edge case
- Effect: changes behavior. Reads that give a default entry in C# give a different entry or undefined behavior in C++.

> **Answer:** Fixed in 926631f: `GetCurrent` gives the default entry before the first `MoveNext`, after the last and over no index, as the Dictionary enumerator does.

### F3. DataStoreEntryEnumerator.h: removing the current entry during a walk is undefined behavior, and the reworded remark describes invalidation inexactly
- Where: Gaia.Core/DataStores/DataStoreEntryEnumerator.cs:13-14 (and DataStoreBase.cs:294-305) against cpp/Gaia.Core/DataStores/DataStoreEntryEnumerator.h:17-21, DataStoreEntryEnumerator.cpp:35-38 and DataStoreBase.cpp:257-270
- C#: on .NET Core 3.0 and later, `Dictionary.Remove` does not invalidate an active enumerator. A host can walk `Entries` and call `Remove(entry.Name)` on the entry it is reading, and the walk carries on. Only a write that adds a name (or `Clear`) makes the next `MoveNext` throw.
- C++: `Remove` runs `_valueTypes->erase(name)`. That invalidates the iterator the walk is standing on, so the next `++_index` is undefined behavior. The C++ remark (listed in PORTING_COMMENTS.md) says writing a new name "invalidates the walk ... and the next MoveNext is undefined behavior". For `std::unordered_map` that is true only when the insert causes a rehash. Otherwise the walk stays valid and may or may not visit the new name. The remark says nothing about `Remove`.
- Kind: lost edge case
- Effect: uncertain. It changes behavior for a remove-while-walking pattern that is legal on current .NET (not on older Mono), and nothing in the slice calls it.

> **Answer:** Fixed in 926631f: the remark now says an insert can invalidate the walk and removing the entry it stands on always does. Removing while walking stays undefined in C++, as documented; nothing in the slice does it. The row in PORTING_COMMENTS.md is updated.

### F4. DataStoreEntryEnumerator.h: the enumerator holds raw iterators into the store's index, which dangle if the store dies first
- Where: Gaia.Core/DataStores/DataStoreEntryEnumerator.cs:22 and DataStoreBase.cs:80 against cpp/Gaia.Core/DataStores/DataStoreEntryEnumerator.h:29-32 and DataStoreBase.cpp:39-42
- C#: the enumerator holds the `Dictionary` enumerator, which references the dictionary, so the garbage collector keeps the index alive for as long as the walk exists.
- C++: `_index` and `_end` are iterators into the map owned by the store's `std::unique_ptr`. If the store is destroyed while a `DataStoreEntryEnumerator` (or a copy from `GetEnumerator`) is still alive, `MoveNext` and `GetCurrent` use freed memory. No doc comment says the store must outlive the walk.
- Kind: lifetime
- Effect: uncertain. It is a dangling-pointer risk C# does not have, and no ported caller keeps a walk past its store.

> **Answer:** Fixed in 926631f: the class remarks add "Port: the walk holds iterators into the store's index, so the store outlives the walk."

### F5. DataStoreBase.h/.cpp: the "keep their capacity, refills without allocating" comment on Clear is false for std::unordered_map
- Where: Gaia.Core/DataStores/DataStoreBase.cs:307-321 and cpp/Gaia.Core/DataStores/DataStoreBase.h:195, DataStoreBase.cpp:272-323
- C#: `Dictionary.Clear` and `HashSet.Clear` keep their entry arrays, so a pooled store refills without allocating. `Dictionary.Remove` also puts the slot on a free list, so a later write of that name allocates nothing.
- C++: `std::unordered_map::clear` and `std::unordered_set::clear` keep their buckets but free every node, so each name written after `Clear` allocates a node again. The same is true after `Remove` and after a kind change, where `PrepareToSet` erases from one table and inserts into another. The summary is carried over word for word and is not listed in PORTING_COMMENTS.md.
- Kind: comment
- Effect: comment only for decisions. The documented "refills without allocating" guarantee, and no allocation for a remove-then-rewrite in a steady cycle, do not hold in C++.

> **Answer:** Fixed in 926631f: the `Clear` summary now says what a std::unordered_map does, it is listed, and the allocation after a remove or clear is recorded in PORTING.md. The guard's steady cycles neither remove nor clear.

### F6. DataStoreBase.cpp: the Stryker comment in ReportAnyTypeMismatch describes C# and is no longer true of the C++
- Where: Gaia.Core/DataStores/DataStoreBase.cs:390 and cpp/Gaia.Core/DataStores/DataStoreBase.cpp:393
- C#: "Stryker disable once all : a mutant of an out variable's condition used after the if does not compile". This is a directive to the C# mutation tester about an `out` variable declared inside the condition.
- C++: the same text is kept word for word. In the C++, `storedValueType` is a local declared before the `if`, no out variable is declared in the condition, and Stryker does not run on C++. The comment describes C# itself and is neither reworded nor listed in PORTING_COMMENTS.md.
- Kind: comment
- Effect: comment only. It makes a claim about the code that is false for the C++.

> **Answer:** Fixed in 926631f: reworded to say the directive is the C#'s, and listed.

### F7. DataStoreEntry.h / DataStoreEntryEnumerator.h: the structs lose the default value C# gives every struct
- Where: Gaia.Core/DataStores/DataStoreEntry.cs:6 and DataStoreEntryEnumerator.cs:17 against cpp/Gaia.Core/DataStores/DataStoreEntry.h:9-14 and DataStoreEntryEnumerator.h:41
- C#: both are structs, so `default(DataStoreEntry)` (Empty, Bool) and `default(DataStoreEntryEnumerator)` exist. The default enumerator has `_hasIndex` false, so `MoveNext` returns false, which the `MoveNext` comment relies on.
- C++: neither class has a default constructor, and there is no "Port:" or "Port only:" note. A default value cannot be written.
- Kind: missing or added member
- Effect: uncertain. Code that compiles in C# does not compile in C++, though no ported caller needs it.

> **Answer:** Fixed in 926631f: both have a port-only default constructor, the Empty name and Bool, and an enumerator over nothing.

### F8. DataStoreValueType.cpp: ToString gives an empty string for a value outside the enumeration
- Where: Gaia.Core/DataStores/DataStoreBase.cs:358 (interpolated `{storedValueType}`) and cpp/Gaia.Core/DataStores/DataStoreValueType.cpp:27
- C#: interpolating an enum value with no name prints its number, such as "8".
- C++: `ToString` returns `""` after the switch, so a mismatch warning for such a value would read "written as  and used as ...".
- Kind: lost edge case
- Effect: uncertain. It is reachable only through a cast to an undefined value, which nothing in the slice makes.

> **Answer:** Real, kept and recorded in PORTING.md (926631f): only a cast can make such a value.

Everything else matched: each member, statement order, condition and constant of DataStoreBase, DataStoreEntry and DataStoreValueType; the compare-exchange and lock in OnTypeMismatch (recorded in Calls made); and all 32 tests of DataStoreBaseSpec with their assertions and expected values. I found no spec that was weakened.

## Reader: Entities

### F1. cpp/Gaia.Core/Entities/Actor.h: `Update` summary's cref still names the property `Brain`
- Where: Gaia.Core/Entities/Actor.cs:23 and cpp/Gaia.Core/Entities/Actor.h:38
- C#: `<see cref="Brain" />` points at the property `Actor.Brain`.
- C++: The comment keeps `<see cref="Brain" />`, but the property is now `GetBrain`/`SetBrain`. In C++ the bare name `Brain` resolves to the type `Brains::Brain`, not the member. PORTING.md ("Comments") says to change a cref where the name it points at changed under the rules, and Threat.h does this (`EntityBase.Position` became `EntityBase.GetPosition`). Actor.h does not, and PORTING_COMMENTS.md has no entry for it.
- Kind: comment
- Effect: comment only. The cref now points at the Brain type rather than the actor's property, and the rename rule is applied unevenly.

> **Answer:** Fixed in 926631f: the cref names `GetBrain`, and the change is listed.

### F2. cpp/Gaia.Core/Entities/Actor.h: class remarks cref names `VariableConsiderationBase.DataStore`, which is `GetDataStore` in C++
- Where: Gaia.Core/Entities/Actor.cs:10 and cpp/Gaia.Core/Entities/Actor.h:17
- C#: `<see cref="Considerations.VariableConsiderationBase.DataStore" />` names a property that exists.
- C++: The cref is copied unchanged. The ported member is `GetDataStore()` (cpp/Gaia.Core/Considerations/VariableConsiderationBase.h:47), so the cref names nothing. Under the cref rule it should read `VariableConsiderationBase.GetDataStore`. PORTING_COMMENTS.md has no entry for it.
- Kind: comment
- Effect: comment only. The cref points at a member that does not exist in the port.

> **Answer:** Fixed in 926631f: the cref names `GetDataStore`, and the change is listed.

### F3. cpp/Gaia.Core/Entities/EntityBase.h: default rotation copies `Rotation::Identity`, a static that is set at run time in another file
- Where: Gaia.Core/Entities/EntityBase.cs:36 and cpp/Gaia.Core/Entities/EntityBase.h:76 (with cpp/Gaia.Core/Spatial/Rotation.cpp:44)
- C#: `Rotation = Rotation.Identity`. `Identity` is a `static readonly` field, and the runtime guarantees it is set before first use, so every new entity faces (0, 0, 0, 1).
- C++: `_rotation = Spatial::Rotation::Identity` copies a `static const Rotation` defined in Rotation.cpp. Its constructor is not `constexpr`, so it is set at run time. An entity built during static initialization in another file (a global or static `Actor`, `Contact` or `Threat` in game or spec code) can copy it before it is set and get (0, 0, 0, 0), which is not a valid rotation. `AiString::Empty` (line 74) has no such problem, because its value is all zero bits. PORTING.md's "Calls made" handles the same ordering problem for `AiStringTable.Texts` and `GaiaChannel`, but not for `Rotation::Identity`.
- Kind: lost edge case
- Effect: uncertain. It only matters if an entity is built during static initialization, which nothing in the pilot does. If one is, `FacesForwardUntilTold`'s promise breaks.

> **Answer:** Fixed in 926631f: `Rotation::Identity` is `constinit`, as under Considerations F5.

### F4. cpp/Gaia.Core.Tests/Entities/EntitySpec.cpp: a failed lookup leads to a null or out-of-range dereference instead of a reported failure
- Where: Gaia.Core.Tests/Entities/EntitySpec.cs:155-156, 182-183, 186-188, 247 and cpp/Gaia.Core.Tests/Entities/EntitySpec.cpp:192-193, 222-223, 226-227, 268
- C#: Each check runs inside `Assert.Multiple`. If `TryGetEntityList` fails, `believed!` / `first!` / `second!` is null (or an empty list makes `[0]` throw), and `bulletImpact.Source!` may be null. Any such exception is caught by NUnit and reported as that test's failure, and the other tests still run.
- C++: `CHECK` does not stop the test, so after a failed `TryGetEntityList` check the next line runs `(*believed)[0]`, `(*first)[0]` or `(*second)[0]` on a null pointer or an empty vector. Likewise `bulletImpact.GetSource()->GetPosition()` runs even if `GetSource()` is null. Each is undefined behavior: it can crash the whole spec program, or abort under the sanitizers, instead of reporting one failed check. The expected values and the number of assertions are unchanged.
- Kind: spec
- Effect: changes behavior, but only on the failure path. A regression would show as a crash of the whole run rather than as the named failing assertion.

> **Answer:** Real, kept and recorded in PORTING.md (926631f). The read follows the C# statement for statement; the specs pass, so the path is not taken, and a regression would still fail the run.

No other differences were found. I checked these and they match the C#:
- Every member, default value, condition and statement order in EntityBase, Actor, Contact and Threat. `Brain?.Update()` and `Source is { IsValid: true }` are ported exactly.
- The ownership notes, which are listed in PORTING_COMMENTS.md.
- The spec's 13 tests and their assertions and expected values, and the fixture's order of destruction.
- The DualUtilityReasoner stand-in, which is recorded in PORTING.md.

## Reader: Options

### F1. cpp/Gaia.Core/Options/OptionBase.h: Setter summaries for ScreeningWeight and ScreeningRank are cut short, and the change is not listed
- Where: Gaia.Core/Options/OptionBase.cs:61-66 and :68-76; cpp/Gaia.Core/Options/OptionBase.h:82-84 and :96-98
- C#: Each of the two properties has one doc summary, which also covers its `internal set`. ScreeningWeight's says "The weight this option must reach to survive, set by DualUtilityReasoner from the best weight it found among the options at the highest rank, scaled by the reasoner's WeightScreeningFactor." ScreeningRank's says "The rank this option must reach to survive, set by DualUtilityReasoner from the best rank it found among its valid options."
- C++: The getters carry the full text. `SetScreeningWeight` has only "The weight this option must reach to survive." and `SetScreeningRank` has only "The rank this option must reach to survive." Neither is a full repeat of its property's summary, which is the only form the names script accepts. Compare `SetName` and `SetIsSelected`, which repeat the summary in full. PORTING_COMMENTS.md has no entry for these two.
- Kind: comment
- Effect: comment only. These are shortened wordings of C# doc text with no record in PORTING_COMMENTS.md, and the names script's "repeats its property's summary" rule should not let them through.

> **Answer:** Fixed in 926631f: both setters repeat the whole summary.

### F2. cpp/Gaia.Core.Tests/Options/ConsiderationAndActionOptionSpec.cpp: Skipping ScoresThroughTheDefaultTuningWhenNoneIsConfigured loses an in-pilot assertion
- Where: Gaia.Core.Tests/Options/ConsiderationAndActionOptionSpec.cs:116-134; cpp/Gaia.Core.Tests/Options/ConsiderationAndActionOptionSpec.cpp:64
- C#: Loads a bare option, then asserts Weight == 1 ("the ensured default tuning contributes an addend of 1") and `IsValid` is true.
- C++: The test is skipped as "covers only Init, loading from a file" (PORTING.md spec table, row Options/ConsiderationAndActionOptionSpec). The ported `AssemblesInCodeWithANameAndADefaultTuning` checks Weight == 1 on a defaulted option. No ported test checks `IsValid()` on an option that gets only the default tuning. The test also covers `EnsureTuningConsideration` and `IsValid`, both in the pilot, so "covers only Init" overstates it. A code-built version (assemble, enable the reasoner, Calculate, check IsValid) would keep that assertion.
- Kind: spec
- Effect: uncertain. No behavior changes, but one C# assertion on in-pilot members has no C++ counterpart, and the recorded reason for the skip is not fully accurate.

> **Answer:** Real, kept and recorded in PORTING.md (926631f): the test loads its option, so it is skipped with the loading tests; its weight of 1 is covered by the code-built test.

### F3. cpp/Gaia.Core/Options/OptionBase.cpp: A null consideration or action is undefined behavior, where the C# fails with an exception
- Where: Gaia.Core/Options/OptionBase.cs:165-174 (via Gaia.Core/Considerations/ConsiderationSet.cs:108-115); cpp/Gaia.Core/Options/OptionBase.cpp:107-115 (via cpp/Gaia.Core/Considerations/ConsiderationSet.cpp:92-100)
- C#: `AddConsideration(null)` adds the null to the list, then `consideration.AttachTo(_option)` throws NullReferenceException at once, because an option's set always has `_option`. `AddAction(null)` is stored, and the next `IsDone`, `Select`, `Deselect` or `Update` throws NullReferenceException.
- C++: `AddConsideration(nullptr)` pushes the null and then runs `*_considerations.back()` (`ConsiderationSet::Add`), which is undefined behavior. `AddAction(nullptr)` is stored, and later `action->IsDone()` and the other calls dereference null. Neither function has a `GAIA_ASSERT`, so this programmer misuse becomes silent undefined behavior. The C# instead fails at a defined point.
- Kind: lost edge case
- Effect: uncertain. It matters only on misuse. The brief says misuse becomes `GAIA_ASSERT`, but the C# has no explicit check here, so whether an assert is owed is open.

> **Answer:** Fixed in 926631f: `AddAction` asserts on a null and refuses it, and `AddConsideration` reaches the same check in `ConsiderationSet::Add`.

### F4. cpp/Gaia.Core/Options/OptionBase.h: OptionBase is no longer abstract in the language, and no recorded call covers it
- Where: Gaia.Core/Options/OptionBase.cs:18 and :162; cpp/Gaia.Core/Options/OptionBase.h:20, :35, :151
- C#: `public abstract class OptionBase`, with `protected abstract bool OnInit(...)`. Every derived option must implement OnInit.
- C++: With OnInit left out of the pilot, OptionBase has no pure virtual member. Only the protected constructor keeps it from being made directly, and a derived class must implement nothing. PORTING.md "Calls made" records the protected-constructor substitute only for "an abstract class with no abstract members" (`DataStoreBase`, `EntityBase`). OptionBase does have an abstract member in C#, so the call does not name it.
- Kind: other
- Effect: uncertain. No behavior in the pilot changes. The undocumented point is that "abstract" now rests on the protected constructor alone.

> **Answer:** Real, kept and recorded in PORTING.md (926631f): the full port brings back `OnInit` as the pure virtual.

Checked and found to match, so not findings:
- Member order and statements: Weight, Rank, IsValid, PassesScreening (same `>=` order and NaN behavior), WeightBeforeScreening, IsDone, EnsureTuningConsideration, Calculate, Select, Deselect, Update.
- Defaults: Name = Empty, ScreeningWeight = 0, ScreeningRank = NoRank, and the default TuningConsideration (1, 1, NoRank).
- Ownership: copy is deleted and move is suppressed. Fields are declared actions first, then the set, so the set is destroyed first.
- Spec lifetimes: `executed` outlives its actions, and `assembled` is a reference into an option the reasoner owns.
- The DualUtilityReasoner stand-in: neither C# reasoner overrides OnEnable.
- Every reworded comment in this folder that PORTING_COMMENTS.md lists.

## Reader: Reasoners

### F1. cpp/Gaia.Core/Reasoners/DualUtilityReasoner.h: SetWeightScreeningFactor carries only part of the property's summary, and no record lists it
- Where: Gaia.Core/Reasoners/DualUtilityReasoner.cs:29-39 and cpp/Gaia.Core/Reasoners/DualUtilityReasoner.h:48-53
- C#: The `WeightScreeningFactor { get; internal set; }` summary has three sentences: "How close to the best weight ... from 0 for no screening to 1 for only the best. The best weight within the winning rank is multiplied by this factor, and options whose weight falls below the result are screened out before the random pick."
- C++: The getter's summary has all three sentences. The setter's summary has only the first ("...from 0 for no screening to 1 for only the best."). PORTING_COMMENTS.md has no entry for `DualUtilityReasoner.SetWeightScreeningFactor`. The names script lets through a setter summary only when it "repeats its property's summary", and a shortened one is not a repeat.
- Kind: comment
- Effect: comment only. The setter's doc comment is shorter than the C# summary it claims to repeat, and the change is not recorded.

> **Answer:** Fixed in 926631f: the setter repeats the whole summary.

### F2. cpp/Gaia.Core/Reasoners/ReasonerBase.h: SetLastDecisionRoll carries only part of the summary, while the record says it repeats it
- Where: Gaia.Core/Reasoners/ReasonerBase.cs:67-71 and cpp/Gaia.Core/Reasoners/ReasonerBase.h:89-91
- C#: The `LastDecisionRoll` summary reads: "The roll in [0, 1) that decided the current cycle, or 0 on a cycle with nothing rolled. A reasoner that rolls sets it from Think, and its monitor reads it."
- C++: The getter keeps both sentences. The setter has only "The roll in [0, 1) that decided the current cycle, or 0 on a cycle with nothing rolled." PORTING_COMMENTS.md (Reasoners/ReasonerBase, `SetLogSink`, `SetLastDecisionRoll`) says these setters "Repeat the summary", which is not true of `SetLastDecisionRoll`.
- Kind: comment
- Effect: comment only. The record does not match what the C++ does. It says "repeats" where the setter's summary is cut short.

> **Answer:** Fixed in 926631f: the setter repeats the whole summary, so the record is true again.

Read and found matching (no findings):
- **ReasonerBase**: members are in C# order, with "Not in the pilot" lines for OptionSlot, Monitor, Init, OnInit, LoadOptions and WarnWhenAnEarlierOptionSharesTheName. `SelectOption` keeps its order: early return, assert, deselect log, Deselect, set, select log, Select. `Update` keeps its phase order. `Clear` keeps a selected option alive as recorded, and I found no dangling, double-free or leak path through repeated `Clear`, `Disable` or reselection. The destructor and copy rules hold.
- **DualUtilityReasoner**: `Think` and `GetWeightedRandomOption` match statement for statement. Conditions (`>`, `<=`, `<`), float arithmetic order, NoRank as the starting rank and the roll walk are the same. The roll is not taken when the total is 0 or less.
- **DualUtilityReasonerSpec**: all 14 ported tests keep their assertions, expected values and messages. The fixture order is kept, Enable before AddOption. Local random sources outlive their use. The 6 skips match the PORTING.md table. The reworded BuildReasoner comment is recorded.

Nothing from memory was used.

## Reader: Services

### F1. cpp/Gaia.Core/Services/Time/Seconds.cpp: GetHashCode does not give NaN the hash .NET gives it
- Where: Gaia.Core/Services/Time/Seconds.cs:73-76 and cpp/Gaia.Core/Services/Time/Seconds.cpp:59-62 (through cpp/Gaia.Core/Porting/Numbers.cpp:65-72)
- C#: `Value.GetHashCode()`. Since .NET Core 3.0, `double.GetHashCode` masks the bits with `0x7FF0000000000000` when the value is NaN or zero, so every NaN hashes alike (to 0x7FF00000), the same way +0 and -0 do. This keeps the hash consistent with `Equals`, which counts NaN equal to NaN.
- C++: `Porting::GetHashCode(double)` makes only -0 the same as +0. A NaN keeps its payload and sign bits. A quiet NaN hashes to 0x7FF80000, and a NaN with the sign bit set hashes to 0xFFF80000. `Seconds::Equals` calls two such NaNs equal, but they hash differently.
- Kind: lost edge case
- Effect: changes behavior. A NaN `Seconds` hashes differently from the C#, and equal NaN values can get unequal hashes, which breaks the Equals/GetHashCode contract. The "Calls made" line ("written out ... as .NET computes them") is wrong for NaN.

> **Answer:** Fixed in 926631f: `Porting::GetHashCode` uses .NET's own test, so every NaN and both zeros hash alike. `PortingSpec` checks the values .NET 10 gives (2139095040 for a float NaN, 2146435072 for a double NaN).

### F2. cpp/Gaia.Core/Services/Time/Seconds.cpp: ToString of an infinite time prints "∞" where invariant .NET prints "Infinity"
- Where: Gaia.Core/Services/Time/Seconds.cs:90 and cpp/Gaia.Core/Services/Time/Seconds.cpp:76 (through cpp/Gaia.Core/Porting/Invariant.cpp:23-33)
- C#: `FormattableString.Invariant($"{Value}s")` uses the invariant culture's `PositiveInfinitySymbol` "Infinity" and `NegativeInfinitySymbol` "-Infinity". So +inf gives "Infinitys" and -inf gives "-Infinitys".
- C++: `FormatShortest` maps "inf" to "\xE2\x88\x9E" (∞) and "-inf" to "-∞". So it gives "∞s" and "-∞s".
- Kind: changed constant
- Effect: changes behavior. The text of an infinite `Seconds` (or any infinite number formatted through `FormatInvariant`) differs from the C#. NaN ("NaN") and -0 ("-0") match.

> **Answer:** Fixed in 926631f: infinity prints as "Infinity" and "-Infinity", which `dotnet fsi` confirmed is what .NET 10 prints for `FormattableString.Invariant`. `PortingSpec` checks "Infinitys".
>
> **Note, December 21, 2026:** Tommy decided the C++ should not imitate .NET's number text ("I would prefer C++ not to imitate .NET's number text in this way. It's rather insignificant."). `FormatInvariant` is now plain `std::to_chars`, so an infinite `Seconds` prints "infs" and "-infs". The `PortingSpec` test for "Infinitys" is removed. See "Number text: the one loosened rule" in `cpp/PORTING.md`.

### F3. cpp/Gaia.Core/Services/Random/FixedRandomSource.cpp: the float-to-int truncation is undefined for NaN and out-of-range values
- Where: Gaia.Core/Services/Random/FixedRandomSource.cs:39 and :68, and cpp/Gaia.Core/Services/Random/FixedRandomSource.cpp:26 and :55
- C#: `(int)_value` is always defined. On .NET 9 and later it saturates (NaN gives 0, and a value beyond the int range gives int.MinValue or int.MaxValue). Earlier runtimes give a fixed result. `Math.Clamp` then brings the result into the range.
- C++: `static_cast<int>(_value)` is undefined behavior when `_value` is NaN or outside the int range, for example `FixedRandomSource(3e9f)`. The `std::clamp` that follows cannot repair it.
- Kind: lost edge case
- Effect: changes behavior. The constructor accepts any float, and a NaN or huge value gives a defined result in C# but undefined behavior in C++.

> **Answer:** Fixed in 926631f: a new `Porting::SaturatingToInt` converts as .NET 9 and later do (NaN gives 0, out of range gives the nearer bound), checked in `PortingSpec` against .NET 10's answers.

### F4. cpp/Gaia.Core/Services/Log/TraceLogSink.cpp: an entry is written in several insertions with no lock, so lines from concurrent writers can interleave
- Where: Gaia.Core/Services/Log/TraceLogSink.cs:18 and cpp/Gaia.Core/Services/Log/TraceLogSink.cpp:14
- C#: The line is built first, then handed to `Trace.WriteLine` in one call. With `Trace.UseGlobalLock` (true by default), each listener gets the whole line under a global lock.
- C++: `std::clog << ToString(severity) << ' ' << channel.GetText() << ' ' << message << '\n'` makes six separate insertions and takes no lock. Two threads writing at once can interleave their characters within a line. If the host has replaced `std::clog`'s buffer with one that is not thread-safe, it is a data race.
- Kind: other
- Effect: changes behavior. The ILogSink remarks say a sink may be called from any thread a brain ticks on, and the C# keeps each entry whole where the C++ does not.

> **Answer:** Fixed in 926631f: `TraceLogSink::Write` holds a lock across the line, as `Trace.UseGlobalLock` does, without building the line first.

### F5. cpp/Gaia.Core/Services/Log/LogSeverity.cpp: ToString gives an empty name for a value outside the enum
- Where: Gaia.Core/Services/Log/LogSeverity.cs:5-10 (printed at TraceLogSink.cs:18) and cpp/Gaia.Core/Services/Log/LogSeverity.cpp:17
- C#: Interpolating a `LogSeverity` with no named member, such as `(LogSeverity)3`, prints its number ("3").
- C++: Falls through the switch and returns "".
- Kind: lost edge case
- Effect: changes behavior. Only for a cast-in value that is not a member: the trace line then starts with an empty severity instead of the number.

> **Answer:** Real, kept and recorded in PORTING.md (926631f).

### F6. cpp/Gaia.Core/Services/Random/Xoshiro128RandomSource.cpp: the default seed reads the count before the clock
- Where: Gaia.Core/Services/Random/Xoshiro128RandomSource.cs:41-42 and cpp/Gaia.Core/Services/Random/Xoshiro128RandomSource.cpp:26-29
- C#: `Environment.TickCount ^ (Interlocked.Increment(ref _defaultSeedCount) * 0x2545F491)`. C# evaluates left to right, so it reads the clock first and increments the count second.
- C++: `DefaultSeed` increments the count first (`fetch_add`) and calls `TickCount()` after it.
- Kind: changed order
- Effect: uncertain, likely none. The two calls are independent, and the seed comes from the clock anyway. The order differs from the C# all the same.

> **Answer:** Fixed in 926631f: the clock is read first.

### F7. cpp/Gaia.Core/Services/Random/Xoshiro128RandomSource.cpp: the incremented count can overflow a signed int
- Where: Gaia.Core/Services/Random/Xoshiro128RandomSource.cs:42 and cpp/Gaia.Core/Services/Random/Xoshiro128RandomSource.cpp:26
- C#: `Interlocked.Increment` wraps from int.MaxValue to int.MinValue, which is defined.
- C++: `defaultSeedCount.fetch_add(1)` wraps safely, but the `+ 1` that follows is a plain signed int addition. When `fetch_add` returns INT_MAX (after 2^31 default constructions), that addition is undefined behavior. The port's own note gives signed overflow as the reason the product is computed in `uint32_t`, but this addition was left signed.
- Kind: lost edge case
- Effect: changes behavior, only after 2^31 default constructions: there the C++ is undefined and the C# wraps.

> **Answer:** Fixed in 926631f: the addition is unsigned and wraps.

### F8. cpp/Gaia.Core/Services/Random/Xoshiro128RandomSource.h: a doc comment's prose was renamed but is not on the list
- Where: Gaia.Core/Services/Random/Xoshiro128RandomSource.cs:164 and cpp/Gaia.Core/Services/Random/Xoshiro128RandomSource.h:86
- C#: "...the mix and each name's AiString.Hash must stay unchanged..."
- C++: "...the mix and each name's AiString.GetHash must stay unchanged..."
- Kind: comment
- Effect: comment only. This is plain text, not a `cref`, so the cref exemption does not cover it, and PORTING_COMMENTS.md has no entry for the change.

> **Answer:** Fixed in 926631f: listed in PORTING_COMMENTS.md.

### F9. cpp/Gaia.Core/Services/Time/SystemTimeSource.cpp: the elapsed time keeps the clock's full resolution where C# rounds to 100 ns ticks
- Where: Gaia.Core/Services/Time/SystemTimeSource.cs:22 and cpp/Gaia.Core/Services/Time/SystemTimeSource.cpp:17
- C#: `_stopwatch.Elapsed.TotalSeconds`. `Elapsed` is a `TimeSpan` truncated to 100 ns ticks, and `TotalSeconds` is ticks / 10^7.
- C++: `std::chrono::duration<double>(steady_clock::now() - _stopwatch).count()` converts the clock's native duration (nanoseconds on common platforms) without truncating to 100 ns.
- Kind: other
- Effect: uncertain. Wall-clock readings are not reproducible in either language, but the values have a different granularity and are computed differently.

> **Answer:** Fixed in 926631f: the elapsed time is truncated to 100-nanosecond ticks and divided by ten million, as `TimeSpan.TotalSeconds` does.

### F10. cpp/Gaia.Core.Tests/Services/Log/LogSinkSpec.cpp: the capture buffer joins partial writes into the next line and splits on embedded newlines
- Where: Gaia.Core.Tests/Services/Log/LogSinkSpec.cs:104-115 and cpp/Gaia.Core.Tests/Services/Log/LogSinkSpec.cpp:73-91
- C#: The listener ignores `Write` (partial text) and records each `WriteLine(message)` as exactly one entry, even when the message itself contains a newline.
- C++: `overflow` collects every character written to `std::clog`. Text written without a newline is not dropped; it becomes the start of the next recorded line. A message containing '\n' becomes two entries.
- Kind: spec
- Effect: uncertain. The current assertions still pass and test the same thing, but this capture would record different lines than the C# listener if the sink, or anything else writing to `std::clog` during a test, wrote partial or multi-line text. The PORTING_COMMENTS.md entry covers the change of comment, not this change of behavior.

> **Answer:** Real, kept and recorded in PORTING.md (926631f): the sink writes one whole line per entry, so the capture records the same lines.

## Reader: Spatial

### F1. Rotation.cpp and Vector3.cpp: equal values with different NaN bit patterns hash differently
- Where: Gaia.Core/Spatial/Rotation.cs:145-158 and Gaia.Core/Spatial/Vector3.cs:85-98; cpp/Gaia.Core/Spatial/Rotation.cpp:117-130 and cpp/Gaia.Core/Spatial/Vector3.cpp:90-101. Both call cpp/Gaia.Core/Porting/Numbers.cpp:21-28.
- C#: `Equals` uses `float.Equals`, which treats every NaN as equal to every other NaN. `HashCode.Combine(X, Y, Z[, W])` hashes each component with `float.GetHashCode`. In .NET Core and later, that function masks the bits of a NaN or a zero with `PositiveInfinityBits`, so all NaNs hash the same, and so do +0 and -0. Equal rotations and equal vectors therefore always hash alike.
- C++: `Porting::Equals` also treats any two NaNs as equal. But `Porting::GetHashCode(float)` only folds -0 into +0. A NaN keeps its raw bits, sign and payload included. So `Rotation(0, NaN, 0, 1)` and `Rotation(0, -NaN, 0, 1)` are `Equals` but get different hash codes. Negating a NaN component, as `RotationSpec` does with `-facing.Y`, produces exactly such a pair. The doc in Numbers.h ("the bits of the value, with 0 and -0 hashing alike") matches the C++ code, but not .NET's `float.GetHashCode` that it claims to write out. `GetHashCode(double)` has the same gap.
- Kind: lost edge case
- Effect: changes behavior. The rule that equal values hash alike, which the C# keeps, breaks for NaN components, so a hashed container could hold two "equal" keys.

> **Answer:** Fixed in 926631f by the change under Services F1.

### F2. RotationSpec.cpp: a comment describes HashCode.Combine, which the C++ does not call
- Where: Gaia.Core.Tests/Spatial/RotationSpec.cs:247-248 and cpp/Gaia.Core.Tests/Spatial/RotationSpec.cpp:259-260
- C#: "HashCode.Combine takes a new seed each process, so two different rotations can share a hash in one run and not the next. Such a test would fail in the rare run where the two happen to collide." This is true of .NET.
- C++: The comment is copied word for word. But `Rotation::GetHashCode` uses `Porting::CombineHashCodes`, which is deterministic and has no per-process seed. Two different rotations either always collide or never do. PORTING.md says a comment that describes C# itself must be reworded to be true of the C++ and listed in PORTING_COMMENTS.md. There is no entry for it.
- Kind: comment
- Effect: comment only. The test itself is unchanged; only the reason the comment gives is false for the C++.

> **Answer:** Fixed in 926631f: reworded and listed.

### F3. Rotation.cpp and Vector3.cpp: `Identity` and `Zero` can be read before they are initialized
- Where: Gaia.Core/Spatial/Rotation.cs:43 and Gaia.Core/Spatial/Vector3.cs:30; cpp/Gaia.Core/Spatial/Rotation.cpp:44 and cpp/Gaia.Core/Spatial/Vector3.cpp:36. One reader is cpp/Gaia.Core/Entities/EntityBase.h:76 (`_rotation = Spatial::Rotation::Identity`).
- C#: `static readonly` fields are set by the type initializer, which runs before any access. Nothing can read `Rotation.Identity` as (0,0,0,0) or `Vector3.Zero` before it is set.
- C++: The constructors are not `constexpr` and are defined in the `.cpp` files. So the two statics may be initialized dynamically, and the standard does not order that across translation units. Any static-duration object in another translation unit could read `Rotation::Identity` as all zeros, which is not a unit quaternion, before Rotation.cpp's initializer runs. An `EntityBase` subclass is one example. Nothing in the slice does this today, as far as these files show.
- Kind: lifetime
- Effect: uncertain. It is latent unless a game or a later port creates a static entity or other static reader. Making the constructors `constexpr` (or the statics `constexpr`/`constinit`) would rule it out.

> **Answer:** Fixed in 926631f: `constexpr` constructors and `constinit` values, as under Considerations F5.

### F4. RotationSpec.cpp: the tolerant asserts are stricter than NUnit's for NaN and infinity
- Where: Gaia.Core.Tests/Spatial/RotationSpec.cs:295-308 and cpp/Gaia.Core.Tests/Spatial/RotationSpec.cpp:83-96. Both call cpp/Gaia.Core.Tests/Helpers/SpecSupport.h:49-52 (`IsWithin`).
- C#: `Is.EqualTo(e).Within(Tolerance)` passes when both values are NaN. It also passes when both are the same infinity, because NUnit compares infinities exactly before it applies the tolerance.
- C++: `std::fabs(actual - expected) <= tolerance` fails for NaN against NaN and for an infinity against the same infinity. For finite values it matches NUnit's float path: a float difference compared with 0.001f.
- Kind: spec
- Effect: uncertain. It never fires with the current expected values, which are all finite. It makes the checks stricter, not weaker.

> **Answer:** Fixed in 926631f: `IsWithin` matches two NaNs and compares infinities exactly, as NUnit does.

Everything else I read matches the C# or is a recorded choice. That covers the arithmetic order in every expression of Rotation and Vector3, the gimbal-lock condition and constants, `MathHelpers` (its "Not in the pilot" reasons check out against the C# callers), the doc and inline comments, test order, and each expected value. The recorded choices are the `std::` trig functions, `Equals(object)` and its spec, the default constructors, and the fixture layout.

## Reader: Strings

### F1. AiStringTable.h: the LogSink remarks still name GaiaLoader, which the C++ does not have
- Where: Gaia.Core/Strings/AiStringTable.cs:58-60 and cpp/Gaia.Core/Strings/AiStringTable.h:73-77
- C#: Says the sink in force is the one the most recently constructed `Factories.GaiaLoader` set. `GaiaLoader` exists in the C#.
- C++: Carries the same words and the same `<see cref="Factories.GaiaLoader" />`. PORTING.md leaves `GaiaLoader` out of the pilot, so nothing in the C++ ever sets this sink except the host. The cref points at nothing. PORTING_COMMENTS.md has no entry for it (its only entry for this member is the added ownership paragraph).
- Kind: comment
- Effect: comment only. The remark describes a setter that the C++ library does not contain.

> **Answer:** Not a defect, as Actions F2: `GaiaLoader` is in the full library.

### F2. AiStringTable.cpp: ComputeHash reads truncated UTF-8 differently from .NET's decoder
- Where: Gaia.Core/Strings/AiStringTable.cs:126-136 and cpp/Gaia.Core/Strings/AiStringTable.cpp:92-105 (through cpp/Gaia.Core/Porting/Utf16.cpp:27 and :77-85; the claim is at Utf16.h:13)
- C#: Hashes the UTF-16 code units of the string. For text decoded from UTF-8, .NET (Core 3.0 and later) replaces each maximal ill-formed subpart with one U+FFFD. For example, `E2 82 41` becomes U+FFFD, 'A', and a trailing `F0 9F 98` becomes one U+FFFD.
- C++: When a sequence turns out ill-formed, `Utf16Reader::MoveNext` moves on by only one byte (`length = 1`). Each leftover continuation byte then becomes its own U+FFFD. `E2 82 41` gives U+FFFD, U+FFFD, 'A', and `F0 9F 98` gives three. Utf16.h says malformed input reads "as .NET's decoder reads it", and PORTING.md:239 says every hash is bit for bit for any text.
- Kind: changed condition
- Effect: uncertain. For a truncated multi-byte prefix the hash differs from the C# hash of the same bytes decoded by .NET. No name in the slice is malformed.

> **Answer:** Fixed in 926631f: the reader follows the Unicode Standard's Table 3-7 and replaces each maximal ill-formed subpart with one U+FFFD. `PortingSpec` checks the reader's examples and four more against what .NET 10's decoder gives.

### F3. PORTING.md "Strings": the record contradicts itself on bit-for-bit hashing
- Where: Gaia.Core/Strings/AiStringTable.cs:132 and cpp/PORTING.md:239 (code at cpp/Gaia.Core/Strings/AiStringTable.cpp:101, cpp/Gaia.Core/Porting/Utf16.cpp ToLowerInvariant)
- C#: `char.ToLowerInvariant` lowers every capital that has a simple lowercase mapping.
- C++: The record says "every hash is bit for bit the C# hash for any text, ASCII or not". The next sentences of the same entry say capitals beyond Latin-1 are not lowered and hash differently. F2 is a second case where the claim fails.
- Kind: other
- Effect: comment only. The record's general claim is wrong, and the reader has to rely on the narrower sentence after it.

> **Answer:** Fixed in 926631f: the record now limits its claim to the capitals it matches, and says malformed UTF-8 reads as .NET reads it.

### F4. AiString.cpp: a null `const char*` is undefined behavior where the C# throws
- Where: Gaia.Core/Strings/AiString.cs:23-26, :63-66 and cpp/Gaia.Core/Strings/AiString.h:37, cpp/Gaia.Core/Strings/AiString.cpp:19
- C#: `new AiString(null)` or a null string through the implicit operator throws `NullReferenceException` in `ComputeHash`'s `foreach`.
- C++: The port-only `AiString(const char*)` passes the pointer to `std::string_view(text)`, which is undefined for null. The constructor is not `explicit`, so a literal `0` or a null `char*` converts silently. There is no `GAIA_ASSERT` and no safe value.
- Kind: lost edge case
- Effect: changes behavior. Misuse that fails loudly in C# becomes undefined behavior in C++.

> **Answer:** Fixed in 926631f: the constructor asserts on a null and reads it as the empty text once the assert is compiled out.

### F5. AiStringTable.cpp: GaiaChannel loses `readonly` and may be read before its own initializer runs
- Where: Gaia.Core/Strings/AiStringTable.cs:39, :42-45 and cpp/Gaia.Core/Strings/AiStringTable.h:57, :59-60, cpp/Gaia.Core/Strings/AiStringTable.cpp:25
- C#: `private static readonly AiString GaiaChannel`. The static constructor guarantees it holds "Gaia" before `Register` can report anything.
- C++: `static AiString GaiaChannel` is not `const`. It is set by dynamic initialization in AiStringTable.cpp. A static `AiString` in another translation unit that registers a colliding text first gets its collision reported with the zero value, the Empty channel, instead of "Gaia". The `// Port:` line says only that Texts exists by then, not that GaiaChannel itself may not. The same early report would write through `DefaultLogSink` to `std::clog`, whose initialization relative to other files is not ordered either.
- Kind: lost edge case
- Effect: uncertain. It only matters for a collision during static initialization, and then the report carries the wrong channel.

> **Answer:** Real, kept and recorded in PORTING.md (926631f): nothing in the slice registers text from a static initializer.

### F6. AiString.cpp: ToString allocates a copy where the C# returns the stored string
- Where: Gaia.Core/Strings/AiString.cs:68-71 and cpp/Gaia.Core/Strings/AiString.cpp:62-65
- C#: `ToString()` returns `Text`, the table's own string, and allocates nothing.
- C++: `std::string ToString() const` returns a new `std::string` copied from `GetText()`, so every call allocates when the text does not fit the small-string buffer. PORTING.md records that `GetText` returns a reference so that reading text back allocates nothing, but says nothing about `ToString`.
- Kind: other
- Effect: uncertain. A caller on the cycle path that uses `ToString` would break the no-allocation rule. No ported code is shown to call it.

> **Answer:** Fixed in 926631f: `ToString` returns a reference to the table's text, as the C# returns the stored string.

### F7. AiStringTable.cpp: unsynchronized `_logSink` pointer is a C++ data race
- Where: Gaia.Core/Strings/AiStringTable.cs:63, :116-119 and cpp/Gaia.Core/Strings/AiStringTable.cpp:27-37, :82-87
- C#: `LogSink` is an unsynchronized auto-property. A racing set and read is still memory safe, because reference assignment is atomic.
- C++: `_logSink` is a plain `ILogSink*`. It is read in `Register` outside the lock and written by `SetLogSink` with no synchronization. The `Lock` remarks say `Register` and other calls run on different threads, and a concurrent set and read is undefined behavior in C++. The pointer also dangles if the game frees its sink without restoring another. The added remarks note that, but nothing checks it.
- Kind: lifetime
- Effect: uncertain. It is only reachable if a host sets the sink while another thread registers a colliding string.

> **Answer:** Fixed in 926631f: `_logSink` is a `std::atomic`. The lifetime of a sink the game sets stays the game's, as its remarks say.

### F8. AiStringSpec.cpp: a portable assertion of EqualsTheSameTextArrivingBoxed is dropped with the test
- Where: Gaia.Core.Tests/Strings/AiStringSpec.cs:40-55 and cpp/Gaia.Core.Tests/Strings/AiStringSpec.cpp:37-38
- C#: The test asserts that `new AiString("Patrol")` equals `new AiString("PATROL")` (case-insensitive equality through `Equals`), and that `Equals((object)"Patrol")` is false.
- C++: The whole test is skipped as "covers only Equals(object)". The first assertion's substance, that equality holds across casings, could be checked with `Equals(AiString)`. Also, in C++ `name.Equals("Patrol")` compiles and returns true through the implicit constructor, which is the opposite of the C# second assertion. No comment notes this.
- Kind: spec
- Effect: uncertain. Case-insensitive equality is still covered by `AiStringTableSpec.CountsEachTextOnce` (`first == second`). The skip reason is broader than the test, and the `Equals` with a literal behaves differently without a note.

> **Answer:** Real, kept and recorded in PORTING.md (926631f).

## Reader: WeightFunctions

### F1. cpp/Gaia.Core/WeightFunctions/WeightValues.cpp: GetHashCode does not give every NaN the same hash, so two values that are Equal can hash differently
- Where: Gaia.Core/WeightFunctions/WeightValues.cs:184 and :192-195; cpp/Gaia.Core/WeightFunctions/WeightValues.cpp:38-49, through cpp/Gaia.Core/Porting/Numbers.cpp:21-37
- C#: `Equals` uses `float.Equals`, which treats any NaN as equal to any other NaN. `GetHashCode` uses `float.GetHashCode`, which on current .NET masks the bits of every NaN, and of both zeros, to one value (`if (((bits - 1) & 0x7FFFFFFF) >= 0x7F800000) bits &= 0x7F800000;`). So values that are Equal always hash alike.
- C++: `Porting::Equals` also treats NaN as equal to NaN. But `Porting::GetHashCode(float)` only folds -0 into 0 and returns a NaN's raw bits. Two WeightValues holding NaNs with different sign or payload (for example `0f/0f` on x86 against `quiet_NaN()`) are `Equals` yet hash differently. The double overload has the same gap. The Numbers.h summary ("with 0 and -0 hashing alike") leaves NaN out too.
- Kind: lost edge case
- Effect: changes behavior. Values with NaN in them break the rule that equal values hash alike, which the C# keeps.

> **Answer:** Fixed in 926631f by the change under Services F1.

### F2. cpp/Gaia.Core/WeightFunctions/WeightValues.cpp: Neutral and Vetoed are set up at program start in no fixed order, so code in another file can read them before they are set
- Where: Gaia.Core/WeightFunctions/WeightValues.cs:55-58; cpp/Gaia.Core/WeightFunctions/WeightValues.cpp:34-36 and WeightValues.h:54-57
- C#: `static readonly` fields are always set before their first use, whenever and from wherever they are read.
- C++: `const WeightValues WeightValues::Neutral = WeightValues(0.0f, 1.0f, NoRank);` calls a constructor that is not `constexpr` and is defined in the .cpp. That makes it dynamic initialization, and C++ does not order dynamic initialization across files. A static in another file (a game's default table, a static `BooleanWeightFunction` or `ConstantWeightFunction`, whose default member initializer copies `Neutral`) can read the zero-filled object `{0, 0, 0}`, which is a veto at rank 0 rather than Neutral. I found no such static in the slice: `TuningConsideration::Default` uses only the `constexpr` `NoRank`. PORTING.md records this same hazard for `AiStringTable.Texts` but not here.
- Kind: lifetime
- Effect: uncertain. Nothing in the slice hits it, but it is a "used before setup" case the C# rules out. Making the constructor `constexpr` and the constants `inline constexpr` would close it.

> **Answer:** Fixed in 926631f: `constexpr` constructor and `constinit` values, as under Considerations F5.

### F3. cpp/Gaia.Core/WeightFunctions/FloatSequenceWeightFunction.cpp: a null entry passed to AddEntry is dereferenced with no check
- Where: Gaia.Core/WeightFunctions/FloatSequenceWeightFunction.cs:125-141; cpp/Gaia.Core/WeightFunctions/FloatSequenceWeightFunction.cpp:44-64
- C#: `AddEntry(null)` throws `NullReferenceException`. That happens at `entry.ThresholdMin` when entries exist, or at `entry.RollThreshold` after the add when the list is empty. Either way it is a defined, catchable failure.
- C++: with entries present, `entry->GetThresholdMin()` dereferences null. With none, `push_back(nullptr)` succeeds and `_entries.back()->RollThreshold(...)` dereferences null. There is no `GAIA_ASSERT(entry != nullptr, ...)` and no safe return. If the call returned, a null would sit in `_entries` and `CalculateFloat`/`OnSelect` would dereference it later.
- Kind: lost edge case
- Effect: changes behavior. Misuse the C# reports as an exception becomes undefined behavior, where the port's errors rule asks for an assert and a safe value.

> **Answer:** Fixed in 926631f: `AddEntry` asserts on a null and refuses it.

### F4. FloatSequenceEntry.cpp and FloatSequenceWeightFunction.cpp: the parameter names in the ArgumentException messages are dropped, and PORTING_COMMENTS.md does not list it
- Where: Gaia.Core/WeightFunctions/FloatSequenceEntry.cs:33-35 and FloatSequenceWeightFunction.cs:133-135; cpp/Gaia.Core/WeightFunctions/FloatSequenceEntry.cpp:17-20 and FloatSequenceWeightFunction.cpp:52-56
- C#: `new ArgumentException(message, nameof(thresholdMax))` and `nameof(entry)`. The exception message carries " (Parameter 'thresholdMax')" or " (Parameter 'entry')".
- C++: the assert message has only the sentence. The parameter name is lost. PORTING_COMMENTS.md lists the changed messages of `CalculateBool`/`CalculateFloat`/`CalculateString` "so the change is reviewed", but not these two.
- Kind: comment
- Effect: comment only. Only the text of a programmer-misuse message changes, and that change is not recorded.

> **Answer:** Fixed in 926631f: listed in PORTING_COMMENTS.md. `GAIA_ASSERT` takes one message.

### F5. cpp/Gaia.Core/WeightFunctions/WeightFunctionBase.h: the class remarks no longer describe the C++
- Where: Gaia.Core/WeightFunctions/WeightFunctionBase.cs:12-15; cpp/Gaia.Core/WeightFunctions/WeightFunctionBase.h:13-15
- C#: "The weight functions this library ships have internal constructors, so game code makes one by loading it through GaiaLoader." This is true in C#.
- C++: copied word for word. But the shipped functions' constructors are public (under `// Internal to the library.`), and `GaiaLoader` is not in the pilot. Game code can only build a function directly, which the remark says it cannot do.
- Kind: comment
- Effect: comment only. The remark describes access and a loader that the C++ does not have.

> **Answer:** Not a defect, as Actions F2: the constructors are public only under the `internal` rule, and `GaiaLoader` is in the full library.

### F6. Several WeightFunctions headers: copied comments promise loading behavior that the C++ does not have
- Where:
  - cpp/Gaia.Core/WeightFunctions/WeightValues.h:27 ("so TryRead refuses one")
  - ConstantWeightFunction.h:22 ("Neutral until OnInit reads the element")
  - BooleanWeightFunction.h:22 and FloatSequenceWeightFunction.h:56 ("until a configuration loads")
  - FloatSequenceWeightFunction.h:94 ("Every entry reaches a function through this method, loaded or built in code")
  - FloatSequenceEntry.h:68 ("a configuration that sets it there is refused")
  - The C# twins are at the same spots: WeightValues.cs:26, ConstantWeightFunction.cs:23, BooleanWeightFunction.cs:18, FloatSequenceWeightFunction.cs:54 and :117, FloatSequenceEntry.cs:62.
- C#: each comment describes `TryRead`, `OnInit` or `TryLoadEntry`, which exist in the C#.
- C++: those members are "Not in the pilot". Nothing in the C++ refuses a negative multiplier or a RerollOnSelect set on a fixed entry, and nothing loads a configuration. The comments are kept word for word with no note.
- Kind: comment
- Effect: comment only. A C++ reader is told about checks that the C++ never makes.

> **Answer:** Not a defect, as Actions F2: `TryRead`, `OnInit` and the entry loading are in the full library, and the comments are true of it.

### F7. cpp/Gaia.Core.Tests/WeightFunctions/WeightValuesSpec.cpp: the fixture summary claims coverage that was skipped
- Where: Gaia.Core.Tests/WeightFunctions/WeightValuesSpec.cs:6-9; cpp/Gaia.Core.Tests/WeightFunctions/WeightValuesSpec.cpp:10-13
- C#: "Covers WeightValues as a value, its equality, its printing, its named values and how it describes a rank." `DescribesARankOfNoRankAsHavingNoDefault` covers the last part.
- C++: the same summary is kept, but that test and `RankAttributeOver` are skipped (lines 94-95 and 105). The C++ spec does not cover how a rank is described.
- Kind: comment
- Effect: comment only. The summary overstates what the C++ spec covers.

> **Answer:** Not a defect. The fixture summary describes the C# fixture; the skipped test is listed in the spec table with its reason.

### F8. cpp/Gaia.Core/WeightFunctions/WeightValues.h: IEquatable<WeightValues> is dropped without a note
- Where: Gaia.Core/WeightFunctions/WeightValues.cs:13; cpp/Gaia.Core/WeightFunctions/WeightValues.h:13
- C#: `public readonly struct WeightValues : IEquatable<WeightValues>`.
- C++: `class WeightValues` with no base and no marker. In the same folder, WeightFunctionBase.h:18 marks its dropped `IAiComponent` with a `// Not in the pilot:` line. `Equals(WeightValues)` itself is ported.
- Kind: missing or added member
- Effect: comment only. No behavior depends on the interface in the pilot, but the omission is unmarked, unlike its sibling.

> **Answer:** Fixed in 926631f: a `// Port:` line marks the dropped interface, and it is listed.

## Reader: Integration and Helpers

### F1. cpp/Gaia.Core.Tests/Integration/GuardTrace.cpp: "vanish" with no valid threat dereferences the end iterator
- Where: cpp/Reference/GuardTraces/GuardTrace.cs:139-141 and cpp/Gaia.Core.Tests/Integration/GuardTrace.cpp:133-137
- C#: `_threats.First(threat => threat.IsValid).IsValid = false;`. If no threat is valid, `First` throws InvalidOperationException.
- C++: `(*std::find_if(...))->SetIsValid(false);` has no check against `end()`. With no valid threat this dereferences the end iterator, which is undefined behavior.
- Kind: lost edge case
- Effect: uncertain. The C# script only writes "vanish" when `ValidThreatCount > 0`, but the C++ replays events from the golden file and never rolls the script. A golden file that is damaged or edited by hand would make the C++ read invalid memory where the C# would fail cleanly.

> **Answer:** Fixed in 926631f: a vanish with no valid threat makes `Apply` return false, so the line is reported.

### F2. cpp/Gaia.Core.Tests/Integration/GuardTrace.h/.cpp: an unknown event returns false instead of asserting
- Where: cpp/Reference/GuardTraces/GuardTrace.cs:148-149 and cpp/Gaia.Core.Tests/Integration/GuardTrace.cpp:146-151, GuardTrace.h:112-113
- C#: `default: throw new ArgumentException($"No such event as {guardEvent}.", nameof(guardEvent));`
- C++: `Apply` returns `bool` and gives `false` for an unknown event. It calls no `GAIA_ASSERT` and drops the message. The header adds `/// <returns>Port: false for an event that does not exist, where the C# throws.</returns>`.
- Kind: other (the error rule's fixed substitute was not used, the signature changed, and the comment is unlisted)
- Effect: changes behavior. PORTING.md says misuse that throws ArgumentException becomes `GAIA_ASSERT`. Here the assert handler is never called and the message naming the event is lost. This choice is not under "Calls made", and the added `<returns>Port:` doc text has no entry in PORTING_COMMENTS.md. GuardTraceSpec does fold the result into `eventsKnown`, so a bad event still fails the line.

> **Answer:** Real, kept and listed (926631f). The replay is a test tool, and a false from `Apply` fails the line with both texts shown, which says more than the assert handler would. The `<returns>Port:` text is now in PORTING_COMMENTS.md.

### F3. cpp/Gaia.Core.Tests/Integration/GuardTrace.h: the class remarks, copied word for word, now describe the file as its own twin
- Where: cpp/Reference/GuardTraces/GuardTrace.cs:21-23 and cpp/Gaia.Core.Tests/Integration/GuardTrace.h:36-38
- C#: "The C++ twin, cpp/Gaia.Core.Tests/Integration/GuardTrace, is a port of this file, so the two build the same guard." This is true of the C# file.
- C++: the same sentence, unchanged, inside cpp/Gaia.Core.Tests/Integration/GuardTrace.h. Here it calls this very file "the C++ twin" of "this file".
- Kind: comment
- Effect: comment only. The sentence is false in its new home and is not reworded or listed in PORTING_COMMENTS.md.

> **Answer:** Fixed in 926631f: the sentence names the C# original, and the change is listed.

### F4. cpp/Gaia.Core.Tests/Integration/GuardTraceSpec.cpp: the replay does not guard malformed lines and checks less of each line than it seems to
- Where: cpp/Reference/GuardTraces/Program.cs:57-80 and cpp/Gaia.Core.Tests/Integration/GuardTraceSpec.cpp:71, 82-109
- C#: writes a header with the seed and the retention factor, then for each cycle the cycle number it counted, the delta it rolled and the events it chose.
- C++:
  - It indexes `fields[0]`, `fields[1]` and `fields[2]` without checking that `Split` returned at least three pieces. A short line reads out of bounds.
  - The two `std::from_chars` results are not checked.
  - It skips every `#` line, so the header's seed and retention factor are never compared with its own copy of `RankRetentionFactors`.
  - It passes the cycle number, delta and events it read straight back into `Describe`. The first three columns of every line therefore match by construction, and only the selection, lifecycle calls and ranks and weights are really compared.
- Kind: lost edge case
- Effect: uncertain. A truncated or edited golden file can cause undefined behavior instead of a reported mismatch. A change to the C# retention table shows up only indirectly, through ranks.

> **Answer:** Fixed in 926631f: a line with fewer than six fields or a number that does not parse whole is reported, and the header's seed and retention factor are compared with the replay's own. Feeding the first three columns back in is the design, now said in PORTING.md: they are the inputs, and the check compares the outputs.

### F5. cpp/Gaia.Core.Tests/Integration/AllocationSpec.cpp: a Port comment says the C++ counts calls, but the ported cases measure bytes
- Where: Gaia.Core.Tests/Integration/AllocationSpec.cs:111-123, 194-202 and cpp/Gaia.Core.Tests/Integration/AllocationSpec.cpp:127-128, 177-189, 205-213
- C#: measures `GC.GetAllocatedBytesForCurrentThread()` differences.
- C++: the added comment says "the C++ counts calls to the replaced global operator new rather than bytes the collector sees". But `MeasureEntryWalks` and `MeasureCycles` read `AllocationCounter::GetAllocatedBytes()`, which counts bytes. Only the port-only guard test counts calls (`GetAllocationCount`).
- Kind: comment
- Effect: comment only. The Port comment does not match the two ported cases it describes.

> **Answer:** Fixed in 926631f: the comment says bytes.

### F6. cpp/Gaia.Core.Tests/Integration/AllocationSpec.cpp: the port-only guard test claims every window covers the sensor write and the float sequence, but the patrol window has neither
- Where: (no C# twin; PORTING.md:318) and cpp/Gaia.Core.Tests/Integration/AllocationSpec.cpp:409-412, 311-322, 419
- C#: none.
- C++: the test comment says "Each window covers the sensor's blackboard write, every consideration the guard holds, the float sequence, ...". PORTING.md says "Each window includes the sensor's write to the blackboard, so the name lookup in the string table is measured too."
  - In the patrol window `NoiseHeardTime` is still `nullopt`, so `CycleGuard` writes nothing to the blackboard.
  - The noise consideration takes the missing-variable (vetoed) path, so the float sequence is not run either.
  - "SecondsSinceAlarm" is never written in any window.
- Kind: comment
- Effect: comment only. The claim about what the patrol window covers is false, here and in PORTING.md.

> **Answer:** Fixed in 926631f: the test comment and PORTING.md say which windows write the noise and which take the missing-variable path, and that nothing writes the alarm's variable.

### F7. cpp/Gaia.Core.Tests/Integration/AllocationSpec.cpp, GuardSpec.cpp, GuardTrace.h: C# comments left untrue, with Port comments added that PORTING_COMMENTS.md does not list
- Where: Gaia.Core.Tests/Integration/AllocationSpec.cs:24-70, 88 and cpp/Gaia.Core.Tests/Integration/AllocationSpec.cpp:80-130, 153-154. Also cpp/Gaia.Core.Tests/Integration/GuardSpec.cpp:160-171 and GuardTrace.h:69-87.
- C#: the AllocationSpec remarks describe a brain "with a monitor attached", "the monitor's recording", tiered compilation, `MonitorSettings.DoneWarningWindow`, and the PauseAction, region and group cases. `BuildMonitoredBrain` is "Wraps the reasoner in a monitored, enabled brain".
- C++:
  - In AllocationSpec, the remarks and the `BuildMonitoredBrain` summary are copied unchanged, though the C++ brain has no monitor and those cases are skipped. Instead of rewording them as PORTING.md's comment rule asks, a `// Port:` block and a `// Port:` line are added.
  - In GuardSpec and GuardTrace, `// Port:` field comments are added about ownership, the random source and the owned threats.
  - None of these additions or untrue copies has an entry in PORTING_COMMENTS.md. That list does record other such additions, for example StubOption's constructor remarks.
- Kind: comment
- Effect: comment only. PORTING_COMMENTS.md, which Tommy is to have reviewed, is incomplete for this folder, and AllocationSpec's doc comments describe a fixture the C++ does not build.

> **Answer:** Fixed in 926631f: the `// Port:` additions in AllocationSpec, GuardSpec and GuardTrace are listed in PORTING_COMMENTS.md. The C# remarks about the monitor are kept, since they describe the C# fixture and the `// Port:` block beside them says what the C++ does.

### F8. cpp/Gaia.Core.Tests/Integration/GuardSpec.cpp, GuardTrace.h, AllocationSpec.cpp: objects the brain points at are destroyed before the brain
- Where: Gaia.Core.Tests/Integration/GuardSpec.cs:252-254 and cpp/Gaia.Core.Tests/Integration/GuardSpec.cpp:157-171, 416-418. Also GuardTrace.h:66-87 and AllocationSpec.cpp:416, 426-427.
- C#: the garbage collector keeps the intruder, the fixed random source and the appeared threats alive while the brain, reasoner or threat list names them.
- C++:
  - GuardSpec: `StubEntity intruder` is a local of the test body pushed into `_threats`, and it is destroyed before the fixture, so `_threats` and the blackboard hold a dangling pointer while the fixture's destructor runs. `_zeroRoll` is declared after `_brain`, so it is destroyed before the brain whose reasoner refers to it.
  - GuardTrace: `_randomSource` and `_appearedThreats` are declared after `_brain`, so they are destroyed first.
  - AllocationSpec: `intruder` is declared after `guard`, so it is destroyed first.
- Kind: lifetime
- Effect: uncertain. No library destructor reads these objects today, since all are defaulted or only free the store's warned set, so nothing goes wrong now. But each is a dangling pointer during teardown, and a future destructor that deselects or logs would read freed memory.

> **Answer:** Real, kept and recorded in PORTING.md (926631f): the fixtures keep the C# member order, and no library destructor reads what they name.

I found nothing to report in the helpers: RecordAction, RecordActionFactory, RecordingLogSink, RecordingWeightFunction, StubConsideration, StubDataStore, StubEntity, StubOption and StubWeightedConsideration. Their members, statement order, defaults, formats and comments match the C#, apart from the recorded "Not in the pilot" members and the StubOption ownership note. The nine GuardSpec tests keep every assertion and expected value.

Nothing in this report came from memory.

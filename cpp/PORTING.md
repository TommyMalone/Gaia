# Gaia C++ pilot port: the rules

Written December 20, 2026, from Tommy Malone's decisions in the planning thread. The decisions and their reasons are in the Claude Doc "Gaia in Unreal: catch-up and planning map", https://claude.ai/artifact/DugBd2aQS3w9Q11Tia58rd.

This page is the whole brief for the session that does the port. Commit a copy as `cpp/PORTING.md` in the first commit, and keep its "Calls made" section current.

## The goal

Port the smallest part of `Gaia.Core` that runs the guard, from C# to portable C++, with its specs. The guard is assembled in code, the way `Gaia.Core.Tests/Integration/GuardSpec.cs` assembles it. Nothing is loaded from XML.

The pilot answers two questions for Tommy: what a port costs, and how good it comes out. He decides on the full port from the result. So the work must be honest about both. Do not go past the slice, and do not cut corners inside it.

Tommy does not review this port line by line. Six checks stand in for his review. Each has its own section below.

1. The ported specs pass.
2. A counting script shows the specs were not weakened.
3. The C++ guard makes the same choices as the C# guard, cycle for cycle, for the same seeds and the same events.
4. A names and comments script shows the C# came across whole.
5. The specs pass under the memory checkers.
6. A fresh reader, who never saw the porting work, reads each C# file beside its C++ twin.

**Model and effort.** Tommy sized this run on December 20, 2026: Opus at high effort for the port, and Opus at high effort for the fresh read. Do not use another model or effort level.

## The first principle: a literal port

Tommy's words: code structure, variable names and comments are "brought over wholesale" where possible. Port statement by statement. Keep every local variable name, the order of members in each file, the order of statements in each method, and every inline `//` comment at the same spot. Do this even where a C++ habit would be shorter or more idiomatic. Change only what C++ cannot express, and use the one fixed substitute this page gives for it, so the same C# always becomes the same C++.

## Run without asking

Tommy is asleep while this runs. Do not ask him questions and do not post decision cards. Where these rules leave a choice open, take the option closest to the C# and record it under "Calls made" in `cpp/PORTING.md`, with one line on why. Stop and report only if you cannot push, cannot build, or would have to change a C# file.

## What is in the slice

Port these, and whatever they need to compile. Follow the C# dependencies and stop at the edges named below.

| Folder in `Gaia.Core` | Port |
| --- | --- |
| Strings | `AiString`, `AiStringTable` |
| Services/Random | `IRandomSource`, `FixedRandomSource`, `Xoshiro128RandomSource` |
| Services/Time | `ITimeSource`, `ManualTimeSource`, `Seconds` |
| Services/Log | `ILogSink`, `LogSeverity`, `LogSinkExtensions`, `NullLogSink`, `TraceLogSink` |
| Spatial | `Vector3`, `Rotation`, and only the helpers they use |
| DataStores, Blackboards | all of both folders |
| Entities | `EntityBase`, `Actor`, and `Contact` or `Threat` only if something in the slice needs them |
| WeightFunctions | `WeightValues`, `WeightFunctionBase`, `BooleanWeightFunction`, `ConstantWeightFunction`, `FloatSequenceWeightFunction`, `FloatSequenceEntry` |
| Considerations | `ConsiderationBase`, `ConsiderationSet`, `WeightedConsiderationBase`, `VariableConsiderationBase`, `FloatVariableConsideration`, `EntityExistsConsideration`, `ExecutionHistoryConsideration`, `TuningConsideration`, and the operator enums they use |
| Actions | `ActionBase` |
| Options | `OptionBase`, `ConsiderationAndActionOption` |
| Reasoners | `ReasonerBase`, `DualUtilityReasoner` |
| Brains | `Brain`, `FaultPolicy` only if it survives the errors rule below |

**The edges.** Leave out everything that exists for loading from a file: `Init`, `OnInit`, `AiCreationData`, `SpecificationNode`, the XML reader, every `Description`, `DescriptionBuilder` and `AttributeDescription`, the factories and `GaiaLoader`. Leave out `Services/Diagnostics` and the brain's monitor. Leave out regions, targets, curves, the group considerations, the other reasoners and the subreasoner action.

Where a ported class drops a member for one of these reasons, leave one comment in its header at that spot: `// Not in the pilot: <member>, <reason>.` The full port fills these in.

## Layout and names

- Everything goes under `cpp/` in the Gaia repository. Do not edit any C# file, `Gaia.sln`, or anything outside `cpp/`, with the one exception under "Building" below.
- `cpp/Gaia.Core/<Folder>/<Class>.h` and `.cpp` mirror `Gaia.Core/<Folder>/<Class>.cs` one for one. `cpp/Gaia.Core.Tests/` mirrors the C# test project the same way.
- The header declares the class, with members in the C# order and each doc comment on its declaration. The source file holds the method bodies in the same order, with their inline comments.
- Anything templated uses a header and an `.inl` file: the header declares, and includes `<Class>.inl` at its end, and the `.inl` holds the template definitions. This is the pattern Tommy knows from his FIEAGameEngine repository (see `source/Library.Shared/RedBlackTree.h` and `.inl` there): the header's last line, after the namespace closes, is `#include "<Class>.inl"`; the `.inl` begins with `#include "<Class>.h"` and opens the same namespace; each definition is written `template <...> inline`. Do not put template bodies in the header itself.
- Class, struct, enum, method and file names are the C# names, unchanged. Namespaces follow the C# ones in C++ spelling: `Gaia::Core::Reasoners`.
- A C# property `Name` becomes `GetName()` and, where C# has a setter, `SetName(value)`. A yes-or-no property that already reads as a question, such as `IsEnabled`, `IsDone` or `HasTuning`, keeps its name as the getter, `IsEnabled()`, and its setter is `SetIsEnabled(value)`. A bare `Name()` is not used, since `Actor.Brain` and `EntityBase.Rotation` share their type's name.
- A C# object initializer becomes the constructor call followed by the same setters in the same order.
- A C# `internal` member becomes public in C++, under a line `// Internal to the library.` so the specs can reach it as they do in C#.
- Private fields, parameters and local variables keep their C# names, underscore included.

## Comments

- Carry every doc comment across in its C# form: `///` lines with the `<summary>`, `<remarks>`, `<para>`, `<param>`, `<returns>`, `<see cref>` and `<seealso>` tags as written, and the same words. Keep each "Modular AI" citation.
- Change a `cref` only where the name it points at changed under these rules, such as a property that became `GetName`.
- Carry every inline `//` comment across in the same words at the same spot.
- Some comments describe C# itself: a boxed enumerator, the garbage collector, `InternalsVisibleTo`, a `foreach` that allocates. A wholesale copy would make them false. Reword only those, as little as possible, so they are true of the C++.
- Keep a running list of every comment you reworded or dropped, in `cpp/PORTING_COMMENTS.md`: the file, the member, the C# text, the C++ text and one line on why. Tommy will have this list reviewed afterwards, so it must be complete. A comment dropped because its member is outside the pilot is not listed.

## The language rules

- **Standard C++20.** No Unreal types, no platform headers, no third-party code in the library. The specs use doctest, one header, vendored under `cpp/third_party/doctest/` with its license.
- **No exceptions and no RTTI in the library.** Unreal builds its modules without either. No `throw`, `try`, `dynamic_cast` or `typeid`. Where C# tests a type with `is`, use a virtual function or a kind enum.
- **Errors.** There are three cases.
  - *Misuse by a programmer* (C# throws `ArgumentException` and similar): a `GAIA_ASSERT(condition, message)` macro defined once in the library. It calls a handler the host can replace. After the assert, the function still returns a safe value, since asserts are compiled out of shipping builds.
  - *Bad data and expected failure*: as in C#, a message to the log sink and a `false` return.
  - *A game action that faults*: C# catches it in `Brain.Update` under the fault policy. C++ cannot. Drop the catch, and record what you did with `FaultPolicy` under "Calls made".
- **Ownership.** C# has a garbage collector. Use these rules.
  - A brain owns its root reasoner. A reasoner owns its options. An option owns its considerations and actions. A consideration owns its weight functions. Hold these in `std::unique_ptr`.
  - The game owns what it shares with a brain: entities, entity lists, the world blackboard, the time source, the random source and the log sink. The library holds plain pointers or references to them and never deletes them. Say in the doc comment that the game must keep them alive longer than the brain.
  - A value type in C# (`struct`) stays a value type.
- **Nullable.** A nullable reference becomes a pointer that may be null. A nullable value (`Seconds?`) becomes `std::optional`.
- **Strings.** `string` becomes `std::string`, and `std::string_view` for a parameter that is only read. The C# hashes UTF-16 text. Keep the hash identical for ASCII names, and record under "Calls made" what you did for anything else.
- **Out parameters.** A C# `out` or `ref` parameter becomes a reference parameter of the same name, in the same position.
- **Containers.** `List<T>` becomes `std::vector<T>`. Where the C# walks a `Dictionary` and the order can reach a spec or a decision, use a container that keeps insertion order, since that is what the C# gets. Otherwise `std::unordered_map`.
- **No allocation in a steady cycle.** The C# guarantees it. Keep it: no containers or strings built inside `Update`, `Calculate` or `Think`.
- **Threads.** A C# `lock` becomes `std::mutex`. `Interlocked` becomes `std::atomic`.
- **Names that clash inside Unreal or Windows.** Do not define anything called `check`, `verify`, `ensure`, `TEXT`, `PI`, `min` or `max`. Write `(std::min)` and `(std::max)`.

## Rules that keep decisions identical

- Port `Xoshiro128RandomSource` bit for bit, with its seeding.
- Port the `AiStringTable` hash bit for bit, since names feed seeds.
- Use `float` where C# uses `float`, and keep the order of every arithmetic expression.
- Build with floating-point contraction off and without fast-math: `-ffp-contract=off` on GCC and Clang, `/fp:precise` on MSVC.

## The specs

- Port every C# spec that tests a ported class, into a file of the same name. Each fixture becomes a doctest `TEST_SUITE` of the same name, and each test a `TEST_CASE` named as the C# method is. Keep every assertion and never change an expected value. A test that covers only left-out members is skipped.
- `[TestCase]` rows become a loop or doctest subcases over the same rows. `Assert.Multiple` becomes consecutive checks.
- A C# test that expects an exception becomes a test that expects the assert handler to be called. The test build installs a handler for that.
- Port the test helpers the specs need, such as `RecordAction` and `RecordingLogSink`, without their loading parts.
- Port `Integration/GuardSpec.cs` whole. It is the pilot's target.
- Add one test with no C# twin: a steady guard cycle allocates nothing. Count calls to a replaced global `operator new` in the test program.
- Keep a table in `cpp/PORTING.md`: each C# spec file, its test count, the C++ count, and each skipped test with its reason.

## The matching check

1. Install the .NET SDK in the cloud session with `apt-get install -y dotnet-sdk-10.0`. Run the C# specs for the slice first, so you know the reference is green.
2. Write a small C# console project under `cpp/Reference/GuardTraces/`. It references `Gaia.Core`, is not added to `Gaia.sln`, and assembles the guard as `GuardSpec` does, with the real `Xoshiro128RandomSource`.
3. It runs a fixed script of events (noises, alarms, threats appearing and leaving, the investigate action finishing) over at least 200 cycles, for at least 20 seeds. Make sure the script holds Investigate and Alarm at the same rank often, so weighted chance is exercised. It writes one text file per seed: per cycle, the selected option and each option's rank and weight.
4. Commit the trace files under `cpp/Gaia.Core.Tests/Golden/`.
5. A C++ test builds the same guard, runs the same script, and compares. The selected option must match exactly on every cycle. Ranks and weights must match exactly too. If one differs in the last bit, find out why before loosening anything, and record it.

## The audit scripts

Write both in Python with the standard library only, under `cpp/tools/`. Run them before the final report and commit their output under `cpp/audit/`.

- **`count_specs.py`.** For each ported spec file it counts the tests and the assertions in the C# and in the C++, and lists every literal expected value that appears in one and not the other. A difference is either fixed or explained in `cpp/PORTING.md`.
- **`compare_names_and_comments.py`.** For each ported C# file it lists, in order, every member and every comment, and checks that the C++ twin has the same members in the same order and the same comment text. Its only allowed differences are the members marked "Not in the pilot", the name changes these rules require, and the comments listed in `cpp/PORTING_COMMENTS.md`. Anything else it reports is fixed.

## The memory checkers

Build the spec program with AddressSanitizer and UndefinedBehaviorSanitizer (`-fsanitize=address,undefined`) on Clang, and run every spec and the matching check under it. C# cannot free an object twice, read past an array or use an object after it is gone. The port can. A finding here is a bug in the port and is fixed, never suppressed.

## The fresh read

When everything above passes, start readers with a fresh context: agents on Opus at high effort, which is what Tommy sized. Use one reader per folder of the slice.

- Give a reader only the C# files, their C++ twins, this page, and the two lists `cpp/PORTING.md` "Calls made" and `cpp/PORTING_COMMENTS.md`. Do not give it your notes, your reasoning or your view of what is fine.
- Ask it to read each pair side by side and report every place the C++ does something the C# does not, or leaves out something the C# does: a changed condition, a changed order, a lost edge case, a lifetime that can dangle, a comment that no longer matches its code.
- Write its findings unedited to `cpp/audit/fresh_read.md`. Under each finding add what you did: fixed, with the commit, or not a defect, with the reason. Fix every real one and rerun all the checks.

## Building

- `cpp/CMakeLists.txt` builds the library and the spec program with CMake 3.28. Warnings are errors: `-Wall -Wextra -Wshadow -Wconversion` on GCC and Clang, `/W4` on MSVC.
- Build and run the specs with both `g++` and `clang++` in the cloud. Also build the library alone with `-fno-exceptions -fno-rtti` to prove it holds.
- Add `.github/workflows/cpp.yml`, which builds and runs the specs on Windows with MSVC and on Linux. This is the one file outside `cpp/` you may add. If the push of a workflow file is refused, leave it out, say so in the report, and carry on. Tommy will run the Windows check on his PC.

## Commits and the pull request

- Work on the branch your session was given. Before the first commit, fetch `origin/main`. Tommy may push three more commits to main during the run. Before the final report, fetch again and check whether any C# file in the slice changed. If one did, bring the C++ in line.
- Commit in dependency order: strings and services first, then data stores, weight functions, considerations, actions, options, the reasoner, the brain, the guard spec, the matching check. Each commit builds and passes its specs.
- A commit message is one sentence saying what the commit does, in the style of the repository's history, with a body where a choice needs explaining.
- Tommy Malone is the author of each commit. Copy his name and address from the repository's existing commits. Each message ends with a co-author line naming the model that did the port. This replaces the repository's older rule of no attribution, for the C++ and Unreal work only, on his word of December 20, 2026.
- Open one pull request to `main` when the checks pass. Do not merge it. Tommy merges it himself.

## The report

End with one reply in your thread. Lead with whether all six checks passed. Then give:

- the C# files ported and the C++ lines written, code and specs separately;
- spec counts, C# against C++, and what was skipped;
- the matching check's result: seeds, cycles, and any difference found;
- what the memory checkers and the fresh read found, and how many findings were real;
- how many comments were reworded, with a link to the list;
- the calls you made that these rules did not cover;
- what was harder than a straight translation, and what the full port should do differently;
- anything about how long the run took or how much it used, as far as you can see it.

Keep the report under 300 words and link the pull request.

## Spec table

Every C# spec file with a ported class, its tests, and the C++ count. `cpp/audit/count_specs.md` has the assertion counts and the literal-value comparison, and `cpp/tools/count_specs.py` rewrites it.

| Spec file | C# tests | C++ tests | Skipped, with the reason |
| --- | ---: | ---: | --- |
| Blackboards/BlackboardSpec | 4 | 4 | None |
| Brains/BrainSpec | 25 | 11 | `CountsNoCyclesWhileDisabled`: covers only BrainMonitor, not in the pilot<br>`EnablesOnlyOnce`: observes a restart through a SequenceReasoner, not in the pilot<br>`LoadsItsRootReasonerAndStampsItsChannel`, `GivesItsOwnBlackboardToWhatItLoads`, `RefusesElementsItDoesNotTake`, `RefusesAnAttributeOnTheBrainElement`, `RefusesATypeOnTheBrainElement`, `LoadsABrainElementWithNoReasoner`, `RefusesASecondReasoner`, `StampsItsBlackboardWithItsSinkAndChannel`: covers only Init, loading from a file<br>`LetsAFaultOutByDefault`, `ContainsAFaultWhenAskedTo`, `ReportsAFaultThatThrowsAgainWhileStopping`, `StaysStoppedWhenEnabledAfterAFault`: covers only FaultPolicy, not in the pilot since the port throws none |
| Considerations/EntityExistsConsiderationSpec | 8 | 7 | `LoadsItsListNameAndWeightFunction`: covers only Init, loading from a file |
| Considerations/ExecutionHistoryConsiderationSpec | 27 | 22 | `RefusesARetentionFactorOutsideZeroToOne`, `LoadsARetentionFactorOfZeroAndOfOne`, `LoadsItsRoleWeightFunctionsAndRetention`, `RefusesARoleFunctionThatCannotConvertAnElapsedTime`, `RefusesARoleFunctionThatFailsToLoad`: covers only Init, loading from a file |
| Considerations/TuningConsiderationSpec | 4 | 1 | `LoadsItsValuesFromItsAttributes`, `KeepsAnAddendOfOneWhenOnlyAMultiplierIsWritten`: covers only Init, loading from a file<br>`RefusesElementsItDoesNotTake`: covers only the factory, loading from a file |
| Considerations/VariableConsiderationSpec | 18 | 7 | `ReadsAnIntAndHandsItAlong`: covers only IntVariableConsideration, not in the pilot<br>`ReadsAStringAndHandsItAlong`: covers only StringVariableConsideration, not in the pilot<br>`LoadsItsConfigurationFromANode`, `ReadsTheWorldStoreWhenAsked`, `RefusesAStoreItDoesNotKnow`, `ReadsTheBrainStoreWhenNamedExplicitly`, `StaysQuietWhenMissingWasConfiguredExplicitly`, `RefusesAWeightFunctionThatCannotConvertItsValue`, `NamesTheWeightFunctionElementAsTheDocumentSpellsIt`, `RefusesTheWorldStoreWhenNoneWasSupplied`: covers only Init, loading from a file<br>`RefusesANodeWithNoWeightFunction`: covers only the factory, loading from a file |
| Considerations/WeightedConsiderationBaseSpec | 6 | 6 | None |
| DataStores/DataStoreBaseSpec | 32 | 32 | None |
| Entities/EntitySpec | 13 | 13 | None |
| Integration/AllocationSpec | 7 | 3 | `RunsTransitioningCyclesWithoutAllocatingUnderAFilteringSink`: needs PauseAction, not in the pilot<br>`AsksARegionThatFollowsATargetWithoutAllocating`, `AsksASectorThatFollowsATargetWithoutAllocating`: covers only regions and targets, not in the pilot<br>`CombinesAGroupWithoutAllocating`, `RunsACycleOfGroupsUnderOrAndNotWithoutAllocating`: covers only group considerations, not in the pilot |
| Integration/GuardSpec | 9 | 9 | None |
| Options/ConsiderationAndActionOptionSpec | 13 | 1 | `CountsATuningInAGroupBuiltInCode`: covers only GroupConsideration, not in the pilot<br>`CountsATuningInsideAGroupAGameDerives`: covers only GroupConsiderationBase, not in the pilot<br>`LoadsItsConsiderationsAndActions`, `ScoresThroughTheDefaultTuningWhenNoneIsConfigured`, `CountsATuningInsideAGroupAsItsOwn`, `CountsATuningTwoGroupsDeep`, `AddsTheDefaultBesideAnEmptyGroup`, `AddsTheDefaultBesideAGroupThatHoldsNoTuning`, `RefusesANodeWithNoName`, `WarnsWhenItsFixedValuesCanNeverSelectIt`, `LoadsAGroupedVetoWithNoWarning`: covers only Init, loading from a file<br>`RefusesElementsItDoesNotTake`: covers only the factory, loading from a file |
| Options/OptionBaseSpec | 7 | 6 | `TellsTheConsiderationsInsideAGroupWhichOptionTheyBelongTo`: covers only GroupConsideration, not in the pilot |
| Reasoners/DualUtilityReasonerSpec | 20 | 14 | `RecordsEachCyclesDecisionWhenAMonitorIsAttached`, `WarnsOnceWhenItHoldsMoreOptionsThanItsMonitorRecords`: covers only ReasonerMonitor, not in the pilot<br>`RefusesAScreeningFactorOutsideZeroToOne`, `RefusesAScreeningFactorThatIsNotANumber`, `LoadsItsScreeningFactorAndRandomSource`, `LoadsAScreeningFactorOfZeroAndOfOne`: covers only OnInit, loading from a file |
| Services/Log/LogSinkSpec | 5 | 5 | None |
| Services/Random/FixedRandomSourceSpec | 5 | 5 | None |
| Services/Random/Xoshiro128RandomSourceSpec | 9 | 9 | None |
| Services/Time/SecondsSpec | 12 | 11 | `EqualsTheSameLengthWhenBoxed`: covers only Equals(object), and C++ has no common object type to box a value into |
| Services/Time/SystemTimeSourceSpec | 1 | 1 | None |
| Spatial/RotationSpec | 17 | 16 | `EqualsTheSameRotationArrivingBoxed`: covers only Equals(object), and C++ has no common object type to box a value into |
| Spatial/Vector3Spec | 2 | 2 | None |
| Strings/AiStringSpec | 3 | 2 | `EqualsTheSameTextArrivingBoxed`: covers only Equals(object), and C++ has no common object type to box a value into |
| Strings/AiStringTableSpec | 2 | 2 | None |
| WeightFunctions/BooleanWeightFunctionSpec | 5 | 2 | `LoadsEachAnswersValuesFromItsElement`, `LeavesAnUnmentionedAnswerNeutral`: covers only Init, loading from a file<br>`RefusesElementsItDoesNotTake`: covers only the factory, loading from a file |
| WeightFunctions/ConstantWeightFunctionSpec | 11 | 2 | `LoadsItsValuesFromItsAttributes`, `LoadsNeutralValuesFromABareElement`, `ReadsAVetoWrittenAsAnAttribute`, `KeepsItsDefaultsForAVetoWrittenFalse`, `RefusesAVetoWrittenBesideAMultiplier`, `RefusesAVetoOfFalseWrittenBesideAMultiplier`, `RefusesANegativeMultiplier`, `RefusesAMalformedAttribute`: covers only Init, loading from a file<br>`RefusesElementsItDoesNotTake`: covers only the factory, loading from a file |
| WeightFunctions/FloatSequenceWeightFunctionSpec | 27 | 15 | `LoadsItsEntriesAndDefaultInOrder`, `RollsALoadedEntryAsItLoads`, `RefusesRerollOnSelectOnAFixedThreshold`, `RefusesARerollOnSelectThatIsNotABoolean`, `LoadsAnEntryThatHoldsItsFirstRoll`, `RerollsALoadedRangeOnSelectUnlessToldNotTo`, `RefusesAnEntryMixingItsThresholdForms`, `RefusesAnEntryWithNoThresholdOrHalfARange`, `RefusesAnEntryOutOfOrder`, `RefusesAnEntryThatStartsInsideTheRolledRangeBeforeIt`, `LoadsAnEntryStartingWhereTheRangeBeforeItEnds`, `RefusesARangeWhoseMaximumIsBelowItsMinimum`: covers only Init, loading from a file |
| WeightFunctions/WeightValuesSpec | 9 | 7 | `EqualsTheSameReportArrivingBoxed`: covers only Equals(object), and C++ has no common object type to box a value into<br>`DescribesARankOfNoRankAsHavingNoDefault`: covers only DescribeAttributes, a description for loading from a file |
| Integration/GuardTraceSpec (no C# twin) | 0 | 1 | Port only: the matching check |
| Porting/PortingSpec (no C# twin) | 0 | 3 | Port only: the support files against values read from .NET 10 |
| **Total** | **301** | **219** | **87** skipped |

### Differences the audit reports, explained

- **Vector3Spec.EqualsOnlyAVectorWithTheSameThreeComponents** has 6 assertions where the C# has 8. The two left out call `Equals(object)`, which C++ cannot make (see "Layout and form" under "Calls made"), and they take the literals "equality survives boxing" and " through Equals(object)" with them. A `// Port:` line stands at each place.
- **AllocationSpec** has one C++-only test, `RunsASteadyGuardCycleWithoutAllocating`, the no-allocation test the brief asks for, and the literals of its guard (option names, variable names, ranks and the seed 7) sit in its port-only fixture helpers.
- **A `0` only in C++**, in `AllocationSpec.WalksAWarmStoresEntriesWithoutAllocating` and in the `ExecutionHistoryConsiderationSpec` fixture: the C++ initializes a local declared before an out argument (`int entriesRead = 0;`) and a field the C# leaves to its default (`float _optionRank = 0.0f;`).
- **"Sentry" in BrainSpec and "Rank" in WeightValuesSpec, only in C#**: each sits in a C# helper used only by skipped tests (`BuildThrowingBrain` and `RankAttributeOver`), which are not ported.
- **`'\n'` in LogSinkSpec, only in C++**: the port's capturing stream buffer ends a line at the newline character, where the C# listener is handed whole lines.

### Number text differences

Each ported spec whose expected value holds number text that the C++ writes differently from .NET (see "Number formatting" under "Calls made"). None so far: after the change to plain `std::to_chars`, every ported spec passes with the C# expected values unchanged.

| Spec file | Test | C# text | C++ text |
| --- | --- | --- | --- |


## Calls made

Choices these rules left open. Each took the option closest to the C#.

### Layout and form

- **Port support files.** `Gaia.Core/Porting/` holds the few files with no C# twin: `GaiaAssert` (the assert macro and its replaceable handler), `Invariant` (number formatting with `std::to_chars`) and `Utf16` (reading UTF-8 as the UTF-16 code units C# hashes). The spec program's equivalents are `Main.cpp` and the `Helpers/AssertRecorder`, `Helpers/AllocationCounter` and `Helpers/SpecSupport` files. Keeping them apart keeps every other file a twin of its C# file.
- **Three comment markers.** `// Not in the pilot: <member>, <reason>.` marks a member left out at the slice's edges, as the rules ask. `// Port only: <member>, <reason>.` marks a member or statement C++ needs that the C# does not have, such as a default constructor, a virtual destructor or the `std::hash` specialization. `// Port: <member>, <how>.` marks a C# member that C++ expresses another way, such as the implicit conversion operator, which becomes a constructor that is not `explicit`. The names script reads all three.
- **Auto-property backing fields.** A C# auto-property has a hidden backing field. The C++ field is named as C# would name it by hand (`_name` for `Name`) and sits in a `private:` block at the end of the class, under `// Backing field(s) of the auto-properties above.`, so the members above it keep the C# order.
- **Interfaces** become abstract classes with pure virtual functions and a defaulted virtual destructor. **Static classes** become classes with only static members and a deleted constructor. **Extension methods** (`LogSinkExtensions`) become free functions in the same namespace that take the sink by reference first, since C++ has no extension methods.
- **Non-nullable references to things the game owns** (a log sink, a time source) are held as pointers and passed in and out as references: `GetLogSink()` returns `ILogSink&` and `SetLogSink(ILogSink&)` takes one, so the C# promise that the property is never null still shows in the types. Nullable references are pointers in both directions.
- **Defaults the C# makes with `new`.** A `TraceLogSink` holds no state, so every default log sink points at one shared static `TraceLogSink` in the file that needs it. A default that holds state (a `Xoshiro128RandomSource`, a `SystemTimeSource`) is owned by the object in a private member, `_default<Property>`, and the property points at it until the game sets its own.
- **Enum names.** C# prints an enum value's name in an interpolated string. Each ported enum gets a `ToString(<Enum>)` free function beside it that gives the same name.
- **Number formatting.** `FormattableString.Invariant` and interpolation of a float or double become `Porting::FormatInvariant`, which is one plain `std::to_chars(first, last, value)`: the shortest text that reads back as the same value, and nothing more. It does not imitate .NET's number text. Tommy decided this on December 21, 2026: "I would prefer C++ not to imitate .NET's number text in this way. It's rather insignificant." He also asked that the review confirm these are the only places the rules were loosened. So where .NET writes `1E-05`, `-3.4028235E+38` and `Infinity`, the C++ writes `1e-05`, `-3.4028235e+38` and `inf`. Ordinary values such as `2.5`, `3` and `0.25` come out the same, and `Seconds.ToString` gives `2.5s`, as in C#. The places this loosening reaches in the pilot: `Porting/Invariant.*` itself; the removed `PortingSpec` test of infinity's text; and the matching check, which compares each number by value (see "The matching check" below). No ported spec's expected value changed; the table "Number text differences" above lists any that do.
- **`Equals(object)` is not ported.** C++ has no common object type to box a value into. `Equals(<Type>)` and the operators are ported. A spec that covers only `Equals(object)` is skipped, and listed in the spec table.
- **`double.Equals` and `ulong`/`double.GetHashCode`** are written out where the C# calls them, so `Seconds` treats NaN as equal to itself and `AiString.GetHashCode` is the low word XOR the high word, as .NET computes them.

### Errors

- **`GAIA_ASSERT`** is on unless `NDEBUG` is defined, and the CMake option `GAIA_ASSERTS` (on by default) sets it for the library and the specs. The default handler prints the failure to the standard error stream and aborts, as an unhandled exception would end the run. The spec program installs a handler that counts calls instead.
- **After an assert, a safe value.** Where the C# throws for misuse, the C++ asserts and then returns a value a caller can survive: the empty range's bound from `NextInt(int)`, the lower bound from `NextInt(int, int)`. Each is marked `// Port only:` at the spot.
- **`<exception cref="...">` tags** keep their text and point their `cref` at `GAIA_ASSERT`, since what the C# throws is what the C++ asserts. The list of comments changes these.

### Strings

- **Text is UTF-8, hashing is UTF-16.** `AiString` takes `std::string_view` (plus `const char*` and `const std::string&`, so a literal or a string converts in one step, as the C# implicit operator lets it). `AiStringTable.ComputeHash` reads the text as the UTF-16 code units C# would hold, without allocating, so the hash is bit for bit the C# hash for any text whose capitals are in the range below, ASCII or not, and for malformed UTF-8, which reads as .NET's decoder reads it, one U+FFFD for each maximal ill-formed subpart. `char.ToLowerInvariant` is matched for A to Z and the Latin-1 capitals U+00C0 to U+00DE (except U+00D7). Other capitals, such as Greek or Cyrillic ones, are not lowered, so a name using them hashes differently from the C# and matches only in the same casing. No name in the slice uses them.
- **`AiStringTable.Texts`** is a function holding the table as a local static, because `AiString::Empty` is a static in another file that registers its text during static initialization, and C++ does not order static initialization across files. `GetText` returns a `const std::string&` into the table, which never evicts and whose nodes never move, so reading text back allocates nothing.
- **`TraceLogSink`** writes each entry as one line to `std::clog`, the standard library's log stream, since C++ has no `System.Diagnostics.Trace`. The spec captures it by putting its own buffer in place of `std::clog`'s, as the C# spec attaches a trace listener.

### Services

- **`SystemTimeSource`** is ported, though the slice table does not list it, because `ExecutionHistoryConsideration` makes one as its default `TimeSource`. Its `Stopwatch` becomes `std::chrono::steady_clock`.
- **`Environment.TickCount`** becomes the steady clock's milliseconds wrapped into an int. The default seed's product is computed in `uint32_t`, since a signed overflow is undefined in C++ where unchecked C# wraps it. The bits come out the same.

### Data stores and entities

- **An abstract class with no abstract members** (`DataStoreBase`, `EntityBase`) gets a protected constructor, which keeps it from being made on its own as `abstract` does in C#.
- **The tables** are `std::unique_ptr<std::unordered_map<...>>`, made on the first write as the C# makes each `Dictionary` on its first write. The index of names and kinds is a `std::unordered_map` too: the C# enumerates it only through `Entries`, whose specs compare entries as a set, so no order reaches a spec or a decision. `Porting::TryGetValue` (a header and `.inl`, the one template in the port) keeps each `Dictionary.TryGetValue` call one statement.
- **The set of warned names** is installed with a compare-exchange on a `std::atomic` pointer, as the C# installs it with `Interlocked.CompareExchange`. C# locks on the set itself; the C++ set carries a `std::mutex` beside it in a small struct. A losing reader deletes the set it made, which the garbage collector does in C#. The store deletes the set in its destructor.
- **Entities and entity lists in a store** are plain pointers to what the game owns: `SetEntity` takes an `EntityBase&`, `SetEntityList` a `std::vector<EntityBase*>&`, and the getters hand back pointers that may be null.
- **`DataStoreEntryEnumerator`** keeps its C# members (`GetCurrent`, `GetEnumerator`, `MoveNext`) and adds the end iterator and a started flag, since a `Dictionary` enumerator starts before the first entry and a C++ iterator starts on it. A walk is `for (auto walk = store.GetEntries(); walk.MoveNext();)`.
- **`Contact` and `Threat`** are ported, though the slice needs them only if something uses them, because `EntitySpec`, the spec of `EntityBase` and `Actor`, builds both. Each is a few lines.
- **`MathHelpers`** keeps only `DegreesToRadians` and `RadiansToDegrees`, the two `Rotation` uses. `MathF.PI` is `std::numbers::pi_v<float>`, the same float. `MathF.Sin`, `Cos`, `Asin` and `Atan2` become the `std::` float overloads, which can differ from .NET's in the last bit; only `Rotation` uses them, its specs compare within a tolerance, and nothing on the guard's decision path calls them.

### Specs

- **doctest fixtures.** A C# fixture becomes a class of the same name whose constructor runs its `[SetUp]` method and whose destructor runs its `[TearDown]` method, and each test is a `TEST_CASE_FIXTURE` inside a `TEST_SUITE` of the fixture's name. A fixture with no state is a `TEST_SUITE` of plain `TEST_CASE`s.
- **`Throws.TypeOf<...>()`** becomes `CHECK_ASSERTS(expression)`, which checks that the assert handler was called. **`Throws.Nothing`** becomes `CHECK_NO_ASSERTS(expression)`.
- **`try` and `finally`** in a spec become the same statements in sequence, since a doctest `CHECK` does not throw.
- **Fixture helpers** (a C# fixture's private methods and nested classes, written below its tests) sit inside the fixture class, above the tests, since a `TEST_CASE_FIXTURE` can only call what its fixture class has already declared.
- **Out parameters in specs.** `out bool isOfficer` declared inside an assert becomes a local declared just before the asserts. `out _` becomes a named local the test never reads.
- **`GC.GetAllocatedBytesForCurrentThread`** becomes the spec program's replaced global `operator new`, which counts calls and bytes per thread. A C# spec that makes objects for the collector to reclaim frees each C++ object as soon as it is made.
- **Lists of expected strings** are `std::vector<std::string>`, compared whole, with a `StringMaker` so a failure prints both lists.

### Weight functions

- **`ConvertsBool`, `ConvertsInt`, `ConvertsFloat` and `ConvertsString`** keep their names, since each reads as a question.
- **The assert messages of `CalculateBool`, `CalculateFloat` and `CalculateString`** say "This weight function" where the C# names the derived type, since there is no RTTI. The safe value after each assert is `WeightValues::Neutral`, which contributes nothing.
- **`FloatSequenceEntry`** with a maximum below its minimum asserts, and its safe value sets the maximum to the minimum, which makes an entry with a fixed threshold.
- **`FloatSequenceWeightFunction` owns its entries** through `std::unique_ptr`. `AddEntry` takes one; an entry it refuses is freed when the call returns. The spec fixture holds its randomized entry until a test moves it in, and keeps a plain pointer to read it afterwards.
- **The default random source** the C# makes with `new` in the property initializer is a `Xoshiro128RandomSource` member the function owns. `SetRandomSource` points the function at a source the game owns instead.
- **A spec that writes `RandomSource = new FixedRandomSource(...)`** declares the source as a named local first (`highRoll`, `lowRoll`), since the function holds only a reference.
- **`WeightFunctionConversionSpec`** is skipped whole: every test in it builds through `FactorySet`.

### Considerations

- **Ownership.** A `ConsiderationSet` owns its considerations through `std::unique_ptr`, and `Add` takes one. A weighted consideration owns its weight function, set with `SetWeightFunction(std::unique_ptr<...>)`; `GetWeightFunction` hands back a plain pointer that may be null. The data store and the log sink of a variable consideration are the game's, held as a pointer and a reference.
- **`ConsiderationSet.Add`** tests `consideration is TuningConsideration or GroupConsiderationBase { HasTuning: true }` in C#. With no RTTI and no groups in the pilot, a port-only virtual `HoldsTuning()` on `ConsiderationBase` answers false, and `TuningConsideration` overrides it to answer true. A group, when ported, overrides it to answer its own `HasTuning`.
- **`MathF.Max`** in `ConsiderationSet.Calculate` is `Porting::Max`, written out from .NET's own order of tests, because `std::max` treats NaN and signed zeros differently and the rank must come out bit for bit.
- **`VariableConsiderationBase.GetMissingVariableWeights(string? readKind)`** is `GetMissingVariableWeightsOrWarn(std::optional<std::string_view>)`. The property `MissingVariableWeights` becomes `GetMissingVariableWeights()` by the property rule, and the two cannot share the name: a call with no argument, which the C# makes to warn, would pick the getter and skip the warning.
- **`QueryPhrase`** is `GetQueryPhrase()` returning `std::string_view`, since every phrase is a literal.
- **A derived variable consideration** writes `using VariableConsiderationBase::CalculateWeights;` beside its two-argument override, since C++ hides the base's one-argument overload otherwise and the compilers warn about it.
- **`BooleanVariableConsideration`** is ported, though the slice names only the float one, because `VariableConsiderationSpec.WarnsOnceWhenItsVariableWasNeverWritten`, the one spec of the never-written warning, builds it. It is 35 lines. The int and string ones are not ported, and the two specs that cover only them are skipped.
- **`RankOperator` and `BooleanOperator`** are not ported: only the group considerations use them, and groups are not in the pilot.
- **`ExecutionHistoryConsideration`** is committed with the options rather than here, since it reads its option's `IsDone` and `Rank` and its spec builds a `StubOption` and a `RecordAction`.
- **Spec helpers** that take a weight function by C# reference and then read it keep a plain pointer after moving the `std::unique_ptr` in. A fixture whose tests each build their own consideration holds the weight function until the test moves it.

### Actions and options

- **An option owns its actions** through `std::unique_ptr`, and its `ConsiderationSet` by value. The set is attached to the option by address in the option's constructor, as the C# does, so an option is neither copied nor moved.
- **`IsDone`, `IsValid`, `IsSelected` and `PassesScreening`** keep their names as questions. `HasTuning` on the set does too.
- **`ActionBase.LogSink`** starts at a shared static `TraceLogSink`, as every other default sink in the port does.
- **`ExecutionHistoryConsideration.TimeSource`** starts at a `SystemTimeSource` the consideration owns, since the C# makes one with `new`. `SetTimeSource` points it at the game's source. Its four weight functions are owned, each set with a `std::unique_ptr`, and `Set...(nullptr)` frees one.
- **Spec lists written inline.** A C# spec writes `new StubOption([first, second], [action])`. C++ cannot write a list of `std::unique_ptr` in braces, since an initializer list copies its items, so the spec writes `MakeOwnedList<ConsiderationBase>(std::move(first), std::move(second))`, a test helper template in a header and an `.inl`. `GetPointers` turns an owning list back into plain pointers, so a spec can compare it with the items it handed over in one check, as NUnit compares two lists of references.
- **`RecordAction(List<string> log)`**, the constructor a spec registers for loading, is not ported.
- **`ConsiderationAndActionOptionSpec`** is committed with the reasoner, since its one code-built test enables a reasoner.

### The reasoner, the brain and the actor

- **A reasoner owns its options**, a brain owns its root reasoner and its blackboard (by value), and an actor names a brain the game owns. `Brain(std::unique_ptr<ReasonerBase>)` and the internal `SetRootReasoner` take the reasoner.
- **`ReasonerBase.Clear`** frees the options, except a selected one, which a port-only `_clearedSelectedOption` keeps until `SelectOption` moves away from it. In C# the garbage collector keeps that option alive while `SelectedOption` names it, and the next cycle deselects it; freeing it would leave a dangling pointer. Nothing in the slice calls `Clear`.
- **`Debug.Assert` in `SelectOption`** is `GAIA_ASSERT`, with the list search written as `std::any_of`. It runs only where asserts are compiled in, as the C# runs only in Debug.
- **`Monitor`** on the reasoner and the brain is not in the pilot. Each place the C# calls it (`Monitor?.OnCycle(this)`, `_monitor?.Attach(this)`, `_monitor?.BeginCycle()`) holds a `// Not in the pilot:` line where the call stood.
- **`FaultPolicy`, `Fault` and `Contain`** are not in the pilot: they exist to catch exceptions, and the port throws none. `Update` runs the cycle as the C# does under `FaultPolicy.Rethrow`, its default, and `Enable` drops the refusal of a faulted brain. `BrainSpec`'s four fault tests are skipped.
- **The brain's blackboard** is a member, reached with `GetBlackboard()`. Its setter, through which only loading hands a brain a kept blackboard, is not in the pilot.
- **`DualUtilityReasoner.RandomSource`** starts at a `Xoshiro128RandomSource` the reasoner owns; `SetRandomSource` points it at the game's.
- **`RuleBasedReasoner` in specs.** `BrainSpec`, `EntitySpec` and `ConsiderationAndActionOptionSpec.AssemblesInCodeWithANameAndADefaultTuning` build a `RuleBasedReasoner`, which is not in the pilot. Each uses a `DualUtilityReasoner` instead and says so in a `// Port:` comment. Every such test runs options that are always valid with weight 1 or always vetoed, where the two reasoners select alike. `BrainSpec.EnablesOnlyOnce` observes a restart through a `SequenceReasoner` and is skipped. The guard it tests, a second `Enable` returning at once, is ported, but no C++ spec calls `Enable` twice.
- **`BrainSpec.TakesItsRootReasonerAtConstruction`** hands the fixture's reasoner to a second brain in C#. A brain owns its reasoner, so the C++ test builds a reasoner of its own and checks the brain holds that one.
- **`DualUtilityReasonerSpec`** puts one neutral tuning in each option where the C# shares one instance between both, since an option owns its considerations.

### The guard spec and the allocation spec

- **`GuardSpec`** is ported whole. The investigate action and history are made in `BuildGuard` as the C# makes them, held by owning pointers until `BuildInvestigateOption` hands them to the option, and read afterwards through plain pointers. The fixture owns the `FixedRandomSource` the reasoner refers to.
- **`AllocationSpec`** keeps the two cases whose parts are all in the pilot: `RunsASteadyStateCycleWithoutAllocating`, with no monitor on the brain since `BrainMonitor` is not ported, and `WalksAWarmStoresEntriesWithoutAllocating`. The transition case needs `PauseAction`, and the region and group cases need regions, targets and groups, so those four are skipped. The C++ measures with the spec program's replaced global `operator new`.
- **The no-allocation test with no C# twin** is `AllocationSpec.RunsASteadyGuardCycleWithoutAllocating`. It builds the guard as `GuardSpec` does, with a seeded `Xoshiro128RandomSource` in place of the fixed roll and a port-only `CountingAction` in place of `RecordAction`, since a `RecordAction` builds a string on every lifecycle call. It holds the guard patrolling, then walking to a noise long faded with all of its rank retained, then fighting, and counts the calls to `operator new` across a thousand cycles of each after a warm-up of two thousand. The walking and fighting windows include the sensor's write to the blackboard, so the name lookup in the string table is measured too; the patrol window, with no noise heard yet, measures the missing-variable path instead. Nothing writes the alarm's variable in any window. All three counts are 0.
- **What reaches `std::clog`.** A `TraceLogSink` writes to `std::clog`. The spec program points `std::clog` at a buffer that drops everything, as a C# test run sends `Trace` nowhere a reader sees. `LogSinkSpec` swaps in a buffer of its own to read what is written.

### The matching check

- **`cpp/Reference/GuardTraces/`** is a net10.0 console that references `Gaia.Core` and is not in `Gaia.sln`. Its assembly is named `Gaia.Core.Tests`, so the library's existing `InternalsVisibleTo` grant lets it assemble the guard through the same internal setters `GuardSpec` uses. It links the spec helpers it needs (`RecordAction`, `RecordActionFactory`, `RecordingLogSink`, `StubEntity`, `StubOption`) from `Gaia.Core.Tests` instead of copying them.
- **The script.** 24 seeds of 240 cycles each. The guard's reasoner rolls with `Xoshiro128RandomSource(seed)`; a second `Xoshiro128RandomSource(seed + 1000)` drives the events. Each cycle it rolls six floats: a noise (8%), an alarm (30% within three seconds of a noise, 4% otherwise), a threat appearing (3% while fewer than two are valid), a valid threat vanishing (12%), invalid threats being cleared from the list (25%), and the investigate walk arriving (15% while walking). The cycle's length is picked from 0.25, 0.5, 1, 1, 1, 1.5 and 2 seconds. The rank retention factor rotates through 0, 0.6 and 1 by seed.
- **The C++ side reads the events back from the golden file** rather than rolling the script again. The reasoner's roll is the one under test, and it is the port's own `Xoshiro128RandomSource`. Each line holds the cycle, its length, the events, the selected option, the actions' calls in order, and every option's name, rank and weight, formatted with .NET's shortest round-trip form. The test compares everything that is not a number as text. Since December 21, 2026 it compares each number by value instead (the cycle as an int, its length as a double, each rank and weight as a float, and the header's retention factor as a float): it reads the number with `std::from_chars` from both lines and requires the same value, bit for bit. A number in a golden file that is not finite is reported, not compared. Before that day the C++ wrote .NET's text and the test compared whole lines.
- **Coverage across the 5,760 cycles:** Patrol selected 2,878 times, Fight 1,330, Investigate 828, Alarm 724. Investigate and Alarm held rank 5 together on 468 cycles. On 367 of them they were the top rank, and weighted chance picked Alarm 190 times and Investigate 177; on the other 101 Fight outranked both. 162 threats appeared, 158 vanished, and the walk arrived 118 times.
- **Result:** every line of every seed matches on g++, clang++ and the sanitizer build. No value differed, in the last bit or anywhere.
- **Regenerating:** `dotnet run --project cpp/Reference/GuardTraces -- cpp/Gaia.Core.Tests/Golden`.

### The audit scripts

- **`cpp/tools/source_text.py`** is shared by both scripts. It masks comments and strings once, so a brace or a number inside either never misleads the structure, and reads comments back in order.
- **`count_specs.py`** compares numbers by value, so `2f` and `2.0f` are one literal, keeps a unary minus, splits an interpolated C# string into its fixed pieces (which the C++ writes as concatenated literals), and reads `\u` and `\x` escapes to the same text. `#include` paths and `TEST_SUITE` names are not values and are left out. A test is ported when a C++ test has its name, and skipped when a `// Skipped:` comment names it.
- **`compare_names_and_comments.py`** compares members by name with a leading Get or Set removed on both sides, which covers the property rule in either direction, and comments as blocks of consecutive lines. Beyond what the brief allows, it accepts: a destructor, a using-declaration and anything under a `// Port only` comment; a backing field under a `// Backing field` comment; a setter's doc comment that repeats its property's summary; and a `Port:` sentence inside a doc comment of a file listed in `PORTING_COMMENTS.md`. Its docstring lists each rule. To check that it is not blind, a renamed member, a reworded summary and a dropped body comment were each planted once and each was reported.
- **One rename it is told about**: `GetMissingVariableWeightsOrWarn`, under "Considerations" above.
- **Two comments marked for it**: the C# `try` and `finally` in `AiStringTableSpec` were `// try` and `// finally` in the C++, and became `// Port:` lines; the port-only guard helpers in `AllocationSpec` start with "Port only, from here to the end of the fixture".

### After the fresh read

The fresh read (`cpp/audit/fresh_read.md`) found these, and each is recorded here rather than changed, since the C++ keeps the C# behavior wherever the slice can reach it.

- **`ActionBase.IsDone` is `const`**, as every getter in the port is. A game action whose getter changes its own state declares that state `mutable`.
- **`OptionBase` is abstract by its protected constructor alone** in the pilot, since `OnInit`, its one abstract member in C#, is not in the pilot. The full port brings back the pure virtual.
- **The static default sinks** (`TraceLogSink` objects in `ActionBase`, `DataStoreBase`, `VariableConsiderationBase`, `ReasonerBase`, `Brain` and `AiStringTable`) are constant-initialized, so they exist before any code runs, but they are destroyed at exit. Nothing may log through one from a static destructor.
- **`Brain::SetRootReasoner` frees the reasoner it held.** In C# the old reasoner lives on while anything names it. The setter is internal, and the library calls it only from the constructor; a host that replaces a running brain's reasoner does it between cycles, never from inside one.
- **`AiStringTable::GaiaChannel`** is made by dynamic initialization, as `Texts` is reached through a local static. A collision reported while other files' statics are still being made could carry the empty channel. Nothing in the slice registers text from a static initializer.
- **`ToString` of an enum value outside its members** (`LogSeverity`, `DataStoreValueType`) gives the empty text, where C# prints the number. Only a cast can make such a value.
- **A remove-then-rewrite in a data store allocates in C++.** A std::unordered_map frees a node on erase and on clear, where a Dictionary keeps its slot. The guard's steady cycles neither remove nor clear, and the allocation specs pass; a game that pools stores pays one allocation per name refilled.
- **`AiString::Equals("Patrol")` compiles in C++** and compares texts through the implicit constructor, where C# `Equals(object)` with a string is false. `AiStringSpec.EqualsTheSameTextArrivingBoxed` is skipped with `Equals(object)`; equality across casings stays covered by `AiStringTableSpec.CountsEachTextOnce`.
- **A failed lookup in `EntitySpec`** is followed by a read of what it returned, as in the C#. Under `Assert.Multiple` C# turns the null into a reported exception; in C++ the run would crash. The specs pass, so the path is not taken; a regression would still fail the run.
- **Teardown order in the integration specs.** A few fixtures declare objects the brain names (the fixed roll, the appeared threats, the intruder) after the brain, in the C# order, so they are destroyed first. No destructor in the library reads them.
- **`LogSinkSpec`'s capture** gathers characters up to each newline, since a `std::streambuf` sees characters. The sink writes one whole line per entry, so the capture records the lines the C# listener records.
- **`BrainSpec.HasABlackboardOfItsOwn`**'s not-null check is true by construction, since the brain holds its blackboard by value.
- **`ConsiderationAndActionOptionSpec.ScoresThroughTheDefaultTuningWhenNoneIsConfigured`** is a loading test, skipped with the rest. Its weight of 1 is covered by `AssemblesInCodeWithANameAndADefaultTuning`.
- **The matching check feeds each line's cycle, length and events back in**, so those three columns match by construction; what it compares is the selection, the calls, and every option's rank and weight. It now also checks the header's seed and retention factor, and reports a malformed line rather than read past it. (December 21, 2026: a wrong header only set the message and did not fail the test. It now fails the test, one check per seed, which a planted wrong factor confirmed.)
- **Port-only specs.** `Gaia.Core.Tests/Porting/PortingSpec.cpp` holds the support files to values read from .NET 10 itself: NaN hashing, the saturating float-to-int conversion, and the replacement of malformed UTF-8. Its test of infinity's invariant text was removed on December 21, 2026, when Tommy decided the C++ should not imitate .NET's number text.


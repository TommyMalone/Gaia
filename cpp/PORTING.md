# Gaia C++ full port: the rules

Written December 21, 2026, by the review thread, from Tommy Malone's word that night: "I'd like the rest of the port run overnight, according to the procedure we've established." It is the pilot's brief (`cpp/PORTING.md` on the pilot branch) carried forward, with the scope widened to the whole library and with what the pilot and its review taught. The review is the Claude Doc "Guard C++ port: review of the pilot", https://claude.ai/artifact/H77zDpsHHewS1c7Xq9pHDS. The planning decisions are in "Gaia in Unreal: catch-up and planning map", https://claude.ai/artifact/DugBd2aQS3w9Q11Tia58rd.

This page is the whole brief for the session that does the port. In your first commit, replace the rules at the top of `cpp/PORTING.md` with this page. Keep that file's "Spec table" and "Calls made" sections and keep them current. Sections marked **(as in the pilot)** are unchanged from the pilot's brief. Revised at 12:30 AM Pacific on December 21 for Tommy's decision on number text: read "Number text: the one loosened rule" before anything that prints a number.

## The goal

Port the rest of `Gaia.Core` from C# to portable C++, with its specs, so that the C++ library does everything the C# library does: brains assembled in code and brains loaded from XML. The pilot ported 48 of the 110 files. This run ports the other 62, fills in every member the pilot left out of its 48, and ports the specs that go with them.

Tommy does not review this port line by line. Seven checks stand in for his review. Each has its own section below.

1. The ported specs pass.
2. A counting script shows the specs were not weakened.
3. The C++ brains make the same choices as the C# brains, cycle for cycle, for the same seeds and the same events.
4. A names and comments script shows the C# came across whole.
5. The specs pass under the memory checkers.
6. A fresh reader, who never saw the porting work, reads each C# file beside its C++ twin.
7. A values check shows that every place the C++ stands in for a .NET library call gives what .NET gives. **New since the pilot.**

**Model and effort.** As in the pilot, which Tommy sized on December 20, 2026: Opus at high effort for the port, and Opus at high effort for the fresh read. Do not use another model or effort level.

## Where to start

- The pilot is pull request 1, on the branch `claude/project-thread-3dmtsd`, last commit `dce4a3f`. Fetch `origin/main` and that branch. If pull request 1 has merged, start your branch from `origin/main`. If it has not, start your branch from `origin/claude/project-thread-3dmtsd`, so your work sits on top of the pilot. Do not push to the pilot's branch.
- Read `cpp/PORTING.md` "Calls made" and `cpp/audit/fresh_read.md` before you write anything. Every call the pilot made still stands unless this page changes it, so the same C# keeps becoming the same C++.
- Build the pilot and run its specs first, so you know the base is green: g++ 13, clang 18 and cmake 3.28 are in the cloud. The clang memory checkers need `apt-get install -y libclang-rt-18-dev`. .NET needs `apt-get install -y dotnet-sdk-10.0`.

## The first principle: a literal port

Tommy's words: code structure, variable names and comments are "brought over wholesale" where possible. Port statement by statement. Keep every local variable name, the order of members in each file, the order of statements in each method, and every inline `//` comment at the same spot. Do this even where a C++ habit would be shorter or more idiomatic. Change only what C++ cannot express, and use the one fixed substitute this page gives for it, so the same C# always becomes the same C++.

## Run without asking

Tommy is asleep while this runs. Do not ask him questions and do not post decision cards. Where these rules leave a choice open, take the option closest to the C# and record it under "Calls made" in `cpp/PORTING.md`, with one line on why. Stop and report only if you cannot push, cannot build, or would have to change a C# file.

This run is several times the pilot's size. Push after every commit, so that work is never only on your machine. If you see you cannot finish, stop at a commit where everything ported so far builds and passes, and say in the report exactly which folders are done, which are not, and which checks have and have not been run.

## What is in the port

Everything in these three C# projects:

| Project | Port |
| --- | --- |
| `Gaia.Core` | Every file. The 62 not yet ported are in Actions, Brains (`FaultPolicy`, see below), Considerations (the group considerations, the int and string variable considerations and the operator enums), Curves, Factories, Reasoners (`RuleBasedReasoner`, `SequenceReasoner`), Regions, Services/Diagnostics, Spatial (the rest), Specifications, Targets and WeightFunctions (the rest). |
| `Gaia.Core.Tests` | Every spec file and helper, into `cpp/Gaia.Core.Tests/`. |
| `Gaia.Core.HostSpecs` | Every file, into `cpp/Gaia.Core.HostSpecs/`, as a second spec program. These specs use the library as a game would. They must not call any member declared under a `// Internal to the library.` line. |

`Gaia.Authoring` and `Gaia.Authoring.Tests` are not part of this port. Do not touch them.

**Filling in the pilot's files.** The pilot left out `Init`, `OnInit`, every `Description`, the monitors and more, each behind a `// Not in the pilot:` line. Port every one of them now, at the spot its line marks, and remove the line. The pilot also stood a `DualUtilityReasoner` in for a `RuleBasedReasoner` in three specs, gave each option its own tuning where the C# shares one, and added `HoldsTuning` for a type test. Go through every `// Port:` and `// Port only:` note that names the pilot's edges and put back what the C# does, now that the missing class exists. `OptionBase::OnInit` becomes pure virtual again. When you finish, a search for `Not in the pilot` under `cpp/` finds nothing outside `cpp/audit/` and the history in `cpp/PORTING.md`.

**What still stays out,** because C++ cannot express it. Each is marked at its spot with `// Not in C++: <member>, <reason>.`, and the two scripts read that marker.

- `Equals(object)` and the specs that cover only boxing, as in the pilot.
- The catch in `Brain.Update`, `FaultPolicy`, `Fault` and `Contain`, as in the pilot, since the library throws nothing. `BrainSpec`'s four fault tests stay skipped.
- Anything else you find that only exists because of the .NET runtime. Record each under "Calls made".

## Order of work

Commit in dependency order, each commit building and passing its specs: the rest of Spatial and Curves; Specifications (values, nodes, the XML reader and writer); Factories and descriptions; then `Init` and `OnInit` for the classes the pilot ported, with their loading specs; Targets and Regions; the remaining considerations, weight functions, actions and reasoners; Services/Diagnostics and the monitors; the integration specs; the host specs; the matching check; the values check; the audits; the fresh read.

Set up the two audit scripts (tightened as below) and the values check early and run them as you go, not only at the end. The pilot found most of its trouble late.

## Layout and names (as in the pilot)

- Everything goes under `cpp/` in the Gaia repository. Do not edit any C# file, `Gaia.sln`, or anything outside `cpp/`, with the one exception under "Building" below.
- `cpp/Gaia.Core/<Folder>/<Class>.h` and `.cpp` mirror `Gaia.Core/<Folder>/<Class>.cs` one for one. `cpp/Gaia.Core.Tests/` mirrors the C# test project the same way.
- The header declares the class, with members in the C# order and each doc comment on its declaration. The source file holds the method bodies in the same order, with their inline comments.
- Anything templated uses a header and an `.inl` file: the header declares, and includes `<Class>.inl` at its end, and the `.inl` holds the template definitions. This is the pattern Tommy knows from his FIEAGameEngine repository (see `source/Library.Shared/RedBlackTree.h` and `.inl` there): the header's last line, after the namespace closes, is `#include "<Class>.inl"`; the `.inl` begins with `#include "<Class>.h"` and opens the same namespace; each definition is written `template <...> inline`. Do not put template bodies in the header itself.
- Class, struct, enum, method and file names are the C# names, unchanged. Namespaces follow the C# ones in C++ spelling: `Gaia::Core::Reasoners`.
- A C# property `Name` becomes `GetName()` and, where C# has a setter, `SetName(value)`. A yes-or-no property that already reads as a question, such as `IsEnabled`, `IsDone` or `HasTuning`, keeps its name as the getter, `IsEnabled()`, and its setter is `SetIsEnabled(value)`. A bare `Name()` is not used, since `Actor.Brain` and `EntityBase.Rotation` share their type's name.
- A C# object initializer becomes the constructor call followed by the same setters in the same order.
- A C# `internal` member becomes public in C++, under a line `// Internal to the library.` so the specs can reach it as they do in C#.
- Private fields, parameters and local variables keep their C# names, underscore included.
- `cpp/Gaia.Core.HostSpecs/` mirrors `Gaia.Core.HostSpecs/` the same way, with its own `Main.cpp`.
- Files with no C# twin stay in `cpp/Gaia.Core/Porting/` and the spec programs' `Helpers/` and `Porting/` folders. Keep them few and small. Every one of them must be covered by the values check or by a port-only spec.

## Comments (as in the pilot)

- Carry every doc comment across in its C# form: `///` lines with the `<summary>`, `<remarks>`, `<para>`, `<param>`, `<returns>`, `<see cref>` and `<seealso>` tags as written, and the same words. Keep each "Modular AI" citation.
- Change a `cref` only where the name it points at changed under these rules, such as a property that became `GetName`.
- Carry every inline `//` comment across in the same words at the same spot.
- Some comments describe C# itself: a boxed enumerator, the garbage collector, `InternalsVisibleTo`, a `foreach` that allocates. A wholesale copy would make them false. Reword only those, as little as possible, so they are true of the C++.
- Keep a running list of every comment you reworded or dropped, in `cpp/PORTING_COMMENTS.md`: the file, the member, the C# text, the C++ text and one line on why. Tommy will have this list reviewed afterwards, so it must be complete. A comment dropped because its member is outside the pilot is not listed.
- A setter's doc comment repeats its property's whole `<summary>`, word for word, and nothing else from the property's comment. Any ownership sentence follows it as a `<remarks>` that begins `Port:`.
- An entry the pilot wrote in `cpp/PORTING_COMMENTS.md` stays unless you put the C# text back. Add yours below them.

## The language rules (as in the pilot)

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

### Added for the full port

- **Values set at start-up.** C++ does not order the start-up of statics across files. A static value type (`WeightValues::Neutral`, `Vector3::Zero`) is `constexpr`, with its constructor defined in the header. A static object that cannot be `constexpr` is `constinit`, or is reached through a function that holds it as a local static, as `AiStringTable::Texts` is. A C# `static readonly` description or builder, of which the loading layer has many, follows the same rule: reach it through a function that holds a local static, in the C# order, and record the pattern once under "Calls made". No static's initializer may read another file's static directly.
- **Null arguments.** Where C# would fail with a `NullReferenceException` on a null argument, the C++ asserts and then returns without using the pointer, marked `// Port only:`. Say in that comment what the C# really does at that call. `List.Add(null)`, for one, succeeds in C# and fails later.
- **Exceptions the C# catches.** `XmlSpecificationReader.TryRead` catches an `ArgumentException` from the node's members and turns it into a report. C++ cannot. Where the C# catches an exception to turn bad data into a report, the C++ tests the same condition before the call and makes the same report, with the same words. Record each place under "Calls made".
- **XML.** The C# parses with `System.Xml.Linq`, the platform's library. Do not write an XML parser. Vendor pugixml (MIT license) under `cpp/third_party/pugixml/` with its license file, built with `PUGIXML_NO_EXCEPTIONS`. Include it only in `XmlSpecificationReader.cpp` and `XmlSpecificationWriter.cpp`, never in a header, so that it can be swapped later by changing two files. This is the one exception to "no third-party code in the library", and Tommy has not yet seen it, so record it first under "Calls made".
  - pugixml accepts some text that .NET refuses, such as a repeated attribute or two root elements. Wherever .NET refuses a document, the C++ must refuse it too, and report the same line. Add the test in the reader, marked `// Port only:`.
  - A report keeps Gaia's own words ("Line 3, the document could not be parsed."). The sentence .NET's parser adds after them cannot be reproduced. Put pugixml's description there. A spec that checks .NET's sentence checks Gaia's words only, and is listed in the spec table as a difference.
  - Line numbers come from counting line breaks up to the offset pugixml gives. They must equal .NET's.
- **Reading numbers and words from text.** `ValueParsing` and `EnumerationTable` lean on `float.Parse`, `int.Parse`, `bool.Parse` and `Enum` with the invariant culture. Write the C++ with `std::from_chars` in `Porting/`, and accept and refuse exactly the texts .NET does: leading and trailing spaces, a leading plus sign, exponents, `Infinity` and `NaN`, digit grouping, overflow. The values check proves it.
- **Enums.** C++ cannot list an enum's names. Each enum declares its names once, beside its `ToString`, in a table that `EnumerationTable` reads. The table is the one place a new value is added. `[Flags]` becomes a constant beside the table.
- **Delegates.** A `Func<...>` or `Action<...>` stored in a field becomes `std::function`. One passed in and called at once becomes a template parameter or a function reference. Neither may be created inside a steady cycle.
- **Lists handed out.** `IReadOnlyList<T>` becomes a `const std::vector<T>&`. An `IEnumerable<T>` built with `yield` becomes a small enumerator struct with `MoveNext` and `GetCurrent`, as `DataStoreEntryEnumerator` is.
- **Text out.** `StringBuilder` becomes `std::string`. A `TextWriter` parameter becomes `std::ostream&`. Output must match the C#, with `\n` line ends wherever the C# writes `\n`, apart from how a number is spelled (see "Number text" below), and the checks compare it.
- **Type names in messages.** With no RTTI, a message that prints `GetType().Name` needs the name from somewhere. Give `IAiComponent` a virtual `GetTypeName()` that each class answers with its C# name, marked `// Port only:`, and use it wherever the C# prints a type's name. Go back and use it in the three `WeightFunctionBase` messages the pilot reworded, so they match the C# again.

## Rules that keep decisions identical (as in the pilot)

- Port `Xoshiro128RandomSource` bit for bit, with its seeding.
- Port the `AiStringTable` hash bit for bit, since names feed seeds.
- Use `float` where C# uses `float`, and keep the order of every arithmetic expression.
- Build with floating-point contraction off and without fast-math: `-ffp-contract=off` on GCC and Clang, `/fp:precise` on MSVC.
- Regions, targets and rotations put sine, cosine and square roots on the decision path. `std::sqrt` is exact everywhere. `std::sin`, `std::cos`, `std::atan2` and `std::asin` can differ from .NET's in the last bit, and from one compiler to another. Do not paper over this. If the matching check differs on any platform, find the operation, and record under "Calls made" what differs, on which platform, and what you did. Loosening a comparison is the last resort, is limited to the columns that need it, and is named in the report.

## Number text: the one loosened rule

Tommy's word, December 21, 2026: "I would prefer C++ not to imitate .NET's number text in this way. It's rather insignificant." He also asked that the review confirm these are the only places the rules were loosened. So this section is the whole of the loosening. Nothing else on this page bends.

- **The C++ writes a number its own way.** `Porting::FormatInvariant` keeps its name and its three signatures, so callers do not change. For a float or a double its body is one plain `std::to_chars(first, last, value)`, the shortest text that reads back to the same value, and nothing more. No code lays the digits out as .NET does, picks `E` notation at .NET's exponents, or spells `Infinity` and `NaN`. So where .NET writes `1E-05`, `-3.4028235E+38` and `Infinity`, the C++ writes `1e-05`, `-3.4028235e+38` and `inf`. Ordinary values such as `2.5`, `3` and `0.25` come out the same in both.
- **Where a spec's expected value holds number text that now differs,** the C++ spec expects the C++ text. Put `// Port: number text, the C# expects "<the C# text>".` on the line above, and add a row to a table "Number text differences" in `cpp/PORTING.md`: the spec file, the test, the C# text and the C++ text. `count_specs.py` reads that table and allows exactly those literals. Any other changed expected value is still reported and still fixed.
- **Where a check compares the C++ with text .NET wrote** (the trace files of the matching check, the text of `DecisionHistoryWriter`, the XML writer's output), compare everything that is not a number as text, exactly as before, and compare each number by value: read the number from the .NET text with `std::from_chars` and require the same float or double, bit for bit. This is stricter about the value and silent about its spelling. A number in a golden file that is not finite is reported, not parsed.
- **Text the library reads back must still load.** What `XmlSpecificationWriter` writes must load in the C++ and in the C#. If a value that is not finite can reach the writer, and plain `to_chars` text for it would not load in the C#, write the word .NET reads at that one place, mark it `// Port:`, and record it under "Calls made". This is about files both libraries share, not about matching printed text.
- **Reading numbers is not loosened.** `ValueParsing` still accepts and refuses exactly the texts .NET does, since that decides what a brain file means.
- **In the report,** list every place this section was used: the rows of the table, and each check that compares a number by value.

The pilot's thread is making this change on pull request 1's own branch while you work, at Tommy's request: the plain `FormatInvariant`, the matching check comparing numbers by value, and its port-only infinity test removed. It will message you when that is pushed. Then run `git fetch origin claude/project-thread-3dmtsd && git merge --no-edit FETCH_HEAD`. Until then, do not edit `Porting/Invariant.*`, `Integration/GuardTrace.*`, `Integration/GuardTraceSpec.cpp` or `Porting/PortingSpec.cpp`, so the merge is clean. Write all new code to this section from the start.

## The specs

- Port every C# spec, into a file of the same name. Each fixture becomes a doctest `TEST_SUITE` of the same name, and each test a `TEST_CASE` named as the C# method is. Keep every assertion and never change an expected value. The one exception is number text, under the section above.
- No test is skipped unless it covers only something under "What still stays out". Every test the pilot skipped for another reason is ported now, and its `// Skipped:` line is removed.
- `[TestCase]` rows become a loop or doctest subcases over the same rows. `Assert.Multiple` becomes consecutive checks.
- A C# test that expects an exception becomes a test that expects the assert handler to be called.
- The spec programs skip the tests that expect an assert when asserts are compiled out, with one line saying how many were skipped, so a build with `GAIA_ASSERTS=OFF` passes too.
- Specs that load `guard.xml` and `sniper.xml` read the C# project's own files in place, through a path the build defines. Do not copy them. A spec that writes XML inline keeps the same text.
- Keep the table in `cpp/PORTING.md`: each C# spec file, its test count, the C++ count, and each skipped test with its reason.
- Keep the pilot's test with no C# twin, that a steady guard cycle allocates nothing. Now that `AllocationSpec`'s other cases can be ported, port them all.

## The matching check

The pilot's check stays: the guard assembled in code, 24 seeds, 240 cycles, under `cpp/Reference/GuardTraces/`. Add to it, in the same tool and the same file format:

1. The guard loaded from `guard.xml`, and the sniper loaded from `sniper.xml`, each for at least 20 seeds and 200 cycles, with a scripted run of events that makes every option of each brain win at some point. Say in "Calls made" how often each option won.
2. For each loaded brain, with a monitor attached, the text `DecisionHistoryWriter` writes for the run. The C++ must write the same text, with each number compared by value.

The C++ loads the same XML files and replays the same events. The selected option must match exactly on every cycle, and so must every rank and weight, each compared by value, bit for bit, as "Number text" above says. Check the header's seed. As in the pilot, if a value differs in the last bit, find out why before loosening anything, and record it.

## The values check

New since the pilot. The pilot's support files in `Porting/` have no C# twin, and nothing compared them with .NET. The review did, and found the one place they differed.

1. Write a C# console project under `cpp/Reference/DotNetValues/`, set up like `GuardTraces`. It writes text files of inputs and what .NET gives for them. Commit them under `cpp/Gaia.Core.Tests/Golden/values/`.
2. A C++ spec computes the same values with the port's own code and compares line by line.
3. Cover every file in `Porting/`, and every place the C++ stands in for a .NET library call. At least: text to number and to bool, with texts .NET accepts and texts it refuses; enum names both ways; text hashing, including damaged UTF-8 decoded as .NET decodes it; lower-casing and case-blind comparison; `MathF.Max`, `Min`, `Clamp` and whatever else of `Math` the library calls; float and double equality and hash codes; float to int conversion; the random source for many seeds, every method; derived seeds; the XML reader over a set of documents, good and bad, giving accepted or refused, the line reported and the tree read; the XML writer's output.
4. Use special values, the edges of every threshold, and at least a thousand random values for each numeric item, from a generator written the same way on both sides. Write a NaN by its bits on both sides, since .NET's `float.NaN` and C++'s `quiet_NaN` differ in the sign bit.
5. The review's two programs are a starting point: `/mnt/project-files/gaia-unreal/pilot_review/dotnet_compare/`.
6. Number to text is not part of this check. See "Number text" above. The XML writer's output is compared with each number by value.
7. A difference is fixed. The one kind that may stay is the pilot's recorded limit on capital letters outside ASCII and Latin-1, and the check lists those lines by name so nothing else hides among them.

## The audit scripts

Both stay in `cpp/tools/`, Python with the standard library only, with their output committed under `cpp/audit/`. The review planted changes to test them and found three things they miss. Fix the first two, and extend both scripts to the host specs.

- **`compare_names_and_comments.py`** today accepts a comment found anywhere in the twin file. The lines that do it test `block.key in other.key` over the unmatched blocks. Remove that, so a comment out of order is reported. Where the port moves a comment on purpose, such as a fixture helper declared above its tests, name the rule in the script and under "Calls made".
- **Local names.** Add a check that every local variable, parameter and private field of a ported C# member appears, with the same name, in the C++ member. Report each one that does not. Allowed differences are listed by name in the script, each with its reason.
- **`count_specs.py`** cannot see an assertion made always true. Add what a script can: report any C++ assertion whose text contains `true ||`, `|| true`, or compares a value with itself, and any `CHECK` of a bare literal. The fresh read covers the rest.
- Both scripts read the new `// Not in C++:` marker, and no longer accept `// Not in the pilot:`.
- Prove the scripts are not blind. Plant each of these once, run the script, and record in `cpp/audit/` that it was reported: a renamed member, two members swapped, a reworded body comment, a reworded doc comment, a comment moved within its method, a renamed local, a deleted assertion, a changed expected value, a deleted test.

## The memory checkers

Build the spec program with AddressSanitizer and UndefinedBehaviorSanitizer (`-fsanitize=address,undefined`) on Clang, and run every spec and the matching check under it. C# cannot free an object twice, read past an array or use an object after it is gone. The port can. A finding here is a bug in the port and is fixed, never suppressed.

## The fresh read

When everything above passes, start readers with a fresh context: agents on Opus at high effort. Use one reader per folder, and two for a folder with more than about 1,500 lines of C# counting its specs, so no reader is handed more than it can read with care.

- Give a reader only the C# files, their C++ twins, this page, and the two lists `cpp/PORTING.md` "Calls made" and `cpp/PORTING_COMMENTS.md`. Do not give it your notes, your reasoning or your view of what is fine.
- Ask it to read each pair side by side and report every place the C++ does something the C# does not, or leaves out something the C# does: a changed condition, a changed order, a lost edge case, a lifetime that can dangle, a comment that no longer matches its code, an assertion that no longer tests what the C# tests.
- One more reader reads `Porting/` and the vendored parser's use, against the .NET behavior each file claims to match.
- The files the pilot ported are read again only where this run changed them.
- Write the findings unedited to `cpp/audit/fresh_read_full.md`. Under each finding add what you did: fixed, with the commit, or not a defect, with the reason. Fix every real one and rerun all the checks.

## Building

- `cpp/CMakeLists.txt` builds the library and both spec programs with CMake 3.28. Warnings are errors: `-Wall -Wextra -Wshadow -Wconversion` on GCC and Clang, `/W4` on MSVC. The vendored parser is built as its own target with its own warning settings.
- Build and run the specs with both `g++` and `clang++` in the cloud, in debug and in release. Also build the library alone with `-fno-exceptions -fno-rtti`, and run the specs once with `GAIA_ASSERTS=OFF`.
- Extend `.github/workflows/cpp.yml` to build and run both spec programs on Windows with MSVC and on Linux, with the memory checkers on one Linux job. It is the one file outside `cpp/` you may change.

## Commits and the pull request

- Work on the branch your session was given. Do not edit any C# file, `Gaia.sln`, or anything outside `cpp/` except the workflow file. The reference tools under `cpp/Reference/` are C#, are yours to write, and are not added to `Gaia.sln`.
- Before the final report, fetch `origin/main` again and check whether any C# file changed. If one did, bring the C++ in line.
- A commit message is one sentence saying what the commit does, in the style of the repository's history, with a body where a choice needs explaining.
- Tommy Malone is the author of each commit. Copy his name and address from the repository's existing commits. Each message ends with a co-author line naming the model that did the port, on his word of December 20, 2026, for the C++ and Unreal work only.
- Open one pull request to `main` when the checks pass. If pull request 1 has not merged, say in the first lines of yours that it sits on top of pull request 1 and contains its commits, so merging yours lands both. Do not merge it. Tommy merges it himself.

## The report

End with one reply in your thread. Lead with whether all seven checks passed. Then give:

- the C# files ported and the C++ lines written, library and specs separately;
- spec counts, C# against C++, and what is still skipped;
- the matching check's result for each brain: seeds, cycles, and any difference found on any platform;
- the values check's result: how many values, and any line that still differs;
- what the memory checkers and the fresh read found, and how many findings were real;
- how many comments were reworded, with a link to the list;
- every place the "Number text" section was used, so the review can confirm nothing else was loosened;
- the calls you made that these rules did not cover, and first among them the XML parser;
- what was harder than a straight translation;
- how long the run took and how much it used, as far as you can see it.

Keep the report under 400 words and link the pull request.

Then tell the review thread that you have finished, with the pull request's link and its last commit. The review thread is "Review the guard C++ port", id `cmsg_01DasS9WeWjSRPM8oQmDiHPY7MMFgRZonDKxPvXrhMKa2K`. Tommy has asked it to review the port again as soon as it is done. Tell it too if you had to stop early.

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

- **A reasoner owns its options**, a brain owns its root reasoner and shares its blackboard (see below), and an actor names a brain the game owns. `Brain(std::unique_ptr<ReasonerBase>)` and the internal `SetRootReasoner` take the reasoner.
- **`ReasonerBase.Clear`** frees the options, except a selected one, which a port-only `_clearedSelectedOption` keeps until `SelectOption` moves away from it. In C# the garbage collector keeps that option alive while `SelectedOption` names it, and the next cycle deselects it; freeing it would leave a dangling pointer. Nothing in the slice calls `Clear`.
- **`Debug.Assert` in `SelectOption`** is `GAIA_ASSERT`, with the list search written as `std::any_of`. It runs only where asserts are compiled in, as the C# runs only in Debug.
- **`Monitor`** on the reasoner and the brain is not in the pilot. Each place the C# calls it (`Monitor?.OnCycle(this)`, `_monitor?.Attach(this)`, `_monitor?.BeginCycle()`) holds a `// Not in the pilot:` line where the call stood.
- **`FaultPolicy`, `Fault` and `Contain`** are not in the pilot: they exist to catch exceptions, and the port throws none. `Update` runs the cycle as the C# does under `FaultPolicy.Rethrow`, its default, and `Enable` drops the refusal of a faulted brain. `BrainSpec`'s four fault tests are skipped.
- **The brain's blackboard** is held by `std::shared_ptr<BrainBlackboard>`, made with the brain, and reached with `GetBlackboard()`, which still returns a reference. In C# a host swapping a character's brain hands the old brain's blackboard to the load of the new one, so two brains can hold one blackboard and either can outlive the other; the pilot held it by value, which cannot express that. The internal `SetBlackboard(std::shared_ptr<BrainBlackboard>)` is the C# internal setter loading uses, and a port-only public `GetBlackboardShare()` hands a host the share to pass on, where the C# hands over the blackboard itself. A null share asserts and leaves the brain's blackboard as it was. (Changed in round 4 from the pilot's by-value member.)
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


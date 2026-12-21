# Spec table: lcons

Rows for the spec table in `cpp/PORTING.md`, from the slice that fills in the considerations' loading. Counts are of `[Test]` methods in the C# file and `TEST_CASE`s in its C++ twin, after this slice.

| Spec file | C# tests | C++ tests | Skipped, with the reason |
| --- | ---: | ---: | --- |
| Considerations/TuningConsiderationSpec | 4 | 4 | None |
| Considerations/VariableConsiderationSpec | 18 | 18 | None |
| Considerations/EntityExistsConsiderationSpec | 8 | 8 | None |
| Considerations/ExecutionHistoryConsiderationSpec | 27 | 27 | None |
| Considerations/DistanceConsiderationSpec | 12 | 12 | None |
| Considerations/GroupConsiderationBaseSpec | 6 | 6 | None |
| Considerations/GroupConsiderationSpec | 32 | 32 | None |
| Options/ConsiderationAndActionOptionSpec | 13 | 13 | None |
| Options/OptionBaseSpec | 7 | 7 | None (nothing pending; unchanged by this slice) |

Thirteen of these tests fail in this slice's worktree alone, since they load a type another slice registers; see "Tests that need another slice's registrations" in `lcons_calls.md`.

### Differences the counting script reports, explained

- **The snippets** show as differing literals in every loading test: each multi-line snippet is written as adjacent literals joined by `\n`, as the lead's specs write them, and an interpolated snippet as pieces joined by `+`.
- **A `0` only in C++ in `GroupConsiderationSpec.RefusesANotGroupThatHoldsOtherThanOneConsideration`**: the counter of the loop standing for `Enumerable.Repeat`.
- **A `1` only in C# in `ConsiderationAndActionOptionSpec.AddsTheDefaultBesideAnEmptyGroup` and `AddsTheDefaultBesideAGroupThatHoldsNoTuning`**: the `[^1]` index, which is `.back()` in C++.

### Number text differences

None. No expected value in these tests holds float or double text.

| Spec file | Test | C# text | C++ text |
| --- | --- | --- | --- |

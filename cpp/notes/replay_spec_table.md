# Spec table: the replay (the matching check for the loaded brains)

Rows for the spec table in `cpp/PORTING.md`. Counts are of `TEST_CASE`s.

| Spec file | C# tests | C++ tests | Skipped, with the reason |
| --- | ---: | ---: | --- |
| Integration/GuardTraceSpec (no C# twin) | 0 | 1 | Port only: the matching check for the guard built in code. Unchanged, apart from its comparison helpers moving to `Helpers/TraceComparison` |
| Integration/LoadedTraceSpec (no C# twin) | 0 | 4 | Port only: the matching check for the guard loaded from `guard.xml` and the sniper loaded from `sniper.xml`, their traces and their `DecisionHistoryWriter` text, against `Golden/LoadedGuard` and `Golden/LoadedSniper`, written by `cpp/Reference/GuardTraces` |

The four tests of `LoadedTraceSpec`: `MatchesTheCSharpLoadedGuardCycleForCycleForEverySeed`,
`WritesTheCSharpLoadedGuardsDecisionHistoryForEverySeed`, `MatchesTheCSharpLoadedSniperCycleForCycleForEverySeed` and
`WritesTheCSharpLoadedSnipersDecisionHistoryForEverySeed`. None expects an assert, so all four run with
`GAIA_ASSERTS=OFF`.

With the four, `GaiaCoreTests` runs 982 tests (978 before) and `GaiaCoreHostSpecs` 22, unchanged.

## Number text differences

None. No expected value changed. The two checks compare every number in the golden files by value, bit for bit,
under "Number text: the one loosened rule"; that is listed in `replay_calls.md`.

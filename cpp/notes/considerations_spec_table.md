# Spec table: considerations

Rows for the spec table in `cpp/PORTING.md`, from the considerations slice. Counts are of `[Test]` methods in the C# file and `TEST_CASE`s in its C++ twin.

| Spec file | C# tests | C++ tests | Skipped, with the reason |
| --- | ---: | ---: | --- |
| Considerations/VariableConsiderationSpec | 18 | 9 | `LoadsItsConfigurationFromANode`, `ReadsTheWorldStoreWhenAsked`, `RefusesAStoreItDoesNotKnow`, `ReadsTheBrainStoreWhenNamedExplicitly`, `StaysQuietWhenMissingWasConfiguredExplicitly`, `RefusesAWeightFunctionThatCannotConvertItsValue`, `NamesTheWeightFunctionElementAsTheDocumentSpellsIt`, `RefusesTheWorldStoreWhenNoneWasSupplied`: covers only Init, loading from a file (pending loading)<br>`RefusesANodeWithNoWeightFunction`: covers only the factory, loading from a file (pending loading) |
| Considerations/GroupConsiderationBaseSpec | 6 | 3 | `LoadsWhatItHoldsBeforeItsOwnConfiguration`, `RefusesWhenItsOwnConfigurationFails`, `SkipsItsOwnConfigurationWhenAHeldConsiderationFailsToLoad`: pending loading |
| Considerations/GroupConsiderationSpec | 32 | 20 | `LoadsItsNestedConsiderations`, `RefusesAGroupHoldingAConsiderationThatFailsToLoad`, `ReportsTheConsiderationsItGroupsInTheOrderTheyWereLoaded`, `RefusesANotGroupThatHoldsOtherThanOneConsideration`, `WarnsWhenAHeldTuningFixesTheGroupsAnswer`, `DrawsNoWarningFromAHeldTuningThatVetoes`, `TakesTheDefaultOperatorsWhenTheFileNamesNeither`, `LoadsEachBooleanOperatorInAnyCasing`, `LoadsEachRankOperatorInAnyCasing`, `RefusesABooleanOperatorThatNamesNoOperator`, `RefusesARankOperatorThatNamesNoOperator`, `LoadsAnOrGroupThroughTheFactory`: pending loading |
| Integration/AllocationSpec | 7 | 5 | `RunsTransitioningCyclesWithoutAllocatingUnderAFilteringSink`: needs PauseAction, another slice<br>`AsksARegionThatFollowsATargetWithoutAllocating`, `AsksASectorThatFollowsATargetWithoutAllocating`: regions and targets, another slice |
| Options/ConsiderationAndActionOptionSpec | 13 | 3 | `LoadsItsConsiderationsAndActions`, `ScoresThroughTheDefaultTuningWhenNoneIsConfigured`, `CountsATuningInsideAGroupAsItsOwn`, `CountsATuningTwoGroupsDeep`, `AddsTheDefaultBesideAnEmptyGroup`, `AddsTheDefaultBesideAGroupThatHoldsNoTuning`, `RefusesANodeWithNoName`, `WarnsWhenItsFixedValuesCanNeverSelectIt`, `LoadsAGroupedVetoWithNoWarning`, `RefusesElementsItDoesNotTake`: loading, still marked `// Skipped:` by the pilot |
| Options/OptionBaseSpec | 7 | 7 | None |
| Porting/PortingSpec (no C# twin) | 0 | 5 | Port only: adds `TakesTheSmallerOfTwoFloatsAsDotNetDoes` for `Porting::Min` |
| WeightFunctions/StringWeightFunctionSpec | 7 | 5 | `LoadsItsEntriesAndDefault`, `RefusesAnEntryWithNoText`: pending loading |

### Differences the counting script reports, explained

- **A `0` only in C++ in `AllocationSpec.CombinesAGroupWithoutAllocating`**: `float addendsRead = 0.0f;`, the local declared before the out argument, as the pilot's `WalksAWarmStoresEntriesWithoutAllocating` does.
- **`0` ×2 only in C++ outside AllocationSpec's tests**: the C# fixture's zeros in `MeasureGroupCalculations` used to cancel the zeros of the C++ port-only guard helpers; with the helper ported on both sides, the guard helpers' two zeros show. They belong to the existing port-only guard entry.
- **The pending-loading tests show as "missing"** in `GroupConsiderationBaseSpec` and `GroupConsiderationSpec`, since the script does not yet read the `// Pending loading:` marker. The names script likewise reports each `// Pending loading:` line as a comment only in C++ and each pending member as only in C#.
- The pilot's loading tests in `VariableConsiderationSpec` and `ConsiderationAndActionOptionSpec` keep their `// Skipped: ..., loading from a file` lines for the lead.

# Spec table: reasoners, subreasoner actions and diagnostics

Rows in the form of `cpp/PORTING.md`'s spec table, one per C# spec file this slice touched. A row here replaces the pilot's row for the same file.

| Spec file | C# tests | C++ tests | Skipped or pending, with the reason |
| --- | ---: | ---: | --- |
| Reasoners/RuleBasedReasonerSpec | 15 | 12 | `LoadsItsOptionsAndRunsTheFirstValidOne`, `WarnsWhenTwoLoadedOptionsShareAName`, `WarnsOnceForEachLaterOptionThatSharesAName`: pending loading |
| Reasoners/SequenceReasonerSpec | 11 | 11 | None |
| Brains/BrainSpec | 25 | 13 | `LoadsItsRootReasonerAndStampsItsChannel`, `GivesItsOwnBlackboardToWhatItLoads`, `RefusesElementsItDoesNotTake`, `RefusesAnAttributeOnTheBrainElement`, `RefusesATypeOnTheBrainElement`, `LoadsABrainElementWithNoReasoner`, `RefusesASecondReasoner`, `StampsItsBlackboardWithItsSinkAndChannel`: covers only Init, loading from a file (left for the lead)<br>`LetsAFaultOutByDefault`, `ContainsAFaultWhenAskedTo`, `ReportsAFaultThatThrowsAgainWhileStopping`, `StaysStoppedWhenEnabledAfterAFault`: covers only FaultPolicy (left for the lead) |
| Entities/EntitySpec | 13 | 13 | None. The reasoners are `RuleBasedReasoner`s again, as in the C#. |
| Options/ConsiderationAndActionOptionSpec | 13 | 1 | Unchanged from the pilot's row; `AssemblesInCodeWithANameAndADefaultTuning` builds a `RuleBasedReasoner` again, as in the C#. |
| Actions/PauseActionSpec | 11 | 9 | `LoadsItsNameAndDuration`, `RefusesANodeWithNoDuration`: pending loading |
| Actions/SubreasonerActionSpec | 28 | 19 | `LoadsItsCompletionRuleInAnyCasing`, `LoadsEachCompletionRuleByName`, `RefusesACompletionRuleThatNamesNothing`, `RefusesANothingEligibleCycleLimitBelowOne`, `LoadsANothingEligibleCycleLimitOfOne`, `RefusesANothingEligibleCycleLimitThatIsNotANumber`, `RefusesANothingEligibleCycleLimitUnderAnotherRule`, `LoadsItsContainedReasoner`, `RefusesANodeWithNoReasoner`: pending loading |
| Reasoners/DualUtilityReasonerSpec | 20 | 16 | `RefusesAScreeningFactorOutsideZeroToOne`, `RefusesAScreeningFactorThatIsNotANumber`, `LoadsItsScreeningFactorAndRandomSource`, `LoadsAScreeningFactorOfZeroAndOfOne`: covers only OnInit, loading from a file (left as the pilot's `// Skipped:` lines for the lead) |
| Integration/AllocationSpec | 7 | 4 | `AsksARegionThatFollowsATargetWithoutAllocating`, `AsksASectorThatFollowsATargetWithoutAllocating`: covers only regions and targets, another agent's slice<br>`CombinesAGroupWithoutAllocating`, `RunsACycleOfGroupsUnderOrAndNotWithoutAllocating`: covers only group considerations, another agent's slice<br>The 4 count the pilot's C++-only `RunsASteadyGuardCycleWithoutAllocating`; 3 have C# twins. `RunsASteadyStateCycleWithoutAllocating` now runs with the monitor on, as the C# does. |
| Services/Diagnostics/MonitorSettingsSpec | 6 | 6 | None |
| Services/Diagnostics/DecisionHistorySpec | 9 | 9 | None |
| Services/Diagnostics/DecisionHistoryWriterSpec | 6 | 6 | None |
| Services/Diagnostics/ReasonerMonitorSpec | 9 | 9 | None |
| Services/Diagnostics/BrainMonitorSpec | 4 | 4 | None |

### Literals only in C++

- **`256`, `8`, `60` and `60`**, the defaults of `MonitorSettings`'s constructor, are written out in `MonitorSettingsSpec` and `ReasonerMonitorSpec` wherever the C# names a later argument and leaves the ones before it at their defaults, since C++ has no named arguments. Each such call has a `// Port:` line.
- **`AllocationSpec.RunsTransitioningCyclesWithoutAllocatingUnderAFilteringSink`** is ported as the C# writes it; it adds no literal.

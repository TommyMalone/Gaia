# Spec table: lreason

Rows in the form of `cpp/PORTING.md`'s spec table, one per C# spec file this slice touched. A row here replaces the
earlier row for the same file (the pilot's and `reasoners_spec_table.md`'s).

| Spec file | C# tests | C++ tests | Skipped or pending, with the reason |
| --- | ---: | ---: | --- |
| Brains/BrainSpec | 25 | 22 | `LetsAFaultOutByDefault`, `ContainsAFaultWhenAskedTo`, `ReportsAFaultThatThrowsAgainWhileStopping`, `StaysStoppedWhenEnabledAfterAFault`: covers only FaultPolicy, not in C++ since the port throws none (under "What still stays out")<br>The 22 count one C++-only test, `KeepsTheDefaultSourcesItsLoadedComponentsRead`; 21 have C# twins. `GivesItsOwnBlackboardToWhatItLoads` passes once the `BooleanVariable` consideration and `Boolean` weight function registrations merge. |
| Actions/PauseActionSpec | 11 | 11 | None |
| Actions/SubreasonerActionSpec | 28 | 28 | None. `LoadsEachCompletionRuleByName`'s three `[TestCase]` rows are a loop. |
| Reasoners/DualUtilityReasonerSpec | 20 | 20 | None |
| Reasoners/RuleBasedReasonerSpec | 15 | 15 | None. `LoadsItsOptionsAndRunsTheFirstValidOne` passes once the `Tuning` consideration registration merges. |

### Differences the audit reports, explained

- **Snippet literals.** `count_specs.py` lists every multi-line XML snippet as differing literals, which is only the
  splitting into adjacent literals joined by `\n`.
- **`"RuleBasedReasoner"` and `"SequenceReasoner"`, only in C++**: `Is.InstanceOf<T>` is checked by the type name the
  component gives (`BrainSpec.LoadsItsRootReasonerAndStampsItsChannel`, `SubreasonerActionSpec.LoadsItsContainedReasoner`).
- **`BrainSpec.KeepsTheDefaultSourcesItsLoadedComponentsRead`** is C++ only: it proves the brain keeps the creation
  data's default sources alive, which the C# collector does unasked.

### Number text differences

None. Every expected message in these specs quotes the attribute text as the document wrote it (`"1.5"`, `"0"`,
`"many"`), not a number the C++ formats, and a line number is an int.

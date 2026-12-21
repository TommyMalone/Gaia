# Spec table: reasoners, subreasoner actions and diagnostics

Rows in the form of `cpp/PORTING.md`'s spec table, one per C# spec file this slice touched. A row here replaces the pilot's row for the same file.

| Spec file | C# tests | C++ tests | Skipped or pending, with the reason |
| --- | ---: | ---: | --- |
| Reasoners/RuleBasedReasonerSpec | 15 | 12 | `LoadsItsOptionsAndRunsTheFirstValidOne`, `WarnsWhenTwoLoadedOptionsShareAName`, `WarnsOnceForEachLaterOptionThatSharesAName`: pending loading |
| Reasoners/SequenceReasonerSpec | 11 | 11 | None |
| Brains/BrainSpec | 25 | 12 | `CountsNoCyclesWhileDisabled`: covers only BrainMonitor, ported in a later commit<br>`LoadsItsRootReasonerAndStampsItsChannel`, `GivesItsOwnBlackboardToWhatItLoads`, `RefusesElementsItDoesNotTake`, `RefusesAnAttributeOnTheBrainElement`, `RefusesATypeOnTheBrainElement`, `LoadsABrainElementWithNoReasoner`, `RefusesASecondReasoner`, `StampsItsBlackboardWithItsSinkAndChannel`: covers only Init, loading from a file (left for the lead)<br>`LetsAFaultOutByDefault`, `ContainsAFaultWhenAskedTo`, `ReportsAFaultThatThrowsAgainWhileStopping`, `StaysStoppedWhenEnabledAfterAFault`: covers only FaultPolicy (left for the lead) |
| Entities/EntitySpec | 13 | 13 | None. The reasoners are `RuleBasedReasoner`s again, as in the C#. |
| Options/ConsiderationAndActionOptionSpec | 13 | 1 | Unchanged from the pilot's row; `AssemblesInCodeWithANameAndADefaultTuning` builds a `RuleBasedReasoner` again, as in the C#. |
| Actions/PauseActionSpec | 11 | 9 | `LoadsItsNameAndDuration`, `RefusesANodeWithNoDuration`: pending loading |
| Actions/SubreasonerActionSpec | 28 | 19 | `LoadsItsCompletionRuleInAnyCasing`, `LoadsEachCompletionRuleByName`, `RefusesACompletionRuleThatNamesNothing`, `RefusesANothingEligibleCycleLimitBelowOne`, `LoadsANothingEligibleCycleLimitOfOne`, `RefusesANothingEligibleCycleLimitThatIsNotANumber`, `RefusesANothingEligibleCycleLimitUnderAnotherRule`, `LoadsItsContainedReasoner`, `RefusesANodeWithNoReasoner`: pending loading |

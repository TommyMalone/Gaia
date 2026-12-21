# Comments reworded or dropped: the loaded integration specs

Rows for "Reworded" in `cpp/PORTING_COMMENTS.md`, in its form.

None. Every doc comment and inline comment of the four spec files is carried across in the same words at the same spot.
Two `cref`s name a getter under the property rule, which the brief allows without a row:
`ExecutionHistoryConsideration.RankRetentionFactor` is `ExecutionHistoryConsideration.GetRankRetentionFactor` in
`LoadedGuardSpec`, and `BrainMonitor.ReasonerMonitors` is `BrainMonitor.GetReasonerMonitors` in `DeterminismSpec`. The
added lines are `// Port:` and `// Port only:` notes.

| File | Member | C# text | C++ text | Why |
| --- | --- | --- | --- | --- |

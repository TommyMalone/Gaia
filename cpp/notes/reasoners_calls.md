# Calls made: reasoners, subreasoner actions and diagnostics

Choices the rules left open in this slice. Each took the option closest to the C#.

### The reasoners

- **`RuleBasedReasoner` and `SequenceReasoner`** each get a port-only public constructor, as `DualUtilityReasoner` has, since C# gives the class one without declaring it. Neither is `final`, since `RuleBasedReasonerSpec` derives its `DisableRecordingReasoner` from `RuleBasedReasoner`.
- **`ReasonerBase::GetMutableOptions() const`** is a port-only const overload beside the internal getter, so that `SequenceReasoner::IsDone`, a const member, reads `MutableOptions` as the C# does rather than switching to `Options`.
- **The pilot's stand-ins are gone.** `BrainSpec`, `EntitySpec` and `ConsiderationAndActionOptionSpec.AssemblesInCodeWithANameAndADefaultTuning` build a `RuleBasedReasoner` again, as the C# does, and their `// Port:` notes are removed. `BrainSpec.EnablesOnlyOnce` is ported with the `SequenceReasoner`.
- **`DualUtilityReasonerSpec` keeps one neutral tuning per option.** The C# shares one `TuningConsideration` between both options. That still cannot be expressed: an option's `ConsiderationSet` owns its considerations through `std::unique_ptr`, and adding one attaches it to that option, so one instance cannot sit in two options. The pilot's choice stands, with its comment.
- **`List.GetRange`** in `SequenceReasonerSpec` is a port-only fixture helper of the same name that copies the entries out, as the C# copies them into a new list.
- **`DisableRecordingReasoner`**, the C# fixture's nested class written below its tests, sits inside the C++ fixture class after its fields, under the pilot's fixture-helper rule.

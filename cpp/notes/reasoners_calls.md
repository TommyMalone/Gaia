# Calls made: reasoners, subreasoner actions and diagnostics

Choices the rules left open in this slice. Each took the option closest to the C#.

### The reasoners

- **`RuleBasedReasoner` and `SequenceReasoner`** each get a port-only public constructor, as `DualUtilityReasoner` has, since C# gives the class one without declaring it. Neither is `final`, since `RuleBasedReasonerSpec` derives its `DisableRecordingReasoner` from `RuleBasedReasoner`.
- **`ReasonerBase::GetMutableOptions() const`** is a port-only const overload beside the internal getter, so that `SequenceReasoner::IsDone`, a const member, reads `MutableOptions` as the C# does rather than switching to `Options`.
- **The pilot's stand-ins are gone.** `BrainSpec`, `EntitySpec` and `ConsiderationAndActionOptionSpec.AssemblesInCodeWithANameAndADefaultTuning` build a `RuleBasedReasoner` again, as the C# does, and their `// Port:` notes are removed. `BrainSpec.EnablesOnlyOnce` is ported with the `SequenceReasoner`.
- **`DualUtilityReasonerSpec` keeps one neutral tuning per option.** The C# shares one `TuningConsideration` between both options. That still cannot be expressed: an option's `ConsiderationSet` owns its considerations through `std::unique_ptr`, and adding one attaches it to that option, so one instance cannot sit in two options. The pilot's choice stands, with its comment.
- **`List.GetRange`** in `SequenceReasonerSpec` is a port-only fixture helper of the same name that copies the entries out, as the C# copies them into a new list.
- **`DisableRecordingReasoner`**, the C# fixture's nested class written below its tests, sits inside the C++ fixture class after its fields, under the pilot's fixture-helper rule.

### The pause and subreasoner actions

- **`PauseAction.TimeSource`** starts at a `SystemTimeSource` the action owns in a private `_defaultTimeSource`, since the C# makes one with `new`, as `ExecutionHistoryConsideration` does in the pilot. `SetTimeSource` points it at the game's clock.
- **A `SubreasonerAction` owns its reasoner** through `std::unique_ptr`. The internal constructor takes one, and the internal `SetReasoner` frees the one held before; `GetReasoner` hands back a plain pointer that may be null. A spec that adds options to a subreasoner after handing it to its action, as the C# does, keeps a plain pointer or reference to it.
- **`ActionBase::AsSubreasonerAction()`** is a port-only internal virtual that answers null, and `SubreasonerAction` overrides it to answer itself. It stands in for the type pattern `action is SubreasonerAction { Reasoner: { } nested }` in `BrainMonitor.Walk`, since the port has no RTTI, as the pilot's `HoldsTuning` stands in for the one in `ConsiderationSet.Add`. It is declared after `OnUpdate`, the last member the C# declares, so that the C# order above it is kept.
- **`SubreasonerCompletion`** gets a port-only `ToString`, as `LogSeverity` has. Only `OnInit`, pending loading, prints it.
- **`ThrowingAction`** is not ported: no non-skipped test in this slice builds one.
- **Owning locals in specs.** Where a C# test reads a local after handing it to its owner, the C++ names the `std::unique_ptr` `owned<Name>` and binds the C# name to the object as a reference, so every read keeps the C# name, as the pilot's `ConsiderationAndActionOptionSpec` does with `ownedAssembled`. Fixture fields keep the pilot's pattern of a plain pointer taken from the local before the move.
- **`static readonly Seconds`** fields of a spec fixture (`PartOfTheDuration`, `PastTheDuration`) are `static inline const` members, as the pilot's `AllocationSpec` writes `OneCycleTime`. Their initializers call a constructor and read no other file's static.

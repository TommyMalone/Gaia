# Comments reworded or dropped: lreason

Rows in the form of `cpp/PORTING_COMMENTS.md`, for the lead to merge there. The fixed forms described in
`factories_calls.md` (`// Port only: StaticFields, ...`, `// Port only: the shared StaticFields.`,
`// Port only: the local the C# declares inside the call as out ...`, `// Port: the child's creation data is a named
local, ...`, `// Port: the builder is moved out of the chain, ...`) are not listed. A `cref` that follows a renamed member
(`FactorySet.Root` to `FactorySet.GetRoot` in `Brain.Description`'s summary) is not listed, as the list's header says.
No C# comment in the slice was reworded or dropped; the rows below are additions.

## Reworded

| File | Member | C# text | C++ text | Why |
| --- | --- | --- | --- | --- |
| Brains/Brain | `SetBlackboard` (the internal setter of `Blackboard`) | (the property's summary and remarks) | The property's summary, then "<remarks>Port: the brain shares the blackboard with whoever handed it over, such as the brain it replaces, so it lives while either holds it.</remarks>" | A setter repeats its property's summary only, and an ownership sentence follows as a Port remark. |
| Brains/Brain | `Init` | (doc comment only) | The doc comment unchanged, then a line "// Port: Init also keeps in the brain a share of the creation data's default time and random sources, so a component loaded with either reads it for as long as the brain lives." | The C++ keeps the sources alive, which the C# collector does. |

# Comments reworded or dropped: factories

Rows in the form of `cpp/PORTING_COMMENTS.md`, for the lead to merge there. A `cref` to a C# property that points at its getter in C++ (`AttributeDescription.Choices` to `GetChoices`, `VariableKind` to `GetVariableKind`, `Brain.Blackboard` to `GetBlackboard`, `WeightFunction` to `GetWeightFunction`) is the brief's rule and is not listed one by one. The fixed forms (`// Port only: GetTypeName, ...`, `// Port only: StaticFields, ...`, `// Port only: the shared StaticFields.`, `// Port: final, ...`, `// Port: the child's creation data is a named local, ...`, `// Port only: the local the C# declares inside the call as out ...`, the enum tables, `// Pending loading:` lines) are described in `factories_calls.md` and not listed here.

## Reworded

| File | Member | C# text | C++ text | Why |
| --- | --- | --- | --- | --- |
| Factories/DescriptionBuilder | class remarks, first paragraph | "C# runs a class's static field initializers in the order they are written, so every field made through or added to the builder above the description is in it. The component's Init reads each name through its field, such as CircleRegion's RadiusAttribute.Name, ..." | "C++ initializes the members of a component's StaticFields in the order they are written, so every field made through or added to the builder above the description is in it. The component's Init reads each name through its field, such as CircleRegion's RadiusAttribute().GetName(), ..." | The fields are StaticFields members reached through a function of the same name. |
| Factories/DescriptionBuilder | `RefuseWhenBuilt` | (summary and exception tag only) | Adds "<returns>Port: true when the call was refused, so the caller returns where the C# throws.</returns>" | The C++ returns a `bool` where the C# throws. |
| Factories/AiCreationData | constructor | (no remarks) | Adds "Port: the caller keeps the node and the factories alive for as long as the data is read." | Ownership rule: the data holds the two by pointer. |
| Factories/AiCreationData | `SetLogSink` | (no remarks) | Adds "Port: the game owns the sink, and keeps it alive longer than what is built from the data." | Ownership rule. |
| Factories/AiCreationData | `SetTimeSource`, `SetRandomSource` | (no remarks) | Adds "Port: the game owns the source, and keeps it alive longer than what is built from the data." | Ownership rule. |
| Factories/AiCreationData | `SetWorldBlackboard` | (no remarks) | Adds "Port: the game owns the blackboard, and keeps it alive longer than what is built from the data." | Ownership rule. |
| Factories/AiCreationData | `SetSelf` | (no remarks) | Adds "Port: the game owns the actor, and keeps it alive longer than what is built from the data." | Ownership rule. |
| Considerations/WeightedConsiderationBase | `TryLoadWeightFunction` remarks | "...would otherwise load clean and throw on the decision path the first time the option is evaluated." | "...would otherwise load clean and assert on the decision path the first time the option is evaluated." | The C++ asserts where the C# throws. |
| Options/OptionBase | `WarnWhenFixedValuesCannotSelect`, comment in the loop | "Stryker disable once all : a mutant of a pattern whose variable is used after the if does not compile" | "In the C#, a Stryker directive stands here, turning off a mutant of a pattern whose variable is used after the if, which does not compile. Stryker does not run on the C++." | As `EnumerationTable.inl` words its Stryker line. |
| Tests Helpers/LoadableComponent | `ReceivedCreationData` | (summary only) | Adds "Port: the address of the data Init was handed, which the caller keeps." | The C++ keeps a pointer. |
| Tests Helpers/LoadingSpecHelpers | `ParseForLoad` | (summary only) | Adds "Port: the creation data is LoadedSnippet's CreationData. A snippet the reader refuses is a spec mistake, as in the C#, where the null root fails at once." | The helper returns the data with what it points at. |

## Exception tags

Each keeps its words and points its `cref` at `GAIA_ASSERT`, as the C++ asserts where the C# throws.

| File | Member | C# exception |
| --- | --- | --- |
| Factories/AttributeDescription | the private constructor, `Required`, `Optional`, `Enumeration<TEnum>`, `Enumeration` (choices), `VariableName`: "The spelling does not spell the name." | `ArgumentException` |
| Factories/AttributeDescription | `Enumeration<TEnum>`: "The enumeration carries the Flags attribute, has no members, or has two member names that differ only in casing." | `ArgumentException` |
| Factories/SlotDescription | all three constructors: "The spelling does not spell the name." | `ArgumentException` |
| Factories/DescriptionBuilder | `Required`, `Optional`, `Enumeration<TEnum>`, `VariableName`, both `Slot`, the three `Add`, both `Record`, `RefuseWhenBuilt`: "The description has been built." | `InvalidOperationException` |
| Factories/DescriptionBuilder | `Enumeration<TEnum>`: the Flags, no members, casing text above | `ArgumentException` |
| Factories/DescriptionBuilder | `Build`: "The description has already been built." | `InvalidOperationException` |
| Factories/FactorySet | `Factory`: "The value names no conceptual abstraction." | `ArgumentOutOfRangeException` |

## Comments the names script reports that are not rewordings

- `Factories/AttributeDescription` "member only in C++: `AttributeDescription`" and `Factories/ComponentFactory` "`_creators` only in C#", "`unique_ptr`, `Report` only in C++", `Factories/DescriptionBuilder` "`Record` only in C++": the script misreads statements in the `.inl` files as members, as it does for `EnumerationTable.inl`. The members are in the same order as the C#.
- `Factories/SlotDescription` and `Factories/DescriptionBuilder` "parameter `inline` ... is not in its C++ twin": the parameter is `inline_`, since `inline` is a C++ keyword, with a `// Port:` line.

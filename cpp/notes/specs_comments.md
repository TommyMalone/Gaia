# Comments reworded or dropped: specifications

Rows for `cpp/PORTING_COMMENTS.md`, from the specifications slice.

| File | Member | C# text | C++ text | Why |
| --- | --- | --- | --- | --- |
| Specifications/EnumerationTable | `JoinNames` comment | "Stryker disable once Arithmetic : a mutant of text joined with + does not compile" | "In the C#, a Stryker directive stands here, turning off a mutant of text joined with +, which does not compile. Stryker does not run on the C++." | The directive is for the C# mutation tester, as in the pilot's `DataStoreBase.ReportAnyTypeMismatch`. |
| Services/Log/LogSeverity, DataStores/DataStoreValueType, Actions/SubreasonerCompletion, Considerations/RankOperator, Considerations/BooleanOperator | `<Enum>Names`, `DescribeEnumeration` | (no member) | Port-only members, each with its own `// Port only:` comment. | C++ cannot list an enum's names or read its type by reflection. |

## Exception tags

| File | Member | C# `cref` |
| --- | --- | --- |
| Specifications/EnumerationTable | `Readable` | `ArgumentException` |

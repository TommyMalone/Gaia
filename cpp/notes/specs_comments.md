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
| Specifications/XmlSpecificationReader | class summary | "the one place in the assembly that reads a concrete format" | "the one place in the library that reads a concrete format" | The C++ has no assembly. |
| Specifications/XmlSpecificationReader | class remarks | (no text) | A last `<para>` beginning "Port:", on UTF-8 text, pugixml and the line .NET names. | Says how the port reads the text. |
| Specifications/XmlSpecificationReader | constructor | (no remarks) | "Port: the game owns the sink, and keeps it alive for as long as the reader or a node it built may report." | The ownership sentence the brief asks for. |
| Specifications/XmlSpecificationWriter | `Write(root, lineByNode)` | (no remarks) | "Port: the map is keyed by each node's address, which stays the node's for as long as the tree holds it." | The C# dictionary is keyed by reference. |
| Specifications/SpecificationNode | class remarks | (no text) | A `<para>` beginning "Port:", on the `std::shared_ptr` ownership of a tree. | Says how the port holds a tree. |
| Tests/Specifications/XmlSpecificationReaderSpec | `RefusesAnElementThatCarriesOneNameInTwoSpellings`, `ReportsADocumentWithNoRootElementUsingTheParsersMessageAndNoLine` | `// @formatter:off` and `// @formatter:on` around the `[TestCase]` attributes | The same lines around the rows, inside the test | The rows are inside the C++ test, so the formatter directives move with them; the names audit lists them as moved. |
| Tests/Specifications/XmlSpecificationWriterSpec | `BuildAttempts` | (no remarks) | "Port: a function holding the list as a local static, under the start-up rule. A member asserts where the C# throws." | The start-up rule, and asserts for exceptions. |

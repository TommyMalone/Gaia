# Comments reworded or dropped: considerations

Rows for `cpp/PORTING_COMMENTS.md`, from the considerations slice.

| File | Member | C# text | C++ text | Why |
| --- | --- | --- | --- | --- |
| Considerations/RankOperator, Considerations/BooleanOperator | `<Enum>Names`, `ToString` | (no member) | Port-only members, each with its own `// Port only:` comment. | C++ cannot list an enum's names; the table is the one place a new value is added. |

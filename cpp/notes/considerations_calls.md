# Calls made: considerations

Entries for "Calls made" in `cpp/PORTING.md`, from the considerations slice.

### Considerations

- **Enum tables.** Each enum this slice ports (`RankOperator`, `BooleanOperator`) declares its names once, beside the enum and its `ToString`, as `inline constexpr std::array<Porting::EnumerationEntry<TEnum>, N> <Enum>Names` in declaration order, and `ToString` walks that table, giving the empty text for a value outside it as the pilot's enums do. `Porting::EnumerationEntry<TEnum>` is a header-only aggregate, `{ TEnum Value; std::string_view Name; }`, in `cpp/Gaia.Core/Porting/EnumerationEntry.h`, the form the lead's `Specifications/EnumerationTable` reads. Neither enum is `[Flags]`, so neither has an `<Enum>IsFlags` constant. The pilot's `LogSeverity` and `DataStoreValueType` keep their `switch` until their own owners move them to tables.
- **`IntVariableConsideration` and `StringVariableConsideration`** are ported as the bool and float ones are, with the C# `out` local declared before the call under a `// Port only:` line, and the loading `Description` left as a `// Pending loading: Description.` line.

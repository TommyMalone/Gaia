# Calls made: specifications

Entries for "Calls made" in `cpp/PORTING.md`, from the specifications slice (`Gaia.Core/Specifications/`, its specs, the
host spec program, and their items in the values check).

### Enumerations

- **What C# reflection tells about an enum** is answered by a port-only hook beside each enum's table of names,
  `constexpr Porting::EnumerationDefinition<E, N> DescribeEnumeration(E) { return {"<C# name>", <IsFlags>, <E>Names}; }`,
  which `EnumerationTable` finds by argument-dependent lookup on `TEnum{}`, as C# finds the type through `typeof`.
  `EnumerationDefinition` (in `Porting/EnumerationEntry.h`) holds the C# type name, whether the enum carries `[Flags]`,
  and the entries in declaration order. So `[Flags]` is the `true` in the hook. `LogSeverity`, `DataStoreValueType` and
  `SubreasonerCompletion` gain the `<E>Names` table the brief asks for, and their `ToString` now walks it, as
  `RankOperator`'s does; all five ported enums have the hook.
- **`Enum.GetNames` and `Enum.GetValues`** become `Porting::GetEnumNames` and `Porting::GetEnumValues` (in
  `Porting/EnumerationNames.h/.inl`), which order the table as .NET 10 does: values read as the unsigned type of the
  enum's width, left in declared order when already in order (`EnumInfo` skips the sort), and otherwise sorted by
  `Porting::ArraySort`, a step-for-step port of `ArraySortHelper<TKey, TValue>`'s introspective sort, so members that
  share a value come out where .NET puts them, which is declared order for 16 members or fewer and can be another order
  beyond that (an F# probe of 20 members, 18 sharing one value, gave `T D R Q P O N M L K J I H G F E C B S A`, and the
  port gives the same). The values check holds `ArraySort` to `Array.Sort` and the names of every library enum to
  `Enum.GetNames`.
- **`EnumerationTable.Shared`** is a function holding the table as a local static (the `static readonly` rule).
  `Readable()` asserts with the problem's text where C# throws, then returns the shared table anyway.
- **`EnumerationTable.FindProblem(Type type, ...)`** takes the definition as `type`, since the definition holds the two
  things the C# reads from the `Type`: its name and the Flags attribute.
- **Generic specs.** A `[TestCase(..., TypeArgs = ...)]` test becomes a template function of the test's name, holding
  its body, and a `TEST_CASE` that calls it once for each row, with the row's type and arguments, in row order. The test
  enums a C# fixture nests are declared in a helper namespace above the suite, each with its table and hook.

### Reading values from text

- **`ValueParsing`** is a class of static functions over `std::string_view`, each one call per C# call:
  `Porting::EqualsOrdinalIgnoreCase` for `string.Equals(..., OrdinalIgnoreCase)`, `Porting::TryParseInvariantInt` and
  `TryParseInvariantFloat` for `int.TryParse` and `float.TryParse` in the invariant culture, and `Porting::TrimWhiteSpace`
  for `string.Trim()`. A `float[] parts` is a `float parts[N]` handed to `TryParseTuple` as a `std::span<float>`.
- **`string.Split(',')`** is a port-only `Split` in `ValueParsing.cpp` that cuts the UTF-8 text at every comma byte and
  keeps every piece, empty ones included, as .NET does. A comma byte is never part of a longer UTF-8 sequence, and a
  malformed sequence reads in .NET as U+FFFD, never a comma, so the pieces are the ones .NET cuts. Byte length and code
  unit length agree for the parenthesis test, since both ends are ASCII. The values check reads tuples, vectors and
  rotations both ways.

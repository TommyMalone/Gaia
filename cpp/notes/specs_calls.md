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

### Specification nodes

- **A node is held by `std::shared_ptr<SpecificationNode>`.** A tree is edited as the C# edits it: a child removed from
  its parent lives on in the caller's hand and can be put back, which one owner cannot express. `AddChild` and
  `InsertChild` take a `std::shared_ptr`, `GetChildren` hands back the list of them, and `RemoveChild` takes the child by
  reference and finds it by address, as `List.IndexOf` finds a reference. A child names its parent with a plain pointer,
  `GetParent()`; the parent's destructor clears it in every child still held elsewhere, since in C# the child would keep
  the parent alive. `RemoveChild` holds the child until its parent is cleared, in case the parent held the last reference.
  A node is neither copied nor moved.
- **A nullable string answer becomes `std::optional<std::string>`** (`NameProblem`, `TextProblem`, `CommentProblem`,
  `EnumerationTable.Problem`), since the answers are built rather than held.
- **The throwing members** assert with the C# exception's text and then leave the node unchanged. `RequireAttributeName`
  answers a `std::optional<AiString>` and `RequireValue` and `RequireComment` a `bool`, which is false after the assert, so
  the caller returns where the C# throws. An `ArgumentOutOfRangeException`'s message is the text the C# passes, without
  the parameter and value .NET appends, as the pilot's `ArgumentException`s are. The constructors assert and then keep the
  name and type as given, where the C# makes no node: a tree holding a refused name writes text the reader refuses.
  `InsertChild` with a null child, which the C# fails on with a `NullReferenceException` at `child.Parent`, asserts and
  adds nothing. `AttributeTextAt` and `AttributeNameAt` outside the attributes assert, where the C# list indexer throws,
  and give empty text and the empty name.
- **A built node logs through a shared static `TraceLogSink`**, `SpecificationNode::DefaultLogSink`, as the pilot's
  defaults do. `TypeAttribute` is a function holding the `AiString` as a local static.
- **`_attributes.TryGetValue`** is a port-only `TryGetText` that hands back a `std::string_view` of the text the map holds
  rather than a copy, so a read allocates nothing, as the C# hands back a reference. `TryParseEnumeration` copies the
  matched name into a local `std::string`, as `TryMatchChoice`'s out parameter is a `std::string`; a name longer than the
  library's short-string buffer (15 bytes in libstdc++) allocates once per read, which a C# read does not. Every name the
  library's enums and the specs read is shorter.
- **`XmlConvert.IsStartNCNameChar`, `IsNCNameChar`, `IsXmlChar` and `IsXmlSurrogatePair`** are `Porting/XmlCharacters`,
  over the UTF-16 code units `Porting::Utf16Reader` reads from the UTF-8. The two name classes are tables of ranges read
  from .NET 10 itself for every code unit, which are XML 1.0's fourth-edition letters and name characters, and the values
  check compares all four functions with .NET for every code unit. `NameProblem` walks the reader as the C# indexes the
  string. `TextProblem` reads the text into a `std::u16string` first, since the C# looks one unit ahead.
- **Text that is not well-formed UTF-8.** A C# string can hold a lone surrogate, which no XML document can carry, and
  the node refuses it. Its C++ form is UTF-8 that is not well formed (a surrogate encoded on its own, `ED A0 80`, among
  others), which `Utf16Reader` reads as U+FFFD, a character XML carries. So `TextProblem` refuses it first, port only, with
  "holds bytes that are not UTF-8, which XML cannot carry", through `Porting::FindIllFormedUtf8`; a name is refused anyway,
  since U+FFFD is no name character. The specs' rows with a lone surrogate pass the surrogate's three-byte encoding.
- **`{(int)character:X4}`** is `Porting::FormatInvariantHex(value, 4)`, upper-case hexadecimal padded with zeros, which
  the values check compares with `ToString("X4")` for every code unit. It is not a float or double, so the number-text
  rule does not reach it.

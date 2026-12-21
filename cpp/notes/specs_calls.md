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
  check (`xml_characters`) compares the three classes with .NET for every code unit, and `IsXmlSurrogatePair` for every
  pair of fifteen code units at the surrogate ranges' edges and a thousand random pairs. `NameProblem` walks the reader as the C# indexes the
  string. `TextProblem` reads the text into a `std::u16string` first, since the C# looks one unit ahead.
- **Text that is not well-formed UTF-8.** A C# string can hold a lone surrogate, which no XML document can carry, and
  the node refuses it. Its C++ form is UTF-8 that is not well formed (a surrogate encoded on its own, `ED A0 80`, among
  others), which `Utf16Reader` reads as U+FFFD, a character XML carries. So `TextProblem` refuses it first, port only, with
  "holds bytes that are not UTF-8, which XML cannot carry", through `Porting::FindIllFormedUtf8`; a name is refused anyway,
  since U+FFFD is no name character. The specs' rows with a lone surrogate pass the surrogate's three-byte encoding.
  The values check (`utf8_valid`) compares `FindIllFormedUtf8` with the offset `Utf8.ToUtf16` reports when told not to
  replace what it cannot read, for every two bytes, three and four bytes after every lead byte, and random bytes.
- **`{(int)character:X4}`** is `Porting::FormatInvariantHex(value, 4)`, upper-case hexadecimal padded with zeros, which
  the values check compares with `ToString("X4")` for every code unit. It is not a float or double, so the number-text
  rule does not reach it.

### XML (record first: third-party code in the library)

- **pugixml 1.16 is vendored** under `cpp/third_party/pugixml/` (`pugixml.hpp`, `pugixml.cpp`, `pugiconfig.hpp`
  unchanged, and its MIT `LICENSE.md`), fetched from the project's v1.16 tag. `cpp/CMakeLists.txt` builds it as its own
  static target `pugixml`, with warnings off (`-w`, `/W3` on MSVC), `-ffp-contract=off -fno-fast-math`, the sanitizer
  flags when `GAIA_SANITIZE` is on, and `PUGIXML_NO_EXCEPTIONS` as a public define, and links it PRIVATE into `GaiaCore`
  and `GaiaCoreNoExceptions`. Only `XmlSpecificationReader.cpp` includes it; no header does. The writer needs no parser,
  as the C# writer builds its text with a `StringBuilder`.
- **`XDocument.Parse`** is a port-only `XDocument` struct, declared in the reader's header and defined in its source,
  that holds pugixml's tree, the text, and where each line starts, and `XNode` wraps one `pugi::xml_node` with the members
  the C# reads from an `XElement`, `XComment`, `XText` or `XDocumentType`. A type test `child is XElement childElement`
  is `const XNode* childElement = child.AsElement()`, as the library's other `As` members are. pugixml parses with
  `parse_fragment` (so text with no root element still parses, and the reader reports "No document element found" at
  line 0 as .NET reports its own sentence) plus comments, processing instructions, the declaration, the document type,
  CDATA, escapes, end-of-line normalization and attribute white space conversion.
- **What .NET refuses and pugixml takes** is refused by port-only checks in the reader's source, each at the offset .NET
  names, so the report has the same line. The earliest error by .NET's reading order wins (`EarliestError`). The checks:
  characters XML cannot hold and malformed UTF-8; a byte order mark in the text (the C# string is already decoded, so a
  BOM is a character .NET refuses at offset 0); the XML declaration's grammar, placement and values (version starting
  "1.0", any encoding text, standalone exactly yes or no, refused at the name or the bad character); a document type's
  whole grammar, read by a port-only `DocumentTypeChecker` (element, attribute-list, entity and notation declarations,
  comments and processing instructions in the internal subset, PubidChar in a public identifier, no `#` in a system
  literal after SYSTEM, DTD names that may start with a colon, parameter entity references, recursive and undeclared
  entity references, and `<` or `]]>` in an entity value where its reference stands); a second document type or one after
  the root; names by .NET's rules (no colon in a processing instruction's target, one prefix in an element or attribute
  name); undeclared prefixes; a repeated attribute after prefix resolution; the reserved `xml` and `xmlns` prefixes and
  namespaces; `xml:space` other than default or preserve; `--` in a comment and a comment ending in `-`; `]]>` in text;
  text, CDATA or references outside the root; and missing white space between attributes.
- **Where pugixml stops and .NET reports another place** (an element, comment, CDATA section, processing instruction or
  attribute value the text never closes, a start tag left open, an end tag left unfinished), the reader maps pugixml's
  status and offset to the offset .NET names: `OffsetOfParseFailure`, `OffsetOfOpenStartTag` and `OffsetOfUnclosedEnd`.
  A document type pugixml refuses is read again by `DocumentTypeChecker` from its start, and the checker's offset is used.
- **Line numbers** count CR LF, a lone CR and LF as one line end each, as .NET does. Two .NET quirks are kept: .NET does
  not count a line break directly after `<!DOCTYPE`, so every later line is one lower, and .NET names a document type by
  the line of the last processing instruction in its internal subset when it holds one. The values check
  (`xml_read`, about 175 hand-written documents and 6000 random ones) compares accepted or refused, the line, Gaia's words
  and the tree with .NET; it passes in full, and so did two runs of 100000 random documents, under the committed seeds
  and under two others, while the checks were written.
- **The report** keeps Gaia's words, "Line N, the document could not be parsed.", and puts pugixml's description (or the
  port's own, such as "Invalid character" or "No document element found") where .NET's sentence stands.
- **The catch in `TryRead`** (`ArgumentException` from a node's members) is a port-only `_buildProblem`: before each call
  the C# makes inside the try, the reader asks `SpecificationNode::NameProblem`, `TextProblem` or `CommentProblem` (made
  reachable by a `friend` declaration in `SpecificationNode`), and on a problem records the message the member would
  throw, unwinds the build, and reports "The document could not be built. <message>", as the catch does. The message
  lacks the " (Parameter 'x')" .NET appends to an `ArgumentException`, as the pilot's messages do.
- **`XmlSpecificationReader()`** is a port-only default constructor standing for the C# `logSink = null` default, which
  reports to a shared static `TraceLogSink`, `DefaultLogSink`. The game owns a sink it passes, as the pilot's rule says.
- **`SpecificationNode::IsTypeName`** builds the `Type` name before the name it is asked about, so the string table meets
  `Type` first, as the C# does through its static field; the values check's corpus uses names no spec uses, since the
  table keeps the casing a name was first met in and every spec in the program shares it.
- **`XmlSpecificationWriter::Write(root, lineByNode)`** fills a `std::unordered_map<const SpecificationNode*, int>&`, the
  C# `out IReadOnlyDictionary<SpecificationNode, int>`, keyed by address as the C# dictionary is keyed by reference.
- **The writer's output** is compared with .NET's in the values check (`xml_write`) as text; the writer prints no number
  of its own, only attribute text, so the number-text rule does not reach it.

### Specs

- **The reader's and writer's sweeps** run the 18 shapes, or the 8 build attempts, for all 65536 UTF-16 code units one
  after another, where the C# uses `Parallel.For`. A code unit is put into a shape as its UTF-8, a lone surrogate in its
  own three-byte form (the port's spelling of a C# string holding one, see "Text that is not well-formed UTF-8"), and
  `{x}` as `FormatInvariantHex(unit, 1)`. A member asserts where the C# throws, so the reader's sweep counts a failed
  assert as the exception it reports, and the writer's member sweep counts an attempt that fails an assert as one the C#
  catch returns from. The three sweeps take about 50 seconds in a debug build. doctest has no categories, so
  `SweepCategory` is kept as a constant, and a run leaves the sweeps out with
  `--test-case-exclude=*WhateverCharacter*,*EveryDocument*,*EveryTree*`.
- **`XmlSpecificationReaderSpec`'s fixture** is declared in `Specifications/XmlSpecificationReaderSpec.h`, a port-only
  header, because `XmlSpecificationWriterSpec` reads its `SweepCategory` and `SweepShapes`, as the C# reads the fixture's
  internal members. The header also holds the port-only `Replace` (`string.Replace`) and `CharacterToString`
  (`char.ToString()`), which both sweeps and `SpecificationNodeSpec` use.
- **The two tests that compare .NET's sentence** (`ReportsAMalformedDocumentAndYieldsNoTree` and
  `ReportsADocumentWithNoRootElementUsingTheParsersMessageAndNoLine`) check that the one entry starts with Gaia's words,
  as the brief says. Each first parses the text with `XDocument.Parse` to hold the exception and checks its line (1, and
  0); with no XDocument in the port, that assertion and its local `thrown` are left out, with a `// Port:` note.
- **`guard.xml` and `sniper.xml`** are read in place by a port-only `Helpers/IntegrationFiles` (`PathOf`, the C#
  `Path.Combine`, and `ReadAllText`, which drops a UTF-8 byte order mark as `File.ReadAllText` does), through the
  directory the build defines as `GAIA_INTEGRATION_DIRECTORY`. `ReplaceLineEndings` is a port-only fixture member of
  `XmlSpecificationWriterSpec` that turns CR LF, CR, LF, form feed, U+0085, U+2028 and U+2029 into the text given, as
  .NET's does.
- **Generic `[TestCase(TypeArgs = ...)]` tests** (`EnumerationTableSpec`'s two, `SpecificationNodeSpec`'s
  `RefusesAnEnumerationAFileCannotNameMemberByMember`) keep their assertions in the test body: each row holds pointers to
  port-only template functions that make the generic calls for the row's type (`Build<TEnum>`, `ReadEnumerationAs<TEnum>`
  and kin, `TypeNameOf<TEnum>`, which reads `typeof(TEnum).Name` from the enum's `DescribeEnumeration`), and one loop over
  the rows makes the checks. This replaces the template test bodies of the first commit, which the counter could not see.
- **A C# `out _` discard** is a local declared just before the call and value-initialized (`float height{};`), so the
  counter sees no literal the C# lacks.
- **A C# string holding a character above U+FFFF** (`"a\uD801\uDC00b"`) is written `"a\U00010400b"`, the same UTF-8.
  The counter reads the C# escapes as two lone surrogates and does not read `\U`, so it lists these literals as a
  difference.
- **Multi-line C# raw string literals** are written as adjacent C++ literals with `\n`, line by line with the same
  indentation. The counter collapses the C# literal's white space and does not join adjacent C++ literals, so it lists
  each as a difference though the texts are equal.

### The host spec program

- **`GaiaCoreHostSpecs`** is a second executable in `cpp/CMakeLists.txt`, built from every `.cpp` under
  `cpp/Gaia.Core.HostSpecs/` with the same warning, floating-point and sanitizer flags (`gaia_set_flags`), doctest, and
  `GAIA_INTEGRATION_DIRECTORY` for the specs that will load `guard.xml` and `sniper.xml`. It links `GaiaCore` and sees only
  the library's headers and its own folder, and it is registered with CTest beside `GaiaCoreTests`.
- **Its own `Main.cpp` and `Helpers/AssertRecorder`** install a counting handler through the public
  `Porting::SetAssertHandler`, as a game would route asserts, and define `CHECK_ASSERTS` the way the test program does.
  The test program's helper is not shared, so the host program stays apart from it as the C# project is.
- **`ListLogSink`** keeps `Entries` as `GetEntries()` and `Errors` as `GetErrors()`, which builds its list on each call as
  the C# getter does, and matches the severity's name through `Services::Log::ToString(LogSeverity::Error)`, the C#
  `nameof(LogSeverity.Error)`.
- **`SpecificationNodeHostSpec`** calls only public members. The names audit flags `SpecificationNode("gaia:Option")`,
  since the internal constructor shares the name; the call has one argument, so it is the public constructor.
  `WrittenOption.ReplaceLineEndings("\n")` is a port-only fixture member for CR LF, CR and LF, since the C# literal holds
  the line ends of its source file and the C++ literal holds line feeds. `ReadsAGamesOwnEnumerationThroughEitherTier`
  builds an `AttributeDescription` and is ported by the factories slice; its `Stance` enumeration is declared with its table and hook,
  as a game would declare its own.

### The values check

- **Seven items** cover what the slice stands in for, written by `cpp/Reference/DotNetValues/SpecificationValues.cs` and
  read by the tests at the end of `ValuesSpec.cpp`, each with its own seed (203 to 208), so no other golden file changed:
  `xml_characters`, `utf8_valid`, `format_hex` ("X4" and "X" for every code unit, and every count from 0 to 10 for the
  int range's edges and random ints, negative ones included), `array_sort`, `enum_names`, `parse_tuple` and
  `match_choice`. The reader and writer have `xml_read` and `xml_write` from step 4. `TextValues.ByteTokens` became
  `internal` so `utf8_valid` draws its random bytes from the same list as `utf8_decode`.
- **`parse_float`, `parse_int` and `parse_bool`** now compute through `ValueParsing::TryParseFloat`, `TryParseInt` and
  `TryParseBool`, as their C# half does, rather than through the `Porting` functions under them, so the check covers
  `ValueParsing` itself. `parse_bool` no longer restates the rule in the spec.
- **`array_sort`** holds `Porting::ArraySort` to `Array.Sort(uint[], int[])`, written as the items' order: sorted,
  reversed, equal, pipe, saw and paired lists at the lengths the sort switches at, a thousand random lists drawn from
  narrow ranges so most keys repeat, and four lists that reach the heap sort past the depth limit, which no random list
  does. Those four were found by playing McIlroy's quicksort adversary against the port's sort, leaving the keys it never
  had to decide equal (or in three values), so the heap sort orders equal keys and its steps show in the items' order.
- **`enum_names`** gives `Enum.GetNames`, `Enum.GetValues` and `EnumerationTable.Build` (names, values, `Expected`,
  `Problem`) for the five library enums, and `ToString` of each of their values; and the same, without `ToString`, for
  nine enums the C# file and `ValuesSpec.cpp` both declare, to reach every rule: values out of order, an alias, negative
  values, the int range's edges, a `long` and an `sbyte` underlying type, twenty members eighteen of which share a value,
  `[Flags]`, no members, names that differ only in casing, one member and two.
- **`ToString` of a value no member has** is not compared. .NET prints the number; the port's `ToString` returns empty
  text, as it did before this slice gave it its table, and the library never prints such a value. Making it print the
  number would be number text the rules leave to `std::to_chars`, for a case that does not arise.
- **`match_choice` lists three lines under the recorded limit** on capitals beyond Latin-1: `hand.32.2`, `random.1129`
  and `random.1893`, each U+0178 against the list that spells the choice U+00FF, where .NET matches and the port does
  not. They may differ only that way. This is the limit `equals_ignore_case` already records, reached through
  `TryMatchChoice`; nothing new is loosened.

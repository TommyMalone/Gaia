# Spec table: specifications

Rows for the spec table in `cpp/PORTING.md`, from the specifications slice. Counts are of `[Test]` methods in the C#
file and `TEST_CASE`s in its C++ twin.

| Spec file | C# tests | C++ tests | Skipped, with the reason |
| --- | ---: | ---: | --- |
| Specifications/EnumerationTableSpec | 2 | 2 | None |
| Specifications/ValueParsingSpec | 8 | 8 | None |
| Specifications/SpecificationNodeSpec | 43 | 42 | `ReadsEveryChoiceItsDescriptionLists`: pending loading, builds an AttributeDescription<br>`RefusesAnEnumerationAFileCannotNameMemberByMember` is ported, with its third assertion, on `AttributeDescription.Enumeration`, pending loading |
| Specifications/XmlSpecificationReaderSpec | 26 | 26 | None |
| Specifications/XmlSpecificationWriterSpec | 19 | 19 | None |
| HostSpecs/SpecificationNodeHostSpec | 9 | 8 | `ReadsAGamesOwnEnumerationThroughEitherTier`: pending loading, builds an AttributeDescription |

### Differences the audit reports, explained

- **`XmlSpecificationReaderSpec.ReportsAMalformedDocumentAndYieldsNoTree` and
  `ReportsADocumentWithNoRootElementUsingTheParsersMessageAndNoLine`** check that the entry starts with Gaia's words, not
  .NET's sentence after them, as the brief says for a spec that checks .NET's sentence. Each also leaves out the C#'s
  first assertion, that `XDocument.Parse` itself throws at line 1 (and at line 0), with its local `thrown`, since the
  port has no XDocument; the line is checked in Gaia's words instead. So each has 4 assertions where the C# has 5.
- **`SpecificationNodeSpec.SaysThatAColonIsRefusedBecauseNoNamespaceIsRead`, `RefusesAChildIndexOutsideItsChildren`,
  `RefusesAnAttributeIndexOutsideItsAttributes` and `RefusesAnEnumerationAFileCannotNameMemberByMember`** check the
  assert's message in a second statement after `CHECK_ASSERTS`, where the C# checks the exception's message in the same
  `Throws...With.Message.Contains`, so each has one assertion more than the C#.
- **Literals only in one side** in these files are the spellings the counter cannot compare: multi-line raw C# strings
  against adjacent C++ literals, `\uD801\uDC00` against `\U00010400`, and `ToString("X")` and `:X4` against
  `FormatInvariantHex(unit, 1)` and `(unit, 4)`; the rows of `ReadsAnEnumerationNameInAnyCasing` (`nameof(Pace.Run)`
  against `"Run"`); `"True"` and `"False"`, which the C# writes by interpolating a bool; and the enum tables beside each
  test enum.

### Number text differences

None in these files: no expected value holds number text the C++ writes differently.

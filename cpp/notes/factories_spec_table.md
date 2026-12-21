# Spec table: factories

Rows in the form of PORTING.md's spec table, for the lead to merge there. A `[TestCase]` method counts once.

| Spec file | C# tests | C++ tests | Skipped or pending, with the reason |
| --- | ---: | ---: | --- |
| Factories/AttributeDescriptionSpec | 5 | 5 | None |
| Factories/SlotDescriptionSpec | 1 | 1 | None |
| Factories/DescriptionBuilderSpec | 11 | 11 | None. Two `Is.SameAs` are every field the same (`IsSameAttribute`), since the port copies descriptions |
| Factories/AiCreationDataSpec | 3 | 3 | None. `Is.InstanceOf` on the defaults is an address check against the default sources and, for the log sink, a line seen on `std::clog` |
| Factories/ComponentFactorySpec | 35 | 35 | None. Two `Is.SameAs` on a description are `IsSameDescription`; `() => loadable` hands out a `LoadableStandIn` |
| Factories/DescriptionSpec | 15 | 0 | Not written: every test reads the shipped components' descriptions, which wait for the derived components' loading |
| Factories/FactorySetSpec | 21 | 0 | Not written: left for later by the brief; it needs every registration |
| Factories/GaiaLoaderSpec | 17 | 0 | Not written: `GaiaLoader` is not ported |
| Specifications/SpecificationNodeSpec | 43 | 43 | `ReadsEveryChoiceItsDescriptionLists` and the third assertion of `RefusesAnEnumerationAFileCannotNameMemberByMember` are ported in this slice; no test of the file is pending now |
| HostSpecs/SpecificationNodeHostSpec | 9 | 9 | None. `ReadsAGamesOwnEnumerationThroughEitherTier` is ported in this slice |

Assertion counts match the C# in every ported file (`count_specs.py`). The literals it lists as differing are the multi-line XML snippets written as joined lines, `[^1]` written as `.back()`, `value_or("")` on an optional text, `nameof` written as `ToString(...)` or the literal, and the type names given to `GetTypeName`.

The spec helpers `LoadableComponent`, `UnloadableComponent` and `LoadingSpecHelpers` are ported, with the port-only `SameDescription` helper beside them.

## Number text differences

None. No expected value in the slice holds a number spelled differently.

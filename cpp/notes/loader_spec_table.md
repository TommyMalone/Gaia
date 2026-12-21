# Spec table: the loader (GaiaLoader, its specs and the host specs that load brains)

Rows for the spec table in `cpp/PORTING.md`, replacing the rows of the same files. Counts are of `[Test]` methods in
the C# file and `TEST_CASE`s in its C++ twin.

| Spec file | C# tests | C++ tests | Skipped, with the reason |
| --- | ---: | ---: | --- |
| Factories/GaiaLoaderSpec | 17 | 16 | `SetsItsFaultPolicyOnEveryBrainItLoads`: covers only `FaultPolicy`, not in C++ since the port throws none |
| Factories/FactorySetSpec | 21 | 21 | None |
| Factories/DescriptionSpec | 15 | 15 | None |
| HostSpecs/BrainSwapHostSpec | 1 | 1 | None |
| HostSpecs/LoadedBrainHostSpec | 7 | 7 | None |
| HostSpecs/HandAssembledBrainHostSpec | 5 | 5 | None |

`DescriptionSpec.NamesEveryAttributeTheShippedConfigurationsCarry` holds 2 `[TestCase]` rows (`guard.xml`, `sniper.xml`),
run as a loop in the one C++ test.

With `GAIA_ASSERTS=OFF`, both programs pass: GaiaCoreTests skips 45 tests that expect an assert (933 run), the host spec
program skips 1 (`SpecificationNodeHostSpec.RefusesFromOutsideWhatItRefusesFromInside`, 21 run).

## Number text differences

None. Every number these specs expect inside a message (a line number, a seed) is written the same by `std::to_chars`
and by .NET.

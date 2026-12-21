# Spec table: hostgeo (GameDefinedConsiderationHostSpec and GeometryHostSpec)

Rows for the spec table in `cpp/PORTING.md`, replacing the rows of the same files. Counts are of `[Test]` and
`[TestCase]` methods in the C# file (a `[TestCase]` method counts once) and `TEST_CASE`s in its C++ twin.

| Spec file | C# tests | C++ tests | Skipped, with the reason |
| --- | ---: | ---: | --- |
| HostSpecs/GameDefinedConsiderationHostSpec | 8 | 8 | None |
| HostSpecs/GeometryHostSpec | 30 | 30 | None |

`GeometryHostSpec.HoldsAMillimeterPastItsBoundaryOnAScaledTarget` holds 2 `[TestCase]` rows, run as a loop in the one
C++ test. `count_specs.py` counts 19 assertions on each side for GameDefinedConsiderationHostSpec and 84 for
GeometryHostSpec; the literal differences it lists are the multi-line XML snippets, the interpolated snippet's pieces
and the type names that stand in for `Is.InstanceOf`, as for the other host specs.

## Number text differences

None. No expected value in either spec holds number text. One failure message prints a vector
(`GeometryHostSpec.TurnsAHullAfterItsPlanesAreAdded`, `sample.ToString()`); see the calls file.

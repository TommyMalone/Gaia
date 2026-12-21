# Spec table: regions

Rows in the form of PORTING.md's spec table, for the lead to merge there. A `[TestCase]` method counts once.

| Spec file | C# tests | C++ tests | Skipped or pending, with the reason |
| --- | ---: | ---: | --- |
| Regions/BoundaryToleranceOverDistanceSpec | 6 | 6 | None. `AssertItsBoundaryHolds` leaves the shape's type name out of its three messages, pending `GetTypeName` |
| Regions/BoxRegionSpec | 14 | 11 | Pending loading: `LoadsItsOriginRotationAndExtents` (Init); `RefusesTheCornersItNoLongerTakes` (the factory); `RefusesAZeroScale` (Init) |
| Regions/CapsuleRegionSpec | 14 | 14 | None |
| Regions/CircleRegionSpec | 19 | 15 | Pending loading: `LoadsItsGeometryAndOriginTarget`, `LoadsItsAbsoluteRotation`, `RefusesANodeMissingItsRadius`, `RefusesASecondOriginTarget` (Init) |
| Regions/ConvexHullRegionSpec | 22 | 16 | Pending loading: `LoadsItsPlanesFromPlaneElements`, `LoadsAndSamplesAHullOfExactlyFourPlanes`, `RefusesAHullWithTooFewPlanes`, `RefusesAPlaneWhoseNormalHasNoLength`, `LoadsAWedgeThatFollowsItsTarget`, `LoadsADistanceAsWrittenWhateverTheNormalsLength` (Init) |
| Regions/CylinderRegionSpec | 15 | 13 | Pending loading: `LoadsItsGeometryAndOriginTarget`, `RefusesASecondOriginTarget` (Init) |
| Regions/ExtrudedPolygonRegionSpec | 12 | 12 | None |
| Regions/PolygonRegionSpec | 23 | 21 | Pending loading: `LoadsItsCornersFromCornerElements`, `RefusesAFootprintWithoutArea` (Init) |
| Regions/RectangleRegionSpec | 17 | 14 | Pending loading: `LoadsItsOriginRotationAndExtents`, `LiesOnTheGroundAtTheWorldsOriginByDefault` (Init); `RefusesTheCornersItNoLongerTakes` (the factory) |
| Regions/SectorRegionSpec | 16 | 12 | Pending loading: `LoadsAHalfHeightOfZeroAsTheCylinderDoes`, `LoadsAFieldOfViewThatFollowsItsTarget`, `RefusesAnAngleOutsideItsLimit`, `RefusesARangeAtOrBelowZero` (Init) |
| Regions/SphereRegionSpec | 24 | 18 | Pending loading: `LoadsItsGeometryAndOriginTarget`, `FollowsItsOriginTargetAsItMoves`, `RefusesASecondOriginTarget`, `LoadsItsScaleAndAbsoluteScale`, `RefusesAMalformedScaleFlagOrTarget`, `HoldsAMillimeterPastItsSurfaceAtALoadedScale` (Init) |
| Considerations/DistanceConsiderationSpec | 12 | 9 | Pending loading: `LoadsItsEndsAndWeightFunction`, `RefusesANodeMissingAnEnd`, `RefusesAnIgnoreHeightThatIsNotABoolean` (Init). `ReportsNeutralValuesForAMissingTargetByDefault` gives its second consideration a target and weight function of its own (see `regions_calls.md`) |
| Integration/AllocationSpec | 7 | 8 | None. `AsksARegionThatFollowsATargetWithoutAllocating` and `AsksASectorThatFollowsATargetWithoutAllocating` are ported in this slice; `RunsASteadyGuardCycleWithoutAllocating` is the pilot's test with no C# twin |
| Regions/RegionLoadingSpec | 1 | 0 | Not written: its one test loads every region from a file, so the whole file waits for the loading layer |

## Notes for the audit

- **`SphereRegionSpec`**: `count_specs.py` reports the literals `0` and `1` ×2 only in C++, outside the tests. They are the fixture helper `CountingTarget`'s `int _askCount = 0;` backing field (C#'s `AskCount { get; private set; }` starts at 0 unwritten) and its two `AskCount++`, written `SetAskCount(GetAskCount() + 1)`, as the pilot writes an auto-property's increment.
- **`BoundaryToleranceOverDistanceSpec`**: `count_specs.py` reports, outside the tests, the message pieces `", "`, `", its worst point comes back "` and `", two millimeters out from "` only in C#, and `"its worst point comes back "` and `"two millimeters out from "` only in C++: each C# message starts with the shape's name and a comma, which the C++ leaves out until `GetTypeName` exists. The numbers it reports only in C++ are the sizes of the `std::array` lists (`18` ×4, `12`, `10`, `6` ×2, `5`, `4`, `3`, `2` ×3), which a C# array does not write, and `1000`, the `worst * 1000.0` the C# writes inside an interpolated message, where the script does not read it as a literal, and the C++ writes in a concatenation. No expected value differs.
- **`compare_names_and_comments.py`** reports five fixture members named `readonly` in `BoundaryToleranceOverDistanceSpec` (C# lines 69, 94, 128, 148, 157). They are `BoxWaysOut`, `BallWaysOut`, `FootprintWaysOutAlongItsAxes`, `RectangleWaysOut` and `FootprintWaysOutOfTheSlantedEdge`, whose tuple type `(Vector3 OnTheBoundary, Vector3 Outward)[]` the script does not read; each is in the C++ under its own name. It also reports the local `shape` (see above), and the `Port:` remarks listed in `regions_comments.md`, which have no row in `PORTING_COMMENTS.md` until the lead merges them.
- **`AllocationSpec`**: each region case's `int answersInside = 0;`, declared before the call that fills it as an `out` argument, is a `0` only in C++, as the pilot's `entriesRead` is. Outside the tests, the `0` reported only in C++ rose from ×2 to ×5: the C# `MeasureRegionQueries`'s three zeros were offsetting three of the pilot's port-only guard helpers' zeros while the C++ lacked the helper.

### Number text differences

None. No region spec's expected value holds number text.

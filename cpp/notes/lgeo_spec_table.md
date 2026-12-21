# Spec table: lgeo

Rows in the form of PORTING.md's spec table, for the lead to merge there. A `[TestCase]` method counts once. These rows
replace the rows for the same files in `regions_spec_table.md` (the region specs and `RegionLoadingSpec`) and
`geometry_spec_table.md` (`TargetSpec`), whose pending tests are now ported.

| Spec file | C# tests | C++ tests | Skipped or pending, with the reason |
| --- | ---: | ---: | --- |
| Targets/TargetSpec | 25 | 25 | None |
| Regions/BoxRegionSpec | 14 | 14 | None |
| Regions/CircleRegionSpec | 19 | 19 | None |
| Regions/ConvexHullRegionSpec | 22 | 22 | None |
| Regions/CylinderRegionSpec | 15 | 15 | None |
| Regions/PolygonRegionSpec | 23 | 23 | None |
| Regions/RectangleRegionSpec | 17 | 17 | None |
| Regions/RegionLoadingSpec | 1 | 1 | None |
| Regions/SectorRegionSpec | 16 | 16 | None |
| Regions/SphereRegionSpec | 24 | 24 | None |

Unchanged and already whole: `Regions/BoundaryToleranceOverDistanceSpec` (6), `Regions/CapsuleRegionSpec` (14),
`Regions/ExtrudedPolygonRegionSpec` (12), whose C# has no loading test.

## Notes for the audit

- **`count_specs.py`** reports every assertion count equal for these files. Its literal differences in the newly ported
  tests are of three kinds only: a multi-line snippet the C# writes as one raw string and the C++ as adjacent literals
  joined by `\n`; a long expected message split into adjacent literals, or around a value the C# interpolates
  (`angle`, `range`, `typeName`); and the type names `"PositionTarget"`, `"SelfTarget"` and `"SectorRegion"` that stand in
  for `Is.InstanceOf<...>` and `as SectorRegion`. No expected value differs.
- **`compare_names_and_comments.py`** reports, in this slice's new code, only the Stryker comment in
  `ConvexHullRegion.OnInit`, which `lgeo_comments.md` lists, until the lead merges that row into
  `PORTING_COMMENTS.md`. Every member of the ten regions and three targets is matched.

### Number text differences

None. No expected value in these specs holds float text; the one number a new library message prints is an int
(`MinPlaneCount`, and the line numbers).

# Spec table: geometry

Rows in the form of PORTING.md's spec table, for the lead to merge there. A `[TestCase]` method counts once.

| Spec file | C# tests | C++ tests | Skipped or pending, with the reason |
| --- | ---: | ---: | --- |
| Spatial/PlaneSpec | 6 | 5 | `EqualsTheSamePlaneArrivingBoxed`: covers only Equals(object), and C++ has no common object type to box a value into |
| Spatial/TransformSpec | 14 | 13 | `EqualsTheSameTransformArrivingBoxed`: covers only Equals(object), and C++ has no common object type to box a value into |
| Spatial/Vector2Spec | 6 | 6 | None. The Equals(object) assert inside `HoldsTheEqualityContract` is not made, marked `// Not in C++:` |
| Curves/CurveSpec | 18 | 18 | None |
| WeightFunctions/CurveWeightFunctionSpec | 16 | 8 | Pending loading: `LoadsItsCurvesAndRank`, `LoadsEveryAttributeItsDescriptionNames`, `StraightensACurveMarkedLinear`, `WarnsAboutAMultiplierCurveAuthoredBelowZero`, `RefusesACurveThatRepeatsAnInput` (Init); `RefusesAnAttributeOnAKeyframe`, `RefusesACurveElementWithNoKeyframes`, `RefusesEachMalformedPieceOfACurve` (the factory) |
| Targets/TargetSpec | 25 | 19 | Pending loading: `LoadsAFixedPositionFromItsAttribute`, `LoadsSelfFromTheCreationData`, `LoadsAByNameLookupWithItsStore`, `ReadsTheStoreInAnyCasing`, `RefusesAByNameLookupMissingItsList`, `RefusesAByNameTargetWhoseStoreNamesNeitherBlackboard` (Init). `ReportsTheSamePositionFromBothQuestions` is ported without its message, which names the target's type |

# Spec table: loading for the weight functions (lwf)

Rows for the spec table in `cpp/PORTING.md`, replacing the rows of the same files. Counts are of `[Test]` methods in
the C# file and `TEST_CASE`s in its C++ twin.

| Spec file | C# tests | C++ tests | Skipped, with the reason |
| --- | ---: | ---: | --- |
| WeightFunctions/BooleanWeightFunctionSpec | 5 | 5 | None |
| WeightFunctions/ConstantWeightFunctionSpec | 11 | 11 | None |
| WeightFunctions/CurveWeightFunctionSpec | 16 | 16 | None |
| WeightFunctions/FloatSequenceWeightFunctionSpec | 27 | 27 | None |
| WeightFunctions/StringWeightFunctionSpec | 7 | 7 | None |
| WeightFunctions/WeightFunctionConversionSpec | 1 | 1 | None |
| WeightFunctions/WeightValuesSpec | 9 | 8 | `EqualsTheSameReportArrivingBoxed`: covers only Equals(object), and C++ has no common object type to box a value into |

`CurveWeightFunctionSpec.RefusesEachMalformedPieceOfACurve` holds 8 `[TestCase]` rows, run as a loop in the one C++ test.

## Number text differences

None. Every number these specs expect inside a message is written the same by `std::to_chars` and by .NET.

# Comments reworded: loading for the weight functions (lwf)

Rows for "Reworded" in `cpp/PORTING_COMMENTS.md`, in its form.

| File | Member | C# text | C++ text | Why |
| --- | --- | --- | --- | --- |
| WeightFunctions/FloatSequenceWeightFunction | `TryLoadEntry` remarks | "...so a configuration mistake is reported as a loading error rather than thrown." | "...so a configuration mistake is reported as a loading error rather than asserted." | The C++ asserts where the C# throws, as `WeightFunctionBase`'s `ConvertsBool` remarks say "assert" for "exception". |
| WeightFunctions/FloatSequenceWeightFunction | `TryLoadEntry`, the three comments above the reads of the range, the threshold and the weights | "Stryker disable once all : a mutant of an out variable's condition used after the if does not compile" | "In the C#, a Stryker directive stands here, turning off a mutant of an out variable's condition used after the if, which does not compile. The C++ declares the local before the if, and Stryker does not run on it." | The directive is for the C# mutation tester; worded as the pilot's `DataStoreBase.ReportAnyTypeMismatch` line. |
| Tests WeightFunctions/FloatSequenceWeightFunctionSpec | `RefusesAnEntryThatStartsInsideTheRolledRangeBeforeIt` comment | "...would pass the entry on to AddEntry, which throws." | "...would pass the entry on to AddEntry, which asserts." | The C++ `AddEntry` asserts where the C# throws. |
| Tests WeightFunctions/WeightFunctionConversionSpec | class remarks | "...or loads one that throws on the decision path." | "...or loads one that asserts on the decision path." | The C++ `Calculate` members assert where the C# throws. |
| Tests WeightFunctions/WeightFunctionConversionSpec | `Converts` summary | "Reports whether the calculation returns rather than throwing NotSupportedException." | "Reports whether the calculation returns rather than failing an assert." | The C++ asserts where the C# throws `NotSupportedException`. |

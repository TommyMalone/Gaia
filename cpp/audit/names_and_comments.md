# Members and comments, C# against C++

Written by `cpp/tools/compare_names_and_comments.py`. Members are compared for library files and spec
helpers; spec files' tests are compared by `count_specs.py`. "Allowed" counts the differences the
script's rules accept; "Reported" counts the rest, each listed below.

| File | C# members | Matched | Allowed | C# comment blocks | Matched | Allowed | Reported |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Gaia.Core.Tests/Blackboards/BlackboardSpec | 0 | 0 | 0 | 4 | 4 | 0 | 0 |
| Gaia.Core.Tests/Brains/BrainSpec | 0 | 0 | 0 | 12 | 3 | 9 | 0 |
| Gaia.Core.Tests/Considerations/EntityExistsConsiderationSpec | 0 | 0 | 0 | 5 | 5 | 0 | 0 |
| Gaia.Core.Tests/Considerations/ExecutionHistoryConsiderationSpec | 0 | 0 | 0 | 18 | 14 | 4 | 0 |
| Gaia.Core.Tests/Considerations/TuningConsiderationSpec | 0 | 0 | 0 | 2 | 1 | 1 | 0 |
| Gaia.Core.Tests/Considerations/VariableConsiderationSpec | 0 | 0 | 0 | 7 | 3 | 4 | 0 |
| Gaia.Core.Tests/Considerations/WeightedConsiderationBaseSpec | 0 | 0 | 0 | 2 | 2 | 0 | 0 |
| Gaia.Core.Tests/DataStores/DataStoreBaseSpec | 0 | 0 | 0 | 24 | 23 | 1 | 0 |
| Gaia.Core.Tests/Entities/EntitySpec | 0 | 0 | 0 | 11 | 11 | 0 | 0 |
| Gaia.Core.Tests/Helpers/RecordAction | 15 | 10 | 5 | 12 | 8 | 4 | 0 |
| Gaia.Core.Tests/Helpers/RecordActionFactory | 6 | 6 | 0 | 3 | 3 | 0 | 0 |
| Gaia.Core.Tests/Helpers/RecordingLogSink | 5 | 5 | 0 | 4 | 4 | 0 | 0 |
| Gaia.Core.Tests/Helpers/RecordingWeightFunction | 16 | 15 | 1 | 17 | 15 | 2 | 0 |
| Gaia.Core.Tests/Helpers/StubConsideration | 6 | 5 | 1 | 8 | 6 | 2 | 0 |
| Gaia.Core.Tests/Helpers/StubDataStore | 4 | 4 | 0 | 3 | 3 | 0 | 0 |
| Gaia.Core.Tests/Helpers/StubEntity | 1 | 1 | 0 | 2 | 2 | 0 | 0 |
| Gaia.Core.Tests/Helpers/StubOption | 2 | 1 | 1 | 5 | 3 | 2 | 0 |
| Gaia.Core.Tests/Helpers/StubWeightedConsideration | 7 | 6 | 1 | 8 | 6 | 2 | 0 |
| Gaia.Core.Tests/Integration/AllocationSpec | 0 | 0 | 0 | 8 | 4 | 4 | 0 |
| Gaia.Core.Tests/Integration/GuardSpec | 0 | 0 | 0 | 28 | 28 | 0 | 0 |
| Gaia.Core.Tests/Options/ConsiderationAndActionOptionSpec | 0 | 0 | 0 | 9 | 2 | 7 | 0 |
| Gaia.Core.Tests/Options/OptionBaseSpec | 0 | 0 | 0 | 6 | 6 | 0 | 0 |
| Gaia.Core.Tests/Reasoners/DualUtilityReasonerSpec | 0 | 0 | 0 | 24 | 21 | 3 | 0 |
| Gaia.Core.Tests/Services/Log/LogSinkSpec | 0 | 0 | 0 | 4 | 0 | 4 | 0 |
| Gaia.Core.Tests/Services/Random/FixedRandomSourceSpec | 0 | 0 | 0 | 1 | 1 | 0 | 0 |
| Gaia.Core.Tests/Services/Random/Xoshiro128RandomSourceSpec | 0 | 0 | 0 | 5 | 4 | 1 | 0 |
| Gaia.Core.Tests/Services/Time/SecondsSpec | 0 | 0 | 0 | 3 | 3 | 0 | 0 |
| Gaia.Core.Tests/Services/Time/SystemTimeSourceSpec | 0 | 0 | 0 | 2 | 2 | 0 | 0 |
| Gaia.Core.Tests/Spatial/RotationSpec | 0 | 0 | 0 | 14 | 12 | 2 | 0 |
| Gaia.Core.Tests/Spatial/Vector3Spec | 0 | 0 | 0 | 2 | 2 | 0 | 0 |
| Gaia.Core.Tests/Strings/AiStringSpec | 0 | 0 | 0 | 4 | 2 | 2 | 0 |
| Gaia.Core.Tests/Strings/AiStringTableSpec | 0 | 0 | 0 | 3 | 3 | 0 | 0 |
| Gaia.Core.Tests/WeightFunctions/BooleanWeightFunctionSpec | 0 | 0 | 0 | 2 | 1 | 1 | 0 |
| Gaia.Core.Tests/WeightFunctions/ConstantWeightFunctionSpec | 0 | 0 | 0 | 6 | 1 | 5 | 0 |
| Gaia.Core.Tests/WeightFunctions/FloatSequenceWeightFunctionSpec | 0 | 0 | 0 | 16 | 11 | 5 | 0 |
| Gaia.Core.Tests/WeightFunctions/WeightValuesSpec | 0 | 0 | 0 | 4 | 3 | 1 | 0 |
| Gaia.Core/Actions/ActionBase | 14 | 11 | 3 | 14 | 11 | 3 | 0 |
| Gaia.Core/Blackboards/BrainBlackboard | 1 | 1 | 0 | 1 | 1 | 0 | 0 |
| Gaia.Core/Blackboards/WorldBlackboard | 1 | 1 | 0 | 1 | 1 | 0 | 0 |
| Gaia.Core/Brains/Brain | 19 | 10 | 9 | 21 | 12 | 9 | 0 |
| Gaia.Core/Considerations/BooleanVariableConsideration | 5 | 4 | 1 | 5 | 5 | 0 | 0 |
| Gaia.Core/Considerations/ConsiderationBase | 14 | 12 | 2 | 14 | 12 | 2 | 0 |
| Gaia.Core/Considerations/ConsiderationSet | 16 | 15 | 1 | 17 | 14 | 3 | 0 |
| Gaia.Core/Considerations/EntityExistsConsideration | 6 | 5 | 1 | 6 | 6 | 0 | 0 |
| Gaia.Core/Considerations/ExecutionHistoryConsideration | 27 | 17 | 10 | 25 | 21 | 4 | 0 |
| Gaia.Core/Considerations/FloatVariableConsideration | 5 | 4 | 1 | 5 | 5 | 0 | 0 |
| Gaia.Core/Considerations/TuningConsideration | 6 | 4 | 2 | 6 | 5 | 1 | 0 |
| Gaia.Core/Considerations/VariableConsiderationBase | 16 | 11 | 5 | 15 | 8 | 7 | 0 |
| Gaia.Core/Considerations/WeightedConsiderationBase | 10 | 8 | 2 | 10 | 7 | 3 | 0 |
| Gaia.Core/DataStores/DataStoreBase | 39 | 39 | 0 | 35 | 32 | 3 | 0 |
| Gaia.Core/DataStores/DataStoreEntry | 3 | 3 | 0 | 4 | 4 | 0 | 0 |
| Gaia.Core/DataStores/DataStoreEntryEnumerator | 7 | 7 | 0 | 7 | 4 | 3 | 0 |
| Gaia.Core/DataStores/DataStoreValueType | 9 | 9 | 0 | 1 | 1 | 0 | 0 |
| Gaia.Core/Entities/Actor | 3 | 3 | 0 | 3 | 3 | 0 | 0 |
| Gaia.Core/Entities/Contact | 1 | 1 | 0 | 1 | 1 | 0 | 0 |
| Gaia.Core/Entities/EntityBase | 6 | 6 | 0 | 6 | 5 | 1 | 0 |
| Gaia.Core/Entities/Threat | 3 | 3 | 0 | 3 | 3 | 0 | 0 |
| Gaia.Core/Options/ConsiderationAndActionOption | 6 | 1 | 5 | 5 | 3 | 2 | 0 |
| Gaia.Core/Options/OptionBase | 27 | 23 | 4 | 26 | 19 | 7 | 0 |
| Gaia.Core/Reasoners/DualUtilityReasoner | 9 | 5 | 4 | 11 | 10 | 1 | 0 |
| Gaia.Core/Reasoners/ReasonerBase | 28 | 22 | 6 | 30 | 21 | 9 | 0 |
| Gaia.Core/Services/Log/ILogSink | 3 | 3 | 0 | 3 | 3 | 0 | 0 |
| Gaia.Core/Services/Log/LogSeverity | 4 | 4 | 0 | 1 | 1 | 0 | 0 |
| Gaia.Core/Services/Log/LogSinkExtensions | 4 | 3 | 1 | 4 | 0 | 4 | 0 |
| Gaia.Core/Services/Log/NullLogSink | 3 | 3 | 0 | 3 | 3 | 0 | 0 |
| Gaia.Core/Services/Log/TraceLogSink | 3 | 3 | 0 | 3 | 1 | 2 | 0 |
| Gaia.Core/Services/Random/FixedRandomSource | 5 | 5 | 0 | 7 | 7 | 0 | 0 |
| Gaia.Core/Services/Random/IRandomSource | 3 | 3 | 0 | 5 | 5 | 0 | 0 |
| Gaia.Core/Services/Random/Xoshiro128RandomSource | 15 | 15 | 0 | 17 | 16 | 1 | 0 |
| Gaia.Core/Services/Time/ITimeSource | 2 | 2 | 0 | 2 | 2 | 0 | 0 |
| Gaia.Core/Services/Time/ManualTimeSource | 3 | 3 | 0 | 3 | 3 | 0 | 0 |
| Gaia.Core/Services/Time/Seconds | 15 | 15 | 0 | 4 | 4 | 0 | 0 |
| Gaia.Core/Services/Time/SystemTimeSource | 4 | 4 | 0 | 3 | 2 | 1 | 0 |
| Gaia.Core/Spatial/MathHelpers | 8 | 3 | 5 | 8 | 3 | 5 | 0 |
| Gaia.Core/Spatial/Rotation | 19 | 19 | 0 | 14 | 14 | 0 | 0 |
| Gaia.Core/Spatial/Vector3 | 21 | 21 | 0 | 12 | 12 | 0 | 0 |
| Gaia.Core/Strings/AiString | 13 | 12 | 1 | 8 | 7 | 1 | 0 |
| Gaia.Core/Strings/AiStringTable | 11 | 10 | 1 | 12 | 10 | 2 | 0 |
| Gaia.Core/WeightFunctions/BooleanWeightFunction | 10 | 5 | 5 | 9 | 7 | 2 | 0 |
| Gaia.Core/WeightFunctions/ConstantWeightFunction | 10 | 8 | 2 | 10 | 9 | 1 | 0 |
| Gaia.Core/WeightFunctions/FloatSequenceEntry | 8 | 8 | 0 | 10 | 10 | 0 | 0 |
| Gaia.Core/WeightFunctions/FloatSequenceWeightFunction | 20 | 9 | 11 | 15 | 9 | 6 | 0 |
| Gaia.Core/WeightFunctions/WeightFunctionBase | 15 | 13 | 2 | 15 | 10 | 5 | 0 |
| Gaia.Core/WeightFunctions/WeightValues | 23 | 13 | 10 | 14 | 8 | 6 | 0 |
| **Total** | **565** | **462** | **103** | **742** | **582** | **160** | **0** |

## Reported

Nothing.

# Members and comments, C# against C++

Written by `cpp/tools/compare_names_and_comments.py`. Members are compared for library files and spec
helpers; spec files' tests are compared by `count_specs.py`. "Allowed" counts the differences the
script's rules accept; "Local names" counts the parameters, locals and spec fixture fields
checked; "Reported" counts the rest, each listed below.

| File | C# members | Matched | Allowed | C# comment blocks | Matched | Allowed | Local names | Reported |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Gaia.Core.Tests/Blackboards/BlackboardSpec | 0 | 0 | 0 | 4 | 4 | 0 | 6 | 0 |
| Gaia.Core.Tests/Brains/BrainSpec | 0 | 0 | 0 | 12 | 3 | 9 | 6 | 0 |
| Gaia.Core.Tests/Considerations/EntityExistsConsiderationSpec | 0 | 0 | 0 | 5 | 5 | 0 | 5 | 0 |
| Gaia.Core.Tests/Considerations/ExecutionHistoryConsiderationSpec | 0 | 0 | 0 | 18 | 14 | 4 | 10 | 0 |
| Gaia.Core.Tests/Considerations/TuningConsiderationSpec | 0 | 0 | 0 | 2 | 1 | 1 | 2 | 0 |
| Gaia.Core.Tests/Considerations/VariableConsiderationSpec | 0 | 0 | 0 | 7 | 3 | 4 | 7 | 0 |
| Gaia.Core.Tests/Considerations/WeightedConsiderationBaseSpec | 0 | 0 | 0 | 2 | 2 | 0 | 0 | 0 |
| Gaia.Core.Tests/DataStores/DataStoreBaseSpec | 0 | 0 | 0 | 24 | 23 | 1 | 65 | 0 |
| Gaia.Core.Tests/Entities/EntitySpec | 0 | 0 | 0 | 11 | 11 | 0 | 34 | 0 |
| Gaia.Core.Tests/Helpers/RecordAction | 15 | 10 | 5 | 12 | 8 | 4 | 5 | 0 |
| Gaia.Core.Tests/Helpers/RecordActionFactory | 6 | 6 | 0 | 3 | 3 | 0 | 5 | 0 |
| Gaia.Core.Tests/Helpers/RecordingLogSink | 5 | 5 | 0 | 4 | 4 | 0 | 4 | 0 |
| Gaia.Core.Tests/Helpers/RecordingWeightFunction | 16 | 15 | 1 | 17 | 15 | 2 | 4 | 0 |
| Gaia.Core.Tests/Helpers/StubConsideration | 7 | 6 | 1 | 8 | 6 | 2 | 2 | 0 |
| Gaia.Core.Tests/Helpers/StubDataStore | 4 | 4 | 0 | 3 | 3 | 0 | 3 | 0 |
| Gaia.Core.Tests/Helpers/StubEntity | 2 | 2 | 0 | 2 | 2 | 0 | 1 | 0 |
| Gaia.Core.Tests/Helpers/StubOption | 3 | 2 | 1 | 5 | 3 | 2 | 4 | 0 |
| Gaia.Core.Tests/Helpers/StubWeightedConsideration | 7 | 6 | 1 | 8 | 6 | 2 | 2 | 0 |
| Gaia.Core.Tests/Integration/AllocationSpec | 0 | 0 | 0 | 8 | 4 | 4 | 23 | 0 |
| Gaia.Core.Tests/Integration/GuardSpec | 0 | 0 | 0 | 28 | 28 | 0 | 19 | 0 |
| Gaia.Core.Tests/Options/ConsiderationAndActionOptionSpec | 0 | 0 | 0 | 9 | 2 | 7 | 3 | 0 |
| Gaia.Core.Tests/Options/OptionBaseSpec | 0 | 0 | 0 | 6 | 6 | 0 | 11 | 0 |
| Gaia.Core.Tests/Reasoners/DualUtilityReasonerSpec | 0 | 0 | 0 | 24 | 21 | 3 | 22 | 0 |
| Gaia.Core.Tests/Services/Log/LogSinkSpec | 0 | 0 | 0 | 4 | 0 | 4 | 1 | 0 |
| Gaia.Core.Tests/Services/Random/FixedRandomSourceSpec | 0 | 0 | 0 | 1 | 1 | 0 | 0 | 0 |
| Gaia.Core.Tests/Services/Random/Xoshiro128RandomSourceSpec | 0 | 0 | 0 | 5 | 4 | 1 | 14 | 0 |
| Gaia.Core.Tests/Services/Time/SecondsSpec | 0 | 0 | 0 | 3 | 3 | 0 | 24 | 0 |
| Gaia.Core.Tests/Services/Time/SystemTimeSourceSpec | 0 | 0 | 0 | 2 | 2 | 0 | 2 | 0 |
| Gaia.Core.Tests/Spatial/RotationSpec | 0 | 0 | 0 | 14 | 12 | 2 | 44 | 0 |
| Gaia.Core.Tests/Spatial/Vector3Spec | 0 | 0 | 0 | 2 | 2 | 0 | 6 | 0 |
| Gaia.Core.Tests/Strings/AiStringSpec | 0 | 0 | 0 | 4 | 2 | 2 | 3 | 0 |
| Gaia.Core.Tests/Strings/AiStringTableSpec | 0 | 0 | 0 | 3 | 3 | 0 | 9 | 0 |
| Gaia.Core.Tests/WeightFunctions/BooleanWeightFunctionSpec | 0 | 0 | 0 | 2 | 1 | 1 | 0 | 0 |
| Gaia.Core.Tests/WeightFunctions/ConstantWeightFunctionSpec | 0 | 0 | 0 | 6 | 1 | 5 | 1 | 0 |
| Gaia.Core.Tests/WeightFunctions/FloatSequenceWeightFunctionSpec | 0 | 0 | 0 | 16 | 11 | 5 | 16 | 0 |
| Gaia.Core.Tests/WeightFunctions/WeightValuesSpec | 0 | 0 | 0 | 4 | 3 | 1 | 3 | 0 |
| Gaia.Core/Actions/ActionBase | 14 | 11 | 3 | 14 | 11 | 3 | 0 | 0 |
| Gaia.Core/Blackboards/BrainBlackboard | 1 | 1 | 0 | 1 | 1 | 0 | 0 | 0 |
| Gaia.Core/Blackboards/WorldBlackboard | 1 | 1 | 0 | 1 | 1 | 0 | 0 | 0 |
| Gaia.Core/Brains/Brain | 21 | 12 | 9 | 21 | 12 | 9 | 1 | 0 |
| Gaia.Core/Considerations/BooleanVariableConsideration | 6 | 5 | 1 | 5 | 5 | 0 | 4 | 0 |
| Gaia.Core/Considerations/ConsiderationBase | 14 | 12 | 2 | 14 | 12 | 2 | 4 | 0 |
| Gaia.Core/Considerations/ConsiderationSet | 16 | 15 | 1 | 17 | 14 | 3 | 10 | 0 |
| Gaia.Core/Considerations/EntityExistsConsideration | 7 | 6 | 1 | 6 | 6 | 0 | 6 | 0 |
| Gaia.Core/Considerations/ExecutionHistoryConsideration | 27 | 17 | 10 | 25 | 21 | 4 | 5 | 0 |
| Gaia.Core/Considerations/FloatVariableConsideration | 6 | 5 | 1 | 5 | 5 | 0 | 4 | 0 |
| Gaia.Core/Considerations/TuningConsideration | 7 | 5 | 2 | 6 | 5 | 1 | 1 | 0 |
| Gaia.Core/Considerations/VariableConsiderationBase | 16 | 11 | 5 | 15 | 8 | 7 | 4 | 0 |
| Gaia.Core/Considerations/WeightedConsiderationBase | 10 | 8 | 2 | 10 | 7 | 3 | 2 | 0 |
| Gaia.Core/DataStores/DataStoreBase | 39 | 39 | 0 | 35 | 32 | 3 | 57 | 0 |
| Gaia.Core/DataStores/DataStoreEntry | 4 | 4 | 0 | 4 | 4 | 0 | 2 | 0 |
| Gaia.Core/DataStores/DataStoreEntryEnumerator | 7 | 7 | 0 | 7 | 4 | 3 | 1 | 0 |
| Gaia.Core/DataStores/DataStoreValueType | 9 | 9 | 0 | 1 | 1 | 0 | 0 | 0 |
| Gaia.Core/Entities/Actor | 3 | 3 | 0 | 3 | 3 | 0 | 0 | 0 |
| Gaia.Core/Entities/Contact | 1 | 1 | 0 | 1 | 1 | 0 | 0 | 0 |
| Gaia.Core/Entities/EntityBase | 6 | 6 | 0 | 6 | 5 | 1 | 0 | 0 |
| Gaia.Core/Entities/Threat | 3 | 3 | 0 | 3 | 3 | 0 | 0 | 0 |
| Gaia.Core/Options/ConsiderationAndActionOption | 8 | 3 | 5 | 5 | 3 | 2 | 1 | 0 |
| Gaia.Core/Options/OptionBase | 27 | 23 | 4 | 26 | 19 | 7 | 6 | 0 |
| Gaia.Core/Reasoners/DualUtilityReasoner | 9 | 5 | 4 | 11 | 10 | 1 | 10 | 0 |
| Gaia.Core/Reasoners/ReasonerBase | 28 | 22 | 6 | 30 | 21 | 9 | 4 | 0 |
| Gaia.Core/Services/Log/ILogSink | 3 | 3 | 0 | 3 | 3 | 0 | 4 | 0 |
| Gaia.Core/Services/Log/LogSeverity | 4 | 4 | 0 | 1 | 1 | 0 | 0 | 0 |
| Gaia.Core/Services/Log/LogSinkExtensions | 4 | 3 | 1 | 4 | 0 | 4 | 0 | 0 |
| Gaia.Core/Services/Log/NullLogSink | 3 | 3 | 0 | 3 | 3 | 0 | 4 | 0 |
| Gaia.Core/Services/Log/TraceLogSink | 3 | 3 | 0 | 3 | 1 | 2 | 4 | 0 |
| Gaia.Core/Services/Random/FixedRandomSource | 8 | 8 | 0 | 7 | 7 | 0 | 4 | 0 |
| Gaia.Core/Services/Random/IRandomSource | 5 | 5 | 0 | 5 | 5 | 0 | 3 | 0 |
| Gaia.Core/Services/Random/Xoshiro128RandomSource | 18 | 18 | 0 | 17 | 16 | 1 | 21 | 0 |
| Gaia.Core/Services/Time/ITimeSource | 2 | 2 | 0 | 2 | 2 | 0 | 0 | 0 |
| Gaia.Core/Services/Time/ManualTimeSource | 3 | 3 | 0 | 3 | 3 | 0 | 1 | 0 |
| Gaia.Core/Services/Time/Seconds | 16 | 15 | 0 | 4 | 4 | 0 | 18 | 1 |
| Gaia.Core/Services/Time/SystemTimeSource | 4 | 4 | 0 | 3 | 2 | 1 | 0 | 0 |
| Gaia.Core/Spatial/MathHelpers | 8 | 3 | 5 | 8 | 3 | 5 | 0 | 0 |
| Gaia.Core/Spatial/Rotation | 20 | 19 | 0 | 14 | 14 | 0 | 27 | 1 |
| Gaia.Core/Spatial/Vector3 | 22 | 21 | 0 | 12 | 12 | 0 | 24 | 1 |
| Gaia.Core/Strings/AiString | 14 | 12 | 1 | 8 | 7 | 1 | 6 | 1 |
| Gaia.Core/Strings/AiStringTable | 11 | 10 | 1 | 12 | 10 | 2 | 9 | 2 |
| Gaia.Core/WeightFunctions/BooleanWeightFunction | 12 | 7 | 5 | 9 | 7 | 2 | 3 | 0 |
| Gaia.Core/WeightFunctions/ConstantWeightFunction | 11 | 9 | 2 | 10 | 9 | 1 | 3 | 0 |
| Gaia.Core/WeightFunctions/FloatSequenceEntry | 10 | 10 | 0 | 10 | 10 | 0 | 6 | 0 |
| Gaia.Core/WeightFunctions/FloatSequenceWeightFunction | 21 | 10 | 11 | 15 | 9 | 6 | 6 | 0 |
| Gaia.Core/WeightFunctions/WeightFunctionBase | 15 | 13 | 2 | 15 | 10 | 5 | 4 | 0 |
| Gaia.Core/WeightFunctions/WeightValues | 24 | 13 | 10 | 14 | 8 | 6 | 8 | 1 |
| **Total** | **596** | **488** | **103** | **742** | **582** | **160** | **643** | **7** |

## Reported

### Gaia.Core/Services/Time/Seconds

- member only in C# (or out of order): `Equals(object? obj)`

### Gaia.Core/Spatial/Rotation

- member only in C# (or out of order): `Equals(object? obj)`

### Gaia.Core/Spatial/Vector3

- member only in C# (or out of order): `Equals(object? obj)`

### Gaia.Core/Strings/AiString

- member only in C# (or out of order): `Equals(object? obj)`

### Gaia.Core/Strings/AiStringTable

- local `text` of `GetText` (line 79) is not in its C++ twin
- local `registeredText` of `Register` (line 95) is not in its C++ twin

### Gaia.Core/WeightFunctions/WeightValues

- member only in C# (or out of order): `Equals(object? obj)`

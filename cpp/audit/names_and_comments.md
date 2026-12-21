# Members and comments, C# against C++

Written by `cpp/tools/compare_names_and_comments.py`. Members are compared for library files and spec
helpers; spec files' tests are compared by `count_specs.py`. "Allowed" counts the differences the
script's rules accept; "Local names" counts the parameters, locals and spec fixture fields
checked; "Reported" counts the rest, each listed below.

| File | C# members | Matched | Allowed | C# comment blocks | Matched | Allowed | Local names | Reported |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Gaia.Core.Tests/Blackboards/BlackboardSpec | 0 | 0 | 0 | 4 | 4 | 0 | 6 | 0 |
| Gaia.Core.Tests/Brains/BrainSpec | 0 | 0 | 0 | 12 | 3 | 8 | 6 | 1 |
| Gaia.Core.Tests/Considerations/EntityExistsConsiderationSpec | 0 | 0 | 0 | 5 | 5 | 0 | 5 | 0 |
| Gaia.Core.Tests/Considerations/ExecutionHistoryConsiderationSpec | 0 | 0 | 0 | 18 | 14 | 4 | 10 | 0 |
| Gaia.Core.Tests/Considerations/TuningConsiderationSpec | 0 | 0 | 0 | 2 | 1 | 1 | 2 | 0 |
| Gaia.Core.Tests/Considerations/VariableConsiderationSpec | 0 | 0 | 0 | 7 | 3 | 4 | 7 | 0 |
| Gaia.Core.Tests/Considerations/WeightedConsiderationBaseSpec | 0 | 0 | 0 | 2 | 2 | 0 | 0 | 0 |
| Gaia.Core.Tests/DataStores/DataStoreBaseSpec | 0 | 0 | 0 | 24 | 23 | 1 | 65 | 0 |
| Gaia.Core.Tests/Entities/EntitySpec | 0 | 0 | 0 | 11 | 11 | 0 | 34 | 0 |
| Gaia.Core.Tests/Helpers/RecordAction | 15 | 10 | 0 | 12 | 8 | 0 | 5 | 3 |
| Gaia.Core.Tests/Helpers/RecordActionFactory | 6 | 6 | 0 | 3 | 3 | 0 | 5 | 0 |
| Gaia.Core.Tests/Helpers/RecordingLogSink | 5 | 5 | 0 | 4 | 4 | 0 | 4 | 0 |
| Gaia.Core.Tests/Helpers/RecordingWeightFunction | 16 | 15 | 0 | 17 | 15 | 0 | 4 | 1 |
| Gaia.Core.Tests/Helpers/StubConsideration | 7 | 6 | 0 | 8 | 6 | 0 | 2 | 1 |
| Gaia.Core.Tests/Helpers/StubDataStore | 4 | 4 | 0 | 3 | 3 | 0 | 3 | 0 |
| Gaia.Core.Tests/Helpers/StubEntity | 2 | 2 | 0 | 2 | 2 | 0 | 1 | 0 |
| Gaia.Core.Tests/Helpers/StubOption | 3 | 2 | 0 | 5 | 3 | 0 | 4 | 1 |
| Gaia.Core.Tests/Helpers/StubWeightedConsideration | 7 | 6 | 0 | 8 | 6 | 0 | 2 | 1 |
| Gaia.Core.Tests/Integration/AllocationSpec | 0 | 0 | 0 | 8 | 4 | 2 | 23 | 2 |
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
| Gaia.Core.Tests/WeightFunctions/WeightValuesSpec | 0 | 0 | 0 | 4 | 3 | 1 | 3 | 1 |
| Gaia.Core/Actions/ActionBase | 14 | 11 | 0 | 14 | 11 | 0 | 0 | 2 |
| Gaia.Core/Blackboards/BrainBlackboard | 1 | 1 | 0 | 1 | 1 | 0 | 0 | 0 |
| Gaia.Core/Blackboards/WorldBlackboard | 1 | 1 | 0 | 1 | 1 | 0 | 0 | 0 |
| Gaia.Core/Brains/Brain | 21 | 12 | 0 | 21 | 12 | 0 | 1 | 3 |
| Gaia.Core/Considerations/BooleanVariableConsideration | 6 | 5 | 0 | 5 | 5 | 0 | 4 | 1 |
| Gaia.Core/Considerations/ConsiderationBase | 14 | 12 | 0 | 14 | 12 | 0 | 4 | 1 |
| Gaia.Core/Considerations/ConsiderationSet | 16 | 15 | 0 | 17 | 14 | 1 | 10 | 1 |
| Gaia.Core/Considerations/EntityExistsConsideration | 7 | 6 | 0 | 6 | 6 | 0 | 6 | 1 |
| Gaia.Core/Considerations/ExecutionHistoryConsideration | 27 | 17 | 0 | 25 | 21 | 0 | 5 | 3 |
| Gaia.Core/Considerations/FloatVariableConsideration | 6 | 5 | 0 | 5 | 5 | 0 | 4 | 1 |
| Gaia.Core/Considerations/TuningConsideration | 7 | 5 | 0 | 6 | 5 | 0 | 1 | 2 |
| Gaia.Core/Considerations/VariableConsiderationBase | 16 | 11 | 0 | 15 | 8 | 1 | 4 | 3 |
| Gaia.Core/Considerations/WeightedConsiderationBase | 10 | 8 | 0 | 10 | 7 | 1 | 2 | 2 |
| Gaia.Core/DataStores/DataStoreBase | 39 | 39 | 0 | 35 | 32 | 3 | 57 | 0 |
| Gaia.Core/DataStores/DataStoreEntry | 4 | 4 | 0 | 4 | 4 | 0 | 2 | 0 |
| Gaia.Core/DataStores/DataStoreEntryEnumerator | 7 | 7 | 0 | 7 | 4 | 3 | 1 | 0 |
| Gaia.Core/DataStores/DataStoreValueType | 9 | 9 | 0 | 1 | 1 | 0 | 0 | 0 |
| Gaia.Core/Entities/Actor | 3 | 3 | 0 | 3 | 3 | 0 | 0 | 0 |
| Gaia.Core/Entities/Contact | 1 | 1 | 0 | 1 | 1 | 0 | 0 | 0 |
| Gaia.Core/Entities/EntityBase | 6 | 6 | 0 | 6 | 5 | 1 | 0 | 0 |
| Gaia.Core/Entities/Threat | 3 | 3 | 0 | 3 | 3 | 0 | 0 | 0 |
| Gaia.Core/Options/ConsiderationAndActionOption | 8 | 3 | 0 | 5 | 3 | 0 | 1 | 2 |
| Gaia.Core/Options/OptionBase | 27 | 23 | 0 | 26 | 19 | 2 | 6 | 3 |
| Gaia.Core/Reasoners/DualUtilityReasoner | 9 | 5 | 0 | 11 | 10 | 0 | 10 | 2 |
| Gaia.Core/Reasoners/ReasonerBase | 28 | 22 | 0 | 30 | 21 | 2 | 4 | 3 |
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
| Gaia.Core/Spatial/MathHelpers | 8 | 3 | 0 | 8 | 3 | 0 | 0 | 1 |
| Gaia.Core/Spatial/Rotation | 20 | 19 | 0 | 14 | 14 | 0 | 27 | 1 |
| Gaia.Core/Spatial/Vector3 | 22 | 21 | 0 | 12 | 12 | 0 | 24 | 1 |
| Gaia.Core/Strings/AiString | 14 | 12 | 1 | 8 | 7 | 1 | 6 | 1 |
| Gaia.Core/Strings/AiStringTable | 11 | 10 | 1 | 12 | 10 | 2 | 9 | 2 |
| Gaia.Core/WeightFunctions/BooleanWeightFunction | 12 | 7 | 0 | 9 | 7 | 0 | 3 | 2 |
| Gaia.Core/WeightFunctions/ConstantWeightFunction | 11 | 9 | 0 | 10 | 9 | 0 | 3 | 2 |
| Gaia.Core/WeightFunctions/FloatSequenceEntry | 10 | 10 | 0 | 10 | 10 | 0 | 6 | 0 |
| Gaia.Core/WeightFunctions/FloatSequenceWeightFunction | 21 | 10 | 0 | 15 | 9 | 0 | 6 | 3 |
| Gaia.Core/WeightFunctions/WeightFunctionBase | 15 | 13 | 0 | 15 | 10 | 3 | 4 | 1 |
| Gaia.Core/WeightFunctions/WeightValues | 24 | 13 | 0 | 14 | 8 | 0 | 8 | 2 |
| **Total** | **596** | **488** | **3** | **742** | **582** | **79** | **643** | **58** |

## Reported

### Gaia.Core.Tests/Brains/BrainSpec

- fixture member `BuildThrowingBrain` (line 514) has no C++ member of that name

### Gaia.Core.Tests/Helpers/RecordAction

- member only in C# (or out of order): `Builder`, `DoneAttribute`, `Description`
- member only in C# (or out of order): `RecordAction(List<string> log)`
- member only in C# (or out of order): `OnInit`

### Gaia.Core.Tests/Helpers/RecordingWeightFunction

- member only in C# (or out of order): `OnInit`

### Gaia.Core.Tests/Helpers/StubConsideration

- member only in C# (or out of order): `OnInit`

### Gaia.Core.Tests/Helpers/StubOption

- member only in C# (or out of order): `OnInit`

### Gaia.Core.Tests/Helpers/StubWeightedConsideration

- member only in C# (or out of order): `OnInit`

### Gaia.Core.Tests/Integration/AllocationSpec

- fixture member `MeasureRegionQueries` (line 133) has no C++ member of that name
- fixture member `MeasureGroupCalculations` (line 164) has no C++ member of that name

### Gaia.Core.Tests/WeightFunctions/WeightValuesSpec

- fixture member `RankAttributeOver` (line 139) has no C++ member of that name

### Gaia.Core/Actions/ActionBase

- member only in C# (or out of order): `NameAttribute`
- member only in C# (or out of order): `Init`, `OnInit`

### Gaia.Core/Brains/Brain

- member only in C# (or out of order): `Builder`, `ReasonerSlot`, `Description`, `_monitor`
- member only in C# (or out of order): `FaultPolicy`, `Fault`, `Monitor`, `Init`
- member only in C# (or out of order): `Contain`

### Gaia.Core/Considerations/BooleanVariableConsideration

- member only in C# (or out of order): `Description`

### Gaia.Core/Considerations/ConsiderationBase

- member only in C# (or out of order): `Init`, `OnInit`

### Gaia.Core/Considerations/ConsiderationSet

- member only in C# (or out of order): `Init`

### Gaia.Core/Considerations/EntityExistsConsideration

- member only in C# (or out of order): `Description`

### Gaia.Core/Considerations/ExecutionHistoryConsideration

- member only in C# (or out of order): `Builder`, `RankRetentionFactorAttribute`, `WhileRunningSlot`, `FinishedSlot`, `NeverRunSlot`, `SinceLastRunSlot`, `Description`
- member only in C# (or out of order): `OnInit`
- member only in C# (or out of order): `RoleSlot`, `TryLoadRoleWeightFunction`

### Gaia.Core/Considerations/FloatVariableConsideration

- member only in C# (or out of order): `Description`

### Gaia.Core/Considerations/TuningConsideration

- member only in C# (or out of order): `Description`
- member only in C# (or out of order): `OnInit`

### Gaia.Core/Considerations/VariableConsiderationBase

- member only in C# (or out of order): `MissingSlot`, `VariableAttribute`
- member only in C# (or out of order): `OnInit`
- member only in C# (or out of order): `Describe`, `TryReadStore`

### Gaia.Core/Considerations/WeightedConsiderationBase

- member only in C# (or out of order): `WeightFunctionSlot`
- member only in C# (or out of order): `TryLoadWeightFunction`

### Gaia.Core/Options/ConsiderationAndActionOption

- member only in C# (or out of order): `Builder`, `ConsiderationSlot`, `ActionSlot`, `Description`
- member only in C# (or out of order): `OnInit`

### Gaia.Core/Options/OptionBase

- member only in C# (or out of order): `NameAttribute`
- member only in C# (or out of order): `Init`, `OnInit`
- member only in C# (or out of order): `WarnWhenFixedValuesCannotSelect`

### Gaia.Core/Reasoners/DualUtilityReasoner

- member only in C# (or out of order): `Builder`, `WeightScreeningFactorAttribute`, `Description`
- member only in C# (or out of order): `OnInit`

### Gaia.Core/Reasoners/ReasonerBase

- member only in C# (or out of order): `OptionSlot`
- member only in C# (or out of order): `Monitor`
- member only in C# (or out of order): `Init`, `OnInit`, `LoadOptions`, `WarnWhenAnEarlierOptionSharesTheName`

### Gaia.Core/Services/Time/Seconds

- member only in C# (or out of order): `Equals(object? obj)`

### Gaia.Core/Spatial/MathHelpers

- member only in C# (or out of order): `MaxSampleAttempts`, `SquaredReach`, `RandomInRange`, `RandomInDisc`, `RandomInBox`

### Gaia.Core/Spatial/Rotation

- member only in C# (or out of order): `Equals(object? obj)`

### Gaia.Core/Spatial/Vector3

- member only in C# (or out of order): `Equals(object? obj)`

### Gaia.Core/Strings/AiString

- member only in C# (or out of order): `Equals(object? obj)`

### Gaia.Core/Strings/AiStringTable

- local `text` of `GetText` (line 79) is not in its C++ twin
- local `registeredText` of `Register` (line 95) is not in its C++ twin

### Gaia.Core/WeightFunctions/BooleanWeightFunction

- member only in C# (or out of order): `Builder`, `TrueSlot`, `FalseSlot`, `Description`
- member only in C# (or out of order): `OnInit`

### Gaia.Core/WeightFunctions/ConstantWeightFunction

- member only in C# (or out of order): `Description`
- member only in C# (or out of order): `OnInit`

### Gaia.Core/WeightFunctions/FloatSequenceWeightFunction

- member only in C# (or out of order): `EntryBuilder`, `ThresholdAttribute`, `ThresholdMinAttribute`, `ThresholdMaxAttribute`, `RerollOnSelectAttribute`, `Builder`, `EntrySlot`, `DefaultSlot`, `Description`
- member only in C# (or out of order): `OnInit`
- member only in C# (or out of order): `TryLoadEntry`

### Gaia.Core/WeightFunctions/WeightFunctionBase

- member only in C# (or out of order): `Init`, `OnInit`

### Gaia.Core/WeightFunctions/WeightValues

- member only in C# (or out of order): `AddendAttribute`, `MultiplierAttribute`, `RankAttribute`, `VetoAttribute`, `Attributes`, `Description`, `DescribeAttributes`, `Number`, `TryRead(SpecificationNode node, out WeightValues values)`, `TryRead(SpecificationNode node, WeightValues defaults, out WeightValues values)`
- member only in C# (or out of order): `Equals(object? obj)`

## Not yet ported

Each C# file with no C++ twin at the same path under `cpp/`.

- **Gaia.Core**: 62 files. `Actions/PauseAction`, `Actions/SubreasonerAction`, `Actions/SubreasonerCompletion`, `Brains/FaultPolicy`, `Considerations/BooleanOperator`, `Considerations/DistanceConsideration`, `Considerations/GroupConsideration`, `Considerations/GroupConsiderationBase`, `Considerations/IntVariableConsideration`, `Considerations/RankOperator`, `Considerations/StringVariableConsideration`, `Curves/Curve`, `Curves/CurveKeyframe`, `Factories/AiCreationData`, `Factories/AttributeDescription`, `Factories/AttributeKind`, `Factories/ComponentDescription`, `Factories/ComponentFactory`, `Factories/ConceptualAbstraction`, `Factories/DescriptionBuilder`, `Factories/FactorySet`, `Factories/GaiaLoader`, `Factories/IAiComponent`, `Factories/IComponentFactory`, `Factories/SlotDescription`, `Factories/StoreKind`, `Reasoners/RuleBasedReasoner`, `Reasoners/SequenceReasoner`, `Regions/BoxRegion`, `Regions/CapsuleRegion`, `Regions/CircleRegion`, `Regions/ConvexHullRegion`, `Regions/CylinderRegion`, `Regions/ExtrudedPolygonRegion`, `Regions/PlanarRegionBase`, `Regions/PolygonRegion`, `Regions/PolygonRegionBase`, `Regions/RectangleRegion`, `Regions/RegionBase`, `Regions/SectorRegion`, `Regions/SphereRegion`, `Services/Diagnostics/BrainMonitor`, `Services/Diagnostics/DecisionCycle`, `Services/Diagnostics/DecisionHistory`, `Services/Diagnostics/DecisionHistoryWriter`, `Services/Diagnostics/DecisionRecord`, `Services/Diagnostics/MonitorSettings`, `Services/Diagnostics/ReasonerMonitor`, `Spatial/Plane`, `Spatial/Transform`, `Spatial/Vector2`, `Specifications/EnumerationTable`, `Specifications/SpecificationNode`, `Specifications/ValueParsing`, `Specifications/XmlSpecificationReader`, `Specifications/XmlSpecificationWriter`, `Targets/ByNameTarget`, `Targets/PositionTarget`, `Targets/SelfTarget`, `Targets/TargetBase`, `WeightFunctions/CurveWeightFunction`, `WeightFunctions/StringWeightFunction`
- **Gaia.Core.Tests**: 57 files. `Actions/PauseActionSpec`, `Actions/SubreasonerActionSpec`, `Considerations/DistanceConsiderationSpec`, `Considerations/GroupConsiderationBaseSpec`, `Considerations/GroupConsiderationSpec`, `Curves/CurveSpec`, `Factories/AiCreationDataSpec`, `Factories/AttributeDescriptionSpec`, `Factories/ComponentFactorySpec`, `Factories/DescriptionBuilderSpec`, `Factories/DescriptionSpec`, `Factories/FactorySetSpec`, `Factories/GaiaLoaderSpec`, `Factories/SlotDescriptionSpec`, `Helpers/LoadableComponent`, `Helpers/LoadingSpecHelpers`, `Helpers/RecordingGroupConsideration`, `Helpers/ThrowingAction`, `Helpers/UnloadableComponent`, `Integration/DeterminismSpec`, `Integration/LoadedGuardSpec`, `Integration/LoadedSniperSpec`, `Integration/MalformedConfigurationSpec`, `Integration/RandomizedCooldownSpec`, `Integration/SniperSpec`, `Reasoners/RuleBasedReasonerSpec`, `Reasoners/SequenceReasonerSpec`, `Regions/BoundaryToleranceOverDistanceSpec`, `Regions/BoxRegionSpec`, `Regions/CapsuleRegionSpec`, `Regions/CircleRegionSpec`, `Regions/ConvexHullRegionSpec`, `Regions/CylinderRegionSpec`, `Regions/ExtrudedPolygonRegionSpec`, `Regions/PolygonRegionSpec`, `Regions/RectangleRegionSpec`, `Regions/RegionLoadingSpec`, `Regions/RegionSpecHelpers`, `Regions/SectorRegionSpec`, `Regions/SphereRegionSpec`, `Services/Diagnostics/BrainMonitorSpec`, `Services/Diagnostics/DecisionHistorySpec`, `Services/Diagnostics/DecisionHistoryWriterSpec`, `Services/Diagnostics/MonitorSettingsSpec`, `Services/Diagnostics/ReasonerMonitorSpec`, `Spatial/PlaneSpec`, `Spatial/TransformSpec`, `Spatial/Vector2Spec`, `Specifications/EnumerationTableSpec`, `Specifications/SpecificationNodeSpec`, `Specifications/ValueParsingSpec`, `Specifications/XmlSpecificationReaderSpec`, `Specifications/XmlSpecificationWriterSpec`, `Targets/TargetSpec`, `WeightFunctions/CurveWeightFunctionSpec`, `WeightFunctions/StringWeightFunctionSpec`, `WeightFunctions/WeightFunctionConversionSpec`
- **Gaia.Core.HostSpecs**: 8 files. `cpp/Gaia.Core.HostSpecs/` does not exist yet. `BrainSwapHostSpec`, `GameDefinedConsiderationHostSpec`, `GeometryHostSpec`, `HandAssembledBrainHostSpec`, `HostRecordAction`, `ListLogSink`, `LoadedBrainHostSpec`, `SpecificationNodeHostSpec`

## Host specs calling internal members

Each call in `cpp/Gaia.Core.HostSpecs/` to a member the library declares under
`// Internal to the library.`, which a host cannot reach in C#.

None.

## Not in the pilot

Each `// Not in the pilot:` line left in the C++. The marker is no longer accepted: the member it
names is reported above as missing, and the line goes when the member is ported or marked
`// Not in C++:` or `// Pending loading:`. 115 lines.

- Gaia.Core.Tests/Brains/BrainSpec, BrainSpec.cpp line 230: "Not in the pilot: BuildThrowingBrain, a helper for the skipped fault tests."
- Gaia.Core.Tests/Helpers/RecordAction, RecordAction.h line 20: "Not in the pilot: Builder, a description for loading from a file."
- Gaia.Core.Tests/Helpers/RecordAction, RecordAction.h line 22: "Not in the pilot: DoneAttribute, a description for loading from a file."
- Gaia.Core.Tests/Helpers/RecordAction, RecordAction.h line 25: "Not in the pilot: Description, a description for loading from a file."
- Gaia.Core.Tests/Helpers/RecordAction, RecordAction.h line 32: "Not in the pilot: RecordAction(List<string> log), which a spec registers for loading from a file."
- Gaia.Core.Tests/Helpers/RecordAction, RecordAction.h line 48: "Not in the pilot: OnInit, which reads the Done attribute from a file."
- Gaia.Core.Tests/Helpers/RecordingWeightFunction, RecordingWeightFunction.h line 63: "Not in the pilot: OnInit, which refuses a load from a file."
- Gaia.Core.Tests/Helpers/StubConsideration, StubConsideration.h line 29: "Not in the pilot: OnInit, which refuses a load from a file."
- Gaia.Core.Tests/Helpers/StubOption, StubOption.h line 26: "Not in the pilot: OnInit, which refuses a load from a file."
- Gaia.Core.Tests/Helpers/StubWeightedConsideration, StubWeightedConsideration.h line 42: "Not in the pilot: OnInit, which refuses a load from a file."
- Gaia.Core.Tests/Integration/AllocationSpec, AllocationSpec.cpp line 193: "Not in the pilot: MeasureRegionQueries, a helper for the skipped region cases."
- Gaia.Core.Tests/Integration/AllocationSpec, AllocationSpec.cpp line 195: "Not in the pilot: MeasureGroupCalculations, a helper for the skipped group case."
- Gaia.Core.Tests/WeightFunctions/WeightValuesSpec, WeightValuesSpec.cpp line 105: "Not in the pilot: RankAttributeOver, a helper for the skipped description test."
- Gaia.Core/Actions/ActionBase, ActionBase.h line 19: "Not in the pilot: IAiComponent, the interface the factories build through."
- Gaia.Core/Actions/ActionBase, ActionBase.h line 34: "Not in the pilot: NameAttribute, a description for loading from a file."
- Gaia.Core/Actions/ActionBase, ActionBase.h line 68: "Not in the pilot: Init, which loads the action from a file."
- Gaia.Core/Actions/ActionBase, ActionBase.h line 71: "Not in the pilot: OnInit, which loads the derived action from a file."
- Gaia.Core/Brains/Brain, Brain.h line 18: "Not in the pilot: Builder, a description for loading from a file."
- Gaia.Core/Brains/Brain, Brain.h line 20: "Not in the pilot: ReasonerSlot, a description for loading from a file."
- Gaia.Core/Brains/Brain, Brain.h line 23: "Not in the pilot: Description, a description for loading from a file."
- Gaia.Core/Brains/Brain, Brain.h line 26: "Not in the pilot: _monitor, the BrainMonitor watching this brain."
- Gaia.Core/Brains/Brain, Brain.h line 51: "Not in the pilot: the Blackboard setter, through which loading hands a brain a kept blackboard."
- Gaia.Core/Brains/Brain, Brain.h line 82: "Not in the pilot: FaultPolicy, what the brain does with an exception, since the port throws none."
- Gaia.Core/Brains/Brain, Brain.h line 84: "Not in the pilot: Fault, the exception that stopped the brain, since the port throws none."
- Gaia.Core/Brains/Brain, Brain.h line 86: "Not in the pilot: Monitor, the BrainMonitor watching this brain."
- Gaia.Core/Brains/Brain, Brain.h line 88: "Not in the pilot: Init, which loads the brain from a file."
- Gaia.Core/Brains/Brain, Brain.h line 116: "Not in the pilot: Contain, which keeps an exception as the brain's Fault, since the port throws none."
- Gaia.Core/Brains/Brain, Brain.cpp line 73: "Not in the pilot: the refusal of a brain with a Fault, since the port throws none and no brain faults."
- Gaia.Core/Brains/Brain, Brain.cpp line 86: "Not in the pilot: _monitor?.Attach(this), which attaches a monitor to the tree."
- Gaia.Core/Brains/Brain, Brain.cpp line 117: "Not in the pilot: the FaultPolicy test and the catch that contains a fault, since the port throws none. The cycle runs as it does under FaultPolicy.Rethrow, ..."
- Gaia.Core/Brains/Brain, Brain.cpp line 124: "Not in the pilot: _monitor?.BeginCycle(), which advances a monitor's cycle."
- Gaia.Core/Considerations/BooleanVariableConsideration, BooleanVariableConsideration.h line 16: "Not in the pilot: Description, a description for loading from a file."
- Gaia.Core/Considerations/ConsiderationBase, ConsiderationBase.h line 23: "Not in the pilot: IAiComponent, the interface the factories build through."
- Gaia.Core/Considerations/ConsiderationBase, ConsiderationBase.h line 66: "Not in the pilot: Init, which loads the consideration from a file."
- Gaia.Core/Considerations/ConsiderationBase, ConsiderationBase.h line 68: "Not in the pilot: OnInit, which loads the derived consideration from a file."
- Gaia.Core/Considerations/ConsiderationSet, ConsiderationSet.h line 87: "Not in the pilot: Init, which loads one consideration for each child of a node from a file."
- Gaia.Core/Considerations/EntityExistsConsideration, EntityExistsConsideration.h line 23: "Not in the pilot: Description, a description for loading from a file."
- Gaia.Core/Considerations/ExecutionHistoryConsideration, ExecutionHistoryConsideration.h line 37: "Not in the pilot: Builder, a description for loading from a file."
- Gaia.Core/Considerations/ExecutionHistoryConsideration, ExecutionHistoryConsideration.h line 39: "Not in the pilot: RankRetentionFactorAttribute, a description for loading from a file."
- Gaia.Core/Considerations/ExecutionHistoryConsideration, ExecutionHistoryConsideration.h line 41: "Not in the pilot: WhileRunningSlot, a description for loading from a file."
- Gaia.Core/Considerations/ExecutionHistoryConsideration, ExecutionHistoryConsideration.h line 43: "Not in the pilot: FinishedSlot, a description for loading from a file."
- Gaia.Core/Considerations/ExecutionHistoryConsideration, ExecutionHistoryConsideration.h line 45: "Not in the pilot: NeverRunSlot, a description for loading from a file."
- Gaia.Core/Considerations/ExecutionHistoryConsideration, ExecutionHistoryConsideration.h line 47: "Not in the pilot: SinceLastRunSlot, a description for loading from a file."
- Gaia.Core/Considerations/ExecutionHistoryConsideration, ExecutionHistoryConsideration.h line 50: "Not in the pilot: Description, a description for loading from a file."
- Gaia.Core/Considerations/ExecutionHistoryConsideration, ExecutionHistoryConsideration.h line 158: "Not in the pilot: OnInit, which loads the consideration from a file."
- Gaia.Core/Considerations/ExecutionHistoryConsideration, ExecutionHistoryConsideration.h line 185: "Not in the pilot: RoleSlot, a description for loading from a file."
- Gaia.Core/Considerations/ExecutionHistoryConsideration, ExecutionHistoryConsideration.h line 187: "Not in the pilot: TryLoadRoleWeightFunction, which builds a role weight function from a file."
- Gaia.Core/Considerations/FloatVariableConsideration, FloatVariableConsideration.h line 16: "Not in the pilot: Description, a description for loading from a file."
- Gaia.Core/Considerations/TuningConsideration, TuningConsideration.h line 21: "Not in the pilot: Description, a description for loading from a file."
- Gaia.Core/Considerations/TuningConsideration, TuningConsideration.h line 32: "Not in the pilot: OnInit, which loads the values from a file."
- Gaia.Core/Considerations/VariableConsiderationBase, VariableConsiderationBase.h line 25: "Not in the pilot: MissingSlot, a description for loading from a file."
- Gaia.Core/Considerations/VariableConsiderationBase, VariableConsiderationBase.h line 27: "Not in the pilot: VariableAttribute, a description for loading from a file."
- Gaia.Core/Considerations/VariableConsiderationBase, VariableConsiderationBase.h line 92: "Not in the pilot: OnInit, which loads the consideration from a file."
- Gaia.Core/Considerations/VariableConsiderationBase, VariableConsiderationBase.h line 128: "Not in the pilot: Describe, a description for loading from a file."
- Gaia.Core/Considerations/VariableConsiderationBase, VariableConsiderationBase.h line 130: "Not in the pilot: TryReadStore, which reads the Store attribute from a file."
- Gaia.Core/Considerations/WeightedConsiderationBase, WeightedConsiderationBase.h line 26: "Not in the pilot: WeightFunctionSlot, a description for loading from a file."
- Gaia.Core/Considerations/WeightedConsiderationBase, WeightedConsiderationBase.h line 55: "Not in the pilot: TryLoadWeightFunction, which builds the weight function from a file."
- Gaia.Core/Options/ConsiderationAndActionOption, ConsiderationAndActionOption.h line 18: "Not in the pilot: Builder, a description for loading from a file."
- Gaia.Core/Options/ConsiderationAndActionOption, ConsiderationAndActionOption.h line 20: "Not in the pilot: ConsiderationSlot, a description for loading from a file."
- Gaia.Core/Options/ConsiderationAndActionOption, ConsiderationAndActionOption.h line 22: "Not in the pilot: ActionSlot, a description for loading from a file."
- Gaia.Core/Options/ConsiderationAndActionOption, ConsiderationAndActionOption.h line 25: "Not in the pilot: Description, a description for loading from a file."
- Gaia.Core/Options/ConsiderationAndActionOption, ConsiderationAndActionOption.h line 39: "Not in the pilot: OnInit, which loads the option's children from a file."
- Gaia.Core/Options/OptionBase, OptionBase.h line 19: "Not in the pilot: IAiComponent, the interface the factories build through."
- Gaia.Core/Options/OptionBase, OptionBase.h line 23: "Not in the pilot: NameAttribute, a description for loading from a file."
- Gaia.Core/Options/OptionBase, OptionBase.h line 155: "Not in the pilot: Init, which loads the option from a file."
- Gaia.Core/Options/OptionBase, OptionBase.h line 158: "Not in the pilot: OnInit, which loads the derived option from a file."
- Gaia.Core/Options/OptionBase, OptionBase.h line 186: "Not in the pilot: WarnWhenFixedValuesCannotSelect, which warns about an option loaded from a file."
- Gaia.Core/Reasoners/DualUtilityReasoner, DualUtilityReasoner.h line 19: "Not in the pilot: Builder, a description for loading from a file."
- Gaia.Core/Reasoners/DualUtilityReasoner, DualUtilityReasoner.h line 21: "Not in the pilot: WeightScreeningFactorAttribute, a description for loading from a file."
- Gaia.Core/Reasoners/DualUtilityReasoner, DualUtilityReasoner.h line 24: "Not in the pilot: Description, a description for loading from a file."
- Gaia.Core/Reasoners/DualUtilityReasoner, DualUtilityReasoner.h line 57: "Not in the pilot: OnInit, which loads the reasoner from a file."
- Gaia.Core/Reasoners/ReasonerBase, ReasonerBase.h line 18: "Not in the pilot: IAiComponent, the interface the factories build through."
- Gaia.Core/Reasoners/ReasonerBase, ReasonerBase.h line 33: "Not in the pilot: OptionSlot, a description for loading from a file."
- Gaia.Core/Reasoners/ReasonerBase, ReasonerBase.h line 54: "Not in the pilot: Monitor, the ReasonerMonitor recording this reasoner's decisions."
- Gaia.Core/Reasoners/ReasonerBase, ReasonerBase.h line 130: "Not in the pilot: Init, which loads the reasoner from a file."
- Gaia.Core/Reasoners/ReasonerBase, ReasonerBase.h line 133: "Not in the pilot: OnInit, which loads the derived reasoner from a file."
- Gaia.Core/Reasoners/ReasonerBase, ReasonerBase.h line 136: "Not in the pilot: LoadOptions, which loads the Option children from a file."
- Gaia.Core/Reasoners/ReasonerBase, ReasonerBase.h line 138: "Not in the pilot: WarnWhenAnEarlierOptionSharesTheName, which warns about options loaded from a file."
- Gaia.Core/Reasoners/ReasonerBase, ReasonerBase.cpp line 196: "Not in the pilot: Monitor?.OnCycle(this), which records the cycle for a monitor."
- Gaia.Core/Spatial/MathHelpers, MathHelpers.h line 21: "Not in the pilot: MaxSampleAttempts, used only by the regions."
- Gaia.Core/Spatial/MathHelpers, MathHelpers.h line 23: "Not in the pilot: SquaredReach, used only by the regions."
- Gaia.Core/Spatial/MathHelpers, MathHelpers.h line 25: "Not in the pilot: RandomInRange, used only by the regions and RandomInBox."
- Gaia.Core/Spatial/MathHelpers, MathHelpers.h line 27: "Not in the pilot: RandomInDisc, used only by the regions."
- Gaia.Core/Spatial/MathHelpers, MathHelpers.h line 29: "Not in the pilot: RandomInBox, used only by the regions."
- Gaia.Core/WeightFunctions/BooleanWeightFunction, BooleanWeightFunction.h line 13: "Not in the pilot: Builder, a description for loading from a file."
- Gaia.Core/WeightFunctions/BooleanWeightFunction, BooleanWeightFunction.h line 15: "Not in the pilot: TrueSlot, a description for loading from a file."
- Gaia.Core/WeightFunctions/BooleanWeightFunction, BooleanWeightFunction.h line 17: "Not in the pilot: FalseSlot, a description for loading from a file."
- Gaia.Core/WeightFunctions/BooleanWeightFunction, BooleanWeightFunction.h line 19: "Not in the pilot: Description, a description for loading from a file."
- Gaia.Core/WeightFunctions/BooleanWeightFunction, BooleanWeightFunction.h line 44: "Not in the pilot: OnInit, which loads the function from a file."
- Gaia.Core/WeightFunctions/ConstantWeightFunction, ConstantWeightFunction.h line 14: "Not in the pilot: Description, a description for loading from a file."
- Gaia.Core/WeightFunctions/ConstantWeightFunction, ConstantWeightFunction.h line 39: "Not in the pilot: OnInit, which loads the function from a file."
- Gaia.Core/WeightFunctions/FloatSequenceWeightFunction, FloatSequenceWeightFunction.h line 30: "Not in the pilot: EntryBuilder, a description for loading from a file."
- Gaia.Core/WeightFunctions/FloatSequenceWeightFunction, FloatSequenceWeightFunction.h line 32: "Not in the pilot: ThresholdAttribute, a description for loading from a file."
- Gaia.Core/WeightFunctions/FloatSequenceWeightFunction, FloatSequenceWeightFunction.h line 34: "Not in the pilot: ThresholdMinAttribute, a description for loading from a file."
- Gaia.Core/WeightFunctions/FloatSequenceWeightFunction, FloatSequenceWeightFunction.h line 36: "Not in the pilot: ThresholdMaxAttribute, a description for loading from a file."
- Gaia.Core/WeightFunctions/FloatSequenceWeightFunction, FloatSequenceWeightFunction.h line 38: "Not in the pilot: RerollOnSelectAttribute, a description for loading from a file."
- Gaia.Core/WeightFunctions/FloatSequenceWeightFunction, FloatSequenceWeightFunction.h line 40: "Not in the pilot: Builder, a description for loading from a file."
- Gaia.Core/WeightFunctions/FloatSequenceWeightFunction, FloatSequenceWeightFunction.h line 42: "Not in the pilot: EntrySlot, a description for loading from a file."
- Gaia.Core/WeightFunctions/FloatSequenceWeightFunction, FloatSequenceWeightFunction.h line 44: "Not in the pilot: DefaultSlot, a description for loading from a file."
- Gaia.Core/WeightFunctions/FloatSequenceWeightFunction, FloatSequenceWeightFunction.h line 46: "Not in the pilot: Description, a description for loading from a file."
- Gaia.Core/WeightFunctions/FloatSequenceWeightFunction, FloatSequenceWeightFunction.h line 82: "Not in the pilot: OnInit, which loads the function from a file."
- Gaia.Core/WeightFunctions/FloatSequenceWeightFunction, FloatSequenceWeightFunction.h line 116: "Not in the pilot: TryLoadEntry, which loads an entry from a file."
- Gaia.Core/WeightFunctions/WeightFunctionBase, WeightFunctionBase.h line 18: "Not in the pilot: IAiComponent, the interface the factories build through."
- Gaia.Core/WeightFunctions/WeightFunctionBase, WeightFunctionBase.h line 50: "Not in the pilot: Init, which loads the function from a file."
- Gaia.Core/WeightFunctions/WeightFunctionBase, WeightFunctionBase.h line 52: "Not in the pilot: OnInit, which loads the derived function from a file."
- Gaia.Core/WeightFunctions/WeightValues, WeightValues.h line 60: "Not in the pilot: AddendAttribute, a description for loading from a file."
- Gaia.Core/WeightFunctions/WeightValues, WeightValues.h line 62: "Not in the pilot: MultiplierAttribute, a description for loading from a file."
- Gaia.Core/WeightFunctions/WeightValues, WeightValues.h line 64: "Not in the pilot: RankAttribute, a description for loading from a file."
- Gaia.Core/WeightFunctions/WeightValues, WeightValues.h line 66: "Not in the pilot: VetoAttribute, a description for loading from a file."
- Gaia.Core/WeightFunctions/WeightValues, WeightValues.h line 68: "Not in the pilot: Attributes, a description for loading from a file."
- Gaia.Core/WeightFunctions/WeightValues, WeightValues.h line 70: "Not in the pilot: Description, a description for loading from a file."
- Gaia.Core/WeightFunctions/WeightValues, WeightValues.h line 72: "Not in the pilot: DescribeAttributes, a description for loading from a file."
- Gaia.Core/WeightFunctions/WeightValues, WeightValues.h line 74: "Not in the pilot: Number, which prints a default for a description for loading from a file."
- Gaia.Core/WeightFunctions/WeightValues, WeightValues.h line 76: "Not in the pilot: TryRead(SpecificationNode, out WeightValues), which reads values from a file."
- Gaia.Core/WeightFunctions/WeightValues, WeightValues.h line 78: "Not in the pilot: TryRead(SpecificationNode, WeightValues, out WeightValues), which reads values from a file."

## Pending loading

Each `// Pending loading:` line, accepted for now as an allowed omission while the loading layer is
ported. This list must shrink to nothing. 0 lines.

None.

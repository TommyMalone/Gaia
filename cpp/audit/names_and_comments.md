# Members and comments, C# against C++

Written by `cpp/tools/compare_names_and_comments.py`. Members are compared for library files and spec
helpers; spec files' tests are compared by `count_specs.py`. "Allowed" counts the differences the
script's rules accept; "Local names" counts the parameters, locals and spec fixture fields
checked; "Reported" counts the rest, each listed below.

| File | C# members | Matched | Allowed | C# comment blocks | Matched | Allowed | Local names | Reported |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Gaia.Core.HostSpecs/BrainSwapHostSpec | 0 | 0 | 0 | 3 | 3 | 0 | 12 | 0 |
| Gaia.Core.HostSpecs/GameDefinedConsiderationHostSpec | 0 | 0 | 0 | 48 | 48 | 0 | 63 | 0 |
| Gaia.Core.HostSpecs/GeometryHostSpec | 0 | 0 | 0 | 45 | 45 | 0 | 174 | 0 |
| Gaia.Core.HostSpecs/HandAssembledBrainHostSpec | 0 | 0 | 0 | 5 | 5 | 0 | 8 | 0 |
| Gaia.Core.HostSpecs/HostRecordAction | 11 | 11 | 0 | 8 | 7 | 1 | 6 | 0 |
| Gaia.Core.HostSpecs/ListLogSink | 6 | 6 | 0 | 5 | 5 | 0 | 6 | 0 |
| Gaia.Core.HostSpecs/LoadedBrainHostSpec | 0 | 0 | 0 | 13 | 12 | 1 | 31 | 0 |
| Gaia.Core.HostSpecs/SpecificationNodeHostSpec | 0 | 0 | 0 | 2 | 0 | 2 | 31 | 0 |
| Gaia.Core.Tests/Actions/PauseActionSpec | 0 | 0 | 0 | 5 | 5 | 0 | 11 | 0 |
| Gaia.Core.Tests/Actions/SubreasonerActionSpec | 0 | 0 | 0 | 37 | 37 | 0 | 67 | 0 |
| Gaia.Core.Tests/Blackboards/BlackboardSpec | 0 | 0 | 0 | 4 | 4 | 0 | 6 | 0 |
| Gaia.Core.Tests/Brains/BrainSpec | 0 | 0 | 0 | 12 | 10 | 2 | 39 | 0 |
| Gaia.Core.Tests/Considerations/DistanceConsiderationSpec | 0 | 0 | 0 | 5 | 5 | 0 | 20 | 0 |
| Gaia.Core.Tests/Considerations/EntityExistsConsiderationSpec | 0 | 0 | 0 | 5 | 5 | 0 | 11 | 0 |
| Gaia.Core.Tests/Considerations/ExecutionHistoryConsiderationSpec | 0 | 0 | 0 | 18 | 18 | 0 | 31 | 0 |
| Gaia.Core.Tests/Considerations/GroupConsiderationBaseSpec | 0 | 0 | 0 | 4 | 4 | 0 | 19 | 0 |
| Gaia.Core.Tests/Considerations/GroupConsiderationSpec | 0 | 0 | 0 | 11 | 11 | 0 | 98 | 0 |
| Gaia.Core.Tests/Considerations/TuningConsiderationSpec | 0 | 0 | 0 | 2 | 2 | 0 | 12 | 0 |
| Gaia.Core.Tests/Considerations/VariableConsiderationSpec | 0 | 0 | 0 | 7 | 7 | 0 | 39 | 0 |
| Gaia.Core.Tests/Considerations/WeightedConsiderationBaseSpec | 0 | 0 | 0 | 2 | 2 | 0 | 0 | 0 |
| Gaia.Core.Tests/Curves/CurveSpec | 0 | 0 | 0 | 9 | 9 | 0 | 30 | 0 |
| Gaia.Core.Tests/DataStores/DataStoreBaseSpec | 0 | 0 | 0 | 24 | 24 | 0 | 65 | 0 |
| Gaia.Core.Tests/Entities/EntitySpec | 0 | 0 | 0 | 11 | 11 | 0 | 34 | 0 |
| Gaia.Core.Tests/Factories/AiCreationDataSpec | 0 | 0 | 0 | 2 | 2 | 0 | 17 | 0 |
| Gaia.Core.Tests/Factories/AttributeDescriptionSpec | 0 | 0 | 0 | 3 | 3 | 0 | 9 | 0 |
| Gaia.Core.Tests/Factories/ComponentFactorySpec | 0 | 0 | 0 | 19 | 19 | 0 | 104 | 0 |
| Gaia.Core.Tests/Factories/DescriptionBuilderSpec | 0 | 0 | 0 | 1 | 1 | 0 | 9 | 0 |
| Gaia.Core.Tests/Factories/DescriptionSpec | 0 | 0 | 0 | 21 | 21 | 0 | 101 | 0 |
| Gaia.Core.Tests/Factories/FactorySetSpec | 0 | 0 | 0 | 23 | 23 | 0 | 102 | 0 |
| Gaia.Core.Tests/Factories/GaiaLoaderSpec | 0 | 0 | 0 | 7 | 6 | 1 | 78 | 0 |
| Gaia.Core.Tests/Factories/SlotDescriptionSpec | 0 | 0 | 0 | 1 | 1 | 0 | 1 | 0 |
| Gaia.Core.Tests/Helpers/LoadableComponent | 4 | 4 | 0 | 4 | 4 | 0 | 1 | 0 |
| Gaia.Core.Tests/Helpers/LoadingSpecHelpers | 2 | 2 | 0 | 2 | 2 | 0 | 4 | 0 |
| Gaia.Core.Tests/Helpers/RecordAction | 15 | 15 | 0 | 12 | 12 | 0 | 9 | 0 |
| Gaia.Core.Tests/Helpers/RecordActionFactory | 6 | 6 | 0 | 3 | 3 | 0 | 5 | 0 |
| Gaia.Core.Tests/Helpers/RecordingGroupConsideration | 11 | 11 | 0 | 11 | 11 | 0 | 3 | 0 |
| Gaia.Core.Tests/Helpers/RecordingLogSink | 5 | 5 | 0 | 4 | 4 | 0 | 4 | 0 |
| Gaia.Core.Tests/Helpers/RecordingWeightFunction | 16 | 16 | 0 | 17 | 17 | 0 | 5 | 0 |
| Gaia.Core.Tests/Helpers/StubConsideration | 7 | 7 | 0 | 8 | 8 | 0 | 3 | 0 |
| Gaia.Core.Tests/Helpers/StubDataStore | 4 | 4 | 0 | 3 | 3 | 0 | 3 | 0 |
| Gaia.Core.Tests/Helpers/StubEntity | 2 | 2 | 0 | 2 | 2 | 0 | 1 | 0 |
| Gaia.Core.Tests/Helpers/StubOption | 3 | 3 | 0 | 5 | 5 | 0 | 5 | 0 |
| Gaia.Core.Tests/Helpers/StubWeightedConsideration | 7 | 7 | 0 | 8 | 8 | 0 | 3 | 0 |
| Gaia.Core.Tests/Helpers/UnloadableComponent | 2 | 2 | 0 | 2 | 2 | 0 | 1 | 0 |
| Gaia.Core.Tests/Integration/AllocationSpec | 0 | 0 | 0 | 8 | 8 | 0 | 85 | 0 |
| Gaia.Core.Tests/Integration/DeterminismSpec | 0 | 0 | 0 | 6 | 6 | 0 | 38 | 0 |
| Gaia.Core.Tests/Integration/GuardSpec | 0 | 0 | 0 | 28 | 28 | 0 | 19 | 0 |
| Gaia.Core.Tests/Integration/LoadedGuardSpec | 0 | 0 | 0 | 13 | 13 | 0 | 14 | 0 |
| Gaia.Core.Tests/Integration/LoadedSniperSpec | 0 | 0 | 0 | 20 | 20 | 0 | 27 | 0 |
| Gaia.Core.Tests/Integration/MalformedConfigurationSpec | 0 | 0 | 0 | 16 | 16 | 0 | 61 | 0 |
| Gaia.Core.Tests/Integration/RandomizedCooldownSpec | 0 | 0 | 0 | 5 | 5 | 0 | 8 | 0 |
| Gaia.Core.Tests/Integration/SniperSpec | 0 | 0 | 0 | 25 | 25 | 0 | 45 | 0 |
| Gaia.Core.Tests/Options/ConsiderationAndActionOptionSpec | 0 | 0 | 0 | 9 | 9 | 0 | 49 | 0 |
| Gaia.Core.Tests/Options/OptionBaseSpec | 0 | 0 | 0 | 6 | 6 | 0 | 13 | 0 |
| Gaia.Core.Tests/Reasoners/DualUtilityReasonerSpec | 0 | 0 | 0 | 24 | 23 | 1 | 46 | 0 |
| Gaia.Core.Tests/Reasoners/RuleBasedReasonerSpec | 0 | 0 | 0 | 28 | 28 | 0 | 27 | 0 |
| Gaia.Core.Tests/Reasoners/SequenceReasonerSpec | 0 | 0 | 0 | 24 | 24 | 0 | 15 | 0 |
| Gaia.Core.Tests/Regions/BoundaryToleranceOverDistanceSpec | 0 | 0 | 0 | 32 | 32 | 0 | 47 | 0 |
| Gaia.Core.Tests/Regions/BoxRegionSpec | 0 | 0 | 0 | 8 | 8 | 0 | 47 | 0 |
| Gaia.Core.Tests/Regions/CapsuleRegionSpec | 0 | 0 | 0 | 10 | 10 | 0 | 47 | 0 |
| Gaia.Core.Tests/Regions/CircleRegionSpec | 0 | 0 | 0 | 11 | 11 | 0 | 56 | 0 |
| Gaia.Core.Tests/Regions/ConvexHullRegionSpec | 0 | 0 | 0 | 18 | 18 | 0 | 98 | 0 |
| Gaia.Core.Tests/Regions/CylinderRegionSpec | 0 | 0 | 0 | 8 | 8 | 0 | 45 | 0 |
| Gaia.Core.Tests/Regions/ExtrudedPolygonRegionSpec | 0 | 0 | 0 | 4 | 4 | 0 | 35 | 0 |
| Gaia.Core.Tests/Regions/PolygonRegionSpec | 0 | 0 | 0 | 16 | 16 | 0 | 110 | 0 |
| Gaia.Core.Tests/Regions/RectangleRegionSpec | 0 | 0 | 0 | 6 | 6 | 0 | 49 | 0 |
| Gaia.Core.Tests/Regions/RegionLoadingSpec | 0 | 0 | 0 | 6 | 6 | 0 | 6 | 0 |
| Gaia.Core.Tests/Regions/RegionSpecHelpers | 11 | 11 | 0 | 11 | 11 | 0 | 33 | 0 |
| Gaia.Core.Tests/Regions/SectorRegionSpec | 0 | 0 | 0 | 11 | 11 | 0 | 72 | 0 |
| Gaia.Core.Tests/Regions/SphereRegionSpec | 0 | 0 | 0 | 23 | 23 | 0 | 91 | 0 |
| Gaia.Core.Tests/Services/Diagnostics/BrainMonitorSpec | 0 | 0 | 0 | 2 | 2 | 0 | 14 | 0 |
| Gaia.Core.Tests/Services/Diagnostics/DecisionHistorySpec | 0 | 0 | 0 | 6 | 6 | 0 | 14 | 0 |
| Gaia.Core.Tests/Services/Diagnostics/DecisionHistoryWriterSpec | 0 | 0 | 0 | 4 | 4 | 0 | 22 | 0 |
| Gaia.Core.Tests/Services/Diagnostics/MonitorSettingsSpec | 0 | 0 | 0 | 3 | 3 | 0 | 4 | 0 |
| Gaia.Core.Tests/Services/Diagnostics/ReasonerMonitorSpec | 0 | 0 | 0 | 8 | 8 | 0 | 28 | 0 |
| Gaia.Core.Tests/Services/Log/LogSinkSpec | 0 | 0 | 0 | 4 | 0 | 4 | 1 | 0 |
| Gaia.Core.Tests/Services/Random/FixedRandomSourceSpec | 0 | 0 | 0 | 1 | 1 | 0 | 0 | 0 |
| Gaia.Core.Tests/Services/Random/Xoshiro128RandomSourceSpec | 0 | 0 | 0 | 5 | 4 | 1 | 14 | 0 |
| Gaia.Core.Tests/Services/Time/SecondsSpec | 0 | 0 | 0 | 3 | 3 | 0 | 24 | 0 |
| Gaia.Core.Tests/Services/Time/SystemTimeSourceSpec | 0 | 0 | 0 | 2 | 2 | 0 | 2 | 0 |
| Gaia.Core.Tests/Spatial/PlaneSpec | 0 | 0 | 0 | 3 | 2 | 1 | 7 | 0 |
| Gaia.Core.Tests/Spatial/RotationSpec | 0 | 0 | 0 | 14 | 12 | 2 | 44 | 0 |
| Gaia.Core.Tests/Spatial/TransformSpec | 0 | 0 | 0 | 15 | 13 | 2 | 81 | 0 |
| Gaia.Core.Tests/Spatial/Vector2Spec | 0 | 0 | 0 | 2 | 2 | 0 | 12 | 0 |
| Gaia.Core.Tests/Spatial/Vector3Spec | 0 | 0 | 0 | 2 | 2 | 0 | 6 | 0 |
| Gaia.Core.Tests/Specifications/EnumerationTableSpec | 0 | 0 | 0 | 9 | 9 | 0 | 10 | 0 |
| Gaia.Core.Tests/Specifications/SpecificationNodeSpec | 0 | 0 | 0 | 19 | 19 | 0 | 135 | 0 |
| Gaia.Core.Tests/Specifications/ValueParsingSpec | 0 | 0 | 0 | 11 | 11 | 0 | 36 | 0 |
| Gaia.Core.Tests/Specifications/XmlSpecificationReaderSpec | 0 | 0 | 0 | 10 | 10 | 0 | 74 | 0 |
| Gaia.Core.Tests/Specifications/XmlSpecificationWriterSpec | 0 | 0 | 0 | 14 | 14 | 0 | 106 | 0 |
| Gaia.Core.Tests/Strings/AiStringSpec | 0 | 0 | 0 | 4 | 2 | 2 | 3 | 0 |
| Gaia.Core.Tests/Strings/AiStringTableSpec | 0 | 0 | 0 | 3 | 3 | 0 | 9 | 0 |
| Gaia.Core.Tests/Targets/TargetSpec | 0 | 0 | 0 | 5 | 5 | 0 | 51 | 0 |
| Gaia.Core.Tests/WeightFunctions/BooleanWeightFunctionSpec | 0 | 0 | 0 | 2 | 2 | 0 | 10 | 0 |
| Gaia.Core.Tests/WeightFunctions/ConstantWeightFunctionSpec | 0 | 0 | 0 | 6 | 6 | 0 | 29 | 0 |
| Gaia.Core.Tests/WeightFunctions/CurveWeightFunctionSpec | 0 | 0 | 0 | 9 | 8 | 1 | 58 | 0 |
| Gaia.Core.Tests/WeightFunctions/FloatSequenceWeightFunctionSpec | 0 | 0 | 0 | 16 | 15 | 1 | 54 | 0 |
| Gaia.Core.Tests/WeightFunctions/StringWeightFunctionSpec | 0 | 0 | 0 | 1 | 1 | 0 | 8 | 0 |
| Gaia.Core.Tests/WeightFunctions/WeightFunctionConversionSpec | 0 | 0 | 0 | 2 | 0 | 2 | 4 | 0 |
| Gaia.Core.Tests/WeightFunctions/WeightValuesSpec | 0 | 0 | 0 | 4 | 3 | 1 | 7 | 0 |
| Gaia.Core/Actions/ActionBase | 14 | 14 | 0 | 14 | 14 | 0 | 3 | 0 |
| Gaia.Core/Actions/PauseAction | 14 | 14 | 0 | 11 | 11 | 0 | 4 | 0 |
| Gaia.Core/Actions/SubreasonerAction | 17 | 17 | 0 | 14 | 14 | 0 | 8 | 0 |
| Gaia.Core/Actions/SubreasonerCompletion | 4 | 4 | 0 | 4 | 4 | 0 | 0 | 0 |
| Gaia.Core/Blackboards/BrainBlackboard | 1 | 1 | 0 | 1 | 1 | 0 | 0 | 0 |
| Gaia.Core/Blackboards/WorldBlackboard | 1 | 1 | 0 | 1 | 1 | 0 | 0 | 0 |
| Gaia.Core/Brains/Brain | 21 | 18 | 3 | 21 | 17 | 4 | 6 | 0 |
| Gaia.Core/Considerations/BooleanOperator | 4 | 4 | 0 | 4 | 4 | 0 | 0 | 0 |
| Gaia.Core/Considerations/BooleanVariableConsideration | 6 | 6 | 0 | 5 | 5 | 0 | 4 | 0 |
| Gaia.Core/Considerations/ConsiderationBase | 14 | 14 | 0 | 14 | 14 | 0 | 6 | 0 |
| Gaia.Core/Considerations/ConsiderationSet | 16 | 16 | 0 | 17 | 16 | 1 | 14 | 0 |
| Gaia.Core/Considerations/DistanceConsideration | 17 | 17 | 0 | 13 | 13 | 0 | 15 | 0 |
| Gaia.Core/Considerations/EntityExistsConsideration | 7 | 7 | 0 | 6 | 6 | 0 | 6 | 0 |
| Gaia.Core/Considerations/ExecutionHistoryConsideration | 27 | 27 | 0 | 25 | 25 | 0 | 16 | 0 |
| Gaia.Core/Considerations/FloatVariableConsideration | 6 | 6 | 0 | 5 | 5 | 0 | 4 | 0 |
| Gaia.Core/Considerations/GroupConsideration | 15 | 15 | 0 | 13 | 11 | 2 | 27 | 0 |
| Gaia.Core/Considerations/GroupConsiderationBase | 15 | 15 | 0 | 14 | 13 | 1 | 5 | 0 |
| Gaia.Core/Considerations/IntVariableConsideration | 6 | 6 | 0 | 5 | 5 | 0 | 4 | 0 |
| Gaia.Core/Considerations/RankOperator | 4 | 4 | 0 | 4 | 4 | 0 | 0 | 0 |
| Gaia.Core/Considerations/StringVariableConsideration | 6 | 6 | 0 | 5 | 5 | 0 | 4 | 0 |
| Gaia.Core/Considerations/TuningConsideration | 7 | 7 | 0 | 6 | 6 | 0 | 4 | 0 |
| Gaia.Core/Considerations/VariableConsiderationBase | 16 | 16 | 0 | 15 | 14 | 1 | 15 | 0 |
| Gaia.Core/Considerations/WeightedConsiderationBase | 10 | 10 | 0 | 10 | 8 | 2 | 5 | 0 |
| Gaia.Core/Curves/Curve | 11 | 11 | 0 | 12 | 12 | 0 | 28 | 0 |
| Gaia.Core/Curves/CurveKeyframe | 8 | 8 | 0 | 8 | 8 | 0 | 8 | 0 |
| Gaia.Core/DataStores/DataStoreBase | 39 | 39 | 0 | 35 | 32 | 3 | 57 | 0 |
| Gaia.Core/DataStores/DataStoreEntry | 4 | 4 | 0 | 4 | 4 | 0 | 2 | 0 |
| Gaia.Core/DataStores/DataStoreEntryEnumerator | 7 | 7 | 0 | 7 | 4 | 3 | 1 | 0 |
| Gaia.Core/DataStores/DataStoreValueType | 9 | 9 | 0 | 1 | 1 | 0 | 0 | 0 |
| Gaia.Core/Entities/Actor | 3 | 3 | 0 | 3 | 3 | 0 | 0 | 0 |
| Gaia.Core/Entities/Contact | 1 | 1 | 0 | 1 | 1 | 0 | 0 | 0 |
| Gaia.Core/Entities/EntityBase | 6 | 6 | 0 | 6 | 5 | 1 | 0 | 0 |
| Gaia.Core/Entities/Threat | 3 | 3 | 0 | 3 | 3 | 0 | 0 | 0 |
| Gaia.Core/Factories/AiCreationData | 16 | 16 | 0 | 16 | 16 | 0 | 8 | 0 |
| Gaia.Core/Factories/AttributeDescription | 16 | 16 | 0 | 16 | 16 | 0 | 33 | 0 |
| Gaia.Core/Factories/AttributeKind | 10 | 10 | 0 | 1 | 1 | 0 | 0 | 0 |
| Gaia.Core/Factories/ComponentDescription | 15 | 15 | 0 | 16 | 16 | 0 | 35 | 0 |
| Gaia.Core/Factories/ComponentFactory | 11 | 11 | 0 | 7 | 7 | 0 | 16 | 0 |
| Gaia.Core/Factories/ConceptualAbstraction | 8 | 8 | 0 | 1 | 1 | 0 | 0 | 0 |
| Gaia.Core/Factories/DescriptionBuilder | 21 | 21 | 0 | 16 | 15 | 1 | 30 | 0 |
| Gaia.Core/Factories/FactorySet | 12 | 12 | 0 | 12 | 12 | 0 | 1 | 0 |
| Gaia.Core/Factories/GaiaLoader | 16 | 15 | 1 | 11 | 10 | 1 | 31 | 0 |
| Gaia.Core/Factories/IAiComponent | 2 | 2 | 0 | 2 | 2 | 0 | 1 | 0 |
| Gaia.Core/Factories/IComponentFactory | 4 | 4 | 0 | 4 | 4 | 0 | 2 | 0 |
| Gaia.Core/Factories/SlotDescription | 11 | 11 | 0 | 11 | 11 | 0 | 17 | 0 |
| Gaia.Core/Factories/StoreKind | 3 | 3 | 0 | 3 | 3 | 0 | 0 | 0 |
| Gaia.Core/Options/ConsiderationAndActionOption | 8 | 8 | 0 | 5 | 5 | 0 | 6 | 0 |
| Gaia.Core/Options/OptionBase | 27 | 27 | 0 | 26 | 23 | 3 | 15 | 0 |
| Gaia.Core/Reasoners/DualUtilityReasoner | 9 | 9 | 0 | 11 | 11 | 0 | 14 | 0 |
| Gaia.Core/Reasoners/ReasonerBase | 28 | 28 | 0 | 30 | 28 | 2 | 13 | 0 |
| Gaia.Core/Reasoners/RuleBasedReasoner | 3 | 3 | 0 | 2 | 2 | 0 | 2 | 0 |
| Gaia.Core/Reasoners/SequenceReasoner | 7 | 7 | 0 | 9 | 9 | 0 | 0 | 0 |
| Gaia.Core/Regions/BoxRegion | 11 | 11 | 0 | 7 | 7 | 0 | 7 | 0 |
| Gaia.Core/Regions/CapsuleRegion | 11 | 11 | 0 | 6 | 6 | 0 | 11 | 0 |
| Gaia.Core/Regions/CircleRegion | 8 | 8 | 0 | 5 | 5 | 0 | 5 | 0 |
| Gaia.Core/Regions/ConvexHullRegion | 25 | 25 | 0 | 21 | 20 | 1 | 30 | 0 |
| Gaia.Core/Regions/CylinderRegion | 11 | 11 | 0 | 7 | 7 | 0 | 10 | 0 |
| Gaia.Core/Regions/ExtrudedPolygonRegion | 9 | 9 | 0 | 6 | 6 | 0 | 7 | 0 |
| Gaia.Core/Regions/PlanarRegionBase | 4 | 4 | 0 | 4 | 4 | 0 | 4 | 0 |
| Gaia.Core/Regions/PolygonRegion | 5 | 5 | 0 | 4 | 4 | 0 | 5 | 0 |
| Gaia.Core/Regions/PolygonRegionBase | 19 | 19 | 0 | 22 | 22 | 0 | 33 | 0 |
| Gaia.Core/Regions/RectangleRegion | 11 | 11 | 0 | 7 | 7 | 0 | 10 | 0 |
| Gaia.Core/Regions/RegionBase | 31 | 31 | 0 | 30 | 30 | 0 | 30 | 0 |
| Gaia.Core/Regions/SectorRegion | 18 | 18 | 0 | 15 | 15 | 0 | 23 | 0 |
| Gaia.Core/Regions/SphereRegion | 8 | 8 | 0 | 5 | 5 | 0 | 7 | 0 |
| Gaia.Core/Services/Diagnostics/BrainMonitor | 10 | 10 | 0 | 9 | 9 | 0 | 7 | 0 |
| Gaia.Core/Services/Diagnostics/DecisionCycle | 6 | 6 | 0 | 6 | 6 | 0 | 4 | 0 |
| Gaia.Core/Services/Diagnostics/DecisionHistory | 15 | 15 | 0 | 11 | 11 | 0 | 11 | 0 |
| Gaia.Core/Services/Diagnostics/DecisionHistoryWriter | 8 | 8 | 0 | 8 | 6 | 2 | 19 | 0 |
| Gaia.Core/Services/Diagnostics/DecisionRecord | 6 | 6 | 0 | 6 | 6 | 0 | 4 | 0 |
| Gaia.Core/Services/Diagnostics/MonitorSettings | 7 | 7 | 0 | 7 | 7 | 0 | 6 | 0 |
| Gaia.Core/Services/Diagnostics/ReasonerMonitor | 15 | 15 | 0 | 10 | 10 | 0 | 8 | 0 |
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
| Gaia.Core/Services/Time/Seconds | 16 | 15 | 1 | 4 | 4 | 0 | 18 | 0 |
| Gaia.Core/Services/Time/SystemTimeSource | 4 | 4 | 0 | 3 | 2 | 1 | 0 | 0 |
| Gaia.Core/Spatial/MathHelpers | 8 | 8 | 0 | 8 | 8 | 0 | 13 | 0 |
| Gaia.Core/Spatial/Plane | 13 | 12 | 1 | 8 | 8 | 0 | 12 | 0 |
| Gaia.Core/Spatial/Rotation | 20 | 19 | 1 | 14 | 14 | 0 | 27 | 0 |
| Gaia.Core/Spatial/Transform | 23 | 22 | 1 | 17 | 17 | 0 | 23 | 0 |
| Gaia.Core/Spatial/Vector2 | 22 | 21 | 1 | 12 | 12 | 0 | 23 | 0 |
| Gaia.Core/Spatial/Vector3 | 22 | 21 | 1 | 12 | 12 | 0 | 24 | 0 |
| Gaia.Core/Specifications/EnumerationTable | 11 | 11 | 0 | 12 | 11 | 1 | 17 | 0 |
| Gaia.Core/Specifications/SpecificationNode | 69 | 69 | 0 | 63 | 62 | 1 | 147 | 0 |
| Gaia.Core/Specifications/ValueParsing | 9 | 9 | 0 | 10 | 10 | 0 | 28 | 0 |
| Gaia.Core/Specifications/XmlSpecificationReader | 8 | 8 | 0 | 15 | 14 | 1 | 37 | 0 |
| Gaia.Core/Specifications/XmlSpecificationWriter | 8 | 8 | 0 | 6 | 6 | 0 | 27 | 0 |
| Gaia.Core/Strings/AiString | 14 | 12 | 2 | 8 | 7 | 1 | 6 | 0 |
| Gaia.Core/Strings/AiStringTable | 11 | 10 | 1 | 12 | 10 | 2 | 9 | 0 |
| Gaia.Core/Targets/ByNameTarget | 15 | 15 | 0 | 11 | 11 | 0 | 11 | 0 |
| Gaia.Core/Targets/PositionTarget | 7 | 7 | 0 | 4 | 4 | 0 | 4 | 0 |
| Gaia.Core/Targets/SelfTarget | 9 | 9 | 0 | 8 | 8 | 0 | 3 | 0 |
| Gaia.Core/Targets/TargetBase | 8 | 8 | 0 | 8 | 8 | 0 | 6 | 0 |
| Gaia.Core/WeightFunctions/BooleanWeightFunction | 12 | 12 | 0 | 9 | 9 | 0 | 8 | 0 |
| Gaia.Core/WeightFunctions/ConstantWeightFunction | 11 | 11 | 0 | 10 | 10 | 0 | 6 | 0 |
| Gaia.Core/WeightFunctions/CurveWeightFunction | 24 | 24 | 0 | 13 | 13 | 0 | 25 | 0 |
| Gaia.Core/WeightFunctions/FloatSequenceEntry | 10 | 10 | 0 | 10 | 10 | 0 | 6 | 0 |
| Gaia.Core/WeightFunctions/FloatSequenceWeightFunction | 21 | 21 | 0 | 15 | 11 | 4 | 18 | 0 |
| Gaia.Core/WeightFunctions/StringWeightFunction | 15 | 15 | 0 | 9 | 9 | 0 | 11 | 0 |
| Gaia.Core/WeightFunctions/WeightFunctionBase | 15 | 15 | 0 | 15 | 12 | 3 | 6 | 0 |
| Gaia.Core/WeightFunctions/WeightValues | 24 | 23 | 1 | 14 | 14 | 0 | 22 | 0 |
| **Total** | **1398** | **1383** | **15** | **2088** | **2014** | **74** | **4620** | **0** |

## Reported

Nothing.

## Not yet ported

Each C# file with no C++ twin at the same path under `cpp/`.

- **Gaia.Core**: 0 files. 
- **Gaia.Core.Tests**: 0 files. 
- **Gaia.Core.HostSpecs**: 0 files. 

## Not in C++

Each C# file with no C++ twin on purpose, with the reason the script's list gives.

- Gaia.Core/Brains/FaultPolicy: the enum Brain.FaultPolicy and GaiaLoader.FaultPolicy read, which are not in C++ since the port throws no exception to catch ("FaultPolicy, Fault, Contain and the catch in Brain.Update" under "The reasoner, the brain and the actor" in "Calls made"; the // Not in C++: lines in Brain.h and GaiaLoader.h).
- Gaia.Core.Tests/Helpers/ThrowingAction: an action that throws, used only by BrainSpec.BuildThrowingBrain for the four fault tests, which are skipped and // Not in C++: since the port throws none ("RecordAction" under "Actions and options" in "Calls made").

## Host specs calling internal members

Each call in `cpp/Gaia.Core.HostSpecs/` to a member the library declares under
`// Internal to the library.`, which a host cannot reach in C#, or under `// Internal to the library,
and protected to a game's derived class.` reached other than from a host class derived from its own.

None.

## Not in the pilot

Each `// Not in the pilot:` line left in the C++. The marker is no longer accepted: the member it
names is reported above as missing, and the line goes when the member is ported or marked
`// Not in C++:` or `// Pending loading:`. 0 lines.

None.

## Pending loading

Each `// Pending loading:` line, accepted for now as an allowed omission while the loading layer is
ported. This list must shrink to nothing. 0 lines.

None.

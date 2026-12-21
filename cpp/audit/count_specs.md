# Spec counts, C# against C++

Written by `cpp/tools/count_specs.py`. A C# test is ported when a C++ test has its name, skipped when a
`// Skipped:` comment in the C++ names it, and missing otherwise. Assertions are counted as statements
in the source, so a check inside a loop over `[TestCase]` rows counts once on each side.

| Spec file | C# tests | `[TestCase]` rows | C++ tests | Skipped | Pending loading | Missing | C++ only | C# assertions (ported tests) | C++ assertions | Literal differences | Cannot fail |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Blackboards/BlackboardSpec | 4 | 0 | 4 | 0 | 0 | 0 | 0 | 11 | 11 | 0 | 0 |
| Brains/BrainSpec | 25 | 0 | 11 | 14 | 0 | 0 | 0 | 17 | 17 | 0 | 0 |
| Considerations/EntityExistsConsiderationSpec | 8 | 0 | 7 | 1 | 0 | 0 | 0 | 12 | 12 | 0 | 0 |
| Considerations/ExecutionHistoryConsiderationSpec | 27 | 0 | 22 | 5 | 0 | 0 | 0 | 38 | 38 | 0 | 0 |
| Considerations/TuningConsiderationSpec | 4 | 0 | 1 | 3 | 0 | 0 | 0 | 1 | 1 | 0 | 0 |
| Considerations/VariableConsiderationSpec | 18 | 0 | 7 | 11 | 0 | 0 | 0 | 12 | 12 | 0 | 0 |
| Considerations/WeightedConsiderationBaseSpec | 6 | 0 | 6 | 0 | 0 | 0 | 0 | 10 | 10 | 0 | 0 |
| DataStores/DataStoreBaseSpec | 32 | 0 | 32 | 0 | 0 | 0 | 0 | 69 | 69 | 0 | 0 |
| Entities/EntitySpec | 13 | 0 | 13 | 0 | 0 | 0 | 0 | 28 | 28 | 0 | 0 |
| Integration/AllocationSpec | 7 | 0 | 3 | 5 | 0 | 0 | 1 | 3 | 9 | 1 | 0 |
| Integration/GuardSpec | 9 | 0 | 9 | 0 | 0 | 0 | 0 | 9 | 9 | 0 | 0 |
| Options/ConsiderationAndActionOptionSpec | 13 | 0 | 1 | 12 | 0 | 0 | 0 | 2 | 2 | 0 | 0 |
| Options/OptionBaseSpec | 7 | 0 | 6 | 1 | 0 | 0 | 0 | 6 | 6 | 0 | 0 |
| Reasoners/DualUtilityReasonerSpec | 20 | 0 | 14 | 6 | 0 | 0 | 0 | 18 | 18 | 0 | 0 |
| Services/Log/LogSinkSpec | 5 | 0 | 5 | 0 | 0 | 0 | 0 | 9 | 9 | 0 | 0 |
| Services/Random/FixedRandomSourceSpec | 5 | 0 | 5 | 0 | 0 | 0 | 0 | 10 | 10 | 0 | 0 |
| Services/Random/Xoshiro128RandomSourceSpec | 9 | 0 | 9 | 0 | 0 | 0 | 0 | 20 | 20 | 0 | 0 |
| Services/Time/SecondsSpec | 12 | 0 | 11 | 1 | 0 | 0 | 0 | 19 | 19 | 0 | 0 |
| Services/Time/SystemTimeSourceSpec | 1 | 0 | 1 | 0 | 0 | 0 | 0 | 1 | 1 | 0 | 0 |
| Spatial/RotationSpec | 17 | 0 | 16 | 1 | 0 | 0 | 0 | 12 | 12 | 0 | 0 |
| Spatial/Vector3Spec | 2 | 0 | 2 | 0 | 0 | 0 | 0 | 9 | 7 | 2 | 0 |
| Strings/AiStringSpec | 3 | 0 | 2 | 1 | 0 | 0 | 0 | 8 | 8 | 0 | 0 |
| Strings/AiStringTableSpec | 2 | 0 | 2 | 0 | 0 | 0 | 0 | 5 | 5 | 0 | 0 |
| WeightFunctions/BooleanWeightFunctionSpec | 5 | 0 | 2 | 3 | 0 | 0 | 0 | 5 | 5 | 0 | 0 |
| WeightFunctions/ConstantWeightFunctionSpec | 11 | 0 | 2 | 9 | 0 | 0 | 0 | 7 | 7 | 0 | 0 |
| WeightFunctions/FloatSequenceWeightFunctionSpec | 27 | 0 | 15 | 12 | 0 | 0 | 0 | 24 | 24 | 0 | 0 |
| WeightFunctions/WeightValuesSpec | 9 | 0 | 7 | 2 | 0 | 0 | 0 | 19 | 19 | 0 | 0 |
| Integration/GuardTraceSpec (no C# twin) | 0 | 0 | 1 | 0 | 0 | 0 | 1 | 0 | 2 | 0 | 0 |
| Porting/PortingSpec (no C# twin) | 0 | 0 | 4 | 0 | 0 | 0 | 4 | 0 | 15 | 0 | 0 |
| **Total** | 301 | 0 | 220 | 87 | 0 | 0 | 6 | 384 | 405 | 3 | 0 |

## Assertions that cannot fail

An assertion holding `true ||` or `|| true`, comparing a value with itself, or checking a bare literal,
and a ported test with no assertion where its C# twin has some.

None.

## Spec files not yet ported

Each C# spec file with no C++ twin, with its tests, which the table above does not count. 57 files, 730 tests.

- Actions/PauseActionSpec: 11 tests
- Actions/SubreasonerActionSpec: 28 tests
- Considerations/DistanceConsiderationSpec: 12 tests
- Considerations/GroupConsiderationBaseSpec: 6 tests
- Considerations/GroupConsiderationSpec: 32 tests
- Curves/CurveSpec: 18 tests
- Factories/AiCreationDataSpec: 3 tests
- Factories/AttributeDescriptionSpec: 5 tests
- Factories/ComponentFactorySpec: 35 tests
- Factories/DescriptionBuilderSpec: 11 tests
- Factories/DescriptionSpec: 15 tests
- Factories/FactorySetSpec: 21 tests
- Factories/GaiaLoaderSpec: 17 tests
- Factories/SlotDescriptionSpec: 1 tests
- Gaia.Core.HostSpecs/BrainSwapHostSpec: 1 tests, and its C++ folder does not exist yet
- Gaia.Core.HostSpecs/GameDefinedConsiderationHostSpec: 8 tests, and its C++ folder does not exist yet
- Gaia.Core.HostSpecs/GeometryHostSpec: 30 tests, and its C++ folder does not exist yet
- Gaia.Core.HostSpecs/HandAssembledBrainHostSpec: 5 tests, and its C++ folder does not exist yet
- Gaia.Core.HostSpecs/LoadedBrainHostSpec: 7 tests, and its C++ folder does not exist yet
- Gaia.Core.HostSpecs/SpecificationNodeHostSpec: 9 tests, and its C++ folder does not exist yet
- Integration/DeterminismSpec: 2 tests
- Integration/LoadedGuardSpec: 4 tests
- Integration/LoadedSniperSpec: 13 tests
- Integration/MalformedConfigurationSpec: 5 tests
- Integration/RandomizedCooldownSpec: 2 tests
- Integration/SniperSpec: 13 tests
- Reasoners/RuleBasedReasonerSpec: 15 tests
- Reasoners/SequenceReasonerSpec: 11 tests
- Regions/BoundaryToleranceOverDistanceSpec: 6 tests
- Regions/BoxRegionSpec: 14 tests
- Regions/CapsuleRegionSpec: 14 tests
- Regions/CircleRegionSpec: 19 tests
- Regions/ConvexHullRegionSpec: 22 tests
- Regions/CylinderRegionSpec: 15 tests
- Regions/ExtrudedPolygonRegionSpec: 12 tests
- Regions/PolygonRegionSpec: 23 tests
- Regions/RectangleRegionSpec: 17 tests
- Regions/RegionLoadingSpec: 1 tests
- Regions/SectorRegionSpec: 16 tests
- Regions/SphereRegionSpec: 24 tests
- Services/Diagnostics/BrainMonitorSpec: 4 tests
- Services/Diagnostics/DecisionHistorySpec: 9 tests
- Services/Diagnostics/DecisionHistoryWriterSpec: 6 tests
- Services/Diagnostics/MonitorSettingsSpec: 6 tests
- Services/Diagnostics/ReasonerMonitorSpec: 9 tests
- Spatial/PlaneSpec: 6 tests
- Spatial/TransformSpec: 14 tests
- Spatial/Vector2Spec: 6 tests
- Specifications/EnumerationTableSpec: 2 tests
- Specifications/SpecificationNodeSpec: 43 tests
- Specifications/ValueParsingSpec: 8 tests
- Specifications/XmlSpecificationReaderSpec: 26 tests
- Specifications/XmlSpecificationWriterSpec: 19 tests
- Targets/TargetSpec: 25 tests
- WeightFunctions/CurveWeightFunctionSpec: 16 tests
- WeightFunctions/StringWeightFunctionSpec: 7 tests
- WeightFunctions/WeightFunctionConversionSpec: 1 tests

## Pending loading

Each C# test the C++ marks `// Pending loading:`, accepted for now while the loading layer is ported.
This list must shrink to nothing. 0 tests.

None.

## Differences by file

### Brains/BrainSpec

- outside the tests (fixture and helpers): only in C#: `"Sentry"`
- skipped `CountsNoCyclesWhileDisabled`: which covers only BrainMonitor, not in the pilot.
- skipped `EnablesOnlyOnce`: which observes a restart through a SequenceReasoner, not in the pilot.
- skipped `LoadsItsRootReasonerAndStampsItsChannel`: which covers only Init, loading from a file.
- skipped `GivesItsOwnBlackboardToWhatItLoads`: which covers only Init, loading from a file.
- skipped `RefusesElementsItDoesNotTake`: which covers only Init, loading from a file.
- skipped `RefusesAnAttributeOnTheBrainElement`: which covers only Init, loading from a file.
- skipped `RefusesATypeOnTheBrainElement`: which covers only Init, loading from a file.
- skipped `LoadsABrainElementWithNoReasoner`: which covers only Init, loading from a file.
- skipped `RefusesASecondReasoner`: which covers only Init, loading from a file.
- skipped `StampsItsBlackboardWithItsSinkAndChannel`: which covers only Init, loading from a file.
- skipped `LetsAFaultOutByDefault`: which covers only FaultPolicy, not in the pilot since the port throws none.
- skipped `ContainsAFaultWhenAskedTo`: which covers only FaultPolicy, not in the pilot since the port throws none.
- skipped `ReportsAFaultThatThrowsAgainWhileStopping`: which covers only FaultPolicy, not in the pilot since the port throws none.
- skipped `StaysStoppedWhenEnabledAfterAFault`: which covers only FaultPolicy, not in the pilot since the port throws none.

### Considerations/EntityExistsConsiderationSpec

- skipped `LoadsItsListNameAndWeightFunction`: which covers only Init, loading from a file.

### Considerations/ExecutionHistoryConsiderationSpec

- outside the tests (fixture and helpers): only in C++: `0`
- skipped `RefusesARetentionFactorOutsideZeroToOne`: which covers only Init, loading from a file.
- skipped `LoadsARetentionFactorOfZeroAndOfOne`: which covers only Init, loading from a file.
- skipped `LoadsItsRoleWeightFunctionsAndRetention`: which covers only Init, loading from a file.
- skipped `RefusesARoleFunctionThatCannotConvertAnElapsedTime`: which covers only Init, loading from a file.
- skipped `RefusesARoleFunctionThatFailsToLoad`: which covers only Init, loading from a file.

### Considerations/TuningConsiderationSpec

- skipped `LoadsItsValuesFromItsAttributes`: which covers only Init, loading from a file.
- skipped `KeepsAnAddendOfOneWhenOnlyAMultiplierIsWritten`: which covers only Init, loading from a file.
- skipped `RefusesElementsItDoesNotTake`: which covers only the factory, loading from a file.

### Considerations/VariableConsiderationSpec

- skipped `ReadsAnIntAndHandsItAlong`: which covers only IntVariableConsideration, not in the pilot.
- skipped `ReadsAStringAndHandsItAlong`: which covers only StringVariableConsideration, not in the pilot.
- skipped `LoadsItsConfigurationFromANode`: which covers only Init, loading from a file.
- skipped `ReadsTheWorldStoreWhenAsked`: which covers only Init, loading from a file.
- skipped `RefusesAStoreItDoesNotKnow`: which covers only Init, loading from a file.
- skipped `RefusesANodeWithNoWeightFunction`: which covers only the factory, loading from a file.
- skipped `ReadsTheBrainStoreWhenNamedExplicitly`: which covers only Init, loading from a file.
- skipped `StaysQuietWhenMissingWasConfiguredExplicitly`: which covers only Init, loading from a file.
- skipped `RefusesAWeightFunctionThatCannotConvertItsValue`: which covers only Init, loading from a file.
- skipped `NamesTheWeightFunctionElementAsTheDocumentSpellsIt`: which covers only Init, loading from a file.
- skipped `RefusesTheWorldStoreWhenNoneWasSupplied`: which covers only Init, loading from a file.

### Integration/AllocationSpec

- `WalksAWarmStoresEntriesWithoutAllocating`: literals only in C++: `0`
- outside the tests (fixture and helpers): only in C++: `"Alarm"`, `"Fight"`, `"Guard"` ×3, `"Investigate"`, `"Patrol"`, `"SecondsSinceAlarm"`, `"SecondsSinceNoise"` ×2, `"Threats"` ×2, `1` ×4, `10`, `3`, `5`, `7`
- skipped `RunsTransitioningCyclesWithoutAllocatingUnderAFilteringSink`: which needs PauseAction, not in the pilot.
- skipped `AsksARegionThatFollowsATargetWithoutAllocating`: which covers only regions and targets, not in the pilot.
- skipped `AsksASectorThatFollowsATargetWithoutAllocating`: which covers only regions and targets, not in the pilot.
- skipped `CombinesAGroupWithoutAllocating`: which covers only group considerations, not in the pilot.
- skipped `RunsACycleOfGroupsUnderOrAndNotWithoutAllocating`: which covers only group considerations, not in the pilot.
- C++ only `RunsASteadyGuardCycleWithoutAllocating`

### Options/ConsiderationAndActionOptionSpec

- skipped `CountsATuningInAGroupBuiltInCode`: which covers only GroupConsideration, not in the pilot.
- skipped `CountsATuningInsideAGroupAGameDerives`: which covers only GroupConsiderationBase, not in the pilot.
- skipped `LoadsItsConsiderationsAndActions`: which covers only Init, loading from a file.
- skipped `ScoresThroughTheDefaultTuningWhenNoneIsConfigured`: which covers only Init, loading from a file.
- skipped `CountsATuningInsideAGroupAsItsOwn`: which covers only Init, loading from a file.
- skipped `CountsATuningTwoGroupsDeep`: which covers only Init, loading from a file.
- skipped `AddsTheDefaultBesideAnEmptyGroup`: which covers only Init, loading from a file.
- skipped `AddsTheDefaultBesideAGroupThatHoldsNoTuning`: which covers only Init, loading from a file.
- skipped `RefusesANodeWithNoName`: which covers only Init, loading from a file.
- skipped `RefusesElementsItDoesNotTake`: which covers only the factory, loading from a file.
- skipped `WarnsWhenItsFixedValuesCanNeverSelectIt`: which covers only Init, loading from a file.
- skipped `LoadsAGroupedVetoWithNoWarning`: which covers only Init, loading from a file.

### Options/OptionBaseSpec

- skipped `TellsTheConsiderationsInsideAGroupWhichOptionTheyBelongTo`: which covers only GroupConsideration, not in the pilot.

### Reasoners/DualUtilityReasonerSpec

- skipped `RecordsEachCyclesDecisionWhenAMonitorIsAttached`: which covers only ReasonerMonitor, not in the pilot.
- skipped `WarnsOnceWhenItHoldsMoreOptionsThanItsMonitorRecords`: which covers only ReasonerMonitor, not in the pilot.
- skipped `RefusesAScreeningFactorOutsideZeroToOne`: which covers only OnInit, loading from a file.
- skipped `RefusesAScreeningFactorThatIsNotANumber`: which covers only OnInit, loading from a file.
- skipped `LoadsItsScreeningFactorAndRandomSource`: which covers only OnInit, loading from a file.
- skipped `LoadsAScreeningFactorOfZeroAndOfOne`: which covers only OnInit, loading from a file.

### Services/Log/LogSinkSpec

- outside the tests (fixture and helpers): only in C++: `'\n'`

### Services/Time/SecondsSpec

- skipped `EqualsTheSameLengthWhenBoxed`: which covers only Equals(object), and C++ has no common object type to box a value into.

### Spatial/RotationSpec

- skipped `EqualsTheSameRotationArrivingBoxed`: which covers only Equals(object), and C++ has no common object type to box a value into.

### Spatial/Vector3Spec

- `EqualsOnlyAVectorWithTheSameThreeComponents`: assertions: C# 8, C++ 6; literals only in C#: `" through Equals(object)"`, `"equality survives boxing"`

### Strings/AiStringSpec

- skipped `EqualsTheSameTextArrivingBoxed`: which covers only Equals(object), and C++ has no common object type to box a value into.

### WeightFunctions/BooleanWeightFunctionSpec

- skipped `LoadsEachAnswersValuesFromItsElement`: which covers only Init, loading from a file.
- skipped `LeavesAnUnmentionedAnswerNeutral`: which covers only Init, loading from a file.
- skipped `RefusesElementsItDoesNotTake`: which covers only the factory, loading from a file.

### WeightFunctions/ConstantWeightFunctionSpec

- skipped `LoadsItsValuesFromItsAttributes`: which covers only Init, loading from a file.
- skipped `LoadsNeutralValuesFromABareElement`: which covers only Init, loading from a file.
- skipped `ReadsAVetoWrittenAsAnAttribute`: which covers only Init, loading from a file.
- skipped `KeepsItsDefaultsForAVetoWrittenFalse`: which covers only Init, loading from a file.
- skipped `RefusesAVetoWrittenBesideAMultiplier`: which covers only Init, loading from a file.
- skipped `RefusesAVetoOfFalseWrittenBesideAMultiplier`: which covers only Init, loading from a file.
- skipped `RefusesANegativeMultiplier`: which covers only Init, loading from a file.
- skipped `RefusesAMalformedAttribute`: which covers only Init, loading from a file.
- skipped `RefusesElementsItDoesNotTake`: which covers only the factory, loading from a file.

### WeightFunctions/FloatSequenceWeightFunctionSpec

- skipped `LoadsItsEntriesAndDefaultInOrder`: which covers only Init, loading from a file.
- skipped `RollsALoadedEntryAsItLoads`: which covers only Init, loading from a file.
- skipped `RefusesRerollOnSelectOnAFixedThreshold`: which covers only Init, loading from a file.
- skipped `RefusesARerollOnSelectThatIsNotABoolean`: which covers only Init, loading from a file.
- skipped `LoadsAnEntryThatHoldsItsFirstRoll`: which covers only Init, loading from a file.
- skipped `RerollsALoadedRangeOnSelectUnlessToldNotTo`: which covers only Init, loading from a file.
- skipped `RefusesAnEntryMixingItsThresholdForms`: which covers only Init, loading from a file.
- skipped `RefusesAnEntryWithNoThresholdOrHalfARange`: which covers only Init, loading from a file.
- skipped `RefusesAnEntryOutOfOrder`: which covers only Init, loading from a file.
- skipped `RefusesAnEntryThatStartsInsideTheRolledRangeBeforeIt`: which covers only Init, loading from a file.
- skipped `LoadsAnEntryStartingWhereTheRangeBeforeItEnds`: which covers only Init, loading from a file.
- skipped `RefusesARangeWhoseMaximumIsBelowItsMinimum`: which covers only Init, loading from a file.

### WeightFunctions/WeightValuesSpec

- outside the tests (fixture and helpers): only in C#: `"Rank"`
- skipped `EqualsTheSameReportArrivingBoxed`: which covers only Equals(object), and C++ has no common object type to box a value into.
- skipped `DescribesARankOfNoRankAsHavingNoDefault`: which covers only DescribeAttributes, a description for loading from a file.

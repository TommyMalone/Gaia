# Spec counts, C# against C++

Written by `cpp/tools/count_specs.py`. A C# test is ported when a C++ test has its name, skipped when a
`// Skipped:` comment in the C++ names it, and missing otherwise. Assertions are counted as statements
in the source, so a check inside a loop over `[TestCase]` rows counts once on each side.

| Spec file | C# tests | `[TestCase]` rows | C++ tests | Skipped | Pending loading | Missing | C++ only | C# assertions (ported tests) | C++ assertions | Literal differences | Cannot fail |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Actions/PauseActionSpec | 11 | 0 | 11 | 0 | 0 | 0 | 0 | 17 | 17 | 0 | 0 |
| Actions/SubreasonerActionSpec | 28 | 3 | 28 | 0 | 0 | 0 | 0 | 57 | 57 | 37 | 0 |
| Blackboards/BlackboardSpec | 4 | 0 | 4 | 0 | 0 | 0 | 0 | 11 | 11 | 0 | 0 |
| Brains/BrainSpec | 25 | 0 | 22 | 4 | 0 | 0 | 1 | 41 | 44 | 35 | 0 |
| Considerations/DistanceConsiderationSpec | 12 | 0 | 12 | 0 | 0 | 0 | 0 | 22 | 22 | 22 | 0 |
| Considerations/EntityExistsConsiderationSpec | 8 | 0 | 8 | 0 | 0 | 0 | 0 | 15 | 15 | 6 | 0 |
| Considerations/ExecutionHistoryConsiderationSpec | 27 | 0 | 27 | 0 | 0 | 0 | 0 | 56 | 56 | 23 | 0 |
| Considerations/GroupConsiderationBaseSpec | 6 | 0 | 6 | 0 | 0 | 0 | 0 | 11 | 11 | 14 | 0 |
| Considerations/GroupConsiderationSpec | 32 | 22 | 32 | 0 | 0 | 0 | 0 | 54 | 54 | 36 | 0 |
| Considerations/TuningConsiderationSpec | 4 | 0 | 4 | 0 | 0 | 0 | 0 | 10 | 10 | 4 | 0 |
| Considerations/VariableConsiderationSpec | 18 | 0 | 18 | 0 | 0 | 0 | 0 | 40 | 40 | 31 | 0 |
| Considerations/WeightedConsiderationBaseSpec | 6 | 0 | 6 | 0 | 0 | 0 | 0 | 10 | 10 | 0 | 0 |
| Curves/CurveSpec | 18 | 0 | 19 | 0 | 0 | 0 | 1 | 43 | 45 | 0 | 0 |
| DataStores/DataStoreBaseSpec | 32 | 0 | 32 | 0 | 0 | 0 | 0 | 69 | 69 | 0 | 0 |
| Entities/EntitySpec | 13 | 0 | 13 | 0 | 0 | 0 | 0 | 28 | 28 | 0 | 0 |
| Factories/AiCreationDataSpec | 3 | 0 | 3 | 0 | 0 | 0 | 0 | 19 | 19 | 2 | 0 |
| Factories/AttributeDescriptionSpec | 5 | 0 | 5 | 0 | 0 | 0 | 0 | 21 | 21 | 3 | 0 |
| Factories/ComponentFactorySpec | 35 | 0 | 35 | 0 | 0 | 0 | 0 | 79 | 79 | 77 | 0 |
| Factories/DescriptionBuilderSpec | 11 | 0 | 11 | 0 | 0 | 0 | 0 | 19 | 19 | 0 | 0 |
| Factories/DescriptionSpec | 15 | 2 | 15 | 0 | 0 | 0 | 0 | 45 | 48 | 1 | 0 |
| Factories/FactorySetSpec | 21 | 0 | 21 | 0 | 0 | 0 | 0 | 57 | 58 | 37 | 0 |
| Factories/GaiaLoaderSpec | 17 | 0 | 16 | 1 | 0 | 0 | 0 | 41 | 53 | 54 | 0 |
| Factories/SlotDescriptionSpec | 1 | 0 | 1 | 0 | 0 | 0 | 0 | 1 | 1 | 0 | 0 |
| Gaia.Core.HostSpecs/BrainSwapHostSpec | 1 | 0 | 1 | 0 | 0 | 0 | 0 | 5 | 5 | 0 | 0 |
| Gaia.Core.HostSpecs/GameDefinedConsiderationHostSpec | 8 | 0 | 8 | 0 | 0 | 0 | 0 | 19 | 19 | 52 | 0 |
| Gaia.Core.HostSpecs/GeometryHostSpec | 30 | 2 | 30 | 0 | 0 | 0 | 0 | 84 | 84 | 8 | 0 |
| Gaia.Core.HostSpecs/HandAssembledBrainHostSpec | 5 | 0 | 5 | 0 | 0 | 0 | 0 | 9 | 10 | 1 | 0 |
| Gaia.Core.HostSpecs/LoadedBrainHostSpec | 7 | 0 | 7 | 0 | 0 | 0 | 0 | 22 | 24 | 27 | 0 |
| Gaia.Core.HostSpecs/SpecificationNodeHostSpec | 9 | 0 | 9 | 0 | 0 | 0 | 0 | 31 | 31 | 4 | 0 |
| Integration/AllocationSpec | 7 | 0 | 8 | 0 | 0 | 0 | 1 | 13 | 19 | 4 | 0 |
| Integration/DeterminismSpec | 2 | 0 | 2 | 0 | 0 | 0 | 0 | 5 | 5 | 0 | 0 |
| Integration/GuardSpec | 9 | 0 | 9 | 0 | 0 | 0 | 0 | 9 | 9 | 0 | 0 |
| Integration/LoadedGuardSpec | 4 | 0 | 4 | 0 | 0 | 0 | 0 | 9 | 9 | 0 | 0 |
| Integration/LoadedSniperSpec | 13 | 0 | 13 | 0 | 0 | 0 | 0 | 19 | 19 | 0 | 0 |
| Integration/MalformedConfigurationSpec | 5 | 0 | 5 | 0 | 0 | 0 | 0 | 2 | 2 | 13 | 0 |
| Integration/RandomizedCooldownSpec | 2 | 0 | 2 | 0 | 0 | 0 | 0 | 5 | 5 | 0 | 0 |
| Integration/SniperSpec | 13 | 0 | 13 | 0 | 0 | 0 | 0 | 17 | 17 | 0 | 0 |
| Options/ConsiderationAndActionOptionSpec | 13 | 0 | 13 | 0 | 0 | 0 | 0 | 37 | 39 | 48 | 0 |
| Options/OptionBaseSpec | 7 | 0 | 7 | 0 | 0 | 0 | 0 | 8 | 8 | 0 | 0 |
| Reasoners/DualUtilityReasonerSpec | 20 | 0 | 20 | 0 | 0 | 0 | 0 | 41 | 41 | 1 | 0 |
| Reasoners/RuleBasedReasonerSpec | 15 | 0 | 15 | 0 | 0 | 0 | 0 | 22 | 22 | 18 | 0 |
| Reasoners/SequenceReasonerSpec | 11 | 0 | 11 | 0 | 0 | 0 | 0 | 17 | 17 | 0 | 0 |
| Regions/BoundaryToleranceOverDistanceSpec | 6 | 0 | 6 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| Regions/BoxRegionSpec | 14 | 7 | 14 | 0 | 0 | 0 | 0 | 24 | 24 | 3 | 0 |
| Regions/CapsuleRegionSpec | 14 | 3 | 14 | 0 | 0 | 0 | 0 | 24 | 24 | 0 | 0 |
| Regions/CircleRegionSpec | 19 | 3 | 19 | 0 | 0 | 0 | 0 | 39 | 39 | 15 | 0 |
| Regions/ConvexHullRegionSpec | 22 | 3 | 22 | 0 | 0 | 0 | 0 | 51 | 51 | 44 | 0 |
| Regions/CylinderRegionSpec | 15 | 5 | 15 | 0 | 0 | 0 | 0 | 32 | 32 | 10 | 0 |
| Regions/ExtrudedPolygonRegionSpec | 12 | 3 | 12 | 0 | 0 | 0 | 0 | 14 | 14 | 0 | 0 |
| Regions/PolygonRegionSpec | 23 | 3 | 23 | 0 | 0 | 0 | 0 | 54 | 54 | 11 | 0 |
| Regions/RectangleRegionSpec | 17 | 5 | 17 | 0 | 0 | 0 | 0 | 37 | 37 | 0 | 0 |
| Regions/RegionLoadingSpec | 1 | 0 | 1 | 0 | 0 | 0 | 0 | 5 | 5 | 0 | 0 |
| Regions/SectorRegionSpec | 16 | 6 | 16 | 0 | 0 | 0 | 0 | 38 | 38 | 9 | 0 |
| Regions/SphereRegionSpec | 24 | 5 | 24 | 0 | 0 | 0 | 0 | 49 | 49 | 23 | 0 |
| Services/Diagnostics/BrainMonitorSpec | 4 | 0 | 4 | 0 | 0 | 0 | 0 | 17 | 19 | 11 | 0 |
| Services/Diagnostics/DecisionHistorySpec | 9 | 0 | 9 | 0 | 0 | 0 | 0 | 23 | 30 | 0 | 0 |
| Services/Diagnostics/DecisionHistoryWriterSpec | 6 | 0 | 6 | 0 | 0 | 0 | 0 | 9 | 11 | 11 | 0 |
| Services/Diagnostics/MonitorSettingsSpec | 6 | 0 | 6 | 0 | 0 | 0 | 0 | 12 | 12 | 8 | 0 |
| Services/Diagnostics/ReasonerMonitorSpec | 9 | 2 | 9 | 0 | 0 | 0 | 0 | 16 | 16 | 22 | 0 |
| Services/Log/LogSinkSpec | 5 | 0 | 5 | 0 | 0 | 0 | 0 | 9 | 9 | 0 | 0 |
| Services/Random/FixedRandomSourceSpec | 5 | 0 | 5 | 0 | 0 | 0 | 0 | 10 | 10 | 0 | 0 |
| Services/Random/Xoshiro128RandomSourceSpec | 9 | 0 | 9 | 0 | 0 | 0 | 0 | 20 | 20 | 0 | 0 |
| Services/Time/SecondsSpec | 12 | 0 | 11 | 1 | 0 | 0 | 0 | 19 | 19 | 0 | 0 |
| Services/Time/SystemTimeSourceSpec | 1 | 0 | 1 | 0 | 0 | 0 | 0 | 1 | 1 | 0 | 0 |
| Spatial/PlaneSpec | 6 | 0 | 5 | 1 | 0 | 0 | 0 | 12 | 12 | 0 | 0 |
| Spatial/RotationSpec | 17 | 0 | 16 | 1 | 0 | 0 | 0 | 12 | 12 | 0 | 0 |
| Spatial/TransformSpec | 14 | 3 | 13 | 1 | 0 | 0 | 0 | 15 | 15 | 0 | 0 |
| Spatial/Vector2Spec | 6 | 0 | 6 | 0 | 0 | 0 | 0 | 21 | 20 | 1 | 0 |
| Spatial/Vector3Spec | 2 | 0 | 2 | 0 | 0 | 0 | 0 | 9 | 7 | 2 | 0 |
| Specifications/EnumerationTableSpec | 2 | 8 | 2 | 0 | 0 | 0 | 0 | 4 | 4 | 0 | 0 |
| Specifications/SpecificationNodeSpec | 43 | 46 | 43 | 0 | 0 | 0 | 0 | 136 | 143 | 14 | 0 |
| Specifications/ValueParsingSpec | 8 | 2 | 8 | 0 | 0 | 0 | 0 | 61 | 61 | 0 | 0 |
| Specifications/XmlSpecificationReaderSpec | 26 | 7 | 26 | 0 | 0 | 0 | 0 | 79 | 79 | 59 | 0 |
| Specifications/XmlSpecificationWriterSpec | 19 | 7 | 19 | 0 | 0 | 0 | 0 | 29 | 29 | 29 | 0 |
| Strings/AiStringSpec | 3 | 0 | 2 | 1 | 0 | 0 | 0 | 8 | 8 | 0 | 0 |
| Strings/AiStringTableSpec | 2 | 0 | 2 | 0 | 0 | 0 | 0 | 5 | 5 | 0 | 0 |
| Targets/TargetSpec | 25 | 0 | 25 | 0 | 0 | 0 | 0 | 65 | 65 | 0 | 0 |
| WeightFunctions/BooleanWeightFunctionSpec | 5 | 0 | 5 | 0 | 0 | 0 | 0 | 14 | 14 | 13 | 0 |
| WeightFunctions/ConstantWeightFunctionSpec | 11 | 0 | 11 | 0 | 0 | 0 | 0 | 29 | 29 | 4 | 0 |
| WeightFunctions/CurveWeightFunctionSpec | 16 | 8 | 16 | 0 | 0 | 0 | 0 | 41 | 41 | 80 | 0 |
| WeightFunctions/FloatSequenceWeightFunctionSpec | 27 | 0 | 27 | 0 | 0 | 0 | 0 | 56 | 56 | 53 | 0 |
| WeightFunctions/StringWeightFunctionSpec | 7 | 0 | 7 | 0 | 0 | 0 | 0 | 11 | 11 | 9 | 0 |
| WeightFunctions/WeightFunctionConversionSpec | 1 | 0 | 1 | 0 | 0 | 0 | 0 | 5 | 5 | 0 | 0 |
| WeightFunctions/WeightValuesSpec | 9 | 0 | 8 | 1 | 0 | 0 | 0 | 21 | 21 | 0 | 0 |
| Integration/GuardTraceSpec (no C# twin) | 0 | 0 | 1 | 0 | 0 | 0 | 1 | 0 | 3 | 0 | 0 |
| Integration/LoadedTraceSpec (no C# twin) | 0 | 0 | 4 | 0 | 0 | 0 | 4 | 0 | 0 | 0 | 0 |
| Porting/PortingSpec (no C# twin) | 0 | 0 | 4 | 0 | 0 | 0 | 4 | 0 | 20 | 0 | 0 |
| Porting/ValuesSpec (no C# twin) | 0 | 0 | 35 | 0 | 0 | 0 | 35 | 0 | 0 | 0 | 0 |
| **Total** | 1031 | 155 | 1067 | 11 | 0 | 0 | 47 | 2276 | 2346 | 989 | 0 |

## Assertions that cannot fail

An assertion holding `true ||` or `|| true`, comparing a value with itself, or checking a bare literal,
and a ported test with no assertion where its C# twin has some.

None.

## Spec files not yet ported

Each C# spec file with no C++ twin, with its tests, which the table above does not count. 0 files, 0 tests.

None.

## Pending loading

Each C# test the C++ marks `// Pending loading:`, accepted for now while the loading layer is ported.
This list must shrink to nothing. 0 tests.

None.

## Differences by file

### Actions/SubreasonerActionSpec

- `LoadsItsCompletionRuleInAnyCasing`: literals only in C#: `"<Action Type="Subreasoner" Name="Investigate" DoneWhen="nothingeligible" NothingEligibleCycleLimit="3"> <Reasoner Type="Sequence"/> </Action>"`; literals only in C++: `"        NothingEligibleCycleLimit="3">\n"`, `"    <Reasoner Type="Sequence"/>\n"`, `"</Action>"`, `"<Action Type="Subreasoner" Name="Investigate" DoneWhen="nothingeligible"\n"`
- `LoadsEachCompletionRuleByName`: literals only in C#: `""> <Reasoner Type="Sequence"/> </Action>"`; literals only in C++: `"    <Reasoner Type="Sequence"/>\n"`, `"">\n"`, `"</Action>"`
- `RefusesACompletionRuleThatNamesNothing`: literals only in C#: `"<Action Type="Subreasoner" Name="Investigate" DoneWhen="WhenReady"> <Reasoner Type="Sequence"/> </Action>"`; literals only in C++: `"    <Reasoner Type="Sequence"/>\n"`, `"</Action>"`, `"<Action Type="Subreasoner" Name="Investigate" DoneWhen="WhenReady">\n"`
- `RefusesANothingEligibleCycleLimitBelowOne`: literals only in C#: `"<Action Type="Subreasoner" Name="Investigate" DoneWhen="NothingEligible" NothingEligibleCycleLimit="0"> <Reasoner Type="Sequence"/> </Action>"`; literals only in C++: `"        NothingEligibleCycleLimit="0">\n"`, `"    <Reasoner Type="Sequence"/>\n"`, `"</Action>"`, `"<Action Type="Subreasoner" Name="Investigate" DoneWhen="NothingEligible"\n"`
- `LoadsANothingEligibleCycleLimitOfOne`: literals only in C#: `"<Action Type="Subreasoner" Name="Investigate" DoneWhen="NothingEligible" NothingEligibleCycleLimit="1"> <Reasoner Type="Sequence"/> </Action>"`; literals only in C++: `"        NothingEligibleCycleLimit="1">\n"`, `"    <Reasoner Type="Sequence"/>\n"`, `"</Action>"`, `"<Action Type="Subreasoner" Name="Investigate" DoneWhen="NothingEligible"\n"`
- `RefusesANothingEligibleCycleLimitThatIsNotANumber`: literals only in C#: `"<Action Type="Subreasoner" Name="Investigate" DoneWhen="NothingEligible" NothingEligibleCycleLimit="many"> <Reasoner Type="Sequence"/> </Action>"`; literals only in C++: `"        NothingEligibleCycleLimit="many">\n"`, `"    <Reasoner Type="Sequence"/>\n"`, `"</Action>"`, `"<Action Type="Subreasoner" Name="Investigate" DoneWhen="NothingEligible"\n"`
- `RefusesANothingEligibleCycleLimitUnderAnotherRule`: literals only in C#: `"<Action Type="Subreasoner" Name="Investigate" NothingEligibleCycleLimit="3"> <Reasoner Type="Sequence"/> </Action>"`; literals only in C++: `"    <Reasoner Type="Sequence"/>\n"`, `"</Action>"`, `"<Action Type="Subreasoner" Name="Investigate" NothingEligibleCycleLimit="3">\n"`
- `LoadsItsContainedReasoner`: literals only in C#: `"<Action Type="Subreasoner" Name="Investigate"> <Reasoner Type="Sequence"/> </Action>"`; literals only in C++: `"    <Reasoner Type="Sequence"/>\n"`, `"</Action>"`, `"<Action Type="Subreasoner" Name="Investigate">\n"`, `"SequenceReasoner"`

### Brains/BrainSpec

- `LoadsItsRootReasonerAndStampsItsChannel`: literals only in C#: `"<Brain> <Reasoner Type="RuleBased"> <Option Type="ConsiderationAndAction" Name="Idle"/> </Reasoner> </Brain>"`; literals only in C++: `"        <Option Type="ConsiderationAndAction" Name="Idle"/>\n"`, `"    </Reasoner>\n"`, `"    <Reasoner Type="RuleBased">\n"`, `"</Brain>"`, `"<Brain>\n"`, `"RuleBasedReasoner"`
- `GivesItsOwnBlackboardToWhatItLoads`: literals only in C#: `"<Brain> <Reasoner Type="RuleBased"> <Option Type="ConsiderationAndAction" Name="Watch"> <Consideration Type="BooleanVariable" Variable="SeesPlayer"> <Missing Multiplier="0"/> <WeightFunction Type="Boolean"/> </Consideration> </Option> </Reasoner> </Brain>"`; literals only in C++: `"                <Missing Multiplier="0"/>\n"`, `"                <WeightFunction Type="Boolean"/>\n"`, `"            </Consideration>\n"`, `"            <Consideration Type="BooleanVariable" Variable="SeesPlayer">\n"`, `"        </Option>\n"`, `"        <Option Type="ConsiderationAndAction" Name="Watch">\n"`, `"    </Reasoner>\n"`, `"    <Reasoner Type="RuleBased">\n"`, `"</Brain>"`, `"<Brain>\n"`
- `RefusesElementsItDoesNotTake`: literals only in C#: `"<Brain> <Option Type="ConsiderationAndAction" Name="Stray"/> </Brain>"`; literals only in C++: `"    <Option Type="ConsiderationAndAction" Name="Stray"/>\n"`, `"</Brain>"`, `"<Brain>\n"`
- `RefusesAnAttributeOnTheBrainElement`: literals only in C#: `"<Brain Name="Guard"> <Reasoner Type="RuleBased"/> </Brain>"`; literals only in C++: `"    <Reasoner Type="RuleBased"/>\n"`, `"</Brain>"`, `"<Brain Name="Guard">\n"`
- `RefusesASecondReasoner`: literals only in C#: `"<Brain> <Reasoner Type="RuleBased"/> <Reasoner Type="RuleBased"/> </Brain>"`; literals only in C++: `"    <Reasoner Type="RuleBased"/>\n"` ×2, `"</Brain>"`, `"<Brain>\n"`
- `StampsItsBlackboardWithItsSinkAndChannel`: literals only in C#: `"<Brain> <Reasoner Type="RuleBased"/> </Brain>"`; literals only in C++: `"    <Reasoner Type="RuleBased"/>\n"`, `"</Brain>"`, `"<Brain>\n"`
- outside the tests (fixture and helpers): only in C#: `"Sentry"`
- skipped `LetsAFaultOutByDefault`: which covers only FaultPolicy, not in C++ since the port throws none.
- skipped `ContainsAFaultWhenAskedTo`: which covers only FaultPolicy, not in C++ since the port throws none.
- skipped `ReportsAFaultThatThrowsAgainWhileStopping`: which covers only FaultPolicy, not in C++ since the port throws none.
- skipped `StaysStoppedWhenEnabledAfterAFault`: which covers only FaultPolicy, not in C++ since the port throws none.
- C++ only `KeepsTheDefaultSourcesItsLoadedComponentsRead`

### Considerations/DistanceConsiderationSpec

- `LoadsItsEndsAndWeightFunction`: literals only in C#: `"<Consideration Type="Distance" IgnoreHeight="true"> <From Type="Position" Position="(0, 50, 0)"/> <To Type="Position" Position="(0, 0, 100)"/> <Missing Multiplier="0"/> <WeightFunction Type="FloatSequence"> <Entry Threshold="50" Multiplier="0"/> <Entry Threshold="300" Addend="1"/> <Default Multiplier="0"/> </WeightFunction> </Consideration>"`; literals only in C++: `"        <Default Multiplier="0"/>\n"`, `"        <Entry Threshold="300" Addend="1"/>\n"`, `"        <Entry Threshold="50" Multiplier="0"/>\n"`, `"    </WeightFunction>\n"`, `"    <From Type="Position" Position="(0, 50, 0)"/>\n"`, `"    <Missing Multiplier="0"/>\n"`, `"    <To Type="Position" Position="(0, 0, 100)"/>\n"`, `"    <WeightFunction Type="FloatSequence">\n"`, `"</Consideration>"`, `"<Consideration Type="Distance" IgnoreHeight="true">\n"`
- `RefusesANodeMissingAnEnd`: literals only in C#: `"<Consideration Type="Distance"> <From Type="Position" Position="(0, 0, 0)"/> <WeightFunction Type="Constant"/> </Consideration>"`; literals only in C++: `"    <From Type="Position" Position="(0, 0, 0)"/>\n"`, `"    <WeightFunction Type="Constant"/>\n"`, `"</Consideration>"`, `"<Consideration Type="Distance">\n"`
- `RefusesAnIgnoreHeightThatIsNotABoolean`: literals only in C#: `"<Consideration Type="Distance" IgnoreHeight="yes"> <From Type="Position" Position="(0, 0, 0)"/> <To Type="Position" Position="(0, 0, 100)"/> <WeightFunction Type="Constant"/> </Consideration>"`; literals only in C++: `"    <From Type="Position" Position="(0, 0, 0)"/>\n"`, `"    <To Type="Position" Position="(0, 0, 100)"/>\n"`, `"    <WeightFunction Type="Constant"/>\n"`, `"</Consideration>"`, `"<Consideration Type="Distance" IgnoreHeight="yes">\n"`

### Considerations/EntityExistsConsiderationSpec

- `LoadsItsListNameAndWeightFunction`: literals only in C#: `"<Consideration Type="EntityExists" Variable="Contacts"> <WeightFunction Type="Boolean"> <False Multiplier="0"/> </WeightFunction> </Consideration>"`; literals only in C++: `"        <False Multiplier="0"/>\n"`, `"    </WeightFunction>\n"`, `"    <WeightFunction Type="Boolean">\n"`, `"</Consideration>"`, `"<Consideration Type="EntityExists" Variable="Contacts">\n"`

### Considerations/ExecutionHistoryConsiderationSpec

- `LoadsItsRoleWeightFunctionsAndRetention`: literals only in C#: `"<Consideration Type="ExecutionHistory" RankRetentionFactor="0.5"> <WhileRunning Type="Constant" Addend="1"/> <Finished Type="Constant" Multiplier="0"/> <NeverRun Type="Constant" Addend="2"/> <SinceLastRun Type="FloatSequence"> <Entry Threshold="5" Multiplier="0"/> </SinceLastRun> </Consideration>"`; literals only in C++: `"        <Entry Threshold="5" Multiplier="0"/>\n"`, `"    </SinceLastRun>\n"`, `"    <Finished Type="Constant" Multiplier="0"/>\n"`, `"    <NeverRun Type="Constant" Addend="2"/>\n"`, `"    <SinceLastRun Type="FloatSequence">\n"`, `"    <WhileRunning Type="Constant" Addend="1"/>\n"`, `"</Consideration>"`, `"<Consideration Type="ExecutionHistory" RankRetentionFactor="0.5">\n"`, `"ConstantWeightFunction"` ×3, `"FloatSequenceWeightFunction"`
- `RefusesARoleFunctionThatCannotConvertAnElapsedTime`: literals only in C#: `"<Consideration Type="ExecutionHistory"> <Finished Type="Boolean"/> </Consideration>"`; literals only in C++: `"    <Finished Type="Boolean"/>\n"`, `"</Consideration>"`, `"<Consideration Type="ExecutionHistory">\n"`
- `RefusesARoleFunctionThatFailsToLoad`: literals only in C#: `" Type="Constant" Addend="many"/> </Consideration>"`, `"<Consideration Type="ExecutionHistory"> <"`; literals only in C++: `"    <"`, `" Type="Constant" Addend="many"/>\n"`, `"</Consideration>"`, `"<Consideration Type="ExecutionHistory">\n"`
- outside the tests (fixture and helpers): only in C++: `0`

### Considerations/GroupConsiderationBaseSpec

- `LoadsWhatItHoldsBeforeItsOwnConfiguration`: literals only in C#: `"<Consideration Type="RecordingGroup"> <Consideration Type="Tuning" Addend="1"/> <Consideration Type="Tuning" Addend="2"/> </Consideration>"`; literals only in C++: `"    <Consideration Type="Tuning" Addend="1"/>\n"`, `"    <Consideration Type="Tuning" Addend="2"/>\n"`, `"</Consideration>"`, `"<Consideration Type="RecordingGroup">\n"`
- `RefusesWhenItsOwnConfigurationFails`: literals only in C#: `"<Consideration Type="RecordingGroup"> <Consideration Type="Tuning" Addend="1"/> <Consideration Type="Tuning" Addend="2"/> </Consideration>"`; literals only in C++: `"    <Consideration Type="Tuning" Addend="1"/>\n"`, `"    <Consideration Type="Tuning" Addend="2"/>\n"`, `"</Consideration>"`, `"<Consideration Type="RecordingGroup">\n"`
- `SkipsItsOwnConfigurationWhenAHeldConsiderationFailsToLoad`: literals only in C#: `"<Consideration Type="RecordingGroup"> <Consideration Type="Unregistered"/> </Consideration>"`; literals only in C++: `"    <Consideration Type="Unregistered"/>\n"`, `"</Consideration>"`, `"<Consideration Type="RecordingGroup">\n"`
- outside the tests (fixture and helpers): only in C++: `"CountingConsideration"`

### Considerations/GroupConsiderationSpec

- `LoadsItsNestedConsiderations`: literals only in C#: `"<Consideration Type="Group"> <Consideration Type="Tuning" Addend="1"/> <Consideration Type="Tuning" Addend="2" Rank="3"/> </Consideration>"`; literals only in C++: `"    <Consideration Type="Tuning" Addend="1"/>\n"`, `"    <Consideration Type="Tuning" Addend="2" Rank="3"/>\n"`, `"</Consideration>"`, `"<Consideration Type="Group">\n"`
- `RefusesAGroupHoldingAConsiderationThatFailsToLoad`: literals only in C#: `"<Consideration Type="Group"> <Consideration Type="Unregistered"/> </Consideration>"`; literals only in C++: `"    <Consideration Type="Unregistered"/>\n"`, `"</Consideration>"`, `"<Consideration Type="Group">\n"`
- `ReportsTheConsiderationsItGroupsInTheOrderTheyWereLoaded`: literals only in C#: `"<Consideration Type="Group"> <Consideration Type="Tuning" Addend="1"/> <Consideration Type="Tuning" Addend="2"/> </Consideration>"`; literals only in C++: `"    <Consideration Type="Tuning" Addend="1"/>\n"`, `"    <Consideration Type="Tuning" Addend="2"/>\n"`, `"</Consideration>"`, `"<Consideration Type="Group">\n"`
- `RefusesANotGroupThatHoldsOtherThanOneConsideration`: literals only in C++: `0`
- `DrawsNoWarningFromAHeldTuningThatVetoes`: literals only in C#: `"<Consideration Type="Group" BooleanOperator="Or"> <Consideration Type="Tuning" Multiplier="0"/> </Consideration>"`; literals only in C++: `"    <Consideration Type="Tuning" Multiplier="0"/>\n"`, `"</Consideration>"`, `"<Consideration Type="Group" BooleanOperator="Or">\n"`
- `TakesTheDefaultOperatorsWhenTheFileNamesNeither`: literals only in C#: `"<Consideration Type="Group"> <Consideration Type="Tuning"/> </Consideration>"`; literals only in C++: `"    <Consideration Type="Tuning"/>\n"`, `"</Consideration>"`, `"<Consideration Type="Group">\n"`
- `LoadsEachBooleanOperatorInAnyCasing`: literals only in C#: `""> <Consideration Type="Group"/> </Consideration>"`; literals only in C++: `"    <Consideration Type="Group"/>\n"`, `"">\n"`, `"</Consideration>"`
- `LoadsEachRankOperatorInAnyCasing`: literals only in C#: `""> <Consideration Type="Group"/> </Consideration>"`; literals only in C++: `"    <Consideration Type="Group"/>\n"`, `"">\n"`, `"</Consideration>"`
- `LoadsAnOrGroupThroughTheFactory`: literals only in C#: `"<Consideration Type="Group" BooleanOperator="Or"> <Consideration Type="Tuning" Addend="3" Multiplier="0"/> <Consideration Type="Tuning" Addend="2"/> </Consideration>"`; literals only in C++: `"    <Consideration Type="Tuning" Addend="2"/>\n"`, `"    <Consideration Type="Tuning" Addend="3" Multiplier="0"/>\n"`, `"</Consideration>"`, `"<Consideration Type="Group" BooleanOperator="Or">\n"`

### Considerations/TuningConsiderationSpec

- `RefusesElementsItDoesNotTake`: literals only in C#: `"<Consideration Type="Tuning"> <Extra/> </Consideration>"`; literals only in C++: `"    <Extra/>\n"`, `"</Consideration>"`, `"<Consideration Type="Tuning">\n"`

### Considerations/VariableConsiderationSpec

- `LoadsItsConfigurationFromANode`: literals only in C#: `"<Consideration Type="FloatVariable" Variable="Health"> <Missing Multiplier="0"/> <WeightFunction Type="Constant" Addend="2"/> </Consideration>"`; literals only in C++: `"    <Missing Multiplier="0"/>\n"`, `"    <WeightFunction Type="Constant" Addend="2"/>\n"`, `"</Consideration>"`, `"<Consideration Type="FloatVariable" Variable="Health">\n"`, `"ConstantWeightFunction"`
- `ReadsTheWorldStoreWhenAsked`: literals only in C#: `"<Consideration Type="BooleanVariable" Variable="IsRaining" Store="World"> <WeightFunction Type="Constant"/> </Consideration>"`; literals only in C++: `"    <WeightFunction Type="Constant"/>\n"`, `"</Consideration>"`, `"<Consideration Type="BooleanVariable" Variable="IsRaining" Store="World">\n"`
- `ReadsTheBrainStoreWhenNamedExplicitly`: literals only in C#: `"<Consideration Type="BooleanVariable" Variable="UnderFire" Store="Brain"> <WeightFunction Type="Constant"/> </Consideration>"`; literals only in C++: `"    <WeightFunction Type="Constant"/>\n"`, `"</Consideration>"`, `"<Consideration Type="BooleanVariable" Variable="UnderFire" Store="Brain">\n"`
- `StaysQuietWhenMissingWasConfiguredExplicitly`: literals only in C#: `"<Consideration Type="FloatVariable" Variable="Health"> <Missing Multiplier="0"/> <WeightFunction Type="Constant" Addend="2"/> </Consideration>"`; literals only in C++: `"    <Missing Multiplier="0"/>\n"`, `"    <WeightFunction Type="Constant" Addend="2"/>\n"`, `"</Consideration>"`, `"<Consideration Type="FloatVariable" Variable="Health">\n"`
- `RefusesAWeightFunctionThatCannotConvertItsValue`: literals only in C#: `"<Consideration Type="FloatVariable" Variable="Health"> <WeightFunction Type="Boolean"/> </Consideration>"`; literals only in C++: `"    <WeightFunction Type="Boolean"/>\n"`, `"</Consideration>"`, `"<Consideration Type="FloatVariable" Variable="Health">\n"`
- `NamesTheWeightFunctionElementAsTheDocumentSpellsIt`: literals only in C#: `"<Consideration Type="FloatVariable" Variable="Health"> <weightfunction Type="Boolean"/> </Consideration>"`; literals only in C++: `"    <weightfunction Type="Boolean"/>\n"`, `"</Consideration>"`, `"<Consideration Type="FloatVariable" Variable="Health">\n"`
- `RefusesTheWorldStoreWhenNoneWasSupplied`: literals only in C#: `"<Consideration Type="BooleanVariable" Variable="IsRaining" Store="World"> <WeightFunction Type="Boolean"/> </Consideration>"`; literals only in C++: `"    <WeightFunction Type="Boolean"/>\n"`, `"</Consideration>"`, `"<Consideration Type="BooleanVariable" Variable="IsRaining" Store="World">\n"`

### Curves/CurveSpec

- C++ only `AssertsWhereTheSearchWouldReadPastACurveOfOneKeyframe`

### Factories/AiCreationDataSpec

- `StartsWithTheProperDefaults`: literals only in C++: `"a line only a TraceLogSink writes to std::clog"` ×2
- outside the tests (fixture and helpers): only in C#: `"<Option Type="ConsiderationAndAction"> <Action Type="Pause" Duration="2"/> </Option>"`; only in C++: `"    <Action Type="Pause" Duration="2"/>\n"`, `"</Option>"`, `"<Option Type="ConsiderationAndAction">\n"`

### Factories/AttributeDescriptionSpec

- `DescribesAnEnumerationFromTheNamesItIsGiven`: literals only in C++: `""`
- `CopiesItselfWithAnotherDefaultAndEveryOtherFieldKept`: literals only in C++: `""` ×2

### Factories/ComponentFactorySpec

- `ReplacesARegistrationWithTheSameName`: literals only in C++: `"LoadableComponent"`
- `KeepsTheSpellingATypeWasRegisteredUnder`: literals only in C#: `1` ×2
- `RefusesAChildThatFillsNoSlot`: literals only in C#: `"<Widget Type="Loadable"> <Junk/> </Widget>"`; literals only in C++: `"    <Junk/>\n"`, `"</Widget>"`, `"<Widget Type="Loadable">\n"`
- `RefusesASecondChildInASlotThatTakesOne`: literals only in C#: `"<Widget Type="Loadable"> <Part/> <Part/> </Widget>"`; literals only in C++: `"    <Part/>\n"` ×2, `"</Widget>"`, `"<Widget Type="Loadable">\n"`
- `RefusesAChildPastABoundAboveOne`: literals only in C#: `"<Widget Type="Loadable"> <Gear/> <Gear/> <Gear/> </Widget>"`; literals only in C++: `"    <Gear/>\n"` ×3, `"</Widget>"`, `"<Widget Type="Loadable">\n"`
- `RefusesAnAttributeOnAnInlineChild`: literals only in C#: `"<Widget Type="Loadable"> <Part Ranck="1"/> </Widget>"`; literals only in C++: `"    <Part Ranck="1"/>\n"`, `"</Widget>"`, `"<Widget Type="Loadable">\n"`
- `RefusesAChildOfAnInlineChild`: literals only in C#: `"<Widget Type="Loadable"> <Part> <Bolt/> </Part> </Widget>"`; literals only in C++: `"        <Bolt/>\n"`, `"    </Part>\n"`, `"    <Part>\n"`, `"</Widget>"`, `"<Widget Type="Loadable">\n"`
- `RefusesATypeOnAnInlineChild`: literals only in C#: `"<Widget Type="Loadable"> <Part Type="Loadable"/> </Widget>"`; literals only in C++: `"    <Part Type="Loadable"/>\n"`, `"</Widget>"`, `"<Widget Type="Loadable">\n"`
- `LeavesATypePickedChildToItsOwnFactory`: literals only in C#: `"<Widget Type="Loadable"> <OriginTarget Type="Position" Ranck="1"/> </Widget>"`; literals only in C++: `"    <OriginTarget Type="Position" Ranck="1"/>\n"`, `"</Widget>"`, `"<Widget Type="Loadable">\n"`
- `ReportsOnlyTheFirstThingItRefuses`: literals only in C#: `"<Widget Type="Loadable" Ranck="1"> <Junk/> </Widget>"`; literals only in C++: `"    <Junk/>\n"`, `"</Widget>"`, `"<Widget Type="Loadable" Ranck="1">\n"`
- `RefusesASlotShortOfAMinimumAboveOne`: literals only in C#: `"<Widget Type="Loadable"> <Gear/> <Gear/> </Widget>"`; literals only in C++: `"    <Gear/>\n"` ×2, `"</Widget>"`, `"<Widget Type="Loadable">\n"`
- `RefusesAShortSlotInsideAnInlineChild`: literals only in C#: `"<Widget Type="Loadable"> <Part/> </Widget>"`; literals only in C++: `"    <Part/>\n"`, `"</Widget>"`, `"<Widget Type="Loadable">\n"`
- `RefusesAJunkChildAfterChildrenItTakes`: literals only in C#: `"<Widget Type="Loadable"> <Gear/> <Gear/> <Junk/> </Widget>"`; literals only in C++: `"    <Gear/>\n"` ×2, `"    <Junk/>\n"`, `"</Widget>"`, `"<Widget Type="Loadable">\n"`
- `SpellsTheChildAsTheDocumentDoesInACountRefusal`: literals only in C#: `"<Widget Type="Loadable"> <Part/> <pART/> </Widget>"`; literals only in C++: `"    <Part/>\n"`, `"    <pART/>\n"`, `"</Widget>"`, `"<Widget Type="Loadable">\n"`
- `TakesAChildAtItsSlotsBound`: literals only in C#: `"<Widget Type="Loadable"> <Gear/> <Gear/> </Widget>"`; literals only in C++: `"    <Gear/>\n"` ×2, `"</Widget>"`, `"<Widget Type="Loadable">\n"`
- `CountsOnlyTheChildrenOfTheSlotItBounds`: literals only in C#: `"<Widget Type="Loadable"> <Gear/> <Gear/> <Part/> </Widget>"`; literals only in C++: `"    <Gear/>\n"` ×2, `"    <Part/>\n"`, `"</Widget>"`, `"<Widget Type="Loadable">\n"`
- `TakesASlotFilledToItsMinimum`: literals only in C#: `"<Widget Type="Loadable"> <Gear/> <Gear/> <Gear/> </Widget>"`; literals only in C++: `"    <Gear/>\n"` ×3, `"</Widget>"`, `"<Widget Type="Loadable">\n"`
- outside the tests (fixture and helpers): only in C#: `0`; only in C++: `"PartWantingComponent"`

### Factories/DescriptionSpec

- `NamesEveryAttributeTheShippedConfigurationsCarry`: literals only in C#: `"Integration"`
- `AssignsTheDefaultItDescribesWhenTheAttributeIsAbsent`: assertions: C# 0, C++ 3
- outside the tests (fixture and helpers): only in C#: `"<Consideration Type="Distance"> <From Type="Position" Position="(0, 0, 0)"/> <To Type="Position" Position="(0, 0, 10)"/> <WeightFunction Type="Constant"/> </Consideration>"`, `"<Region Type="ConvexHull"> <Plane Normal="(1, 0, 0)" Distance="1"/> <Plane Normal="(0, 1, 0)" Distance="1"/> <Plane Normal="(0, 0, 1)" Distance="1"/> <Plane Normal="(-1, -1, -1)" Distance="1"/> </Region>"`, `"<Region Type="ExtrudedPolygon" HalfHeight="1"> <Corner Position="(0, 0)"/> <Corner Position="(1, 0)"/> <Corner Position="(0, 1)"/> </Region>"`, `"<Region Type="Polygon"> <Corner Position="(0, 0)"/> <Corner Position="(1, 0)"/> <Corner Position="(0, 1)"/> </Region>"`, `"<WeightFunction Type="Curve"> <AddendCurve> <Keyframe Input="0" Value="0"/> <Keyframe Input="10" Value="4"/> </AddendCurve> </WeightFunction>"`, `"<WeightFunction Type="FloatSequence"> <Entry ThresholdMin="0" ThresholdMax="100" Addend="7"/> </WeightFunction>"`; only in C++: `"        <Keyframe Input="0" Value="0"/>\n"`, `"        <Keyframe Input="10" Value="4"/>\n"`, `"    </AddendCurve>\n"`, `"    <AddendCurve>\n"`, `"    <Corner Position="(0, 0)"/>\n"` ×2, `"    <Corner Position="(0, 1)"/>\n"` ×2, `"    <Corner Position="(1, 0)"/>\n"` ×2, `"    <Entry ThresholdMin="0" ThresholdMax="100" Addend="7"/>\n"`, `"    <From Type="Position" Position="(0, 0, 0)"/>\n"`, `"    <Plane Normal="(-1, -1, -1)" Distance="1"/>\n"`, `"    <Plane Normal="(0, 0, 1)" Distance="1"/>\n"`, `"    <Plane Normal="(0, 1, 0)" Distance="1"/>\n"`, `"    <Plane Normal="(1, 0, 0)" Distance="1"/>\n"`, `"    <To Type="Position" Position="(0, 0, 10)"/>\n"`, `"    <WeightFunction Type="Constant"/>\n"`, `""`, `"</Consideration>"`, `"</Region>"` ×3, `"</WeightFunction>"` ×2, `"<Consideration Type="Distance">\n"`, `"<Region Type="ConvexHull">\n"`, `"<Region Type="ExtrudedPolygon" HalfHeight="1">\n"`, `"<Region Type="Polygon">\n"`, `"<WeightFunction Type="Curve">\n"`, `"<WeightFunction Type="FloatSequence">\n"`, `0` ×5, `2`

### Factories/FactorySetSpec

- `BuildsEveryBuiltInWeightFunctionByItsTypeName`: literals only in C++: `"BooleanWeightFunction"`, `"ConstantWeightFunction"`, `"CurveWeightFunction"`, `"FloatSequenceWeightFunction"`, `"StringWeightFunction"`
- `BuildsEveryBuiltInConsiderationByItsTypeName`: literals only in C++: `"BooleanVariableConsideration"`, `"DistanceConsideration"`, `"EntityExistsConsideration"`, `"ExecutionHistoryConsideration"`, `"FloatVariableConsideration"`, `"GroupConsideration"`, `"IntVariableConsideration"`, `"StringVariableConsideration"`, `"TuningConsideration"`
- `BuildsEveryBuiltInTargetByItsTypeName`: literals only in C++: `"ByNameTarget"`, `"PositionTarget"`, `"SelfTarget"`
- `LoadsAnOriginTargetWrittenAfterTheShapesOwnChildren`: literals only in C++: `2`
- `BuildsEveryBuiltInActionByItsTypeName`: literals only in C++: `"PauseAction"`, `"SubreasonerAction"`
- `BuildsTheBuiltInOptionByItsTypeName`: literals only in C++: `"ConsiderationAndActionOption"`
- `BuildsEveryBuiltInReasonerByItsTypeName`: literals only in C++: `"DualUtilityReasoner"`, `"RuleBasedReasoner"`, `"SequenceReasoner"`
- `RefusesAJunkChildInEveryRegisteredType`: literals only in C#: `""> <Junk/> </"`; literals only in C++: `"    <Junk/>\n"`, `"">\n"`, `"</"`
- `RefusesASecondChildInEverySlotThatTakesOne`: assertions: C# 3, C++ 4; literals only in C#: `""> <"`, `"/> <"`, `"/> </"`; literals only in C++: `"    <"` ×2, `"">\n"`, `"/>\n"` ×2, `"</"`
- outside the tests (fixture and helpers): only in C#: `"" Variable="Anything"> <WeightFunction Type="Constant"/> </Consideration>"`, `"<Action Type="Subreasoner" Name="Investigate"> <Reasoner Type="Sequence"/> </Action>"`, `"<Consideration Type="Distance"> <From Type="Position" Position="(0, 0, 0)"/> <To Type="Position" Position="(0, 0, 10)"/> <WeightFunction Type="Constant"/> </Consideration>"`; only in C++: `"    <From Type="Position" Position="(0, 0, 0)"/>\n"`, `"    <Reasoner Type="Sequence"/>\n"`, `"    <To Type="Position" Position="(0, 0, 10)"/>\n"`, `"    <WeightFunction Type="Constant"/>\n"` ×2, `"" Variable="Anything">\n"`, `"</Action>"`, `"</Consideration>"` ×2, `"<Action Type="Subreasoner" Name="Investigate">\n"`, `"<Consideration Type="Distance">\n"`, `"Actions"`, `"BoxRegion"`, `"CapsuleRegion"`, `"CircleRegion"`, `"Considerations"`, `"ConvexHullRegion"` ×2, `"CylinderRegion"`, `"ExtrudedPolygonRegion"`, `"Options"`, `"PolygonRegion"`, `"PositionTarget"`, `"Reasoners"`, `"RectangleRegion"`, `"Regions"`, `"SectorRegion"`, `"SphereRegion"`, `"Targets"`, `"WeightFunctions"`

### Factories/GaiaLoaderSpec

- `LoadsABrainFromConfigurationText`: literals only in C#: `"<Brain> <Reasoner Type="RuleBased"/> </Brain>"`; literals only in C++: `"    <Reasoner Type="RuleBased"/>\n"`, `"</Brain>"`, `"<Brain>\n"`, `"RuleBasedReasoner"`
- `WatchesEveryBrainItLoadsUnderItsDiagnostics`: literals only in C#: `"<Brain> <Reasoner Type="RuleBased"/> </Brain>"`; literals only in C++: `"    <Reasoner Type="RuleBased"/>\n"`, `"</Brain>"`, `"<Brain>\n"`
- `LetsOneLoadCarryItsOwnDiagnostics`: literals only in C#: `"<Brain> <Reasoner Type="RuleBased"/> </Brain>"`; literals only in C++: `"    <Reasoner Type="RuleBased"/>\n"`, `"</Brain>"`, `"<Brain>\n"`
- `PrefersTheDiagnosticsOneLoadCarriesOverItsOwn`: literals only in C#: `"<Brain> <Reasoner Type="RuleBased"/> </Brain>"`; literals only in C++: `"    <Reasoner Type="RuleBased"/>\n"`, `"</Brain>"`, `"<Brain>\n"`
- `YieldsNoBrainWhenAComponentRefusesItsConfiguration`: literals only in C#: `"<Brain> <Reasoner Type="Nope"/> </Brain>"`; literals only in C++: `"    <Reasoner Type="Nope"/>\n"`, `"</Brain>"`, `"<Brain>\n"`
- `RefusesARootThatIsNotABrain`: literals only in C#: `"<Brian> <Reasoner Type="RuleBased"/> </Brian>"`; literals only in C++: `"    <Reasoner Type="RuleBased"/>\n"`, `"</Brian>"`, `"<Brian>\n"`
- `TakesTheRootNameInAnyCasing`: literals only in C#: `"<brain> <Reasoner Type="RuleBased"/> </brain>"`; literals only in C++: `"    <Reasoner Type="RuleBased"/>\n"`, `"</brain>"`, `"<brain>\n"`, `"RuleBasedReasoner"`
- `LoadsManyBrainsFromOneParsedTree`: assertions: C# 3, C++ 4; literals only in C#: `"<Brain> <Reasoner Type="RuleBased"/> </Brain>"`; literals only in C++: `"    <Reasoner Type="RuleBased"/>\n"`, `"</Brain>"`, `"<Brain>\n"`
- `GivesTheLoadedBrainABlackboardTheHostKept`: literals only in C#: `"<Brain> <Reasoner Type="RuleBased"/> </Brain>"`; literals only in C++: `"    <Reasoner Type="RuleBased"/>\n"`, `"</Brain>"`, `"<Brain>\n"`
- `GivesEachBrainAStreamOfItsOwn`: assertions: C# 4, C++ 7; literals only in C#: `"<Brain> <Reasoner Type="DualUtility"/> </Brain>"`; literals only in C++: `"    <Reasoner Type="DualUtility"/>\n"`, `"</Brain>"`, `"<Brain>\n"`
- `ScriptsABrainThroughASourceHandedToItsLoad`: assertions: C# 2, C++ 4; literals only in C#: `"<Brain> <Reasoner Type="DualUtility"/> </Brain>"`; literals only in C++: `"    <Reasoner Type="DualUtility"/>\n"`, `"</Brain>"`, `"<Brain>\n"`
- `GivesANamedBrainTheSameStreamInAnyLoadOrder`: assertions: C# 1, C++ 4; literals only in C#: `"<Brain> <Reasoner Type="DualUtility"/> </Brain>"`; literals only in C++: `"    <Reasoner Type="DualUtility"/>\n"`, `"</Brain>"`, `"<Brain>\n"`
- `GivesUnnamedActorsBrainsStreamsOfTheirOwn`: assertions: C# 1, C++ 4; literals only in C#: `"<Brain> <Reasoner Type="DualUtility"/> </Brain>"`; literals only in C++: `"    <Reasoner Type="DualUtility"/>\n"`, `"</Brain>"`, `"<Brain>\n"`
- skipped `SetsItsFaultPolicyOnEveryBrainItLoads`: which covers only FaultPolicy, not in C++ since the port throws none.

### Gaia.Core.HostSpecs/GameDefinedConsiderationHostSpec

- `SelectsAnOptionBuiltFromComponentsThatWriteNoOnInit`: literals only in C#: `"<Brain> <Reasoner Type="RuleBased"> <Option Type="ConsiderationAndAction" Name="Advance"> <Consideration Type="Ready"/> <Consideration Type="Distance"> <From Type="Origin"/> <To Type="Origin"/> <WeightFunction Type="Steady"/> </Consideration> <Action Type="Step" Name="Advance"/> </Option> </Reasoner> </Brain>"`; literals only in C++: `"                <From Type="Origin"/>\n"`, `"                <To Type="Origin"/>\n"`, `"                <WeightFunction Type="Steady"/>\n"`, `"            </Consideration>\n"`, `"            <Action Type="Step" Name="Advance"/>\n"`, `"            <Consideration Type="Distance">\n"`, `"            <Consideration Type="Ready"/>\n"`, `"        </Option>\n"`, `"        <Option Type="ConsiderationAndAction" Name="Advance">\n"`, `"    </Reasoner>\n"`, `"    <Reasoner Type="RuleBased">\n"`, `"</Brain>"`, `"<Brain>\n"`
- `RefusesAChildOfAComponentThatWritesNoOnInit`: literals only in C#: `"<Brain> <Reasoner Type="RuleBased"> <Option Type="ConsiderationAndAction" Name="Advance"> <Consideration Type="Ready"> <Extra/> </Consideration> </Option> </Reasoner> </Brain>"`; literals only in C++: `"                <Extra/>\n"`, `"            </Consideration>\n"`, `"            <Consideration Type="Ready">\n"`, `"        </Option>\n"`, `"        <Option Type="ConsiderationAndAction" Name="Advance">\n"`, `"    </Reasoner>\n"`, `"    <Reasoner Type="RuleBased">\n"`, `"</Brain>"`, `"<Brain>\n"`
- `LoadsAGameWeightedConsiderationThroughTheWeightFunctionSlotItsBaseReads`: literals only in C#: `"<Brain> <Reasoner Type="RuleBased"> <Option Type="ConsiderationAndAction" Name="Advance"> <Consideration Type="Range"> <WeightFunction Type="Constant" Addend="2"/> </Consideration> </Option> </Reasoner> </Brain>"`; literals only in C++: `"                <WeightFunction Type="Constant" Addend="2"/>\n"`, `"            </Consideration>\n"`, `"            <Consideration Type="Range">\n"`, `"        </Option>\n"`, `"        <Option Type="ConsiderationAndAction" Name="Advance">\n"`, `"    </Reasoner>\n"`, `"    <Reasoner Type="RuleBased">\n"`, `"</Brain>"`, `"<Brain>\n"`, `"ConstantWeightFunction"`, `"HostRangeConsideration"`, `0` ×5
- `LoadsAGameGroupThatDerivesTheGroupBase`: literals only in C#: `"<Brain> <Reasoner Type="RuleBased"> <Option Type="ConsiderationAndAction" Name="Threatened"> <Consideration Type="AnyOf" VetoWhenNoneAllow="false"> <Consideration Type="Tuning" Addend="2" Multiplier="0"/> <Consideration Type="Tuning" Addend="3"/> </Consideration> </Option> </Reasoner> </Brain>"`; literals only in C++: `"                <Consideration Type="Tuning" Addend="2" Multiplier="0"/>\n"`, `"                <Consideration Type="Tuning" Addend="3"/>\n"`, `"            </Consideration>\n"`, `"            <Consideration Type="AnyOf" VetoWhenNoneAllow="false">\n"`, `"        </Option>\n"`, `"        <Option Type="ConsiderationAndAction" Name="Threatened">\n"`, `"    </Reasoner>\n"`, `"    <Reasoner Type="RuleBased">\n"`, `"</Brain>"`, `"<Brain>\n"`
- outside the tests (fixture and helpers): only in C++: `"HostAnyOfConsideration"`, `"HostDistanceConsideration"`, `"HostGroupConsideration"`, `"HostOriginTarget"`, `"HostRangeConsideration"`, `"HostRangeWeightFunction"`, `"HostReadyConsideration"`, `"HostSteadyWeightFunction"`, `"HostStepAction"`, `0`

### Gaia.Core.HostSpecs/GeometryHostSpec

- `LoadsTheCornersOfAGameDefinedFootprint`: literals only in C#: `"<Region Type="Triangle"> <Corner Position="(0, 0)"/> <Corner Position="(10, 0)"/> <Corner Position="(0, 10)"/> </Region>"`; literals only in C++: `"    <Corner Position="(0, 0)"/>\n"`, `"    <Corner Position="(0, 10)"/>\n"`, `"    <Corner Position="(10, 0)"/>\n"`, `"</Region>"`, `"<Region Type="Triangle">\n"`, `"HostFootprintRegion"`
- `LoadsTheTransformOfAGameDefinedShape`: literals only in C++: `"HostUnitBallRegion"`
- outside the tests (fixture and helpers): only in C#: `" </Consideration> <Action Type="Record" Name="Hold"/> </Option> </Reasoner> </Brain>"`, `"<Brain> <Reasoner Type="RuleBased"> <Option Type="ConsiderationAndAction" Name="Hold"> <Consideration Type="InRegion"> "`; only in C++: `"            </Consideration>\n"`, `"            <Action Type="Record" Name="Hold"/>\n"`, `"            <Consideration Type="InRegion">\n"`, `"        </Option>\n"`, `"        <Option Type="ConsiderationAndAction" Name="Hold">\n"`, `"    </Reasoner>\n"`, `"    <Reasoner Type="RuleBased">\n"`, `"</Brain>"`, `"<Brain>\n"`, `"HostFootprintRegion"`, `"HostRegionConsideration"` ×2, `"HostUnitBallRegion"`, `"HostWaypointTarget"`, `"\n"`, `0` ×7

### Gaia.Core.HostSpecs/HandAssembledBrainHostSpec

- `WatchesTheAssembledBrainThroughAMonitorTheHostAttaches`: assertions: C# 4, C++ 5; literals only in C++: `0`
- outside the tests (fixture and helpers): only in C++: `"HostGateConsideration"`

### Gaia.Core.HostSpecs/LoadedBrainHostSpec

- `ReadsAGameComponentsDescriptionBackThroughTheSet`: assertions: C# 7, C++ 9
- `ReadsAGameTypesSpellingBackThroughTheSet`: literals only in C#: `1`
- `RefusesARecordActionWithAStrayChild`: literals only in C#: `"<Brain> <Reasoner Type="RuleBased"> <Option Type="ConsiderationAndAction" Name="Retreat"> <Action Type="Record" Name="Retreat" Done="false"> <Consideration Type="Tuning" Rank="5"/> </Action> </Option> </Reasoner> </Brain>"`; literals only in C++: `"                <Consideration Type="Tuning" Rank="5"/>\n"`, `"            </Action>\n"`, `"            <Action Type="Record" Name="Retreat" Done="false">\n"`, `"        </Option>\n"`, `"        <Option Type="ConsiderationAndAction" Name="Retreat">\n"`, `"    </Reasoner>\n"`, `"    <Reasoner Type="RuleBased">\n"`, `"</Brain>"`, `"<Brain>\n"`
- `RefusesAnAttributeAGameComponentDoesNotDescribe`: literals only in C#: `"<Brain> <Reasoner Type="RuleBased"> <Option Type="ConsiderationAndAction" Name="Retreat"> <Action Type="Record" Name="Retreat" Dnoe="false"/> </Option> </Reasoner> </Brain>"`; literals only in C++: `"            <Action Type="Record" Name="Retreat" Dnoe="false"/>\n"`, `"        </Option>\n"`, `"        <Option Type="ConsiderationAndAction" Name="Retreat">\n"`, `"    </Reasoner>\n"`, `"    <Reasoner Type="RuleBased">\n"`, `"</Brain>"`, `"<Brain>\n"`
- `ReportsAGameActionsRefusalInTheLoadersGrammar`: literals only in C#: `"<Brain> <Reasoner Type="RuleBased"> <Option Type="ConsiderationAndAction" Name="Close"> <Action Type="Dash" Name="Close" Speed="-3"/> </Option> </Reasoner> </Brain>"`; literals only in C++: `"            <Action Type="Dash" Name="Close" Speed="-3"/>\n"`, `"        </Option>\n"`, `"        <Option Type="ConsiderationAndAction" Name="Close">\n"`, `"    </Reasoner>\n"`, `"    <Reasoner Type="RuleBased">\n"`, `"</Brain>"`, `"<Brain>\n"`
- outside the tests (fixture and helpers): only in C++: `"HostDashAction"`, `0` ×2

### Gaia.Core.HostSpecs/SpecificationNodeHostSpec

- `ReadsBackTheTreeItWrote`: literals only in C++: `0` ×3
- `ReadsAGamesOwnEnumerationThroughEitherTier`: literals only in C++: `"Stand"`
- outside the tests (fixture and helpers): only in C#: `"<!-- Shoots from the tower. --> <Option Type="ConsiderationAndAction" Name="Snipe"> <Actions> <Action Type="Pause" Name="Aim" Duration="2"/> </Actions> <!-- More actions go here. --> </Option>"`; only in C++: `"        <Action Type="Pause" Name="Aim" Duration="2"/>\n"`, `"    <!-- More actions go here. -->\n"`, `"    </Actions>\n"`, `"    <Actions>\n"`, `"<!-- Shoots from the tower. -->\n"`, `"</Option>\n"`, `"<Option Type="ConsiderationAndAction" Name="Snipe">\n"`, `"Crouch"`, `"Stance"`, `"Stand"`, `'\n'` ×2, `'\r'` ×2, `0`, `1` ×2, `2` ×2

### Integration/AllocationSpec

- `WalksAWarmStoresEntriesWithoutAllocating`: literals only in C++: `0`
- `AsksARegionThatFollowsATargetWithoutAllocating`: literals only in C++: `0`
- `AsksASectorThatFollowsATargetWithoutAllocating`: literals only in C++: `0`
- `CombinesAGroupWithoutAllocating`: literals only in C++: `0`
- outside the tests (fixture and helpers): only in C++: `"Alarm"`, `"Fight"`, `"Guard"` ×3, `"Investigate"`, `"Patrol"`, `"SecondsSinceAlarm"`, `"SecondsSinceNoise"` ×2, `"Threats"` ×2, `0` ×5, `1` ×4, `10`, `3`, `5`, `7`
- C++ only `RunsASteadyGuardCycleWithoutAllocating`

### Integration/DeterminismSpec

- outside the tests (fixture and helpers): only in C#: `"<Brain> <Reasoner Type="DualUtility"> <Option Type="ConsiderationAndAction" Name="Graze"> <Consideration Type="Tuning" Addend="3"/> </Option> <Option Type="ConsiderationAndAction" Name="Wander"> <Consideration Type="Tuning" Addend="1"/> <Action Type="Subreasoner" Name="PickADirection"> <Reasoner Type="DualUtility"> <Option Type="ConsiderationAndAction" Name="Left"> <Consideration Type="Tuning" Addend="1"/> </Option> <Option Type="ConsiderationAndAction" Name="Right"> <Consideration Type="Tuning" Addend="1"/> </Option> </Reasoner> </Action> </Option> </Reasoner> </Brain>"`; only in C++: `"                        <Consideration Type="Tuning" Addend="1"/>\n"` ×2, `"                    </Option>\n"` ×2, `"                    <Option Type="ConsiderationAndAction" Name="Left">\n"`, `"                    <Option Type="ConsiderationAndAction" Name="Right">\n"`, `"                </Reasoner>\n"`, `"                <Reasoner Type="DualUtility">\n"`, `"            </Action>\n"`, `"            <Action Type="Subreasoner" Name="PickADirection">\n"`, `"            <Consideration Type="Tuning" Addend="1"/>\n"`, `"            <Consideration Type="Tuning" Addend="3"/>\n"`, `"        </Option>\n"` ×2, `"        <Option Type="ConsiderationAndAction" Name="Graze">\n"`, `"        <Option Type="ConsiderationAndAction" Name="Wander">\n"`, `"    </Reasoner>\n"`, `"    <Reasoner Type="DualUtility">\n"`, `"</Brain>"`, `"<Brain>\n"`

### Integration/LoadedGuardSpec

- outside the tests (fixture and helpers): only in C#: `"Integration"`; only in C++: `0`

### Integration/LoadedSniperSpec

- outside the tests (fixture and helpers): only in C#: `"Integration"`

### Integration/MalformedConfigurationSpec

- `RefusesEachWeightsElementHoldingAnUnreadableValue`: literals only in C#: `"<Consideration Type="Distance"> <From Type="Self"/> <To Type="Position" Position="(0, 0, 150)"/> <Missing Veto="sometimes"/> <WeightFunction Type="Constant"/> </Consideration>"`, `"<Consideration Type="StringVariable" Variable="Stance"> <WeightFunction Type="String"> <Default Veto="sometimes"/> </WeightFunction> </Consideration>"`; literals only in C++: `"        <Default Veto="sometimes"/>\n"`, `"    </WeightFunction>\n"`, `"    <From Type="Self"/>\n"`, `"    <Missing Veto="sometimes"/>\n"`, `"    <To Type="Position" Position="(0, 0, 150)"/>\n"`, `"    <WeightFunction Type="Constant"/>\n"`, `"    <WeightFunction Type="String">\n"`, `"</Consideration>"` ×2, `"<Consideration Type="Distance">\n"`, `"<Consideration Type="StringVariable" Variable="Stance">\n"`
- outside the tests (fixture and helpers): only in C#: `"Integration"`

### Options/ConsiderationAndActionOptionSpec

- `LoadsItsConsiderationsAndActions`: literals only in C#: `"<Option Type="ConsiderationAndAction" Name="Snipe"> <Consideration Type="Tuning" Addend="2"/> <Action Type="Pause" Name="Hold" Duration="1"/> </Option>"`; literals only in C++: `"    <Action Type="Pause" Name="Hold" Duration="1"/>\n"`, `"    <Consideration Type="Tuning" Addend="2"/>\n"`, `"</Option>"`, `"<Option Type="ConsiderationAndAction" Name="Snipe">\n"`
- `CountsATuningInsideAGroupAsItsOwn`: literals only in C#: `"<Option Type="ConsiderationAndAction" Name="Patrol"> <Consideration Type="Group"> <Consideration Type="Tuning" Addend="5"/> </Consideration> </Option>"`; literals only in C++: `"        <Consideration Type="Tuning" Addend="5"/>\n"`, `"    </Consideration>\n"`, `"    <Consideration Type="Group">\n"`, `"</Option>"`, `"<Option Type="ConsiderationAndAction" Name="Patrol">\n"`
- `CountsATuningTwoGroupsDeep`: literals only in C#: `"<Option Type="ConsiderationAndAction" Name="Patrol"> <Consideration Type="Group"> <Consideration Type="Group"> <Consideration Type="Tuning" Addend="5"/> </Consideration> </Consideration> </Option>"`; literals only in C++: `"            <Consideration Type="Tuning" Addend="5"/>\n"`, `"        </Consideration>\n"`, `"        <Consideration Type="Group">\n"`, `"    </Consideration>\n"`, `"    <Consideration Type="Group">\n"`, `"</Option>"`, `"<Option Type="ConsiderationAndAction" Name="Patrol">\n"`
- `AddsTheDefaultBesideAnEmptyGroup`: assertions: C# 5, C++ 6; literals only in C#: `"<Option Type="ConsiderationAndAction" Name="Idle"> <Consideration Type="Group"/> </Option>"`, `1`; literals only in C++: `"    <Consideration Type="Group"/>\n"`, `"</Option>"`, `"<Option Type="ConsiderationAndAction" Name="Idle">\n"`, `"TuningConsideration"`
- `AddsTheDefaultBesideAGroupThatHoldsNoTuning`: assertions: C# 5, C++ 6; literals only in C#: `"<Option Type="ConsiderationAndAction" Name="Watch"> <Consideration Type="Group"> <Consideration Type="ExecutionHistory"/> </Consideration> </Option>"`, `1`; literals only in C++: `"        <Consideration Type="ExecutionHistory"/>\n"`, `"    </Consideration>\n"`, `"    <Consideration Type="Group">\n"`, `"</Option>"`, `"<Option Type="ConsiderationAndAction" Name="Watch">\n"`, `"ExecutionHistoryConsideration"`, `"TuningConsideration"`
- `RefusesElementsItDoesNotTake`: literals only in C#: `"<Option Type="ConsiderationAndAction" Name="Snipe"> <Reasoner Type="RuleBased"/> </Option>"`; literals only in C++: `"    <Reasoner Type="RuleBased"/>\n"`, `"</Option>"`, `"<Option Type="ConsiderationAndAction" Name="Snipe">\n"`
- `WarnsWhenItsFixedValuesCanNeverSelectIt`: literals only in C#: `"<Option Type="ConsiderationAndAction" Name="Disabled"> <Consideration Type="Tuning" Multiplier="0"/> </Option>"`; literals only in C++: `"    <Consideration Type="Tuning" Multiplier="0"/>\n"`, `"</Option>"`, `"<Option Type="ConsiderationAndAction" Name="Disabled">\n"`
- `LoadsAGroupedVetoWithNoWarning`: literals only in C#: `"<Option Type="ConsiderationAndAction" Name="Disabled"> <Consideration Type="Group"> <Consideration Type="Tuning" Multiplier="0"/> </Consideration> </Option>"`; literals only in C++: `"        <Consideration Type="Tuning" Multiplier="0"/>\n"`, `"    </Consideration>\n"`, `"    <Consideration Type="Group">\n"`, `"</Option>"`, `"<Option Type="ConsiderationAndAction" Name="Disabled">\n"`

### Options/OptionBaseSpec

- outside the tests (fixture and helpers): only in C++: `"AttachRecordingConsideration"`

### Reasoners/DualUtilityReasonerSpec

- `WarnsOnceWhenItHoldsMoreOptionsThanItsMonitorRecords`: literals only in C++: `1`

### Reasoners/RuleBasedReasonerSpec

- `LoadsItsOptionsAndRunsTheFirstValidOne`: literals only in C#: `"<Reasoner Type="RuleBased"> <Option Type="ConsiderationAndAction" Name="Patrol"> <Consideration Type="Tuning" Multiplier="0"/> </Option> <Option Type="ConsiderationAndAction" Name="Idle"/> </Reasoner>"`; literals only in C++: `"        <Consideration Type="Tuning" Multiplier="0"/>\n"`, `"    </Option>\n"`, `"    <Option Type="ConsiderationAndAction" Name="Idle"/>\n"`, `"    <Option Type="ConsiderationAndAction" Name="Patrol">\n"`, `"</Reasoner>"`, `"<Reasoner Type="RuleBased">\n"`
- `WarnsWhenTwoLoadedOptionsShareAName`: literals only in C#: `"<Reasoner Type="RuleBased"> <Option Type="ConsiderationAndAction" Name="Idle"/> <Option Type="ConsiderationAndAction" Name="Idle"/> </Reasoner>"`; literals only in C++: `"    <Option Type="ConsiderationAndAction" Name="Idle"/>\n"` ×2, `"</Reasoner>"`, `"<Reasoner Type="RuleBased">\n"`
- `WarnsOnceForEachLaterOptionThatSharesAName`: literals only in C#: `"<Reasoner Type="RuleBased"> <Option Type="ConsiderationAndAction" Name="Idle"/> <Option Type="ConsiderationAndAction" Name="Idle"/> <Option Type="ConsiderationAndAction" Name="Idle"/> </Reasoner>"`; literals only in C++: `"    <Option Type="ConsiderationAndAction" Name="Idle"/>\n"` ×3, `"</Reasoner>"`, `"<Reasoner Type="RuleBased">\n"`
- outside the tests (fixture and helpers): only in C++: `"DisableRecordingReasoner"`

### Regions/BoundaryToleranceOverDistanceSpec

- outside the tests (fixture and helpers): only in C++: `10` ×2, `1000`, `12`, `18` ×4, `2` ×3, `3`, `4` ×2, `5` ×2, `6` ×3

### Regions/BoxRegionSpec

- `RefusesAZeroScale`: literals only in C#: `"Error guard.xml Line 1, the Region element's Scale attribute has a zero component, which leaves the shape containing nothing"`; literals only in C++: `"Error guard.xml Line 1, the Region element's Scale attribute has a zero component, which leaves "`, `"the shape containing nothing"`

### Regions/CircleRegionSpec

- `LoadsItsGeometryAndOriginTarget`: literals only in C#: `"<Region Type="Circle" Radius="5"> <OriginTarget Type="Position" Position="(100, 0, 100)"/> </Region>"`; literals only in C++: `"    <OriginTarget Type="Position" Position="(100, 0, 100)"/>\n"`, `"</Region>"`, `"<Region Type="Circle" Radius="5">\n"`, `"PositionTarget"`
- `LoadsItsAbsoluteRotation`: literals only in C#: `"<Region Type="Circle" Radius="3" AbsoluteRotation="true"> <OriginTarget Type="Self"/> </Region>"`; literals only in C++: `"    <OriginTarget Type="Self"/>\n"`, `"</Region>"`, `"<Region Type="Circle" Radius="3" AbsoluteRotation="true">\n"`, `"SelfTarget"`
- `RefusesASecondOriginTarget`: literals only in C#: `"<Region Type="Circle" Radius="5"> <OriginTarget Type="Position" Position="(100, 0, 100)"/> <OriginTarget Type="Position" Position="(200, 0, 200)"/> </Region>"`; literals only in C++: `"    <OriginTarget Type="Position" Position="(100, 0, 100)"/>\n"`, `"    <OriginTarget Type="Position" Position="(200, 0, 200)"/>\n"`, `"</Region>"`, `"<Region Type="Circle" Radius="5">\n"`

### Regions/ConvexHullRegionSpec

- `LoadsItsPlanesFromPlaneElements`: literals only in C#: `"<Region Type="ConvexHull"> <Plane Normal="(1, 0, 0)" Distance="1"/> <Plane Normal="(-1, 0, 0)" Distance="1"/> <Plane Normal="(0, 1, 0)" Distance="1"/> <Plane Normal="(0, -1, 0)" Distance="1"/> <Plane Normal="(0, 0, 1)" Distance="1"/> <Plane Normal="(0, 0, -1)" Distance="1"/> </Region>"`; literals only in C++: `"    <Plane Normal="(-1, 0, 0)" Distance="1"/>\n"`, `"    <Plane Normal="(0, -1, 0)" Distance="1"/>\n"`, `"    <Plane Normal="(0, 0, -1)" Distance="1"/>\n"`, `"    <Plane Normal="(0, 0, 1)" Distance="1"/>\n"`, `"    <Plane Normal="(0, 1, 0)" Distance="1"/>\n"`, `"    <Plane Normal="(1, 0, 0)" Distance="1"/>\n"`, `"</Region>"`, `"<Region Type="ConvexHull">\n"`
- `LoadsAndSamplesAHullOfExactlyFourPlanes`: literals only in C#: `"<Region Type="ConvexHull"> <Plane Normal="(-1, 0, 0)" Distance="0"/> <Plane Normal="(0, -1, 0)" Distance="0"/> <Plane Normal="(0, 0, -1)" Distance="0"/> <Plane Normal="(1, 1, 1)" Distance="3"/> </Region>"`; literals only in C++: `"    <Plane Normal="(-1, 0, 0)" Distance="0"/>\n"`, `"    <Plane Normal="(0, -1, 0)" Distance="0"/>\n"`, `"    <Plane Normal="(0, 0, -1)" Distance="0"/>\n"`, `"    <Plane Normal="(1, 1, 1)" Distance="3"/>\n"`, `"</Region>"`, `"<Region Type="ConvexHull">\n"`
- `RefusesAHullWithTooFewPlanes`: literals only in C#: `"<Region Type="ConvexHull"> <Plane Normal="(0, 1, 0)" Distance="1"/> </Region>"`, `"Error guard.xml Line 1, the Region element has fewer than 4 Plane elements, too few to close a volume"`; literals only in C++: `"    <Plane Normal="(0, 1, 0)" Distance="1"/>\n"`, `"</Region>"`, `"<Region Type="ConvexHull">\n"`, `"Error guard.xml Line 1, the Region element has fewer than 4 Plane elements, too few to close a "`, `"volume"`
- `RefusesAPlaneWhoseNormalHasNoLength`: literals only in C#: `"<Region Type="ConvexHull"> <Plane Normal="(0, 0, 0)" Distance="1"/> </Region>"`; literals only in C++: `"    <Plane Normal="(0, 0, 0)" Distance="1"/>\n"`, `"</Region>"`, `"<Region Type="ConvexHull">\n"`
- `LoadsAWedgeThatFollowsItsTarget`: literals only in C#: `"<Region Type="ConvexHull" Origin="(0, 1.5, 0)"> <OriginTarget Type="Self"/> <Plane Normal="(1, 0, -0.577)" Distance="0"/> <Plane Normal="(-1, 0, -0.577)" Distance="0"/> <Plane Normal="(0, 0, 1)" Distance="20"/> <Plane Normal="(0, 1, 0)" Distance="1.5"/> <Plane Normal="(0, -1, 0)" Distance="1.5"/> </Region>"`; literals only in C++: `"    <OriginTarget Type="Self"/>\n"`, `"    <Plane Normal="(-1, 0, -0.577)" Distance="0"/>\n"`, `"    <Plane Normal="(0, -1, 0)" Distance="1.5"/>\n"`, `"    <Plane Normal="(0, 0, 1)" Distance="20"/>\n"`, `"    <Plane Normal="(0, 1, 0)" Distance="1.5"/>\n"`, `"    <Plane Normal="(1, 0, -0.577)" Distance="0"/>\n"`, `"</Region>"`, `"<Region Type="ConvexHull" Origin="(0, 1.5, 0)">\n"`
- `LoadsADistanceAsWrittenWhateverTheNormalsLength`: literals only in C#: `"<Region Type="ConvexHull"> <Plane Normal="(1, 0, 1)" Distance="10"/> <Plane Normal="(-1, 0, 0)" Distance="0"/> <Plane Normal="(0, 0, -1)" Distance="0"/> <Plane Normal="(0, 1, 0)" Distance="1"/> <Plane Normal="(0, -1, 0)" Distance="1"/> </Region>"`; literals only in C++: `"    <Plane Normal="(-1, 0, 0)" Distance="0"/>\n"`, `"    <Plane Normal="(0, -1, 0)" Distance="1"/>\n"`, `"    <Plane Normal="(0, 0, -1)" Distance="0"/>\n"`, `"    <Plane Normal="(0, 1, 0)" Distance="1"/>\n"`, `"    <Plane Normal="(1, 0, 1)" Distance="10"/>\n"`, `"</Region>"`, `"<Region Type="ConvexHull">\n"`

### Regions/CylinderRegionSpec

- `LoadsItsGeometryAndOriginTarget`: literals only in C#: `"<Region Type="Cylinder" Radius="5" HalfHeight="1.5"> <OriginTarget Type="Position" Position="(100, 0, 100)"/> </Region>"`; literals only in C++: `"    <OriginTarget Type="Position" Position="(100, 0, 100)"/>\n"`, `"</Region>"`, `"<Region Type="Cylinder" Radius="5" HalfHeight="1.5">\n"`, `"PositionTarget"`
- `RefusesASecondOriginTarget`: literals only in C#: `"<Region Type="Cylinder" Radius="5" HalfHeight="1.5"> <OriginTarget Type="Position" Position="(100, 0, 100)"/> <OriginTarget Type="Position" Position="(200, 0, 200)"/> </Region>"`; literals only in C++: `"    <OriginTarget Type="Position" Position="(100, 0, 100)"/>\n"`, `"    <OriginTarget Type="Position" Position="(200, 0, 200)"/>\n"`, `"</Region>"`, `"<Region Type="Cylinder" Radius="5" HalfHeight="1.5">\n"`

### Regions/PolygonRegionSpec

- `LoadsItsCornersFromCornerElements`: literals only in C#: `"<Region Type="Polygon"> <Corner Position="(0, 0)"/> <Corner Position="(10, 0)"/> <Corner Position="(0, 10)"/> </Region>"`; literals only in C++: `"    <Corner Position="(0, 0)"/>\n"`, `"    <Corner Position="(0, 10)"/>\n"`, `"    <Corner Position="(10, 0)"/>\n"`, `"</Region>"`, `"<Region Type="Polygon">\n"`
- `RefusesAFootprintWithoutArea`: literals only in C#: `"<Region Type="Polygon"> <Corner Position="(0, 0)"/> <Corner Position="(10, 0)"/> </Region>"`; literals only in C++: `"    <Corner Position="(0, 0)"/>\n"`, `"    <Corner Position="(10, 0)"/>\n"`, `"</Region>"`, `"<Region Type="Polygon">\n"`

### Regions/SectorRegionSpec

- `LoadsAFieldOfViewThatFollowsItsTarget`: literals only in C#: `"<Region Type="Sector" Origin="(0, 1.5, 0)" Angle="60" Range="20" HalfHeight="1.5"> <OriginTarget Type="Self"/> </Region>"`; literals only in C++: `"    <OriginTarget Type="Self"/>\n"`, `"</Region>"`, `"<Region Type="Sector" Origin="(0, 1.5, 0)" Angle="60" Range="20" HalfHeight="1.5">\n"`, `"SectorRegion"`, `"SelfTarget"`
- `RefusesAnAngleOutsideItsLimit`: literals only in C#: `"Error guard.xml Line 1, the Region element's Angle is not above 0 and at most 360, it reads ""`; literals only in C++: `"Error guard.xml Line 1, the Region element's Angle is not above 0 and at most 360, "`, `"it reads ""`

### Regions/SphereRegionSpec

- `LoadsItsGeometryAndOriginTarget`: literals only in C#: `"<Region Type="Sphere" Radius="5"> <OriginTarget Type="Position" Position="(100, 0, 100)"/> </Region>"`; literals only in C++: `"    <OriginTarget Type="Position" Position="(100, 0, 100)"/>\n"`, `"</Region>"`, `"<Region Type="Sphere" Radius="5">\n"`, `"PositionTarget"`
- `FollowsItsOriginTargetAsItMoves`: literals only in C#: `"<Region Type="Sphere" Radius="5"> <OriginTarget Type="Position" Position="(100, 0, 100)"/> </Region>"`; literals only in C++: `"    <OriginTarget Type="Position" Position="(100, 0, 100)"/>\n"`, `"</Region>"`, `"<Region Type="Sphere" Radius="5">\n"`
- `RefusesASecondOriginTarget`: literals only in C#: `"<Region Type="Sphere" Radius="5"> <OriginTarget Type="Position" Position="(100, 0, 100)"/> <OriginTarget Type="Position" Position="(200, 0, 200)"/> </Region>"`; literals only in C++: `"    <OriginTarget Type="Position" Position="(100, 0, 100)"/>\n"`, `"    <OriginTarget Type="Position" Position="(200, 0, 200)"/>\n"`, `"</Region>"`, `"<Region Type="Sphere" Radius="5">\n"`
- `RefusesAMalformedScaleFlagOrTarget`: literals only in C#: `"Error guard.xml Line 1, the Region element's AbsoluteRotation is not true or false, it reads "yes""`, `"Error guard.xml Line 1, the Region element's AbsoluteScale is not true or false, it reads "yes""`, `"Error guard.xml Line 1, the Region element's Scale is not a tuple like (0, 1.5, 300), it reads "2""`; literals only in C++: `""2""`, `""yes""` ×2, `"Error guard.xml Line 1, the Region element's AbsoluteRotation is not true or false, it reads "`, `"Error guard.xml Line 1, the Region element's AbsoluteScale is not true or false, it reads "`, `"Error guard.xml Line 1, the Region element's Scale is not a tuple like (0, 1.5, 300), it reads "`
- outside the tests (fixture and helpers): only in C++: `"CountingTarget"`, `0`, `1` ×2

### Services/Diagnostics/BrainMonitorSpec

- `MonitorsEveryReasonerInTheTreeInTreeOrder`: literals only in C++: `0` ×2, `1` ×3
- `StampsEveryHistoryWithTheBrainsCycle`: assertions: C# 5, C++ 6; literals only in C++: `1`
- `KeepsTheMonitorsAlreadyInPlaceWhenTheBrainIsEnabledAgain`: assertions: C# 3, C++ 4; literals only in C++: `0`, `1` ×2
- `MonitorsAReasonerAddedAfterItWasAttached`: literals only in C++: `2` ×2

### Services/Diagnostics/DecisionHistorySpec

- `RefusesToReadACycleOutsideTheCyclesRecorded`: assertions: C# 2, C++ 4
- `RefusesToReadPastTheOldestCycleOnceTheRingHasWrapped`: assertions: C# 1, C++ 2
- `RefusesToReadARecordFromACycleOutsideTheCyclesRecorded`: assertions: C# 2, C++ 4
- `RefusesToReadARecordAtAnOptionIndexOutsideTheRecordsItsCycleHolds`: assertions: C# 2, C++ 4
- outside the tests (fixture and helpers): only in C++: `""`, `"(Parameter '"` ×2, `','`, `'\''`, `0` ×3, `3`

### Services/Diagnostics/DecisionHistoryWriterSpec

- `WritesNoneForTheRankOfAnOptionWithNoRank`: literals only in C++: `7`
- `WritesALegendAndAReasonerLineForAHistoryThatHasRecordedNothing`: literals only in C++: `5`
- `WritesEveryReasonerOfABrainUnderALineNamingTheBrain`: literals only in C++: `5`, `6`
- `WritesAFloatThatReadsBackAsTheSameFloat`: assertions: C# 1, C++ 3; literals only in C++: `0`, `2` ×5, `6`
- outside the tests (fixture and helpers): only in C++: `0` ×2, `1` ×2

### Services/Diagnostics/MonitorSettingsSpec

- `HoldsTheWarningWindowsItWasMadeWith`: literals only in C++: `0`, `256`, `8`
- `RefusesANegativeWarningWindow`: literals only in C++: `256` ×2, `60`, `8` ×2

### Services/Diagnostics/ReasonerMonitorSpec

- `RecordsNothingWhileItsReasonerIsDisabled`: literals only in C++: `0`
- `WarnsWhenItsSelectionHasBeenDoneForAWholeWindow`: literals only in C++: `1`
- `StartsTheDoneCountOverForEachOptionSelected`: literals only in C++: `0`, `1`, `256`, `8`
- `WarnsWhenNothingHasBeenSelectableForAWholeWindow`: literals only in C++: `1`
- `StaysQuietWhileItsSelectionIsRunning`: literals only in C++: `0`, `256`, `8`
- `StaysQuietAboutSelectingNothingOnceASequenceHasRunOffItsEnd`: literals only in C++: `0`, `256`, `60`, `8`
- `StaysQuietWhenItsOptionsExactlyFillTheRecord`: literals only in C++: `0`, `256`
- `NamesTheNestedReasonerAWarningCameFrom`: literals only in C++: `256` ×2, `60` ×2, `8` ×2

### Services/Log/LogSinkSpec

- outside the tests (fixture and helpers): only in C++: `'\n'`

### Services/Time/SecondsSpec

- skipped `EqualsTheSameLengthWhenBoxed`: which covers only Equals(object), and C++ has no common object type to box a value into.

### Spatial/PlaneSpec

- skipped `EqualsTheSamePlaneArrivingBoxed`: which covers only Equals(object), and C++ has no common object type to box a value into.

### Spatial/RotationSpec

- skipped `EqualsTheSameRotationArrivingBoxed`: which covers only Equals(object), and C++ has no common object type to box a value into.

### Spatial/TransformSpec

- skipped `EqualsTheSameTransformArrivingBoxed`: which covers only Equals(object), and C++ has no common object type to box a value into.

### Spatial/Vector2Spec

- `HoldsTheEqualityContract`: assertions: C# 5, C++ 4; literals only in C#: `"equality survives boxing"`

### Spatial/Vector3Spec

- `EqualsOnlyAVectorWithTheSameThreeComponents`: assertions: C# 8, C++ 6; literals only in C#: `" through Equals(object)"`, `"equality survives boxing"`

### Specifications/EnumerationTableSpec

- outside the tests (fixture and helpers): only in C++: `"Empty"`, `"FAST"`, `"Far"`, `"Fast"`, `"First"`, `"Left"`, `"Lone"`, `"Mask"`, `"Near"`, `"Only"`, `"Order"`, `"Pace"`, `"Right"`, `"Run"`, `"Second"`, `"Side"`, `"Sprint"`, `"Twins"`, `"Walk"`, `0` ×2, `1` ×2, `2` ×8, `3` ×2

### Specifications/SpecificationNodeSpec

- `NamesTheElementAsTheDocumentSpellsIt`: assertions: C# 2, C++ 3
- `ReadsAnEnumerationNameInAnyCasing`: literals only in C++: `"Run"`, `"Sprint"`, `"Walk"`
- `RefusesAnEnumerationAFileCannotNameMemberByMember`: assertions: C# 3, C++ 6; literals only in C#: `"A choice."`, `"Choice"` ×2, `"Fast"`
- `SaysThatAColonIsRefusedBecauseNoNamespaceIsRead`: assertions: C# 1, C++ 2
- `RefusesAValueHoldingTheTwoHalvesOfACharacterInTheWrongOrder`: literals only in C#: `"a\\xed\\xb0\\x80\\xed\\xa0\\x81b"`; literals only in C++: `"a\\xed\\xb0\\x80\\xed\\xa0\\x81"`, `"b"`
- `TakesAValueHoldingACharacterOutsideTheFirstPlane`: literals only in C#: `"<Region Note="a\\xed\\xa0\\x81\\xed\\xb0\\x80b"/>\n"`, `"a\\xed\\xa0\\x81\\xed\\xb0\\x80b"`; literals only in C++: `"<Region Note="a\\U00010400b"/>\n"`, `"a\\U00010400b"`
- `RefusesAChildIndexOutsideItsChildren`: assertions: C# 3, C++ 4
- `RefusesAnAttributeIndexOutsideItsAttributes`: assertions: C# 3, C++ 4
- outside the tests (fixture and helpers): only in C#: `"<Region Type="Circle" Name="KillZone" Center="(0, 0, 150)" Radius="40" Ratio="1.5" Attempts="10" IgnoreHeight="true" Speed="fast" Armed="yes" Offset="(1, 2)" Fraction="1,5" Corner="(0.5, -2.25)" Facing="(0, 90, 0)" Pace="run" Gait="jog"/>"`; only in C++: `"        Corner="(0.5, -2.25)" Facing="(0, 90, 0)" Pace="run" Gait="jog"/>"`, `"        IgnoreHeight="true" Speed="fast" Armed="yes" Offset="(1, 2)" Fraction="1,5"\n"`, `"<Region Type="Circle" Name="KillZone" Center="(0, 0, 150)" Radius="40" Ratio="1.5" Attempts="10"\n"`, `"A choice."`, `"Bottom"`, `"Choice"` ×2, `"Empty"`, `"FAST"`, `"Far"`, `"Fast"` ×2, `"First"`, `"High"`, `"Level"`, `"Low"`, `"Mask"`, `"Near"`, `"Order"`, `"Pace"`, `"Run"`, `"Second"`, `"Sprint"`, `"Twins"`, `"Walk"`, `0` ×3, `2` ×6, `3` ×4

### Specifications/XmlSpecificationReaderSpec

- `BuildsTheTreeTheDocumentDescribes`: literals only in C++: `0`, `1`
- `SeparatesTheTypeFromTheOtherAttributes`: assertions: C# 3, C++ 5; literals only in C++: `0`
- `AttachesACommentToTheElementBelowIt`: literals only in C++: `0`, `1`
- `KeepsEveryCommentInARunAboveAnElement`: literals only in C#: `"<Option Type="ConsiderationAndAction"> <!-- Waits out the cooldown. --> <!-- Two seconds suits the guard. --> <Action Type="Pause" Duration="2"/> </Option>"`; literals only in C++: `"    <!-- Two seconds suits the guard. -->\n"`, `"    <!-- Waits out the cooldown. -->\n"`, `"    <Action Type="Pause" Duration="2"/>\n"`, `"</Option>"`, `"<Option Type="ConsiderationAndAction">\n"`, `0`
- `AttachesATrailingCommentToItsContainingElement`: literals only in C#: `"<Option Type="ConsiderationAndAction"> <Action Type="Pause" Duration="2"/> <!-- More actions land here. --> </Option>"`; literals only in C++: `"    <!-- More actions land here. -->\n"`, `"    <Action Type="Pause" Duration="2"/>\n"`, `"</Option>"`, `"<Option Type="ConsiderationAndAction">\n"`, `0`
- `AttachesACommentAboveTheRootToTheRoot`: literals only in C#: `"<!-- The guard's whole brain. --> <Brain/>"`; literals only in C++: `"<!-- The guard's whole brain. -->\n"`, `"<Brain/>"`
- `WarnsAboutACommentAfterTheRootElement`: literals only in C#: `"<Brain/> <!-- Nothing below can carry this. -->"`; literals only in C++: `"<!-- Nothing below can carry this. -->"`, `"<Brain/>\n"`
- `RecordsTheLineEachElementStartedOn`: literals only in C++: `0`
- `ReportsAMalformedDocumentAndYieldsNoTree`: assertions: C# 5, C++ 4; literals only in C#: `"<Option>"`; literals only in C++: `0`
- `ReportsEmptyAndBlankTextAndYieldsNoTree`: literals only in C++: `""`
- `ReportsADocumentWithNoRootElementUsingTheParsersMessageAndNoLine`: assertions: C# 5, C++ 4; literals only in C++: `0`, `1`
- `GivesEachParsedChildItsParent`: literals only in C++: `0`, `1`
- `RefusesAnAttributeWrittenWithAPrefix`: literals only in C#: `"<Brain xmlns:p="urn:p"> <Region p:Radius="4"/> </Brain>"`; literals only in C++: `"    <Region p:Radius="4"/>\n"`, `"</Brain>"`, `"<Brain xmlns:p="urn:p">\n"`
- `RefusesAnElementWrittenWithAPrefix`: literals only in C#: `"<Brain xmlns:p="urn:p"> <p:Region Radius="4"/> </Brain>"`; literals only in C++: `"    <p:Region Radius="4"/>\n"`, `"</Brain>"`, `"<Brain xmlns:p="urn:p">\n"`
- `ReportsWhatIsRefusedBeneathARefusedElementInTheSameRead`: literals only in C#: `"<Brain xmlns="urn:x"> <Region Radius="4" radius="5"/> <Region Height="4" HEIGHT="5"/> </Brain>"`; literals only in C++: `"    <Region Height="4" HEIGHT="5"/>\n"`, `"    <Region Radius="4" radius="5"/>\n"`, `"</Brain>"`, `"<Brain xmlns="urn:x">\n"`
- `RefusesADocumentTypeDefinition`: literals only in C#: `"<!DOCTYPE Brain [<!ATTLIST Entry Veto CDATA "true">]> <Brain> <Entry/> </Brain>"`; literals only in C++: `"    <Entry/>\n"`, `"<!DOCTYPE Brain [<!ATTLIST Entry Veto CDATA "true">]>\n"`, `"</Brain>"`, `"<Brain>\n"`
- `ReturnsWithoutThrowingWhateverCharacterStandsAnywhereInADocument`: literals only in C#: `"X"`, `0`; literals only in C++: `"False"`, `"True"`, `1`, `4` ×4
- outside the tests (fixture and helpers): only in C#: `"<!--{c}--><a/>"`, `"<!DOCTYPE a [<!ATTLIST a {c} CDATA "1">]><a k="2"/>"`, `"<!DOCTYPE a [<!ENTITY e "{c}">]><a v="&e;"/>"`, `"<Option Type="ConsiderationAndAction" Name="Snipe"> <!-- The marketplace kill zone. --> <Region Type="Circle" Origin="(0, 0, 150)" Radius="40"/> <Action Type="Pause" Duration="2"/> </Option>"`, `"<a Type="&#x{x};"/>"`, `"<a Type="{c}"/>"`, `"<a b{c}="v"/>"`, `"<a t{c}pe="1" Type="2"/>"`, `"<a v="&#x{x};"/>"`, `"<a v="{c}"/>"`, `"<a xmlns:p="urn:p" p:{c}="1"/>"`, `"<a {c}="1" k="2"/>"`, `"<a {c}="v"/>"`, `"<a><!--x{c}--></a>"`, `"<a><!--{c}--><b/></a>"`, `"<a>{c}</a>"`, `"<a{c}/>"`, `"<{c}/>"`, `"<{c}:a xmlns:{c}="urn:p"/>"`, `"Sweep"`, `"test.xml"`; only in C++: `0`

### Specifications/XmlSpecificationWriterSpec

- `WritesACanonicalDocumentBackByteForByte`: literals only in C#: `"<Option Type="ConsiderationAndAction" Name="Snipe"> <Consideration Type="Tuning" Addend="2"/> <Action Type="Pause" Name="Aim" Duration="2"/> </Option>"`; literals only in C++: `"    <Action Type="Pause" Name="Aim" Duration="2"/>\n"`, `"    <Consideration Type="Tuning" Addend="2"/>\n"`, `"</Option>"`, `"<Option Type="ConsiderationAndAction" Name="Snipe">\n"`
- `WritesCommentsBackWhereTheyStood`: literals only in C#: `"<!-- The sniper's whole brain. --> <Option Type="ConsiderationAndAction" Name="Snipe"> <!-- Vetoes outside the range band. --> <Consideration Type="Tuning" Addend="2"/> <!-- More considerations land here. --> </Option>"`; literals only in C++: `"    <!-- More considerations land here. -->\n"`, `"    <!-- Vetoes outside the range band. -->\n"`, `"    <Consideration Type="Tuning" Addend="2"/>\n"`, `"<!-- The sniper's whole brain. -->\n"`, `"</Option>"`, `"<Option Type="ConsiderationAndAction" Name="Snipe">\n"`
- `RoundTripsTheSniperConfigurationCommentsAndAll`: literals only in C#: `"Integration"`
- `ReachesItsFixedPointInOneWrite`: literals only in C#: `"<Option Name="Snipe" Type="ConsiderationAndAction"><Consideration Type="Tuning"/></Option>"`; literals only in C++: `"    Name="Snipe"   Type="ConsiderationAndAction"><Consideration Type="Tuning"/></Option>"`, `"<Option\n"`
- `RoundTripsTheGuardConfigurationCommentsAndAll`: literals only in C#: `"Integration"`
- `WritesNoTypeForAnElementThatHasNone`: literals only in C++: `""`
- `ReadsEveryDocumentTheReaderAcceptsBackAsAnEqualTree`: literals only in C#: `"X"`; literals only in C++: `1`, `4` ×3
- `ReadsBackAValueHoldingACharacterOutsideTheFirstPlane`: literals only in C#: `"a\\xed\\xa0\\x81\\xed\\xb0\\x80b"` ×2; literals only in C++: `"a\\U00010400b"` ×2
- `ReadsEveryTreeTheMembersAcceptBackAsAnEqualTree`: literals only in C++: `4` ×2
- outside the tests (fixture and helpers): only in C++: `"False"` ×2, `"True"` ×2, `"\r\n"`, `"\u2028"`, `"\u2029"`, `"\x85"`, `'\f'`, `'\n'`, `'\r'`, `0` ×9, `2` ×4, `3` ×2, `8` ×2

### Strings/AiStringSpec

- skipped `EqualsTheSameTextArrivingBoxed`: which covers only Equals(object), and C++ has no common object type to box a value into.

### WeightFunctions/BooleanWeightFunctionSpec

- `LoadsEachAnswersValuesFromItsElement`: literals only in C#: `"<WeightFunction Type="Boolean"> <True Addend="2"/> <False Multiplier="0"/> </WeightFunction>"`; literals only in C++: `"    <False Multiplier="0"/>\n"`, `"    <True Addend="2"/>\n"`, `"</WeightFunction>"`, `"<WeightFunction Type="Boolean">\n"`
- `LeavesAnUnmentionedAnswerNeutral`: literals only in C#: `"<WeightFunction Type="Boolean"> <False Multiplier="0"/> </WeightFunction>"`; literals only in C++: `"    <False Multiplier="0"/>\n"`, `"</WeightFunction>"`, `"<WeightFunction Type="Boolean">\n"`
- `RefusesElementsItDoesNotTake`: literals only in C#: `"<WeightFunction Type="Boolean"> <Maybe/> </WeightFunction>"`; literals only in C++: `"    <Maybe/>\n"`, `"</WeightFunction>"`, `"<WeightFunction Type="Boolean">\n"`

### WeightFunctions/ConstantWeightFunctionSpec

- `RefusesElementsItDoesNotTake`: literals only in C#: `"<WeightFunction Type="Constant"> <Extra/> </WeightFunction>"`; literals only in C++: `"    <Extra/>\n"`, `"</WeightFunction>"`, `"<WeightFunction Type="Constant">\n"`

### WeightFunctions/CurveWeightFunctionSpec

- `LoadsItsCurvesAndRank`: literals only in C#: `"<WeightFunction Type="Curve" Rank="5"> <AddendCurve> <Keyframe Input="0" Value="0"/> <Keyframe Input="10" Value="4"/> </AddendCurve> <MultiplierCurve> <Keyframe Input="0" Value="1"/> </MultiplierCurve> </WeightFunction>"`; literals only in C++: `"        <Keyframe Input="0" Value="0"/>\n"`, `"        <Keyframe Input="0" Value="1"/>\n"`, `"        <Keyframe Input="10" Value="4"/>\n"`, `"    </AddendCurve>\n"`, `"    </MultiplierCurve>\n"`, `"    <AddendCurve>\n"`, `"    <MultiplierCurve>\n"`, `"</WeightFunction>"`, `"<WeightFunction Type="Curve" Rank="5">\n"`
- `LoadsEveryAttributeItsDescriptionNames`: literals only in C#: `"="0"/> </"`, `"="1"/> <"` ×2, `"="2"/> </"`, `"="5"> <"`, `"="true"> <"`, `"> <"` ×2, `"> </WeightFunction>"`; literals only in C++: `"        <"` ×4, `"    <"` ×2, `"    </"` ×2, `"</WeightFunction>"`, `"="0"/>\n"`, `"="1"/>\n"` ×2, `"="2"/>\n"`, `"="5">\n"`, `"="true">\n"`, `">\n"` ×3, `1`
- `StraightensACurveMarkedLinear`: literals only in C#: `"<WeightFunction Type="Curve"> <AddendCurve Linear="true"> <Keyframe Input="0" Value="0"/> <Keyframe Input="10" Value="4"/> </AddendCurve> </WeightFunction>"`; literals only in C++: `"        <Keyframe Input="0" Value="0"/>\n"`, `"        <Keyframe Input="10" Value="4"/>\n"`, `"    </AddendCurve>\n"`, `"    <AddendCurve Linear="true">\n"`, `"</WeightFunction>"`, `"<WeightFunction Type="Curve">\n"`
- `WarnsAboutAMultiplierCurveAuthoredBelowZero`: literals only in C#: `"<WeightFunction Type="Curve"> <MultiplierCurve> <Keyframe Input="0" Value="1"/> <Keyframe Input="10" Value="-1"/> </MultiplierCurve> </WeightFunction>"`; literals only in C++: `"        <Keyframe Input="0" Value="1"/>\n"`, `"        <Keyframe Input="10" Value="-1"/>\n"`, `"    </MultiplierCurve>\n"`, `"    <MultiplierCurve>\n"`, `"</WeightFunction>"`, `"<WeightFunction Type="Curve">\n"`
- `RefusesACurveThatRepeatsAnInput`: literals only in C#: `"<WeightFunction Type="Curve"> <AddendCurve> <Keyframe Input="0" Value="0"/> <Keyframe Input="5" Value="2"/> <Keyframe Input="5" Value="4"/> </AddendCurve> </WeightFunction>"`; literals only in C++: `"        <Keyframe Input="0" Value="0"/>\n"`, `"        <Keyframe Input="5" Value="2"/>\n"`, `"        <Keyframe Input="5" Value="4"/>\n"`, `"    </AddendCurve>\n"`, `"    <AddendCurve>\n"`, `"</WeightFunction>"`, `"<WeightFunction Type="Curve">\n"`
- `RefusesAnAttributeOnAKeyframe`: literals only in C#: `"<WeightFunction Type="Curve"> <AddendCurve> <Keyframe Input="0" Value="0" Ranck="1"/> </AddendCurve> </WeightFunction>"`; literals only in C++: `"        <Keyframe Input="0" Value="0" Ranck="1"/>\n"`, `"    </AddendCurve>\n"`, `"    <AddendCurve>\n"`, `"</WeightFunction>"`, `"<WeightFunction Type="Curve">\n"`
- `RefusesACurveElementWithNoKeyframes`: literals only in C#: `"<WeightFunction Type="Curve"> <AddendCurve/> </WeightFunction>"`; literals only in C++: `"    <AddendCurve/>\n"`, `"</WeightFunction>"`, `"<WeightFunction Type="Curve">\n"`
- `RefusesEachMalformedPieceOfACurve`: literals only in C#: `"<WeightFunction Type="Curve" Rank="5"> <AddendCurve Linear="false"> <Keyframe Input="0" Value="0" InTangent="0" OutTangent="1"/> <Keyframe Input="10" Value="4"/> </AddendCurve> <MultiplierCurve> <Keyframe Input="0" Value="1"/> </MultiplierCurve> </WeightFunction>"`; literals only in C++: `"        <Keyframe Input="0" Value="0" InTangent="0" OutTangent="1"/>\n"`, `"        <Keyframe Input="0" Value="1"/>\n"`, `"        <Keyframe Input="10" Value="4"/>\n"`, `"    </AddendCurve>\n"`, `"    </MultiplierCurve>\n"`, `"    <AddendCurve Linear="false">\n"`, `"    <MultiplierCurve>\n"`, `"</WeightFunction>"`, `"<WeightFunction Type="Curve" Rank="5">\n"`
- outside the tests (fixture and helpers): only in C++: `0`

### WeightFunctions/FloatSequenceWeightFunctionSpec

- `LoadsItsEntriesAndDefaultInOrder`: literals only in C#: `"<WeightFunction Type="FloatSequence"> <Entry Threshold="50" Multiplier="0"/> <Entry Threshold="300" Addend="1"/> <Default Multiplier="0"/> </WeightFunction>"`; literals only in C++: `"    <Default Multiplier="0"/>\n"`, `"    <Entry Threshold="300" Addend="1"/>\n"`, `"    <Entry Threshold="50" Multiplier="0"/>\n"`, `"</WeightFunction>"`, `"<WeightFunction Type="FloatSequence">\n"`
- `RollsALoadedEntryAsItLoads`: literals only in C#: `"<WeightFunction Type="FloatSequence"> <Entry ThresholdMin="10" ThresholdMax="20" Multiplier="0"/> </WeightFunction>"`; literals only in C++: `"    <Entry ThresholdMin="10" ThresholdMax="20" Multiplier="0"/>\n"`, `"</WeightFunction>"`, `"<WeightFunction Type="FloatSequence">\n"`
- `RefusesRerollOnSelectOnAFixedThreshold`: literals only in C#: `"<WeightFunction Type="FloatSequence"> <Entry Threshold="50" RerollOnSelect="false" Multiplier="0"/> </WeightFunction>"`; literals only in C++: `"    <Entry Threshold="50" RerollOnSelect="false" Multiplier="0"/>\n"`, `"</WeightFunction>"`, `"<WeightFunction Type="FloatSequence">\n"`
- `RefusesARerollOnSelectThatIsNotABoolean`: literals only in C#: `"<WeightFunction Type="FloatSequence"> <Entry ThresholdMin="10" ThresholdMax="20" RerollOnSelect="sometimes" Multiplier="0"/> </WeightFunction>"`; literals only in C++: `"    <Entry ThresholdMin="10" ThresholdMax="20" RerollOnSelect="sometimes" Multiplier="0"/>\n"`, `"</WeightFunction>"`, `"<WeightFunction Type="FloatSequence">\n"`
- `LoadsAnEntryThatHoldsItsFirstRoll`: literals only in C#: `"<WeightFunction Type="FloatSequence"> <Entry ThresholdMin="10" ThresholdMax="20" RerollOnSelect="false" Multiplier="0"/> </WeightFunction>"`; literals only in C++: `"    <Entry ThresholdMin="10" ThresholdMax="20" RerollOnSelect="false" Multiplier="0"/>\n"`, `"</WeightFunction>"`, `"<WeightFunction Type="FloatSequence">\n"`
- `RerollsALoadedRangeOnSelectUnlessToldNotTo`: literals only in C#: `"<WeightFunction Type="FloatSequence"> <Entry ThresholdMin="10" ThresholdMax="20" Multiplier="0"/> </WeightFunction>"`; literals only in C++: `"    <Entry ThresholdMin="10" ThresholdMax="20" Multiplier="0"/>\n"`, `"</WeightFunction>"`, `"<WeightFunction Type="FloatSequence">\n"`
- `RefusesAnEntryMixingItsThresholdForms`: literals only in C#: `"<WeightFunction Type="FloatSequence"> <Entry Threshold="50" ThresholdMin="10" ThresholdMax="20"/> </WeightFunction>"`; literals only in C++: `"    <Entry Threshold="50" ThresholdMin="10" ThresholdMax="20"/>\n"`, `"</WeightFunction>"`, `"<WeightFunction Type="FloatSequence">\n"`
- `RefusesAnEntryWithNoThresholdOrHalfARange`: literals only in C#: `" </WeightFunction>"`, `"<WeightFunction Type="FloatSequence"> "`; literals only in C++: `"<WeightFunction Type="FloatSequence">\n    "`, `"\n</WeightFunction>"`
- `RefusesAnEntryOutOfOrder`: literals only in C#: `"<WeightFunction Type="FloatSequence"> <Entry Threshold="300" Addend="1"/> <Entry Threshold="50" Multiplier="0"/> </WeightFunction>"`; literals only in C++: `"    <Entry Threshold="300" Addend="1"/>\n"`, `"    <Entry Threshold="50" Multiplier="0"/>\n"`, `"</WeightFunction>"`, `"<WeightFunction Type="FloatSequence">\n"`
- `RefusesAnEntryThatStartsInsideTheRolledRangeBeforeIt`: literals only in C#: `"<WeightFunction Type="FloatSequence"> <Entry ThresholdMin="10" ThresholdMax="20" Multiplier="0"/> <Entry Threshold="15" Addend="1"/> </WeightFunction>"`; literals only in C++: `"    <Entry Threshold="15" Addend="1"/>\n"`, `"    <Entry ThresholdMin="10" ThresholdMax="20" Multiplier="0"/>\n"`, `"</WeightFunction>"`, `"<WeightFunction Type="FloatSequence">\n"`
- `LoadsAnEntryStartingWhereTheRangeBeforeItEnds`: literals only in C#: `"<WeightFunction Type="FloatSequence"> <Entry ThresholdMin="10" ThresholdMax="20" Multiplier="0"/> <Entry Threshold="20" Addend="1"/> </WeightFunction>"`; literals only in C++: `"    <Entry Threshold="20" Addend="1"/>\n"`, `"    <Entry ThresholdMin="10" ThresholdMax="20" Multiplier="0"/>\n"`, `"</WeightFunction>"`, `"<WeightFunction Type="FloatSequence">\n"`
- `RefusesARangeWhoseMaximumIsBelowItsMinimum`: literals only in C#: `"<WeightFunction Type="FloatSequence"> <Entry ThresholdMin="20" ThresholdMax="10" Multiplier="0"/> </WeightFunction>"`; literals only in C++: `"    <Entry ThresholdMin="20" ThresholdMax="10" Multiplier="0"/>\n"`, `"</WeightFunction>"`, `"<WeightFunction Type="FloatSequence">\n"`

### WeightFunctions/StringWeightFunctionSpec

- `LoadsItsEntriesAndDefault`: literals only in C#: `"<WeightFunction Type="String"> <Entry Text="Enemy" Multiplier="0"/> <Default Addend="1"/> </WeightFunction>"`; literals only in C++: `"    <Default Addend="1"/>\n"`, `"    <Entry Text="Enemy" Multiplier="0"/>\n"`, `"</WeightFunction>"`, `"<WeightFunction Type="String">\n"`
- `RefusesAnEntryWithNoText`: literals only in C#: `"<WeightFunction Type="String"> <Entry Multiplier="0"/> </WeightFunction>"`; literals only in C++: `"    <Entry Multiplier="0"/>\n"`, `"</WeightFunction>"`, `"<WeightFunction Type="String">\n"`

### WeightFunctions/WeightFunctionConversionSpec

- outside the tests (fixture and helpers): only in C++: `" cannot convert a "`, `1`

### WeightFunctions/WeightValuesSpec

- skipped `EqualsTheSameReportArrivingBoxed`: which covers only Equals(object), and C++ has no common object type to box a value into.

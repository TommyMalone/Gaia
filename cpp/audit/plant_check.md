# Planted changes, and what the audit scripts reported

Written by `cpp/tools/plant_check.py`. Each change was planted alone in a scratch copy of the tree, in a
pilot file, and the script that must see it was run. "New lines" are the lines of its output the
unplanted copy did not have; a plant counts as reported when one of them holds the text it expects.

| Planted | File | Script | Result |
| --- | --- | --- | --- |
| a renamed member | `cpp/Gaia.Core/Options/OptionBase.h` | `compare_names_and_comments.py` | reported |
| two members swapped | `cpp/Gaia.Core/Options/OptionBase.h` | `compare_names_and_comments.py` | reported |
| a reworded body comment | `cpp/Gaia.Core/Reasoners/DualUtilityReasoner.cpp` | `compare_names_and_comments.py` | reported |
| a reworded doc comment | `cpp/Gaia.Core/Reasoners/DualUtilityReasoner.h` | `compare_names_and_comments.py` | reported |
| a comment moved within its method, keeping the order of the comments | `cpp/Gaia.Core/Reasoners/DualUtilityReasoner.cpp` | `compare_names_and_comments.py` | reported |
| a renamed local | `cpp/Gaia.Core/Reasoners/DualUtilityReasoner.cpp` | `compare_names_and_comments.py` | reported |
| a deleted assertion | `cpp/Gaia.Core.Tests/Reasoners/DualUtilityReasonerSpec.cpp` | `count_specs.py` | reported |
| a changed expected value | `cpp/Gaia.Core.Tests/Services/Random/Xoshiro128RandomSourceSpec.cpp` | `count_specs.py` | reported |
| a deleted test | `cpp/Gaia.Core.Tests/Strings/AiStringTableSpec.cpp` | `count_specs.py` | reported |
| a comment moved past another comment | `cpp/Gaia.Core/Reasoners/DualUtilityReasoner.cpp` | `compare_names_and_comments.py` | reported |
| an assertion made always true | `cpp/Gaia.Core.Tests/Reasoners/DualUtilityReasonerSpec.cpp` | `count_specs.py` | reported |
| words added to a doc comment, not listed | `cpp/Gaia.Core/Reasoners/DualUtilityReasoner.h` | `compare_names_and_comments.py` | reported |
| a host spec calling an internal member | `cpp/Gaia.Core.HostSpecs/HandAssembledBrainHostSpec.cpp` | `compare_names_and_comments.py` | reported |

13 of 13 plants reported.

## New lines in each output

### a renamed member

    - member only in C# (or out of order): `WarnWhenFixedValuesCannotSelect`, `Calculate`
    - member only in C++ (or out of order): `Compute`

### two members swapped

    - member only in C# (or out of order): `Select`
    - member only in C++ (or out of order): `Select`

### a reworded body comment

    - comment only in C# (or out of order), line 71: "1. Eliminate the options with a weight of zero. 2. Find the highest rank category, and eliminate options that don't belong to it. The search starts at no ran..."
    - comment only in C++ (or out of order), DualUtilityReasoner.cpp line 35: "1. Eliminate the options with a weight of 0. 2. Find the highest rank category, and eliminate options that don't belong to it. The search starts at no rank, ..."

### a reworded doc comment

    - doc comment only in C# (or out of order), line 111: "<summary>Chooses an option at random, in proportion to weight.</summary> <param name="totalWeightPostScreening">The sum of the options' weights, after screen..."
    - doc comment only in C++ (or out of order), DualUtilityReasoner.h line 63: "<summary>Picks an option at random, in proportion to weight.</summary> <param name="totalWeightPostScreening">The sum of the options' weights, after screenin..."

### a comment moved within its method, keeping the order of the comments

    - comment moved: line 96 stands before `float screeningWeight = highestWeightInTopRank * WeightScreeningFactor;` in C#, and DualUtilityReasoner.cpp line 61 before `float totalWeightPostScreening = 0.0f;`: "3. Eliminate options much worse than the best remaining one. A factor of 0 skips this step."

### a renamed local

    - local `highestRank` of `Think` (line 69) is not in its C++ twin

### a deleted assertion

    - `SelectsNothingWhenEveryOptionIsVetoed`: assertions: C# 3, C++ 2

### a changed expected value

    - `ReproducesTheReferenceFloatsOfSeedSeven`: literals only in C#: `7035534`; literals only in C++: `7035535`

### a deleted test

    - **missing** `CountsEachTextOnce`: neither ported nor skipped

### a comment moved past another comment

    - comment only in C# (or out of order), line 107: "4. Use weight-based random to select from the options that remain."
    - comment only in C++ (or out of order), DualUtilityReasoner.cpp line 47: "4. Use weight-based random to select from the options that remain."

### an assertion made always true

    - line 210, `SelectsNothingWhenEveryOptionIsVetoed`: holds `true ||` or `|| true`: `CHECK((true || _dualUtilityReasoner->GetSelectedOption() == nullptr))`

### words added to a doc comment, not listed

    - doc comment only in C# (or out of order), line 9: "<summary> A reasoner that narrows its options to the highest rank, screens out the ones far below the best weight, and picks among the rest at random in prop..."
    - doc comment only in C++ (or out of order), DualUtilityReasoner.h line 10: "<summary> A reasoner that narrows its options to the highest rank, screens out the ones far below the best weight, and picks among the rest at random in prop..."

### a host spec calling an internal member

    - fixture member `AssembleBrain` (line 26) has no C++ member of that name
    - fixture type `HostGateConsideration` (line 129) has no C++ type of that name
    - doc comment only in C# (or out of order), line 13: "<summary> Proves a host can assemble a running brain in code using only the public surface. Brains, reasoners and options have public constructors, while the..."
    - private field `_selections` (line 55) is not a C++ field of that name
    - private field `_logSink` (line 56) is not a C++ field of that name
    - private field `_patrolGate` (line 57) is not a C++ field of that name
    - private field `_brain` (line 58) is not a C++ field of that name
    - **Gaia.Core.HostSpecs**: 7 files. `BrainSwapHostSpec`, `GameDefinedConsiderationHostSpec`, `GeometryHostSpec`, `HostRecordAction`, `ListLogSink`, `LoadedBrainHostSpec`, `SpecificationNodeHostSpec`
    - Gaia.Core.HostSpecs/HandAssembledBrainHostSpec.cpp line 10: calls `SetWeightScreeningFactor`, internal in DualUtilityReasoner: `reasoner.SetWeightScreeningFactor(0.5f)`

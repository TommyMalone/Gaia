# Calls made: loading for the weight functions (lwf)

Entries for "Calls made" in `cpp/PORTING.md`, from the round that filled in loading for `Gaia.Core/WeightFunctions/`
(`ConstantWeightFunction`, `BooleanWeightFunction`, `StringWeightFunction`, `FloatSequenceWeightFunction`,
`CurveWeightFunction`), their `FactorySet` registrations, and their loading specs with `WeightFunctionConversionSpec`.
`Curve`, `CurveKeyframe`, `FloatSequenceEntry` and `RecordingWeightFunction` held nothing pending.

### Weight functions

- **Each function's static readonly fields** follow the StaticFields pattern: a private `struct StaticFields`, held by
  `GetStaticFields()` as a function-local static, with one static function per C# field at the field's place in the
  header. The private builders, attributes and slots stay private; `Description` is public under
  `// Internal to the library.`. `ConstantWeightFunction` has only `Description`, and follows the same pattern for one
  field. Why: the C# order of initialization, made once, with no start-up order problem across files.
- **A description the C# builds inside a slot's call** (`EntryBuilder.Add(WeightValues.Attributes).Build()` for the Entry
  slots of `StringWeightFunction` and `FloatSequenceWeightFunction`, `KeyframeBuilder.Build()` for `CurveWeightFunction`'s
  Keyframe slot) is a port-only StaticFields member, `EntryDescription` or `KeyframeDescription`, written just before the
  slot that points at it, as `PolygonRegionBase` holds `CornerDescription`. Why: a slot points at its inline
  description, so the description must live as long as the slot.
- **The private loading helpers** (`FloatSequenceWeightFunction::TryLoadEntry`, `CurveWeightFunction::TryLoadCurve` and
  `WarnAboutNegativeKeyframes`) take `const SpecificationNode&` and `const AiCreationData&`, since they only read and
  report. `TryLoadCurve`'s `out Curve? curve` is `std::unique_ptr<Curve>& curve`, and `OnInit` moves the loaded curve
  into `SetAddendCurve` or `SetMultiplierCurve`. Why: the function owns its curves, under the pilot's ownership rule.
- **`Dictionary<float, int> linesByInput`** in `TryLoadCurve` is a `std::unordered_map<float, int, InputHash, InputEquals>`
  with two port-only function objects in an anonymous namespace of `CurveWeightFunction.cpp` over `Porting::GetHashCode`
  and `Porting::Equals`. Why: the C# dictionary compares keys by `float.Equals`, which counts NaN equal to NaN and 0 equal
  to -0; `std::hash<float>` and `==` do not. The dictionary is only looked up, never walked, so its order reaches nothing.
- **`TryLoadEntry`'s `thresholdMin` and `thresholdMax`** start at 0, under a `// Port only:` line, where the C# leaves them
  unassigned until a read or the else branch assigns them. Why: C++ compiles a read of an indeterminate float where C#
  refuses one; every path that reads them assigns them first, as the C# compiler proves, so the 0 is never read.
- **The object initializer `new FloatSequenceEntry(...) { RerollOnSelect = rerollOnSelect }`** is a named
  `std::unique_ptr` local, its setter, then `AddEntry(std::move(entry))`, under a `// Port:` line. Why: the brief's
  object-initializer rule, with the function taking ownership.
- **`FloatSequenceWeightFunction::OnInit` sets the function's source to `creationData.GetRandomSource()`**, a reference,
  as `RegionBase::Init` does. When that is the creation data's default source, the share of `DefaultSources` must outlive
  the function: a brain keeps one, and a loading spec keeps its `LoadedSnippet` for the whole test.
- **The three Stryker directives in `TryLoadEntry`** become the sentence `DataStoreBase::ReportAnyTypeMismatch` uses
  ("In the C#, a Stryker directive stands here, ..."), listed in `lwf_comments.md`.
- **`FactorySet`**: the five `// Pending loading: <Type> registration.` lines are the five `GetWeightFunctions().Register`
  calls, in the C# order, each with a lambda returning `std::unique_ptr<WeightFunctionBase>`, as the
  `ConsiderationAndAction` registration is written. The file also gains the five `#include "WeightFunctions/..."` lines and
  five `using WeightFunctions::...;` lines; no other line changed.

### Specs

- **A loading test** writes `constexpr std::string_view snippet = ...;`, then, under
  `// Port: the creation data lives in the parsed snippet, beside the node and the factory set it points at.`,
  `LoadingSpecHelpers::LoadedSnippet parsed = LoadingSpecHelpers::ParseForLoad(snippet, *_logSink);` and
  `AiCreationData& creationData = parsed.CreationData;`. Why: the C# local `creationData` keeps its name, and `loaded`,
  the C# name of the function under test, stays free.
- **`creationData.RandomSource = new FixedRandomSource(x)` and `loaded.RandomSource = new FixedRandomSource(x)`** declare
  the source as a named local first (`halfRoll` for 0.5, `highRoll` for 0.9, `zeroRoll` for 0), then call the setter, as
  the pilot's `highRoll` and `lowRoll` do. Each is declared before the function that points at it, so it outlives it.
- **`TryCreate(creationData, out WeightFunctionBase? loaded)`** is a `std::unique_ptr<WeightFunctionBase> loaded` declared
  just before the call, under a `// Port only:` line, and `Is.Null` is `loaded == nullptr`.
- **`RefusesAnEntryWithNoThresholdOrHalfARange`**: the C# array of `(string entry, string missingAttribute)` tuples is an
  array of `std::pair<std::string_view, std::string_view>` walked with a structured binding of the same two names; each
  iteration makes its own `RecordingLogSink logSink`, as the C# does, and the interpolated snippet is concatenated.
- **`RefusesEachMalformedPieceOfACurve`'s eight `[TestCase]` rows** are a loop over a `Row` struct with `piece`,
  `malformedPiece` and `refusal` copied into locals of the C# parameter names, with `CAPTURE(piece)`. Each row calls the
  fixture's `BuildCurves()` first, under a `// Port:` line, since NUnit runs `[SetUp]` afresh for each row and the test
  reads the first entry of the fixture's sink. `_logSink.Entries[0]` is `.at(0)`, so a missing entry fails the test as the
  C# indexer's exception does rather than reading past the list.
- **`string.Replace`** in that test is a port-only static `Replace` in the fixture, replacing every occurrence as .NET
  does, written as `XmlSpecificationReaderSpec.h`'s helper is.
- **`LoadsEveryAttributeItsDescriptionNames`** holds the description and its slots by const reference
  (`CurveWeightFunction::Description()` and the `GetSlots()` entries), reads `GetInline()` through the pointer, and builds
  the interpolated raw string by concatenation, line by line.
- **`WeightValuesSpec.RankAttributeOver`**: `.Single(attribute => attribute.Spelling == "Rank")` is `std::find_if` over the
  list `DescribeAttributes` hands back, under a `// Port:` line. `Single` would also throw on a second Rank; the list is
  the four attributes of one fixed `new[]`, which name Rank once.
- **`WeightFunctionConversionSpec`** is a fixture class holding `Converts`, a template static helper (the brief's rule for
  a delegate called at once) that compares `AssertRecorder::GetCount()` before and after the call, where the C# catches
  `NotSupportedException`. The `FactorySet` the C# makes with `new` to read its `Types`, and the `RecordingLogSink` it
  makes inside the call, are named locals. With `GAIA_ASSERTS=OFF`, `Converts` answers true for every calculation, so the
  test needs asserts compiled in, as every `CHECK_ASSERTS` test does.
- **No number text changed**: every number the specs expect in a message (`50`, `300`, `15`, `20`, `10`, `5`, `2`) is the
  same text from `std::to_chars` and .NET, so this slice adds no row to "Number text differences".

## Replaces in PORTING.md

Under "Calls made", "Weight functions", the bullet that begins "**The assert messages of `CalculateBool`,
`CalculateFloat` and `CalculateString`**" becomes:

- **The assert messages of `CalculateBool`, `CalculateFloat` and `CalculateString`** name the derived type, as the C#
  does with `GetType().Name`, through `IAiComponent::GetTypeName()` (`std::string(GetTypeName()) + " cannot convert a
  bool."` and the like), so they read as the C# messages do. The safe value after each assert is `WeightValues::Neutral`,
  which contributes nothing.

In the same list, the bullet "**`WeightFunctionConversionSpec`** is skipped whole: every test in it builds through
`FactorySet`." is stale too, now that the five weight functions are registered, and becomes:

- **`WeightFunctionConversionSpec`** is ported whole, through `FactorySet`, which registers all five weight functions
  (see "Specs" in `cpp/notes/lwf_calls.md` for its `Converts` helper).

The spec table's five `WeightFunctions/` rows and its `WeightValuesSpec` row are replaced by the rows in
`cpp/notes/lwf_spec_table.md`.

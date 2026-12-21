# Spec table: considerations

Rows for the spec table in `cpp/PORTING.md`, from the considerations slice. Counts are of `[Test]` methods in the C# file and `TEST_CASE`s in its C++ twin.

| Spec file | C# tests | C++ tests | Skipped, with the reason |
| --- | ---: | ---: | --- |
| Considerations/VariableConsiderationSpec | 18 | 9 | `LoadsItsConfigurationFromANode`, `ReadsTheWorldStoreWhenAsked`, `RefusesAStoreItDoesNotKnow`, `ReadsTheBrainStoreWhenNamedExplicitly`, `StaysQuietWhenMissingWasConfiguredExplicitly`, `RefusesAWeightFunctionThatCannotConvertItsValue`, `NamesTheWeightFunctionElementAsTheDocumentSpellsIt`, `RefusesTheWorldStoreWhenNoneWasSupplied`: covers only Init, loading from a file (pending loading)<br>`RefusesANodeWithNoWeightFunction`: covers only the factory, loading from a file (pending loading) |

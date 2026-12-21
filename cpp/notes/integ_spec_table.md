# Spec table: the loaded integration specs

Rows for the spec table in `cpp/PORTING.md`, replacing the "see audit" rows of the same files. Counts are of `[Test]`
methods in the C# file and `TEST_CASE`s in its C++ twin; `count_specs.py` agrees, with the assertion counts beside them.

| Spec file | C# tests | C++ tests | Skipped, with the reason |
| --- | ---: | ---: | --- |
| Integration/DeterminismSpec | 2 | 2 | None |
| Integration/LoadedGuardSpec | 4 | 4 | None |
| Integration/LoadedSniperSpec | 13 | 13 | None |
| Integration/MalformedConfigurationSpec | 5 | 5 | None |

Assertion statements, C# against C++ (`count_specs.py`): DeterminismSpec 5 and 5, LoadedGuardSpec 9 and 9,
LoadedSniperSpec 19 and 19, MalformedConfigurationSpec 2 and 2 in the tests (the rest sit in the fixture helpers, the
same on both sides). None of these tests uses `CHECK_ASSERTS` or reads the assert recorder, so a `GAIA_ASSERTS=OFF` build would skip none
of them (not run here).

## Number text differences

None. The only numbers these specs put in text are ints (a line number in `MalformedConfigurationSpec`'s subject and in
the expected refusals, a `cyclesBack` in `DeterminismSpec`'s failure messages), which `std::to_chars` and .NET write
alike. `DeterminismSpec` compares rolls, ranks and weights as floats, never as text.

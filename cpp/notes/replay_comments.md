# Comments: the replay

Rows for `cpp/PORTING_COMMENTS.md`, in its form. The files are the C++ ports of `cpp/Reference/GuardTraces/*.cs` under
`cpp/Gaia.Core.Tests/Integration/`.

| File | Member | C# text | C++ text | Why |
| --- | --- | --- | --- | --- |
| Integration/LoadedGuardTrace | constructor | `<exception cref="InvalidOperationException">The file did not load cleanly.</exception>` | `<remarks>Port: where the C# throws because the file did not load cleanly, IsLoaded answers false.</remarks>` | The port throws nothing; a port-only `IsLoaded` says whether the load succeeded. |
| Integration/LoadedSniperTrace | constructor | `<exception cref="InvalidOperationException">The file did not load cleanly.</exception>` | `<remarks>Port: where the C# throws because the file did not load cleanly, IsLoaded answers false.</remarks>` | As above. |
| Integration/LoadedGuardTrace | `Apply` | (no returns) | Adds `<returns>Port: false for an event that does not exist, or a vanish with no valid threat, where the C# throws.</returns>` | `Apply` returns `bool` where the C# throws, as the pilot's `GuardTrace::Apply`. |
| Integration/LoadedSniperTrace | `Apply` | (no returns) | Adds `<returns>Port: false for an event that does not exist, or that names a spot or a contact that does not, where the C# throws.</returns>` | As above. |
| Integration/LoadedSniperTrace | `ContactSpot` | (no remarks) | Adds `<remarks>Port: the empty text for a contact that is not there, where the C# throws.</remarks>` | The C# indexer throws `KeyNotFoundException`. |
| Integration/LoadedSniperTrace | `Spot` | (no comment) | Adds `<remarks>Port: null for a name no spot has, where the C# throws.</remarks>` | Answers a pointer where the C# throws an `ArgumentException`. |
| Integration/LoadedSniperTrace | `Contact` | (no comment) | Adds `<remarks>Port: null for a name no contact has, where the C#'s First throws.</remarks>` | Answers a pointer where `First` throws. |
| Integration/TraceText | class | (no Port line) | Adds `// Port: the C++ writes each number with Porting::FormatInvariant, the shortest text that reads back as the same value, which need not be .NET's spelling (see "Number text: the one loosened rule" in cpp/PORTING.md).` below the class remarks, which keep the C# words | The remarks say each number is .NET's shortest round-trip form, which the C++ does not imitate. |

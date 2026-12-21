# Comments reworded or dropped: reasoners, subreasoner actions and diagnostics

Rows in the form of `cpp/PORTING_COMMENTS.md`. A comment dropped because its member is pending loading is not listed.

| File | Member | C# text | C++ text | Why |
| --- | --- | --- | --- | --- |
| Services/Diagnostics/DecisionHistoryWriter | class remarks, second paragraph | "The writer takes a <see cref=\"TextWriter\" />" | "The writer takes a <see cref=\"std::ostream\" />" | The C++ writes to the standard stream type. |
| Services/Diagnostics/DecisionHistoryWriter | class remarks, fourth paragraph | "on every runtime this assembly loads on" | "on every platform this library builds on" | C++ has no runtime or assembly; nine significant digits read back as the same float on every IEEE 754 platform. |
| Services/Diagnostics/DecisionHistoryWriter | class remarks | (no fifth paragraph) | Adds "Port: a stream opened in text mode on Windows writes each line feed as a carriage return and a line feed, so a host that wants the bytes the C# writes opens its file in binary mode." | The C# `TextWriter` writes the `\n` it is given; a C++ text-mode stream does not on Windows. |
| Services/Diagnostics/BrainMonitor | class remarks | (no last paragraph) | Adds a Port paragraph: the brain monitor owns the reasoner monitors it makes, so the game keeps it alive longer than the brain. | The ownership rule asks a doc comment to say who owns a game-held object. |
| Services/Diagnostics/BrainMonitor, ReasonerMonitor | `GetSettings` | (no remarks) | Adds "Port: the monitor keeps a copy of the settings, which never change once made." | C# shares the one settings object by reference. |
| Brains/Brain | `SetMonitor` | (no remarks) | Adds a Port remark: the game owns the monitor and keeps it alive longer than the brain. | Ownership rule. |
| Reasoners/ReasonerBase | `SetMonitor` | (no remarks) | Adds a Port remark: the game owns a monitor it sets, and a monitor a BrainMonitor sets is owned by that BrainMonitor. | Ownership rule. |
| Integration/AllocationSpec | class comment | The pilot's words that the monitor, PauseAction, the regions and the groups are not in the pilot | "The regions, the targets and the groups are not ported yet, so the cases that need them are skipped." | The monitor and PauseAction are ported now. |

### Exception tags

| File | Member | C# `cref` |
| --- | --- | --- |
| Services/Diagnostics/DecisionHistory | `DecisionHistory(int, int)` | `ArgumentOutOfRangeException` |
| Services/Diagnostics/DecisionHistory | `GetCycleFromNewest` | `ArgumentOutOfRangeException` |
| Services/Diagnostics/DecisionHistory | `GetRecordFromNewest` | `ArgumentOutOfRangeException` |
| Services/Diagnostics/MonitorSettings | `MonitorSettings(int, int, int, int)` | `ArgumentOutOfRangeException` |
| Services/Diagnostics/MonitorSettings | `RefuseNegative` | `ArgumentOutOfRangeException` |

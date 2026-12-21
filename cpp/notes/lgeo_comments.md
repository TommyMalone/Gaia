# Comments reworded or dropped: lgeo

Rows in the form of `cpp/PORTING_COMMENTS.md`, for the lead to merge there. `// Port only:` lines marking an `out` local,
the `StaticFields` lines, and the `// Port:` lines the specs add (the parsed snippet, the `out` region, a cast, the named
actor, a tuple list) follow fixed forms and are listed in `lgeo_calls.md`, not here. Comments the C++ wraps at a
narrower width, since they stand at a deeper indent in the C++ spec than in the C#, keep every word and are not listed.

## Reworded

| File | Member | C# text | C++ text | Why |
| --- | --- | --- | --- | --- |
| Regions/ConvexHullRegion | `OnInit`, comment above the read of a plane | "Stryker disable once all : a mutant of an out variable's condition used after the if does not compile" | "In the C#, a Stryker directive stands here, turning off a mutant of an out variable's condition used after the if, which does not compile. The C++ declares the locals before the if, and Stryker does not run on it." | The directive is for the C# mutation tester, worded as `DataStoreBase.ReportAnyTypeMismatch`'s row, with "locals" since the C++ declares two. |

## Dropped

None.

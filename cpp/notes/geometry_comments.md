# Comments reworded or dropped: geometry

Rows in the form of `cpp/PORTING_COMMENTS.md`, for the lead to merge there.

## Reworded

| File | Member | C# text | C++ text | Why |
| --- | --- | --- | --- | --- |
| Spatial/MathHelpers | `RandomInBox` | (no comment) | "Port: each pick is taken into a local first, since C++ leaves the order of a call's arguments open and C# evaluates them left to right, picking X, then Y, then Z from the source." | Records why the body has three locals the C# does not. |
| Spatial/Transform | `Identity` | (summary only) | Adds remarks "Port: reached through a function holding it as a local static, since its directions come from Rotation's members, which cannot run before any code does." | Records why a C# field is a function. |
| Spatial/Plane | `Plane(Vector3, float)` assert message | `ArgumentException(message, nameof(normal))`, which appends " (Parameter 'normal')" | The message alone. | GAIA_ASSERT takes one message. A message, not a comment; listed so the change is reviewed. |
| Tests Spatial/Vector2Spec | `HoldsTheEqualityContract` | (the Equals(object) assert, "equality survives boxing") | "Not in C++: the Equals(object) assert, "equality survives boxing", since C++ has no common object type to box a value into." | The assert cannot be made in C++. |
| Tests Spatial/TransformSpec | `HashesEqualTransformsAlike` comment | "HashCode.Combine takes a new seed each process, so two different transforms can share a hash in one run and not the next. Such a test would fail in the rare run where the two happen to collide." | "In C#, HashCode.Combine takes a new seed each process, so two different transforms can share a hash in one run and not the next. The C++ combination has no seed, but the promise is still only that equal transforms hash alike." | The C++ combination is deterministic; worded as the pilot's RotationSpec entry. |
| Tests Spatial/TransformSpec | `MirrorsTheLocalTurnUnderAFlippedScale` | (three `[TestCase]` attributes) | "Port: the three [TestCase] rows, each run in turn as scaleX, scaleY and scaleZ." | Marks the loop that stands for the rows. |
| Curves/Curve | `AddKeyframe` assert message | `ArgumentException(message, nameof(keyframe))`, which appends " (Parameter 'keyframe')" | The message alone. | GAIA_ASSERT takes one message. A message, not a comment; listed so the change is reviewed. |

## Exception tags

| File | Member | C# `cref` |
| --- | --- | --- |
| Spatial/Plane | `Plane(Vector3, float)` | `ArgumentException` |
| Curves/Curve | `AddKeyframe` | `ArgumentException` |
| Curves/Curve | `RemoveKeyframe` | `InvalidOperationException` |

# Comments reworded or dropped: sniper

Rows in the form of `cpp/PORTING_COMMENTS.md`, for the lead to merge there. No C# comment in this slice was reworded or dropped; the rows below are the `// Port:` lines the C++ adds.

## Reworded

| File | Member | C# text | C++ text | Why |
| --- | --- | --- | --- | --- |
| Tests Integration/SniperSpec | fields | (no comments) | `// Port:` lines on `_halfwayRoll` and `_ownedContacts`, the roll the cooldown refers to and the contacts the game would own, which the fixture owns. | Ownership rule. |
| Tests Integration/SniperSpec | `AddContact` | (no comment) | "Port: the fixture owns the contact, and the list names it." | Ownership rule. |

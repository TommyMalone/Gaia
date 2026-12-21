# Comments reworded or added: hostgeo (GameDefinedConsiderationHostSpec and GeometryHostSpec)

Rows for "Reworded" in `cpp/PORTING_COMMENTS.md`, in its form.

| File | Member | C# text | C++ text | Why |
| --- | --- | --- | --- | --- |
| HostSpecs/GameDefinedConsiderationHostSpec | `HostStepAction` constructor | (no remarks) | Adds "Port: the host owns the list, and keeps it alive longer than the action." | Ownership rule, as on `HostRecordAction`'s constructors. |

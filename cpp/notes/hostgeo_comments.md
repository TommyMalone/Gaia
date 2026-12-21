# Comments reworded or added: hostgeo (GameDefinedConsiderationHostSpec and GeometryHostSpec)

Rows for "Reworded" in `cpp/PORTING_COMMENTS.md`, in its form.

| File | Member | C# text | C++ text | Why |
| --- | --- | --- | --- | --- |
| HostSpecs/GameDefinedConsiderationHostSpec | `HostStepAction` constructor | (no remarks) | Adds "Port: the host owns the list, and keeps it alive longer than the action." | Ownership rule, as on `HostRecordAction`'s constructors. |
| HostSpecs/GeometryHostSpec | `HostRegionConsideration.Region` setter | (no remarks) | Adds "Port: the consideration owns the region, and frees the one it held before." | Ownership rule: a setter's ownership sentence follows its summary as a Port remark. |

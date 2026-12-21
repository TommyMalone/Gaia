# Comments reworded or added: the loader (GaiaLoader, its specs and the host specs that load brains)

Rows for "Reworded" in `cpp/PORTING_COMMENTS.md`, in its form.

| File | Member | C# text | C++ text | Why |
| --- | --- | --- | --- | --- |
| Factories/GaiaLoader | constructor | (no remarks) | Adds "Port: the game owns the factories, the time source, the random source and the sink, and keeps them alive longer than the loader and every brain it loads. The string table reports through the sink from then on, so the game keeps the sink alive for as long as text is hashed, or points AiStringTable's sink elsewhere first. The master source the loader rolls when given none is the loader's own." | Ownership rule; C# keeps the sink the string table holds alive by collection. |
| Factories/GaiaLoader | both `TryLoadBrain` | (no remarks) | Adds "Port: the caller owns the brain handed out. The brain shares the blackboard it is given, and owns the source it derives and the monitor made for it. The game owns the world blackboard, the actor and a source it hands in, and keeps them alive longer than the brain." | Ownership rule. |
| Factories/GaiaLoader | `DeriveBrainSource` | (no remarks) | Adds "Port: the caller owns the source made, and hands it to the brain, which must keep it as long as it lives." | Ownership rule; the C# returns a collected source. |
| HostSpecs/HostRecordAction | both constructors | (no remarks) | Adds "Port: the host owns the list, and keeps it alive longer than the action." | Ownership rule. |

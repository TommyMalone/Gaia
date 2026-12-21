# Calls made: sniper (SniperSpec, RandomizedCooldownSpec)

Written as PORTING.md's "Calls made" entries, for the lead to merge there.

### The integration specs built in code

- **`SniperSpec`** is ported whole, as `GuardSpec` was. The brain owns its `RuleBasedReasoner`, which owns the four options; the Snipe option owns its `SubreasonerAction`, which owns the `SequenceReasoner` of four steps. The fixture owns, through `std::unique_ptr`, the time source, the executed list, the sink, the action factory, the three entity lists, the actor, the brain and the two regions, in the C# field order, as `GuardSpec` holds its own.
- **The contacts.** C# `_contacts` is a `List<EntityBase>` of entities the garbage collector keeps alive. The C++ `_contacts` is a `std::vector<EntityBase*>`, the form the blackboard's entity lists take, so `Sense` walks it as the C# does, and a port-only `_ownedContacts` (`std::vector<std::unique_ptr<StubEntity>>`) at the end of the fixture owns each contact `AddContact` makes. `AddContact` returns a `StubEntity*`, so `WaitsOutTheCooldownBeforeTheNextShot` marks its patrol invalid through the pointer.
- **The cooldown's roll.** `ShotCooldown` makes `new FixedRandomSource(0.5f)` as a local, which the weight function keeps by reference. A local would die when the helper returns, so the fixture owns it in a port-only `_halfwayRoll`, and the helper names it with a reference local `halfwayRoll`, so the C# local's name stays. This follows `GuardSpec`'s `_zeroRoll`.
- **Order of evaluation.** `new StubOption([UnderFire(), LineOfRetreatClear()], ...)` evaluates its helpers left to right in C#. `MakeOwnedList<ConsiderationBase>(UnderFire(), LineOfRetreatClear())` leaves the order to the compiler, but the list keeps the written order, and the helpers have nothing between them that the order could change: each makes and returns one consideration, and only `ShotCooldown` writes the fixture, once.
- **`Selections`** turns `EndsWith` and `Substring` into `std::string::ends_with` and `substr`, and `const string suffix` into a `constexpr std::string_view`. `Selections` and `CountSelections` are `const`, since they read only.
- **Assert messages.** `Assert.That(actual, Is.EqualTo(expected), "message")` becomes `CHECK_MESSAGE(actual == expected, "message")`, as `GroupConsiderationSpec` writes it.

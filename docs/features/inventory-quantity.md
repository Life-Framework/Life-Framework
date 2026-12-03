# Inventory / Quantity

### `LF_QuantityComponent` — `Feature/Quantity/LF_QuantityComponent.c`
- ✅ Virtual stack system: `AddQuantity`/`RemoveQuantity` clamp to
  `[0, max]` (0 = unlimited), `SetQuantity(0)` deletes the entity,
  `CanCombine`/`Combine` (conservation: source decrease == dest increase ==
  transferred), `CombineQuantities` (2 and 3 yield 5), `Split`,
  `QuantityRemainingAfterSplit` (5 into 2 leaves 3), `SortByQuantity`
  (descending), `GetRemainingCapacity` (verified 2026-10-11).
- 🔧 (2026-12-03, #6305, in-dev) **The split dialog opens without a stack overflow and has its title.**
  `SetText` on the Keep and Split-off boxes fires `OnChange`, which wrote the boxes again until the VM overflowed
  (a `Stack overflow` VME in the console on every open); `LF_SplitQuantityDialog.WriteAmounts` holds OnChange off
  while it writes. The layout's title override pointed at a widget the base dialog no longer has, so the header read
  "Title"; `OnMenuOpen` now sets it to `#EL-SplitQuantityDialog_Name` ("Split Stack"). Proof: `ui-sweep rich chat`
  opens the dialog with `invstore split LF_Lockpick` and photographs it.
- 🔧 (2026-12-03, #6305, in-dev) **Release 0.5.0 / 0.4.0 port: the split dialog opens without a stack overflow and has
  its title.** Same fix as main (#6608): `LF_SplitQuantityDialog.WriteAmounts` holds OnChange off while it writes the
  Keep and Split-off boxes, and `BindWidgets` (called from `OnMenuOpen`) sets the header to
  `#EL-SplitQuantityDialog_Name`. Pin test `quantity/split-dialog` (`LF_Test_SplitQuantityDialog`) loads the real
  layout, makes the dialog the handler of both boxes and counts OnChange re-entries.
- ✅ **In-inventory split mint closed** (verified 2026-11-07): the
  split stack is sized and marked keep-separate before `TryInsertItemInStorage`,
  so `HandleOnItemAdded` no longer merges the spawned init quantity (100 for
  MoneyStack) into the source. Split 1 used to add 99. Pin test
  `security/inventory-split-no-mint`.
- ✅ Stack tier meshes hold their `Resource` while applied, so a tier swap no longer logs
  `Usage of released BaseResourceObject` (2026-11-08, `quantity/operations` visual path).
- ✅ **Transfer intent lifetime** (2026-11-08, test `robustness/lifetime`): `OnDelete` removes
  the entity's intent (no dead keys); an intent older than `INTENT_TTL_MS` (5 s)
  belonged to a failed move and is ignored by the next add.
  `LF_DefaultLoadoutItemQuantityComponent` logs `LF_Debug.Error` instead of
  crashing on a prefab without `LF_QuantityComponent`.
- ✅ **Storage panel refresh joins vanilla batching** (#977, 2026-11-14): the quantity menu's three
  direct `Refresh()` calls now call `RequestRefresh()`, so a split or merge rebuilds each panel
  once; on gamepad the focused source panel consumes the request itself. The 10 ms debounce stays.
- 🔧 (2026-11-29, #5401; merged, in-dev) **A stack weighs what it holds.** Before, a merged stack kept one
  unit's weight: a worn pack "took" 60 sacks (59 merged into the first, which weighed 10), so no weight cap held a
  stackable item (nearly every LF item: `RoleplayItem_Base` carries the component). `OnQuantityChanged` now sets
  the item's additional weight to `unit × (quantity - 1)` (`LF_QuantityComponent.StackWeight`, on the authority and
  proxies), so the engine's storage caps, the inventory screen's weight and encumbrance see the whole stack. Volume
  stays one unit's (money weighs 0 and stacks to thousands; per-note volume would push it out of every pocket). A
  merge into a stack in another storage, by pick-up (`TransferQuantity`) or by drag (`LF_ServerQuantityTransfer`,
  refused and logged `Quantity transfer refused: the destination storage is at its weight cap`), takes only what
  that storage's weight cap allows (`RoomByWeight`; one storage moves no weight). `Split` takes the units off the
  source before inserting the new stack, and gives them back if the insert fails. A scripted grant
  (`LF_InventoryUtils.AddAmount`: mines, shops, processing) tops stacks up only to their storage's cap (`RoomFor`);
  the rest goes to another storage, the feet (`dropOverflow`, with the toast) or the refusal. A save comes back
  whole: a carried snapshot inserts a stack as one unit and sets its quantity after (a stack no storage takes joins a
  carried stack of the same item, logged `restore: no storage took ...`), and a world-saved stack (trunk, stash)
  holds one unit's weight for the frame it is put back (`HoldStackWeight`). A slot with no weight cap of its own
  (the vanilla hand slot, max 0, no attributes) holds a stack of up to `UNCAPPED_SLOT_WEIGHT` 10 (about one sack, so
  the hands add one rung of loose goods, carry.md); before that cap `RoomFor` gave such a slot no room at all and a grant of 2
  bottles in the hand slot stopped at 1. Measured worn (ore sack =
  Sandbag, weight 10): starter canvas 4, Veshmeshok and M70 10, Kolobok, ALICE, IIFS 20, pockets of the test
  character 1. Tests `quantity/stack-weight` (WORLD), `everon/worn-carry` (pack leg).
- ⚠️ `Split` with `splitSize` 0 spawns an item then deletes it via
  `SetQuantity(0)`; `ExtractQuantityComponents` inserts null components with
  no check; `HandleOnItemAdded` may refresh UI on a just-deleted entity.

### `LF_InventoryUtils` (Quantity) — `Feature/Quantity/LF_InventoryUtils.c`
- ✅ Quantity-aware `GetAmount`/`AddAmount`/`RemoveAmount` returning *actual*
  amounts; AddAmount fills stacks then spawns; RemoveAmount drains smallest
  stacks first (ascending sort).
- ✅ `GetAmount` counts with `FindItemsByPrefab` plus `CarriedAmount` only, every item its quantity (1 without a
  quantity component). It never calls the engine's `GetDepositItemCountByResource`: as the old fallback when no stack
  was found it answered -1 on a client whose last stack had just been deleted, and the engine then held that client's game
  thread for 15-30 s (paying a fine at the booking desk #4824, depositing all cash #4870). `validate-no-deposit-count`
  fails any call. Proof: `booking-desk-proof` step 1f0 and `atm-quick` read the client's longest frame gap (`framegap`).
- ✅ `AddAmount(..., dropOverflow=true)` leaves what did not fit at the owner's feet, logs
  `[LFDebug:Quantity] inventory refused ...` and tells a player "No room on you: X x1 is on the
  ground at your feet." (`#LF-Inventory_DroppedAtFeet`). A pocketable item sets its own
  `ItemPhysAttributes` (`SizeSetupStrategy Volume`); without them the engine sizes it from the mesh,
  and a 26 cm bottle fits no backpack (Veshmeshok takes 20 cm), only the hands (0.2.1 N1, AppleJuice).
  Test: `everon/outputs-fit-pack`.
- ⚠️ `AddAmount` fills **largest** stacks first (descending) while Remove
  drains smallest — asymmetric by design, untested. Non-quantity
  `RemoveAmount` permanently deletes entities. `GetAmount` returns −1 on
  null target.

### `ScriptedInventoryStorageManagerComponent` (Quantity) — `Feature/Quantity/ScriptedInventoryStorageManagerComponent.c`
- ✅ RPC endpoints for split/transfer/intent (`RPC_LF_RequestQuantitySplit`,
  `RPC_LF_QuantityTransfer`, `RPC_LF_SetTransferIntent`), all server-side,
  range-gated.
- ✅ **Ownership gate added** (verified 2026-08-30): `LF_CanManipulateOwned`
  rejects another living player's carried items (only your own storage or
  unowned containers/ground loot); the old range-only anti-cheat is closed.
- ✅ **Locked owners refused** (verified 2026-11-07):
  `LF_CanManipulateOwned` also refuses a storage whose owner has a locked
  `LF_VehicleLockComponent` or `LF_LockComponent` (`LF_IsStorageOwnerLocked`).
  Pin test `security/locked-storage-refused`. A living character stops the owner climb, so a player seated in a locked car still splits and merges their own items; the check honours the `VehicleLock` switch (#2411).
- ✅ **Restricted storages apply their own rule** (#2585, merged, in-dev): a split or transfer changes a stack in place, so a storage's `CanStoreItem` and `HandleAccessValidation` never run. `LF_CanManipulateOwned` asks `LF_AllowsRestrictedStorage` (declared in `Core/LF_RestrictedStorageGate.c`) for every container around the stack: a hideout stash takes members only (`Hideouts/LF_HideoutStashQuantityGate.c`, logs `[LFDebug:Hideout] stash <id> kept ...`), a trader crate refuses everyone (`Trader/LF_TraderCrateGuard.c`), and a downed or logout body follows `m_bDownedCanBeSearched` (`Medic/LF_Downed.c`). Pin test `hideout/stash-quantity`.

### Hand-Carry — `Feature/Character/Inventory/HandCarry/`
- ✅ `LF_HandInventoryStorageComponent` state machine
  (`NONE→READY→AWAIT_HOLSTER→ACTIVE→AWAIT_SWAP→NONE`), hands-only storage,
  modded vanilla SCR inventory/gadget wiring.
- ✅ (#1846) The courier parcel left this system: it is a core hand tool (`LF_HandToolComponent`, weapon quick slot), so `LF_HandCarryComponent` no longer forwards slot changes to it; `ShouldGadgetBeDropped` still keeps a living carrier's parcel in the hands (sprint, stance). The money bag and contraband crate are the hand-carry users.
- ✅ Missing `CharacterControllerComponent`, weapon manager, or inventory
  manager logs `LF_Debug.Error("HandCarry", ...)` and skips that step instead of
  a null dereference (2026-11-07).
- ⚠️ Weapon-holster flow is client-only (server never sees the transition);
  `OnGadgetModeSet` lacks the `HasLocalControl` guard its siblings have;
  `SCR_CharacterControllerComponent` destructor touches `GetOwner()` at
  teardown.


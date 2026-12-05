# Lockers

### `LF_LockerRules` — `Feature/Lockers/LF_LockerRules.c`
- ✅ Pure locker rules (2026-11-17, #2658): `CheckRent` (one locker per character per site, price in hand),
  `PaidUntil` (a renewal stacks on unexpired time), `LapseMoment` (paid-until plus grace), `StateAt`
  (`ACTIVE`, `GRACE`, `LAPSED`), `MoveToLostAndFound`, `CheckReclaim`. `rentPeriodDays 0` never lapses.
  Proof: `LF_Test_LockerRules` (LOGIC).
- ⚠️ No stored contents, renewal, reclaim or lapse sweep yet (later slices of #1038).

### `LF_LockerConfig` — `Feature/Lockers/LF_LockerConfig.c`
- ✅ Owner section `lockers` over `Configs/Lockers/LF_Lockers.conf`: `rentPrice` 100, `rentPeriodDays` 7,
  `gracePeriodDays` 2, `reclaimFee` 50, `weightCapacity` 60 kg. A bad value keeps the shipped one;
  `/configreload` re-reads it.

### `LF_LockerBank` — `Feature/Lockers/LF_LockerBank.c`, `LF_LockerBankComponent.c`, `LF_LockerRentAction.c`
- ✅ Rent a locker at a locker bank (2026-11-18, #2659): "Rent a locker" on `Prefabs/Props/Lockers/LF_LockerBank.et` takes
  `rentPrice` in cash and records `{siteId, characterKey, paidUntil}`. The server finds the bank from the character's
  position; refused out of reach, already renting at the site, or short of cash (nothing taken).
  Proof: `LF_Test_LockerRent` (WORLD).
- ✅ Saved as the `lockers` payload (save v57); a pre-v57 save loads with nobody renting. Proof: `LF_Test_LockerPersist`
  (PERSISTENCE), `tools\cli wt e2e`.
- 🧪 The Saint-Philippe bank holds one locker bank (2026-11-19, #3192): kit row `lf-locker-bank` in `tools/town/kits/bank.json`,
  site id `saint_philippe_bank`, fitted into `Place_saint-philippe_bank.layer` in the ground-floor corridor. Needs a session
  check on the island (rent, store, rejoin, reopen).
- 🧪 Pack rent (2026-11-19, #3192): `LF_LockerConfig` reads pack overlays (the mission header's `m_aLF_ConfigOverlays`); a root
  `LF_LockerConfig` sets the fields it names, an out-of-range one is refused. Everon 1989 rents at 40 cash a week, reclaim 25
  (`LF_Lockers_Everon1989.conf`). Proof: `LF_Test_LockerPackOverlay` (LOGIC).

### `LF_LockerStorageManagerComponent` — `Feature/Lockers/LF_LockerStorageManagerComponent.c`, `LF_LockerOpenAction.c`, `LF_LockerPlayerController.c`
- 🧪 Open your own locker (2026-11-18, #2661): "Open your locker" on the bank. The server finds the bank from the
  character's position and the renter from their own record key; a non-renter and an out-of-reach character are refused
  with a toast and nothing is built. The contents are an `LF_StorageSnapshotRecord` (owner = character key, slot
  `locker:<siteId>`) in the existing `carried` payload: no new save section. Each open builds a transient container
  (`Prefabs/Props/Lockers/LF_LockerContents.et`), fills it from the snapshot (`LF_StorageSnapshot.Apply`) and opens it on the
  renter's client only. A change recaptures the snapshot; close, disconnect, death, walking away (`reach + 3 m`) and every
  save point (`CaptureAllOpen`, one line in the `carried` payload write) capture it before the container is deleted. Release
  also captures the renter's carried inventory in the same step, so an item that moved between them is in exactly one
  snapshot. Death clears `carried`, never `locker:<siteId>`. The engine's access check (`HandleAccessValidation`) lets only
  the renter's own inventory touch an open locker. Weight capacity is 60 kg on the container prefab (the config's
  `weightCapacity` is not read by the prefab yet). Logs `[LFDebug:Lockers]`.
  Proof: `LF_Test_LockerRoundtrip`, `LF_Test_LockerIsolation` (WORLD), `tools\cli wt e2e` (a stored handgun survives the restart).
- 🧪 Opens on a dedicated client (2026-11-18, #3369): the server spawns the container and sends its `RplId` in the same call,
  so the client could resolve it before it streamed in and drop the open (9 of 9 opens on a dedicated server with one remote
  client, a listen host never saw it). `LF_LockerPlayerController` now retries the lookup 10 times, 100 ms apart, then gives up
  with the same warning; a newer open cancels a pending retry. Proof: `node agent-box/session.mjs locker-open-proof` (up
  `--mission grid --clients 1`, ten rent-and-open cycles at the bank in grid cell `slice-3369`): 0 dropped lines.
- ⚠️ A snapshot is current at every capture, not marked "open" in the save: a crash between a change and the next capture
  loses that change, it never duplicates an item (the opener's carried inventory is captured with it). The lost-and-found
  sweep and reclaim are wave 2.

### `LF_LostAndFound` — `Feature/Lockers/LF_LostAndFound.c`, `LF_LostAndFoundBoxComponent.c`, `LF_LostAndFoundReclaimAction.c`
- ✅ Lapse and reclaim (2026-11-19, #3457): `Prefabs/Props/Lockers/LF_LostAndFoundBox.et` beside a bank. A locker past paid-until plus grace is
  freed (`LF_LockerBank.Free`) and its contents move to the owner's `lostfound:<siteId>` snapshot (the existing `carried`
  payload, no new section); a slow sweep armed by the first bank or box, the renter's visit to the box and their next open all run it. "Reclaim your things
  (fee)" takes `reclaimFee` after every check and moves every item to the owner's inventory or feet; a stranger gets nothing,
  short of the fee is refused, a second try finds nothing. Proof: `LF_Test_LostAndFound`, `LF_Test_LockerLapseOnOpen` (WORLD).
- ⚠️ The prompt is hidden from non-owners on a listen host only; a dedicated client shows it and the server refuses with a toast.
  No box is placed in a world yet.
- 🧪 (2026-11-29, #5201) **The rent toast names the price and says whether the rent runs out.** `LF_LockerBank.RentedKey(rentPeriodDays)`: "You rented a locker here for $40. The rent runs out, so renew it at the locker bank." (`#LF-LockerBank_RentedPeriod`), or "... It never runs out." at a period of 0 days (`#LF-LockerBank_RentedOnce`); `LF_LockerRentAction` sends the configured price. Test `lockers/rent`.

- 🧪 (2026-12-03, #6112, town-draft) **The Saint-Philippe harbour lockers are placed.** The `lockers` slot (b03, the quay workshop `Workshop_02_grey`, kit `saint-philippe-dock-lockers`, site id `saint_philippe_dock`) puts an `LF_LockerBank` and its `LF_LostAndFoundBox` on the front wall west of the shop door, under a painted "Harbor Lockers" fascia (sign `dock-lockers`, $100 a week), with a lobster trap and barrel at the corner, a hurricane lantern (`LF_LakeLantern` plus `LF_LanternGlow`) and two window glows so the bank reads at 22:00. The door and the chandler slot stay clear. Both action rows were proven by aim in an island session (`island-actions --entity`: offered contexts `LF_LockerBank` and `LF_LostAndFound`). Merged, in-dev.
- 🧪 (2026-12-05, #7100, island-polish) **The Saint-Pierre harbour lockers are placed.** The `lockers` slot (b01, the harbour office `Office_E_01_ENP`, kit `saint-pierre-harbour-lockers` named on the mapping entry, site id `saint_pierre_harbour`) puts an `LF_LockerBank` and its `LF_LostAndFoundBox` on the east frontage south of the front door, with a lobster trap, a hurricane lantern (`LF_LakeLantern` plus `LF_LanternGlow`) and two window glows so the bank reads at 22:00, a rusty barrel at the corner and a pole plate (sign `dock-lockers`, "Harbor Lockers", $100 a week, the dock's existing def) on the paving in front. The spot is a base-game doorstep slab 0.39 m over the terrain, so the bank, box, trap and lantern rows carry the step height (`free` rows at y 2.92) instead of the terrain mount, and the office wall cannot take a hung fascia (the strict audit read it floating), which is why the dock's fascia became a pole plate. The strict placement audit reports nothing on the slot (two night-light advisories) and `island-actions --entity` offers `LF_LockerBank`, `LF_LostAndFound` and the plate's `LF_Sign` from where a player stands. No feature code. Looks in `website/public/docs-images/7100/`.

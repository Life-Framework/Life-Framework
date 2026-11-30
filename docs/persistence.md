# Persistence

How Life Framework saves and restores player and world state. It uses the base
game's first-party persistence (`SCR_PersistenceSystem` + `SaveGameManager` +
scripted serializers bound in a `.conf`). There is no EPF/EDF dependency: EPF
does not compile on Reforger 1.8, so the mod was migrated off it (2026-08-29)
and `LifeFramework.gproj` depends on the base game (`58D0FB3206B6F859`) only.
Do not re-add EPF.

## Save reset (2026-11-09, EL_ to LF_ rename)

The `EL_` to `LF_` rename (#334) changed the persisted type names: the component keys
`EL_PersistenceComponent:<id>` and `EL_QuantityComponent:<id>` and the record `$type`
values `EL_PlayerAccountRecord`, `EL_PlayerCharacterRecord`, `EL_BankAccountRecord` and
`EL_VehicleRecord`. The engine matches them literally and has no alias API (a `typedef`
alias fixes the record `$type` but not the component keys), and M1 was never published,
so this is a deliberate pre-release save reset. The payload format and version (12 at the time) are
unchanged (the ledger payload later raised it to 14).

- A save written before the rename is not loaded: none of accounts, bank, jail, carried
  inventories, progression, stash or tickets come back.
- A boot that continues a save (`-loadSessionSave`) and reaches `ACTIVE` without the store
  being read logs once `[LFDebug:Persistence] continued save never reached the LF store`
  (`LF_PersistenceComponentSerializer.WasStoreLoaded()`, an `LF_Debug.Error` since #980,
  because a game update that drops saves looks the same) and runs as a fresh world with
  autosave paused, so the save on disk is not overwritten. No partial load of our data.
- Operators: delete the old `.save` playthrough once so autosaves do not build on it.
  The next save is written with the new names.

## Observable contract

Each of these must survive a server restart:

1. A player's account: characters (id, prefab, first/last name, age), active
   character index, faction (the duty role: POLICE only while clocked in), on-duty,
   wanted level. A save from the faction-screen era loads POLICE-off-duty as CIVILIAN.
2. Bank balances.
3. Survival stats (hunger, thirst, health).
4. Stacked item quantity.
5. Organizations, hideout ownership, and owned vehicle records (lock
   identifier, key id, owner, lock flag).
6. Serving jail sentences (player uid, remaining seconds).
7. Each living player's carried inventory: the storage tree under the character
   (prefab, stack quantity, nesting). Death drops it.
8. Each player's progression, keyed by player uid: delivery career paid total;
   police rank, on-duty and unpaid duty seconds; seconds since the last benefit
   collection; licences (by enum name); turned-in quest ids. Death keeps it. Job
   XP is item 20; the record's career level and XP and its single player level
   are a mirror of the DELIVERY and CIVILIAN jobs since #749 (skill points are 0).
9. The contents of placed storage (the hideout stash), keyed by a stable
   storage key such as `hideout:Roadmap_Hideout`, never an entity id.
10. Both duty inventories (M1-11): the police inventory stored at the desk
   (`police_duty`) or the civilian one (`civilian_stash`), whichever is not
   worn, keyed by character persistence id in the carried payload, and the
   rounds in every stored magazine (`itemstate` payload).
11. Wanted reports: offence, the description recorded at the crime, and the
   identified flag, keyed by player uid.
12. The money ledger (save version 14, payload `ledger`): every cash and bank change with
   Then the hidden crime record (save version 15, payload `crimerecord`): completed crimes per
   account uid and offence key, never replicated (`LF_CrimeRecord`).
   its reason, counterparty and balance after, trimmed by `Configs/Money/LF_Ledger.conf`.
13. The fence serial book (save version 16, payload `fenceserials`): serial text, buyer account uid and tool prefab, never replicated (`LF_FenceSerials`). The serial itself is saved with the item (`LF_SerialComponentSerializer`).
14. Incident flags (save version 17, payload `incidentflags`): incident number, reporter account uid and report time for each incident a player reported and no admin has marked handled; never replicated (`LF_IncidentFlags`). The cooldown clock is not saved.
15. Store stock (save version 21, payload `storestock`): units in stock per physical-store line, keyed by the store's stable key and the item prefab, never an entity id (`LF_Stores`). The shelf is rebuilt from it on load; a row for a store that is not in the world waits and is saved again. Unpaid-goods tags ride their own payload (item 17).
16. Carried item serials (save version 22, payload `itemserials`): the fence serial of each stamped item in a stored inventory snapshot (carried, stash, vehicle), parallel to the snapshot item list and keyed by its owner key and slot, never an entity id (`LF_StorageSnapshot`). Applied after `carried`; a row whose snapshot is gone or resized is skipped with a warning and those items come back unstamped (#470).
17. Unpaid store tags (save version 25, payload `storeunpaid`, #479): store key, item prefab, price, the carrier's character record key and whether the item was used up, never an entity id (`LF_Stores`). Only tags a living player carries are saved; a disconnect parks them the same way. They wait until that character's body spawns with its carried inventory back, then go on an untagged item of that prefab (`ReattachUnpaid`); a tag whose item or store is gone is dropped with a warning. A re-applied load replaces the tags of characters in the world now. A restored tag is not swept as shoplifting while its carrier has the store's grace (`m_iRestoredGraceSeconds`) to come back and pay; after that, or once back inside, the sweep applies.
18. Playtime (save version 26, payload `playtime`, #692): seconds played per account uid and job (`CIVILIAN`, `POLICE`, `MEDIC`, a delivery job name), never replicated (`LF_Playtime`). The save holds the time up to the save: export credits the online clocks first. The clocks themselves are session-only; a load replaces the counts and leaves running clocks alone, so a live re-apply rolls playtime back to the save like every other payload. A version 1-25 save never reaches this payload and leaves the live counts alone: at a boot load they are empty, so every account starts at zero. One credit is capped at 300 s (a longer gap is a wall-clock jump); a player id that changes account settles the old clock and starts a new one.
19. Organization ranks (save version 27, payload `orgranks`, #750a): each rank's rights bitmask and ladder order, keyed by organization id and rank id (`LF_OrganizationManager`). The `organizations` record keeps its layout: a positional record read through a changed class would misread every older save, so the mask that does not fit the four saved bools rides its own payload (the `itemstate` route). The record version is 2. A version 1-26 save has record version 1 organizations: `ApplyAll` turns each rank's four bools into a mask (the founder gets every right, any other rank its bools plus the stash every member already had), adds the officer rung between founder and member, keeps every member on their rank and logs `load migrated N organization(s) from record version 1`. Rows for a gone organization or rank are dropped with a warning; a rank with no row keeps the mask from its bools.
20. Job XP (save version 28, payload `joblevels`, #749, decision D12): total XP per character record key and job id (`LF_JobXpRow`, `LF_JobLevels`), never replicated except the DELIVERY level the sign-up offer reads. The level is never saved: the `jobs` config's thresholds derive it, so a rebalance reaches every save. Per-job XP replaced the single player level and its skill points (`LF_PlayerLevelComponent` is gone). The `progression` record keeps its layout: its career level and XP and its single level are written as a mirror of DELIVERY and CIVILIAN in the pre-#749 curves, and `LF_Progression.ApplyAll` seeds the job store from them (`LF_JobLevels.SeedFromLegacy`) on every load; a version 28 save's `joblevels` rows, read later in the same load, replace that seed. **Migration (the choice, recorded):** a version 7-27 save keeps its progress. The single level's total XP (50 L (L-1) + XP toward the next level) goes onto CIVILIAN, because quests, fruit picking and debug grants all fed that one number and it cannot be split by job; the delivery career's total XP (500, then doubling, plus the remainder) goes onto DELIVERY. The shipped CIVILIAN and DELIVERY thresholds are those old curves, so every character keeps its level; FARMER, MINER and the other jobs start at 0. The load logs `save version N has no job xp rows: job levels migrated ...`. Rows with no character, no job or negative XP are skipped; a row for a job the config does not list is kept and reads as level 1. The cooldown and daily-cap clocks are session-only. The pre-#749 career curve is read from the jobs config at migration time (`jobXpFirstLevel` 500, `jobXpLevelGrowth` 2, the values the old career read), and the single level converts whole at any level (no level 20 clamp). Proof: `persist/job-levels` (round trip, second load, a version 27 save) and `e2e/pass2-verify-load` (a real restart; with `--legacy-save` the version 23 save migrates CIVILIAN and DELIVERY and has no FARMER or MINER XP).
21. Wanted looks (save version 29, payload `wantedlooks`, #758): the suspect's look at the crime (`LF_WantedLookRow`: the report sequence and the look, the character prefab and loadout item GUIDs of `LF_WantedLook`), so the portraits on the wanted board's face come back after a restart. A separate payload because the `wanted` records are positional and never change; `LF_WantedReports.ApplyLooks` matches rows to the loaded reports by sequence and skips a row whose report is gone. A version 28 or older save loads its reports with no look (an empty photo frame until the next crime). Proof: `persist/wanted-looks` (round trip, second load, a version 28 save) and `e2e/pass2-verify-load` (a real restart; with `--legacy-save` the report has no look).
22. Identity cards (save version 30, payload `idcards`, #902): every printed identity card (`LF_PhotoIdRow`: number, holder character id, first and last name, age, in-game date of issue, the holder's look at issue as `LF_WantedLook` GUIDs). The card item carries only its number in its `LF_SerialComponent`, which the `itemserials` payload and the item serializer already persist; after a load `LF_IdCard.EnsurePrinted` prints a numbered blank card from its row (at spawn and whenever the server reads a card). The newest row of a holder is their valid card, an older one is void. A version 29 or older save has no rows: its carried cards come back blank, and a resident who earned a card has one printed (with a new number and photo) at their next spawn. Proof: `persist/photo-id-cards` (round trip, second load, a version 29 save) and `e2e/pass2-verify-load` (a real restart; with `--legacy-save` the restored card keeps its number and stays blank).
24. Build stamp (save version 32, payload `buildstamp`, #980): one `LF_SaveStampRecord` with the game build that wrote the save (`GetGame().GetBuildVersion()`) and the save version (`LF_SaveStamp`). Read last; a load from another build warns with both builds. Every store read ends with `save loaded: version N, game build X, running Y` (the host preflight waits for it), or with `save load damaged` when any payload failed to read, which pauses autosave (`IsLoadDamaged`). A version 31 or older save reads as build `unknown`. Owners run `tools\cli host preflight` after a game update (`docs/ops/game-updates.md`). Proof: `persist/save-build-stamp` (an older build's save loads whole, twice; a version 31 save; a damaged load keeps live state and pauses autosave) and `e2e/pass2-verify-load` (`tools\cli e2e --old-build`: the restart loads a save stamped 1.8.0.13 on the real build, after the build gate backed it up).
25. Vehicle state (save version 33, payload `vehiclestate`, #752a, spec `docs/architecture/record-shape-vehicle.md`): one `LF_VehicleStateRow` per owned vehicle whose state is not the default, keyed by vehicle id: tow state (`LF_EVehicleTowState`: 0 none, 1 towed, 2 police impound), towed-at and inspected-at (unix seconds, the real clock, so a timer keeps running while the server is down; 0 = never) and the hidden compartment size (0 none to 3). On the live side these are `[NonSerialized()]` fields on `LF_VehicleRecord`, so the `vehicles` payload layout does not move. Loaded after `vehicles`; `LF_VehicleOwnership.ApplyState` puts every record at the default, then writes each row; a row for a vehicle that is not loaded is skipped with a warning, a bad tow state or negative stamp reads as none, a compartment level is clamped to 0-3 (each `LF_Debug.Error`). The restart impound stays derived and untowed (a restart never writes `TOWED`). Nothing replicates. No feature writes the state yet: garages and towing (#774), inspection and compartments (#778, #779) and the vehicle cache (#859) fill it. A version 32 or older save has no rows and every vehicle loads with the default, which is what those builds had. Proof: `persist/vehicle-state` (round trip, second load, a stock car writes no row), `persist/vehicle-state-legacy` (version 32 and 23 saves), `vehicles/state-bad-row`, and `e2e/pass2-verify-load` (a real restart; with `--legacy-save` the car loads untowed).
26. Held ground (save version 34, payload `heldground`, #751, spec `docs/architecture/record-shape-held-ground.md`): one `LF_HeldGroundRow` per hideout whose held ground is not the default, keyed by hideout id (a place id, resolved through `LF_SaveIds.ResolveHeldGround` like the leases): the holder organization id, the current hold in whole online seconds and the banked points. On the live side these are fields on `LF_HideoutState`, so the `hideout` payload and `LF_HideoutRecord` do not move. The holder is always the leasing organization (maintainer defaults on #751): `LF_Hideout.ApplyHeldGround` leaves every site unheld, then writes each row; a row whose organization is gone or does not lease the site is dropped with a warning, points above `LF_OrgConfig.HeldGroundMaxPoints()` (owner key `organizations.heldGroundMaxPoints`, default 1000) are clamped, a negative hold or points reads as 0. A lapsed lease (`LF_Hideout.Release`) loses its held ground. Not saved: the contest (presence, recomputed on the first tick), the member minimum and the points-per-hour cap (owner config, added with the scoring behaviour). Nothing replicates. No feature writes it yet: the scoring tick, the org desk read-out and the site flag come with the behaviour PR. A version 33 or older save has no rows and every site loads unheld, which is exact. Proof: `persist/held-ground` (round trip, second load, an unheld site writes no row), `persist/held-ground-legacy` (version 33 and 23 saves), `hideouts/held-ground-bad-row`, and `e2e/pass2-verify-load` (a real restart; with `--legacy-save` the site loads unheld).
27. Stolen items (save version 35, payload `itemstolen`, #1855): one `LF_StorageItemStolenRecord` per inventory snapshot holding an item `LF_StolenGoods` flagged, keyed by the snapshot's owner key and slot (resolved like `itemserials`): the snapshot's item count and the indexes of its stolen items. The live flag is an `EntityID` in a session set, never saved; capture reads it into `LF_StorageItemRecord.m_bStolen` (`[NonSerialized()]`, so the `carried` format does not move) and apply marks the restored entity again. A row whose snapshot is gone or has another item count is skipped with a warning. An item on the ground is in no snapshot and loses the flag. Proof: `persist/carried-stolen` and `wt e2e` (a real restart).
28. First-spawn marks (save version 37, payload `firstspawns`, #1964): one `LF_FirstSpawnRow` per character the creation flow registered and that has not spawned yet, keyed by the character persistence id (`LF_PlayerCharacter.GetId`), never an entity id (`LF_FirstSpawn`). The creation flow marks the character when it is added; `LF_SpawnLogic.CreateCharacter` reads and clears the mark once the body exists, so only that spawn is first (a death, a rejoin or a restart after it is not). The mark is in the save until a save runs after the spawn; a server that stops between the spawn and the next save spawns that character as new again. A version 1-36 save never reaches the payload: no character is marked, so every character in it is existing. Rows with no id or a repeated id are skipped; a re-applied load replaces the marks. Proof: `character/first-spawn-persist` and `wt e2e` (a real restart).
29. Race records (save version 38, payload `racerecords`, #1925): one `LF_RaceRecordRow` per character per course that has finished a race on it (any finisher, #2160), keyed by course id and player uid (the character record key), never an entity id (`LF_RaceRecords`): the best time in milliseconds and the character's full name when it was set, so the board names a racer who is offline. `LF_OnRaceFinished` offers every finisher's time; a faster time replaces the record, an equal or slower one does not. The record board (`LF_RaceBoardProvider`, kind `racerecords`) reads the top five per course. Rows with no course, no uid or no positive time are skipped; a repeated course and uid keeps the faster time; a re-applied load replaces the rows. A version 1-37 save never reaches the payload and the board starts empty. Proof: `racing/race-records` and `wt e2e` (a real restart).
30. Last positions (save version 39, payload `lastpos`, #1777): one `LF_LastPositionRow` per character (position, yaw, `System.GetUnixTime()` when taken), keyed by the character persistence id (`LF_PlayerCharacter.GetId`), never an entity id (`LF_LastPosition`). Taken on disconnect (a `modded class LF_GameModeRoleplay` override, before the game mode's cleanup) and for every connected player as the payload is written, so each save carries where everyone stands. A dead body is not taken. A version 1-38 save never reaches the payload: no last position is kept. Rows with no id are skipped; of two rows for one character the newer wins; a re-applied load replaces the rows. Proof: `spawn/last-position` and `wt e2e` (a real restart).
31. Hospital rejoins (save version 40, payload `hospitalrejoin`, #2101): one `LF_HospitalRejoinRow` per player who logged out downed and died at the logout (`downedDies`): the player uid (`LF_Utils.GetPlayerUID`) and the unix time of the logout (`LF_HospitalRejoin`, never an entity id). `LF_DisconnectRules.Apply` records it; the kill marks the session wake as before (`LF_HospitalRespawn.MarkDied`) and the save keeps a row only while that wake is pending; a load puts each pending wake back, so the rejoin after a restart wakes at a hospital bed and writes the treatment bill once, instead of spawning at the plaza with no bill. The save drops a row whose wake was already taken, so a woken player is not woken again. Rows with no uid or a repeated uid are skipped; a re-applied load replaces the rows and leaves one pending wake per uid. A version 1-39 save never reaches the payload: nothing is pending, which is what that build did. Not covered: a death in session that has no respawn before a restart. Proof: `persist/hospital-rejoin` and `wt e2e` (a real restart).
32. Map knowledge (save version 42, payload `mapknown`, #2241): one `LF_MapKnownRow` per character per place it has heard of (state 1) or visited (state 2), keyed by the character record key (`LF_Utils.GetPlayerUID`) and the `LF_Places` place id, never an entity id (`LF_MapKnown`). Kept across the 24 h world reset with the characters; a row for a place that is not live or no longer exists is kept and counts again when the place comes back. A version 1-41 save never reaches the payload: every character starts with a blank map. Rows with no key or an unknown state are skipped; a re-applied load replaces the store. Proof: `map/known-persist` and `wt e2e`.
33. Houses (save version 46, payload `houses`, #2410): one `LF_HouseLockRecord` per house with a stable identifier (the editor identifier on `LF_HouseManagerComponent`, or one bound with `BindIdentifier`): the identifier (a place key, resolved through `LF_SaveIds.ResolveHouses`), the lock state and the owner's character key (`LF_Houses.CharacterKeyOf`), never an entity id (`LF_Houses`). A house registers at init; a row that loads before its house waits and is applied when it registers, and a row whose house is not in the world is kept and saved again. A house with no editor identifier gets a per-boot id and is not saved (logged at init). A version 1-45 save never reaches the payload: every house keeps its editor state and has no owner. Proof: `houses/registry-persist` and `wt e2e` (a real restart).
34. House keys (save version 47, payload `itemkeys`, #2410): one `LF_StorageItemKeyRecord` per inventory snapshot holding a bound house key, keyed by the snapshot's owner key and slot (resolved like `itemserials`): the house each item opens, parallel to the item list. Capture reads `LF_KeyComponent` into `LF_StorageItemRecord.m_sHouseKey` (`[NonSerialized()]`, so the `carried` format does not move) and apply binds the restored key again. A row whose snapshot is gone or has another item count is skipped with a warning. A version 1-46 save never reaches the payload: carried house keys come back unbound. Proof: `houses/carried-key-persist` and `e2e/pass2-verify-load` (`wt e2e`, a real restart).
35. Grace clocks (save version 48, payload `graceclock`, #2443): one `LF_GraceClockRow` per character, its record key and the seconds it has been played (capped at 36000, the longest grace), never replicated (`LF_GraceCharacterClock`). `LF_Playtime.Settle` credits each stretch to the account's active character too, so the new-character grace (`LF_Grace.Protects`) runs on the character's own time and a second character on an old account gets its own grace. Written after `playtime`, whose export settles the online clocks. A version 1-47 save never reaches the payload: `DeserializeStore` seeds every character the save holds with its account's playtime (`SeedFromAccounts`), what the grace read then, so the upgrade gives no existing character a fresh grace. Proof: `onboarding/grace-per-character` and `wt e2e` (a real restart).
36. Held job runs (save version 49, payload `jobruns`, #2408, #2481): one `LF_JobRunRow` per cargo run in progress, the player uid, the deposit it holds and the job (`LF_CivilianJob.ExportDeposits`). A run is session state and is not saved; the load (`ApplyDeposits`) first takes one cargo item of the run (the job's parcel or fuel can) out of that character's saved carried snapshot (`LF_StorageSnapshot.StripOne`; the "carried" payload loads earlier), then gives the deposit back to that player's bank account with ledger reason `job-deposit-back`: a restart never keeps the deposit and the cargo both, and a cargo no longer carried is just refunded. A run live in the session (a re-applied load) gets neither. A version 1-48 save never reaches `jobruns`. Proof: `jobs/deposit-cargo`, `jobs/deposit-restart` and `e2e/pass2-verify-load` (`wt e2e`, a real restart).
37. Hideout idle clocks (save version 50, payload `leaseidle`, #2573): one `LF_HideoutIdleRow` per leased hideout, its id (a place id, resolved through `LF_SaveIds.Resolve`) and the unix time a member of the leasing organisation was last connected (`LF_HideoutState.m_iLastActive`, not in the `hideout` record). A server sweep every 5 minutes (`LF_Hideout.SweepIdle`) restarts the clock of a lease with a member connected and releases a lease idle longer than `LF_OrgConfig.HideoutLeaseIdleDays()` (owner key `organizations.hideoutLeaseIdleDays`, default 14, 0 = never), logged `[LFDebug:Hideout] released hideout=… reason=idle N days`. `ApplyAll` seeds every lease at the load time and `ApplyIdle` puts the saved time back (a stamp past the limit at load means the server was down, so the lease gets one more day). A version 1-49 save never reaches the payload: every lease starts its clock at the first load, so none lapses on the first boot after the update. Proof: `persist/hideout-lease-idle` and `wt e2e` (a real restart).
38. Property rows (save version 51, payload `properties`, #2646, spec #756): one `LF_PropertyRecord` (record VERSION 1, append-only) per house or plot, keyed by its stable id (the house identifier or the plot key, never coordinates): owner key, organisation id, layout id, build stage, work done, deposited materials (`prefab=count;...`), purchase time, rent paid until (0 = owned outright) and the owner-spawns-here flag (`LF_Properties`). A sidecar, not new fields on `LF_HouseLockRecord`, because `houses` is positional (item 19). A house keeps its owner of record in `houses`; the property row mirrors it on export. A row whose property is not in the world is kept and saved again. House contents stay in `LF_PersistentStorageComponent` under `property:<id>`. A version 1-50 save never reaches the payload: the property book loads empty. Proof: `property/record`, `property/persist` and `wt e2e` (a real restart).
39. Standing (save version 53, payload `reputation`, #2698, design `docs/architecture/reputation.md` section 6): one `LF_ReputationRow` per character and faction with points other than 0 (row version 1, character record key, faction id, points). `LF_Reputation.ApplyAll` (`Feature/Reputation/Persistence/`) replaces the store: a faction the config no longer lists is skipped with a warning, points clamp to the current thresholds, and with no config loaded every row is kept unclamped. Cooldowns and daily caps stay session state. A version 1-52 save never reaches the payload: every character starts with no standing. Proof: `reputation/persist` and `wt e2e` (a real restart).
40. Organization wars (save version 54, payload `orgwars`, #2672): one `LF_OrgWarRecord` per declared or accepted war, per closed war still inside its pair cooldown, and always the newest war (so a `war-N` id is never reused). Row version 1, war id, both organization ids, state, unix-second times. `LF_OrgWars.ApplyAll` replaces the table and drops a row whose organization is gone (warning); it never ticks, so a deadline passed during downtime closes on the first sweep at the deadline. A version 1-53 save never reaches the payload: no war is restored. Proof: `org/war-persist` and `wt e2e` (a real restart).
41. Bought garage slots (save version 55, payload `garageslots`, #2656): one `LF_GarageSlotRow` per character with at least one bought slot (row version 1, character record key, slots bought). `LF_GarageSlotStore.ApplyAll` replaces the store, skips a row with no key or no slot, and clamps a count past `m_iMaxSlots - m_iBaseSlots` with a warning. The key is the character's, so each character of an account buys its own slots. A version 1-54 save never reaches the payload: every character has only the base slots. Proof: `vehicles/garage-slots-persist` and `wt e2e` (a real restart).
42. Planted crops (save version 56, payload `plants`, #2664): one `LF_PlantRow` per planted crop (plant id, crop id, position, planted-at and watered-at, owner key = the planter's player UID). The two clocks are seconds on the farming clock, which runs only while a server runs with Farming on; the save writes them relative to the save moment (zero or less) and `LF_Plants.ApplyAll` rebases them on the live clock, so downtime neither ages nor rejuvenates a plant. Load replaces the table, skips a row with no id or a repeated id, drops a row whose crop the catalogue no longer has (warning), and with no crop catalogue loaded keeps every row unchecked; the position is set on the terrain under it. A version 1-55 save never reaches the payload: nothing is planted. Proof: `farming/plant-persist` and `wt e2e` (a real restart).
43. Locker rentals (save version 57, payload `lockers`, #2659): one `LF_LockerRentalRow` per rental (row version 1, the bank's site id, the character record key, paid-until in UTC seconds, 0 = never lapses). Character-scoped: a second character on the same account rents its own locker. The serializer variable is `lockerRentalRows`, because `JsonSaveContext` keys a payload by its variable name and `lockerRows` is the evidence locker's. `LF_LockerBank.ApplyAll` replaces the table and drops a row with no site, no character or an unknown row version (warning). Lapsed rentals are kept as saved; the lapse sweep is a later slice of #1038. A wipe (a new playthrough) starts with no rentals. A version 1-54 save never reaches the payload: nobody rents a locker. Proof: `lockers/persist` and `wt e2e` (a real restart).
44. Hideout tenancy (save version 58, payload `tenancy`, #2816): one `LF_HideoutTenancyRow` per CAPTURED hideout (row version 1, hideout place id resolved through `LF_SaveIds.Resolve`, kind `LF_EHideoutTenancy.CAPTURED`). A site with no row is a base lease. `LF_Hideout.ApplyTenancy` runs after `hideout` and `heldground`: it marks every lease a base, then each row captured (a row whose site has no lease is dropped with a warning), then redoes every lease's `org_base` registration so a captured site never keeps the organisation's base place. A captured site does not count against the one-base-lease limit. A version 1-55 save never reaches the payload: every lease loads as a base lease. Proof: `persist/site-capture` and `wt e2e` (a real restart; its pass-2 check runs only when the loaded save is version 56 or newer).
23. Case board (save version 31, payload `caseboard`, #148): `LF_CaseBoardRow` per open report (the world clock at the crime) and per evidence card (the locker row number, the kind, the note the piece carried, the pin order). Rows of a closed report (its suspect no longer wanted) are not saved. Loaded after `wanted` and `evidencelocker`; `LF_CaseBoard.ApplyAll` replaces the store and resumes the pin order after the highest loaded pin. A version 30 or older save loads its cases with no time and nothing pinned; the evidence stays logged in the locker. Proof: `investigation/case-board-persist` (round trip, second load) and `e2e/pass2-verify-load` (a real restart).

On connect the player spawns at a spawn point with the active character's
prefab. A saved carried inventory is applied to it; without one the character
gets the default loadout configured on `LF_SpawnLogic` in
`GameMode_Roleplay.et` (jacket carrying `MoneyStack`, plus clothing).

Identity:

- Account key = player identity id (`SCR_PlayerIdentityUtils.GetPlayerIdentityId`),
  resolved through `LF_Utils.GetPlayerUID`. On a non-dedicated session (offline
  Workbench play, listen host) it falls back to a name-derived identity.
- Character persistence id = `PersistenceIdUtils.Generate()` (stable UUID).

## Stable ids and renamed content (#965)

A save names pack content (items, jobs, shops, quests, places) by an id that survives a rename,
and a pack that renames or removes content ships aliases instead of breaking saves.
`LF_SaveIds` (`Scripts/Game/Persistence/LF_SaveIds.c`). The save format is unchanged: no new
payload, no version bump (still 32). Proof: `tools\cli wt e2e <slug> --content-ids` (three boots).

- **Ids.** A prefab is its `{GUID}`: a moved resource keeps it, so the path part may change
  (`LF_Utils.SamePrefab` and the alias table both match on the GUID). A job, quest, chain or crop
  is its config id; a place is the key its component registers (store key, station key, plot key,
  hideout id, stash key such as `hideout:<id>`).
- **Aliases.** `LF_SaveAliasesConfig` rows: `m_sKind` (`prefab`, `job`, `quest`, `place`,
  `chain`, `crop`), `m_sFrom` (the id an older save holds) and `m_sTo` (the id now). The core
  ships `Configs/Systems/Persistence/LF_SaveAliases.conf` empty; a pack lists its own
  `LF_SaveAliasesConfig` file in the mission header's `m_aLF_ConfigOverlays` (the D4 seam, later
  files win). Every store read runs the records it read through the table before the feature
  applies them (`LF_SaveIds.Resolve*` in `ReadPersistencePayload`), so the next save writes the new
  id and a second load changes nothing. Chains follow (a -> b -> c); a loop logs an error and loads
  the id unchanged. Each alias logs `save alias used: <kind> <old> -> <new>` once per session, and a
  load that used any ends with `save ids: N reference(s) loaded through an alias, M missing id(s)
  held this session`.
- **Missing.** A prefab that does not load after the aliases logs `save content missing: prefab
  <id> ...` once per id and keeps its saved id. A stored inventory (carried, duty locker, placed
  stash) holds such an item and everything inside it: `LF_StorageSnapshot.Set` carries it from the
  snapshot being replaced into the new capture (`CarryHeld`), back into the same container when the
  new capture has it (matched by the chain of prefabs above it), otherwise onto the root. Only a
  fresh capture is topped up: a record that already names a missing prefab is stored as it is, so
  nothing is held twice. It comes back the first load after the content or its alias returns. Death
  drops held items with the rest of the carried snapshot. A character body whose prefab is missing
  spawns from the first default body that loads (`LF_SaveIds.SpawnablePrefab`); the account keeps
  the saved id, so the old body returns with its content. Other kinds are held by their features already: job XP and playtime rows
  for a job the config does not list are kept, and a station, plot or store row with no live
  component waits for it and is saved again.
- **Owners.** No `config.json` section yet; aliases come from the core and pack files.

What each payload stores (audit, 2026-11-14):

| Payload | Content reference | Stored as | Through the table |
|---|---|---|---|
| accounts (prefix) | character prefab | `{GUID}path` | prefab |
| hideout | hideout id | place key | place |
| vehicles | vehicle and spawn prefab; vehicle shop id | `{GUID}path`; key | prefab; place |
| carried, itemstate, itemserials | item prefab per record; owner key | `{GUID}path`; character id or stash key | prefab; place |
| progression | turned-in quest ids; licences | quest id; `LF_ELicenseType` name | quest; licences are core enum names |
| progression | police rank | **index** into the ladder | no: the ladder only appends (`LF_PoliceConfig`); a rank id is a record-shape change for #761 |
| jobsignups, playtime, joblevels | job | job id | job |
| fenceserials, evidencelocker | tool or evidence prefab | `{GUID}path` | prefab |
| chainstations | station key; chain id | place key; chain id | place; chain |
| storestock, storeunpaid | store key; item prefab | place key; `{GUID}path` | place; prefab |
| farmplots | plot key; crop id | place key; crop id | place; crop |
| wanted, crimerecord | offence | core offence key | no: offences are core constants |
| wantedlooks, idcards | look | prefab GUIDs (`LF_WantedLook`) | no: a missing GUID only drops that piece of the portrait |
| organizations, orgranks | rank id | organization-local rank id | no: made by players, not pack content |

A car's colour is its spawn prefab (epic #1826): the colour prefab is the `vehicles` record's `m_sSpawnPrefab`, so colours add no field and the save version stays 34. A respawn whose saved colour no longer loads falls back to the model's base colour.

Apart from the police rank, no payload stores pack content by index or by a bare path.

## Layer 1: data (serializers and config)

- **Config binding (load-bearing).** `Configs/Systems/Persistence/LifeFramework.conf`
  is a `PersistenceSystemConfig` inheriting the vanilla `Common.conf`. It binds:
  - the game-mode entity serializer and its component serializers, including
    `LF_PersistenceComponentSerializer`;
  - item entity configs with `SelfSpawn 1` and `LF_QuantityComponentSerializer`.
    A stack saves with its parent (no `ParentHandling "Ignore always"`): with that
    flag a stack in a pocket was saved as a root and self-spawned on the ground
    after a restart, a copy of the cash the carried snapshot restores;
  - the player character config with `SelfSpawn 0` (the vanilla value). `LF_SpawnLogic`
    spawns every player character fresh and the carried snapshot restores what it
    carried; a self-spawned saved body would be an unowned copy of the same items.
- **System registration.** `SCR_PersistenceSystem` (pointing at
  `LifeFramework.conf`) is registered in `Configs/Systems/LifeFrameworkSystems.conf`,
  which inherits vanilla `ChimeraSystemsConfig.conf` by GUID and is referenced
  from each mission header's `SystemsConfig`
  (`Missions/EL_DebugTest.conf`, `Missions/EveronLifeGameMode.conf`). Do not
  override the base `ChimeraSystemsConfig.conf` at a case-differing path: two
  resources claiming one GUID resolve flakily between boots.
- **Game-mode prefab.** `GameMode_Roleplay.et` carries the native
  `Persistence` component, `LF_PersistenceComponent`, and
  `LF_PersistenceManagerComponent`.
- **`LF_PersistenceComponent`** (`Scripts/Game/Persistence/`) is a
  `ScriptComponent` on the game-mode entity. It owns only the survival-stats
  map (`GetSurvivalStats` / `SetSurvivalStats`, keyed by character
  persistence id). Accounts, bank accounts, and organizations live in their
  manager singletons (`LF_PlayerAccountManager`, `LF_ATMManager`,
  `LF_OrganizationManager`); hideout records in `LF_Hideout`; vehicle records
  in `LF_VehicleOwnership`, keyed by lock identifier.
- **`LF_PersistenceComponentSerializer`** (`Scripts/Game/Persistence/Serializers/`)
  writes `version` first, then accounts and bank records (the prefix on every
  version), then the payloads listed in `RegisterPersistencePayloads`:
  survival, organizations, hideout, vehicles, jail, carried, progression, introductions,
  itemstate, wanted, jobsignups, tickets, ... joblevels, wantedlooks, idcards, caseboard, buildstamp, vehiclestate, heldground, itemstolen, convictions, firstspawns, racerecords, lastpos, hospitalrejoin, worldevents, mapknown. The written version is that list's length (currently 42). Deserialize stops at the stored version, so an
  older save leaves later payloads untouched. The list is frozen at 58 (#2841):
  a new system is a section ("Sections" above), never an entry here. Never insert,
  append or reorder.
  The override bodies live in public static `SerializeStore` /
  `DeserializeStore` so a test drives the real path;
  `tools/validation/validate-persistence-version.ps1` checks those bodies.

  | Version | Adds |
  |---|---|
  | 1 | survival |
  | 2 | organizations |
  | 3 | hideout ownership |
  | 4 | owned vehicles |
  | 5 | serving jail sentences (`LF_Jail.ExportAll` / `ApplyAll`) |
  | 6 | carried inventories (`LF_StorageSnapshot.ExportAll` / `ApplyAll`); placed storage rides the same records (slot `placed`, no new version) |
  | 7 | progression (`LF_Progression.ExportAll` / `ApplyAll`; `ApplyToCharacter` on each spawn) |
  | 8 | introductions (`LF_Introductions.ExportAll` / `ApplyAll`) |
  | 9 | per-item state of every snapshot: magazine ammo by item index (`LF_StorageSnapshot.ExportItemState` / `ApplyItemState`) |
  | 10 | wanted reports (`LF_WantedReports.ExportAll` / `ApplyAll`) |
  | 11 | delivery-job sign-ups (`LF_CivilianJob.ExportSignUps` / `ApplySignUps`; `ApplySignUpToCharacter` on each spawn) |
  | 12 | police tickets: amount, online clock, stage, paid flag (`LF_FineTickets.ExportAll` / `ApplyAll`; the carried paper is reprinted on spawn) |
  | 19 | treatment bills: amount, paid flag, medic share and whether it was paid (`LF_TreatmentBills.ExportAll` / `ApplyAll`; the carried paper is reprinted on spawn) |
  | 20 | chain stations: a half-finished batch per station, by station key, chain, step, work done and work needed (`LF_ChainStations.ExportAll` / `ApplyAll`); only loaded stations are saved, site heat is not |
  | 24 | character slots (#331): each character's record key and wanted level, by account uid and character id (`LF_PlayerAccountManager.ExportCharacterSlots` / `ApplyCharacterSlots`) |
  | 25 | unpaid store tags (#479): by character record key, store key and prefab (`LF_Stores.ExportUnpaid` / `ApplyUnpaid`; `ReattachUnpaid` on each spawn, `ParkCarrier` on disconnect) |
  | 26 | playtime per account and job (#692): account uid, job name, seconds (`LF_Playtime.ExportAll` / `ApplyAll`; export settles the online clocks) |
  | 27 | organization ranks (#750a): rights mask and ladder order per organization id and rank id (`LF_OrganizationManager.ExportRanks` / `ApplyRanks`, after `organizations`) |
  | 28 | job XP (#749): character record key, job id, total XP (`LF_JobLevels.ExportAll` / `ApplyAll`, after `progression`, which seeds it from a pre-#749 record) |
  | 32 | build stamp (#980): game build and save version that wrote the save (`LF_SaveStamp.Export` / `Apply`) |
  | 33 | vehicle state (#752a): tow state, towed-at, inspected-at and compartment level per vehicle id (`LF_VehicleOwnership.ExportState` / `ApplyState`, after `vehicles`) |
  | 34 | held ground (#751): holder organization, hold seconds and banked points per hideout id (`LF_Hideout.ExportHeldGround` / `ApplyHeldGround`, after `organizations` and `hideout`) |
  | 35 | stolen items (#1855): the item indexes of each carried or stored snapshot flagged stolen, with the snapshot's item count (`LF_StorageSnapshot.ExportItemStolen` / `ApplyItemStolen`, after `carried`); a version 1-34 save restores items unflagged |

- **Characters per account (#331, save version 24).** An account holds up to
  `LF_CharacterConfig.MaxPerAccount()` characters (`Configs/Account/LF_Characters.conf`,
  1 by default). Every character-scoped store (bank, progression, wanted reports,
  tickets, jail, vehicles, job sign-ups, introductions, ...) is keyed by the
  active character's **record key**, which `LF_Utils.GetPlayerUID` returns;
  account-level checks (whitelists, staff actions) use `LF_Utils.GetAccountUID`.
  Slot 1 of an account is keyed by the account uid and every later slot by its
  own character id, so with one character per account nothing changes.
  Wanted level, police rank and duty totals live on the character
  (`LF_CharacterStanding`); rank and duty totals ride the progression payload
  under the record key.
  - **Migration.** A save before version 24 has no character slots. Registration
    refused a second character before #331, so every old account has at most
    one; `LF_PlayerAccountManager.ApplyAll` gives it the account uid as its key
    (slot 1), which is the key every uid-keyed record in that save already uses.
    Nothing is rewritten and nothing is lost. The load logs
    `[LFDebug:Persistence] save version N has no character slots: K account(s) load their character into slot 1`.
  - **Order.** The prefix gives every character the default key (slot 1 the
    uid, later slots their id) before the earlier payloads load; the
    `characters` payload, last in the list, confirms the saved keys. A saved key
    that differs from the default (a roster that lost its first character)
    re-applies progression (`LF_Progression.ReapplyStandings`). Wanted posters
    load whole and are pruned after the last payload
    (`LF_WantedReports.PruneCleared`): a poster stays while the character it
    names is wanted, whichever character the account plays.
  - **Proof.** `persist/character-slots` (two characters, version 24 and 23
    loads, a moved key) and the `e2e/pass*` pair: `tools\cli e2e` round-trips a
    two-character account, and `tools\cli e2e --legacy-save` writes the restart
    save at version 23 and loads it into slot 1.
- Managers expose `ExportAll()` / `ApplyAll(records)` / `GetOrCreate(id)`.
  Record classes are plain Managed: `LF_PlayerAccountRecord`,
  `LF_BankAccountRecord`, `LF_SurvivalStatsRecord` (each under the feature's
  `Persistence/` folder).
- **`LF_QuantityComponentSerializer`** (`Scripts/Game/Feature/Quantity/Persistence/`)
  writes the stack quantity (skipped when 1).
- Spawning: `LF_SpawnLogic : SCR_SpawnLogic`; `Prefabs/MP/Spawn/SpawnPoint_LIFE.et`
  is a vanilla `SCR_SpawnPoint`.

## Sections: one payload, one file, its own version (#2841)

Until #2841 the save version was the length of `RegisterPersistencePayloads`, so every new
payload changed the same lines (the last `Insert`, the last `else if` of the write and the
read, `WriteValue("version", N)`, `LF_TestSaveVersion.CURRENT`, the lock's `saveVersion`) and
claimed the same number: on 2026-11-18 six PRs wanted one version. The list is now frozen
and every new payload is a **section**.

**Format.** `version` 1 to `LEGACY_COUNT` (58) is the positional format, unchanged.
`SECTIONED_FORMAT` (1000) is: the prefix, all 58 legacy payloads positionally (exactly as a
version 58 save holds them), then a manifest (`sections`, the names in written order) and one
named object per section (`sec_<name>`, holding `v`, the section's own version, and its rows).
The engine's binary save context has object seeking and skippable objects on
(`SCR_PersistenceBinarySaveContext`), so a section the reader cannot read is skipped whole and
the next one still reads (`persist/save-sections`, JSON and binary).

**Adding a payload.**
1. `class LF_<Area>SavePayload : LF_SavePayload` in the feature's folder: `Name()` (a literal
   or a `static const string`, lowercase, digits and `_`; saved in every save, never renamed),
   `Version()` (from 1), `WriteSection` (`context.WriteValue("rows", rows)`), `ReadSection`
   (replacement, so a second load ends in the same state; false on a failed read),
   `OnAbsent()` (the save predates the section: seed what an older save implies) and, only when
   it must apply after another section, `Order()`. Nothing registers it: `LF_SaveSections` finds
   every subclass by reflection, sorted by `(Order(), Name())`, after every legacy payload.
2. `node tools/validation/validate-record-shapes.mjs --update` writes its lock,
   `tools/validation/record-shapes/<name>.json`.
3. Its own PERSISTENCE test: a round trip, a save without it
   (`SerializeStoreOmitting(persistence, ctx, {"<name>"})`), and the restart check under
   `#ifdef LF_E2E_LOAD_BOOT`, gated on `LF_E2E.RequiresSection("<name>")` (`SaveHasSection` for a branch) (`wt e2e` runs
   every PERSISTENCE test in both boots). Do not append to `LF_Test_E2E_SaveState`.
4. The observable contract goes in `docs/features/<area>.md`, not in this file's list.

Two such PRs share no line (`tools/validation/save-sections-merge-selftest.mjs` merges two in
a scratch repo; two legacy appends conflict there).

**Changing a section's shape.** Raise its `Version()`, read every older version in
`ReadSection`, run `--update`. The record-shapes check fails a locked section whose record
changed without the raise. A save whose section is newer than the build is not read.

**Size.** `perf/budget-128` (`tools\cli test --no-build --tier perf`) holds the save under 1000
bytes per player with the shared logs empty and prints `section-bytes-<name>` for every section
(the store minus the store written without it), so a budget miss names the section that grew. A
section that keeps a server-wide log capped whatever the player count (the Courier's facts and
back issues) is emptied for the per-player measure, like the ledger and incident log; its size is
bounded by its cap, not by the player count. A section that grows per player counts in the per-player figure.

**Loads.**

| Save | This build |
|---|---|
| positional, version 1 to 58 (v32, v55, the pre-move ref) | today's path; every section gets `OnAbsent()` |
| sectioned | the legacy payloads, then each section in the manifest |
| sectioned, with a section this build does not know (a newer build, a reverted PR) or at a newer section version | that section is skipped, the rest load, the load counts as damaged so autosave keeps the save on disk |
| sectioned, read by a build from before #2841 (a rollback) | `1000 > 58`: every legacy payload loads (same positions), "newer than this build", damaged, autosave pauses |
| a section fails to read | counted as a failed read (damaged); the sections after it still load |

A skipped section keeps every boot read-only until a build that reads it runs again (backups from
the newer build hold it too): the operator steps are in `docs/ops/game-updates.md` "When a load
goes wrong". Never delete a shipped section's class; keep it, or the lead decides to drop its data.
`tools\cli upgrade-page` lists sections added, removed and raised between two refs.

`LF_SaveStamp` records 1000 for a sectioned save, so a test gate
`BootSaveVersion() >= PayloadSinceVersion(<legacy payload>)` holds for it.
`validate-persistence-version.ps1` fails an `Insert` past the frozen 58 ("add an LF_SavePayload
section"); `validate-record-shapes.mjs` checks each section against its lock and fails a
duplicate name, a legacy name, or a lock whose section is gone.

## Record shapes: append only (#761)

A payload is an array of record objects written by reflection, so a record's
saved shape is its serialized fields in declaration order (base class first,
nested `LF_` records inline). The rule, adapted from Overthrow's
`OVT_PlayerManagerSerializer`: new data is only ever appended, and every older
save still loads.

- A shipped field is never removed, renamed, reordered or retyped. A retired
  field stays as padding (`LF_SurvivalStatsRecord.m_fHealth`).
- New data is a **sidecar payload**: a `[NonSerialized()]` field on the live
  record and a row class (`int m_iVersion` first) in a new section (#2841; before
  it, a payload appended to `RegisterPersistencePayloads` with a version bump), which
  an older save simply lacks (`orgranks` #750a, `joblevels` #749). One PR per reshape (D6).
- Before the persistent launch (#556) a serialized field may be appended to a
  record only with a save version bump and a read path for the older shape.
  After it, a shipped record takes no new serialized field at all.
- `tools/validation/validate-record-shapes.mjs` locks every record's fields in
  `tools/validation/record-shapes.json` and fails on a removed, renamed,
  reordered or retyped field, a dropped payload, or an append or new record
  without a bump. After a legal change (a bump with appends or a new payload)
  run `node tools/validation/validate-record-shapes.mjs --update` and commit
  the lock. At #556 set `"launched": true` in the lock.
- The audit of every record, its version and whether it is final for launch:
  [`docs/architecture/record-shape-audit.md`](architecture/record-shape-audit.md).
- **Record keys (#2799).** A record is keyed by the variable name passed to
  `context.Write`/`context.Read` in `LF_PersistenceComponentSerializer.c`, not by
  its payload name. A reused name makes two payloads share one key: #2656 first
  named its garage rows `slotRows`, already the characters payload's key, and
  every bought garage slot loaded as 0 (found in the #2795 review).
  `tools/validation/validate-record-var-names.mjs` fails a name used by two
  payloads (the account and bank prefix counts as one), or written or read other
  than once. Give each new payload its own variable name.
- **Character delete (future card).** Deleting a character must call
  `LF_GarageSlotStore.Forget(key)` (to be added with that card) and the `Forget`
  of every other per-character store, or the freed key keeps the old bought slots.

## Layer 2: orchestration (when a save happens)

Without this layer nothing asked for a save point, so a dedicated-server
restart could lose everything. `LF_PersistenceManagerComponent`
(`Scripts/Game/Persistence/`) is a server-side `ScriptComponent` on the game-mode
entity that drives two engine layers:

1. `SCR_PersistenceSystem` - server-only world system that tracks and
   serializes instances. Resolved via `GetScriptedInstance()`.
2. `SaveGameManager` - engine singleton that owns save points
   (create / list / load / delete).

Tuning lives in `[Attribute]`s on the component: `m_bEnableAutosave`
(default on) and `m_fAutosaveInterval` (default 600 s). A prefab override
tunes it per server.

- **Resolve and subscribe** (server only): resolve the persistence system at
  entity init and again on game start; subscribe to its `OnStateChanged` /
  `OnBeforeSave` / `OnAfterSave` and to the game mode's `OnGameStart` /
  `OnGameEnd`. Seed the has-save cache with an async `GetSaves()` scan.
- **Autosave**: one repeating `CallLater` timer. A tick is skipped (not
  queued) while a save or load is in flight. One `AUTO` slot per playthrough:
  the latest AUTO save of the current playthrough is overwritten, else one is
  created. The selection is `LF_SaveSelection` (pure, tested).
- **Manual save**: `SaveGame()` -> `RequestSavePoint(MANUAL)`. Result via
  `GetOnSaveFinished()` and `GetCompletedSaveCount()`.
- **Shutdown save is engine-owned.** The engine requests the SHUTDOWN save
  point itself on graceful exit. A manual request from `OnGameEnd` is rejected
  because the persistence system is already tearing down (the callback
  arrives false and nothing is written). The manager marks the session as
  ending, reports the engine's outcome through `OnAfterSave`, and logs an
  `LF_Debug.Error` if the session ends without a shutdown save.
- **Same-second saves (#5211)**: the engine stamps a save point in whole seconds and
  `-loadSessionSave` continues the newest by that stamp, so two saves of one playthrough in the
  same second (a manual or autosave, then the SHUTDOWN save) tied and a reload sometimes took the
  older one. On `SaveGameManager.OnSaveCreated` (every new save point, the engine's SHUTDOWN save
  and admin saves too) the manager deletes the other saves of that playthrough with the same
  stamp and a lower save point number (`LF_SaveSelection.FindTiedOlderSaves`), logging
  `deleting save point N ... shares second`. That covers mid-session ties only: after the
  SHUTDOWN save the engine runs no more async save callbacks before exit. So the closes we own
  (`LF_HostStop` for `host stop`, `LF_RestartClose` for scheduled restarts) wait until the second
  after the last save (`LF_SaveTie.StopMustWait`, log `stop waits one poll`). A close we do not
  own (a panel kill, Ctrl+C) can still tie. The engine still picks the save. No save format change.
- **Save cache**: `HasSaveGame()` / `IsSaveCacheSeeded()`, kept current by
  `OnAfterSave` (fires for engine-initiated saves too).
- **Load / continue**: `LoadLatestSave()` (engine transition into the save),
  `ReapplyLatestSaveData()` / `ReapplyEntitySaveData()` (idempotent live
  re-apply). Diagnostics: `GetLastLoadDiagnostic()` / `GetLastReapplyDiagnostic()`.
- **Wipe**: `WipeSave()` purges every save point of the mission.
- **Session-start check** (dedicated only): `CheckSessionContinued()` logs
  `LF_Debug.Error` ("started a NEW session while N save point(s) exist") when
  the session was not launched from a save and the mission has saves.

### Continuing after a restart (production launch)

A dedicated server continues its saved world only when launched with
`-loadSessionSave` (bare = latest save point of the scenario, or a save UUID
from that save's `meta-info.json`). This is the vanilla engine mechanism: the
save loads at launch, before the game starts, with no extra transition.

```
ArmaReforgerServer.exe -config <server.json> -loadSessionSave
```

Without the flag the engine starts a new playthrough even when saves exist; to
players that is a full wipe, and the next autosave makes the fresh session the
latest save. Script deliberately does not auto-load at game start:
`LoadLatestSave()` is a game-state transition that boots the world a second
time, drops connected players, and would hijack Workbench play and the test
server. A missing save under the flag is engine-handled and starts fresh; an
EL payload that fails to read logs a `Persistence` warning and leaves that
feature's live state untouched.

`tools\cli host start` passes the flag whenever the host profile has a save, and
`host stop` closes the server through `$profile:lf-host-stop` so the engine
writes the SHUTDOWN save (see `docs/playtest.md`).

## Owner persistence switches (#689)

`config.json` `persistence.keepCash`, `keepCarriedGear`, `keepSurvival`, `keepWanted`, `keepJail`
and `keepLicences` (all on by default; owner page `docs/owner/persistence-switches.md`) choose
which fields survive a restart. They do not change what is written: every payload is still saved
and read, so the format and the save version are unchanged and any save, old or new, loads under
any combination. After the last payload is read, `DeserializeStore` calls
`LF_PersistenceKeep.ApplyAfterLoad` (before `LF_WantedReports.PruneCleared`, so a cleared warrant's
posters go too), which resets each switched-off field in the live stores:

| Switch off | Reset |
|---|---|
| `keepCarriedGear` | `LF_StorageSnapshot.ClearSlot` on `carried` and `civilian_stash`: every carried snapshot and every duty-desk civilian stash; the body gets the starting loadout, and an officer saved on duty gets the civilian kit at clock-out. The `police_duty` / `medic_duty` kits stay, consistent with the armory book (#2547). `LF_ArmoryKits.ClearAllOutstanding` then clears every officer's outstanding serials, since the issued kits went with the carried gear, except a serial still in a kept snapshot (a kit stored in `police_duty`); the 2 h issue cooldown stays as saved (#2621) |
| `keepCash` | `LF_StorageSnapshot.StripPrefab(<slot>, cash slot)` on `carried`, `civilian_stash`, `police_duty` and `medic_duty` (only the duty slots when gear is off): cash stacks that hold nothing, and marked notes (#2850) from the same slots; later items' parent indexes are remapped (#2547) |
| `keepSurvival` | `LF_PersistenceComponent.ClearSurvivalStats()`: hunger and thirst start full |
| `keepWanted` | `LF_PlayerAccountManager.ClearAllCharactersWanted()`: every character of every account, republished |
| `keepJail` | `LF_Jail.ApplyAll([])`: every sentence, the #691 logout sentences included |
| `keepLicences` | `LF_Progression.ClearAllLicences()`: earned licences; starter ones come back at spawn |

The reset is idempotent (a second load of the same save resets the same fields to the same
defaults) and the switches are read at each load (`LF_PersistenceConfig.ResolveKeep`), so a change
applies at the next restart. A field turned off and on again before a save comes back; the first
save after an off-load writes the default. Each reset logs `[LFDebug:Persistence] keep<Field> off:
N ...`. Vehicles, the bank, organizations and the rest always persist; position, vehicle fuel,
damage and trunk are not saved, so they have no switch. Tests `persistence/switch-config` (LOGIC)
and `persistence/switches` (PERSISTENCE: every switch off twice, on again, a version 23 save; and
across the `wt e2e` restart, keepLicences off from the owner file).

## Gates, logging, fail-safes

- Every save path passes `PassesSaveGates()`: save manager present, saving
  allowed, persistence system active. Each rejection logs an `LF_Debug`
  message under the `Persistence` feature with a reason and degrades that one
  request.
- Logged transitions: autosave scheduled, tick skipped (busy), save point
  requested / created / failed, session end marked, load requested, re-apply
  accepted/rejected, wipe complete, system state change.
- No persistence system at game start (server): `LF_Debug.Error` (the systems
  config lacks the `SCR_PersistenceSystem` entry). Clients and editor worlds
  degrade to a no-op.
- A rejected save request logs and fires `GetOnSaveFinished()` with `false`.
- `OnGameEnd` raised twice (dedicated-server shutdown) is a no-op the second
  time.
- A load that lost a payload, or a continued save that never reached the store,
  marks the load damaged (`LF_PersistenceComponentSerializer.IsLoadDamaged()`) and logs
  `LF_Debug.Error`. The save on disk then stays the newest save point for `host restore` (#980):
  - **The load stops at the first failed read (#2489).** The store is read positionally, so every
    read after a failure can be misaligned, and one that happens to succeed would replace live state
    with what it misread. The payloads before the failure are applied; the rest are not read and keep
    their live state (`save load stopped at the first failed read: N later payload(s) not applied`).
    The steps after the payloads (persistence switches, wanted-report prune) still run: they only
    reset or drop state, never apply what was read (`persist/stop-after-failed-read`).
  - **Every save path refuses (#2489).** `PassesSaveGates` checks the damage first, so `SaveGame()`
    (manual and admin requests through the manager) and `AutoSave()`, timer or direct, log
    `save rejected: the save load was damaged` and fire `GetOnSaveFinished()` with `false`;
    `GetLastSaveRejection()` keeps the reason. Saves that go straight to the `SaveGameManager` (the
    Game Master save, the engine's SHUTDOWN save) are stopped by `SetSavingAllowed(false)`, which
    `SyncSavingWithLoadDamage` sets after the boot load (at `ACTIVE`), after an in-session re-apply
    (`ReapplyLatestSaveData`) and at `OnGameEnd` (`shutdown save refused`). A clean re-apply turns
    saving back on only when this component turned it off. A disconnect writes no save point here:
    it only updates the in-memory store, which reaches disk with the next save point, and that one is
    refused (`persist/save-refused-on-damage`).
- A save whose version is above the payload list's length was written by a newer build (a
  rollback, or a merge the main guard reverted after it saved). The known payloads load and the
  load counts as damaged, so no save drops the payloads this build cannot read
  (`persist/save-newer-version`). The serializer's own statics (`WasStoreLoaded`, the damage
  flag) reset at world end, so an in-process scenario restart checks its own store again
  (`persist/store-static-reset`).

## Save timing (#2945)

Every save logs two lines (`LF_SaveTiming`):

- `save timing: store N ms (name=ms ...)`: the LF store write (the account and bank prefix, every
  legacy payload, every section), naming at most 6 parts of 2 ms or more.
- `save timing: engine save AUTO N ms over F frame(s), longest frame L ms, LF store S ms`: the whole
  engine save from `OnBeforeSave` to `OnAfterSave`. A callqueue tick runs once a frame while the save
  is in flight, so `longest frame` is the hitch players feel. At the server's 30 fps cap, 34 ms is
  one normal frame.

Measured on the island (`session up --mission island`, 2 spawned players, 2026-11-18, PC1): the engine
spreads a save over 3 to 4 frames, 98 to 131 ms in total; the longest frame was 34 ms on every save
and the LF store took 2 to 11 ms of it. The 2.8 to 6 s frames #2934 recorded came with the server's
working set jumping from about 450 MB to 920 MB at each save on a box short of RAM: Windows had paged
the server's cold memory out, and the save, which walks that memory, faulted it back in from the
pagefile. Trimming the working set on a box with free RAM (soft faults) did not reproduce it
(longest frame 34 ms). A host with RAM to spare and no pagefile pressure does not show it. On a live
server, read the `longest frame` value. If it is over 500 ms, check the host's free RAM and swap
before the save code, then the `store` line's slowest parts.

## Rules (paid for by real bugs)

- A serializer that compiles but is not listed in the `.conf` is silently
  never called.
- Binary save contexts are positional: write order == read order. Version
  first; `if (version < 1)` skip.
- Load must be idempotent: it runs on a fresh load and when re-applying to a
  live session. `ApplyAll()` replaces cached state; the survival map is
  cleared before rebuild.
- `SelfSpawn` is the only mechanism that crosses a restart boundary for
  entities.
- The vanilla `Common.conf` we inherit saves every `Character_Base`
  character, `AIGroup` and `AIWaypoint`, and every plain vehicle and item.
  Anything a system spawns again at each boot must leave the world save, or
  a restart puts back a second copy (and a saved `AIGroup` VMEs on load:
  our game mode has no faction manager). NPCs and AI:
  `LF_WorldSaveHold.Hold`; session cars: `LF_VehicleWorldSave.Hold`; shelf
  copies: `LF_StoreShelfSave.Hold` (walker-group-restart, 2026-11-27).
- No console guards. `ESaveGameType` is a bitmask. `GetSaves()` is async.
- GUID-matched `.conf` overrides replace list entries: never write partial
  lists.
- Never persist `IEntity` or a session-local `EntityID`; persist a stable key
  and re-resolve on load.
- Manager singletons (`LF_ATMManager`, `LF_JobManager`,
  `LF_CharacterCreationManager`) are created only by `GetInstance()`. A
  constructor never registers itself and a destructor only clears its own
  registration. The game mode once did `new LF_ATMManager()` on the first
  connect, which replaced the bank cache the load had filled and wiped every
  balance.
- Carried inventory is a snapshot, not engine entity persistence. The player
  character is spawned fresh by `LF_SpawnLogic`, so the snapshot (keyed by
  character persistence id and slot name) is captured at each save point and on
  disconnect, and applied on spawn in place of the starter kit. Apply reconciles
  against what the entity already has, so it is idempotent. Death clears it.
- A field added to a persisted record class breaks every older positional save
  ("Record shapes: append only" above). The M3 record reshapes follow this as sidecar payloads: `docs/architecture/record-shape-vehicle.md`
  (#752a) and `docs/architecture/record-shape-held-ground.md` (#751).
  Per-item state (`LF_StorageItemRecord.m_iAmmo`) is `[NonSerialized()]` and
  travels in its own payload instead; `police/item-state` proves the carried
  record format did not change.
- Session-only registries must be rebuilt on load: saved plates are
  re-reserved in `LF_LicensePlateRegistry` by `LF_VehicleOwnership.ApplyAll`.
- Garage it to keep it: after a load, an owned vehicle that was not stored is
  not spawned; it is at the impound lot (`LF_VehicleOwnership.IsImpounded`,
  derived from "not stored and no live entity", so the save has no impound
  field). No key is spawned at load. The impound desk releases it for the
  configured cash fee and hands the owner a key bound to it.
- The whitelist file is outside this serializer; an unreadable file blocks
  `LF_WhitelistManager.Save()` so it is never overwritten.

## Tests and proof

- `save/autosave-selection` (LOGIC) drives `LF_SaveSelection` across bitmask
  and playthrough edge cases.
- `save/manager-wiring` (WORLD) checks the manager is on the game-mode entity
  and resolved the persistence system.
- `restart/*` (`LF_Test_RestartSafety.c`): bank cache survives the connect
  path (LOGIC), jail payload through the real serializer write and read
  (WORLD), street vehicle impounded at load with no key (WORLD), plates re-reserved on
  load (LOGIC), unreadable whitelist file is kept (LOGIC).
- `e2e/pass1-write-save` / `e2e/pass2-verify-load` (PERSISTENCE, two boots)
  also carry a jail sentence and a carried inventory (237 cash, 3 apples, a
  water bottle inside a backpack) across the real restart.
- `tools\cli wt e2e` proves the SHUTDOWN save, the save a real server
  writes when it stops (#830). Both boots run the suite's mission header
  (`Missions/EL_DebugTest.conf`, an `LF_MissionHeader` watching the stop
  file): on a bare world (`-server DebugWorld.ent`, no mission header) the
  engine enters `SHUTDOWN` but writes no SHUTDOWN save, so pass 2 used to load
  the manual save. Pass 1 (`LF_E2E_HOST_STOP`) ends through the host stop
  file, as `host stop` does, and fails unless its log shows `stop requested`,
  then `save completed (SHUTDOWN)`, then `feature statics reset`
  (`tools/test/e2e-shutdown.mjs`); `session ended without a shutdown save`
  fails it. `e2e/shutdown-save-loaded` opens a marker account only after the
  manual save finished, so pass 2 finds it (77 and its ledger line) only when
  it loaded the shutdown save and that save was written before the statics
  reset. Pass 2 keeps the profile, so pass 1's log folder (with its SUMMARY)
  is still in it: the harness skips every `logs_*` folder that existed before
  its launch, and `e2e` fails pass 2 unless a folder of its own boot holds a
  `session continued from a save point` line (#3569; before it, pass 2 could
  report green in about 1 s from the previous boot's SUMMARY).
- `persist/carried-roundtrip` (PERSISTENCE) and `persist/carried-death-no-dupe`
  (WORLD) drive the carried payload through the real serializer and the death rule.
- `persist/save-aliases` (WORLD): the alias file read through the pack-source seam, chains, the
  GUID match, a loop and a bad row refused, a missing prefab kept. `persist/held-missing-content`
  (WORLD): a capture holds missing items once, in their container, and an alias brings them back.
  `e2e/content-ids` (`tools\cli wt e2e <slug> --content-ids`, three boots): boot 1 saves 4 apples
  under a renamed id and a removed canteen; boot 2 loads the apples through the alias, logs and holds
  the canteen, captures again and stops (SHUTDOWN save); boot 3, with the canteen's content back
  (aliased to the water bottle), restores it inside the backpack.
- In-session round trips prove nothing; the restart is ground truth. `wt e2e`
  covers save -> host-stop shutdown -> boot -> load with two processes; a
  single `LF_Test` run cannot survive a game-state transition.

## Pre-move save gate (#327, decision D7 (a))

A move keeps each GUID and changes its path, so a save made before the pack move must still load
after it. That is a standing guarantee, not a one-off check of #323:

- **Pinned reference:** `PRE_MOVE_REF` in `tools/lib/pre-move-gate.mjs` is `502ebf39` (PR #1144),
  the last commit before the first move batch. It is a fixed commit, not "the previous release",
  so the guarantee does not slide forward with `main`. The playtest header (GUID `1054CC8646357708`)
  is the save key a real host has; it lives in the core at that commit and in the pack now.
- **Proof:** `tools\cli e2e --pre-move 502ebf39 --mission playtest`. Pass 1 checks out the ref (a
  clean tree is required; the checkout returns either way), boots core only, and ends through the
  host stop file so the engine writes the SHUTDOWN save. Pass 2 runs on the current tree with both
  addons and `-loadSessionSave latest`; `e2e/pass2-verify-load` asserts the marker values (cash, the
  carried inventory, the jail sentence, the card, the accounts) came back.
- **Gate:** `ci`, `wt gate` and `wt ship` run it as the `pre-move save` step when the diff touches
  persistence code (`Scripts/Game/Persistence/`, `*Persist*.c`, `*SaveAlias*.c`, `*SaveIds*.c`), any
  `Missions/` file, a `.gproj`, the pack/core boundary (`tools/lib/addons.mjs`,
  `validate-addon-boundary.mjs`) or the e2e harness. Other diffs skip it with one line. The trigger
  is `tools/validation/pre-move-gate-selftest.mjs`, offline.
- **Newer-than-ref assertions:** pass 2 compiles with `LF_E2E_PRE_MOVE`. An e2e assertion about state the ref build never wrote (a record, flag or owner file added after `PRE_MOVE_REF`) goes inside `#ifndef LF_E2E_PRE_MOVE`; without that the gate fails on the test, not on the save. Today: the rules quiz flag (`LF_Test_E2E_SaveState`), the switches reload boot (`LF_Test_PersistSwitchesRestart`) and the saved 03:00 clock (`LF_Test_DayCycleSave`, #1302).
- **A skipped seed is not a pass (#3630):** a restart proof that seeds in pass 1 and verifies in pass 2 behind `LF_E2E.RequiresSeed` skips quietly when the seed never ran, and a skip is green. `RESTART_PROOFS` in `tools/test/e2e-shutdown.mjs` lists each such test (today `LF_Test_CargoBedPersist`, the #3266 truck bed) with the one line its verify prints when it reached the end; a leg that holds the test fails in pass 2 without that line (`missingRestartProofs`, `e2e-shutdown-selftest`). Not asked on `--legacy-save` or `--pre-move`, whose saves predate the data. A seed that must not stand in a plain suite run goes behind `#ifdef LF_E2E_HOST_STOP` (pass 1 defines it).
- **A skipped seed is not a pass (#3630):** a restart proof that seeds in pass 1 and verifies in pass 2 behind `LF_E2E.RequiresSeed` skips quietly when the seed never ran, and a skip is green. `RESTART_PROOFS` in `tools/test/e2e-shutdown.mjs` lists each such test (today `LF_Test_CargoBedPersist`, the #3266 truck bed) with the one line its verify prints when it reached the end; a leg that holds the test fails in pass 2 without that line (`missingRestartProofs`, `e2e-shutdown-selftest`). Not asked on `--legacy-save` or `--pre-move`, whose saves predate the data. A seed that must not stand in a plain suite run goes behind `#ifdef LF_E2E_HOST_STOP` (pass 1 defines it).
- **Newer-than-ref payloads (#2812):** an assertion about a payload the ref build's save cannot hold (added to `RegisterPersistencePayloads` after the ref, or a `--legacy-save`) asks `LF_E2E` first (`Scripts/Game/Tests/LF_E2E.c`): `if (LF_E2E.RequiresPayload("<payload>"))` runs the check and logs `[LFDebug:E2E] e2e check skipped ...` otherwise; `LF_E2E.SaveHas("<payload>")` picks between a positive and an "older save" assertion; `LF_E2E.RequiresSeed(what, seeded)` covers data with no payload of its own. That helper is the only place that turns a payload name into a save version, so a change to how payload versions are counted (per-payload sections, #2841) touches it alone. `validate-e2e-payload-guard` fails a hand-rolled `BootSaveVersion()` against `PayloadSinceVersion()` compare, a guard naming an unregistered payload and an `Owner.VerifyE2E(` call with no guard (`tools/validation/e2e-payload-guard-selftest.mjs`). The main guard backs it up: a pre-move red that reproduces while the plain `e2e` passes gets a fix card and a PR comment, never a revert.
- **Not a save failure:** pass 2 logs `save load damaged: 34 payload(s) failed to read (save version 32 ...)` once, from `persist/save-build-stamp` loading a deliberately empty version 32 save. The real load is the `save loaded: version 32` line before `session continued from a save point`.
- **Failure reading:** a load that resolves a prefab by path instead of GUID shows as a missing
  marker value in `pass2-verify-load` or an `Unable to find` line in the second boot. Fix the loader
  to compare GUIDs (`LF_SaveIds`), never re-point the ref.
- **When the ref may change:** never to hide a failure. Only if a later save-format break makes the
  old save unreadable by design (record that in "Save reset" above), then pin the newest commit
  that is still readable and say why in the PR.

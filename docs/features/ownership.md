# Ownership

### `LF_OrganizationManager` — `Feature/Organizations/` (verified 2026-10-11; ledger and invites 2026-11-08)
- ✅ A character founds one organization. The id comes from `PersistenceIdUtils`,
  never an entity id. The founder invites and kicks. A member can leave. The
  founder cannot leave or be kicked. A second membership is refused.
- ✅ The shared fund is a balance keyed by organization id, the same shape as
  `LF_BankAccount`. Deposit credits it. Withdraw requires the withdraw rank and
  takes the whole amount or nothing. Buying an upgrade (extra storage,
  processing slot, parked vehicle) debits the configured price in one step or
  leaves the fund and the flag untouched. The price and the new flag are logged.
- ✅ Cash moves only as MoneyStack through `LF_OrganizationPlayer`. A short
  removal is returned to the character. A short payout puts the fund back. The
  personal ATM balance is not read or written. The desk is
  `Roadmap_Org_Desk` on `Street_Org.layer` at `288.9 0 255.7` (org registry porch), using
  `{6B7B7CCC74AACA67}Prefabs/Props/Furniture/Desk_01_short.et`.
  The desk mesh origin is its back-right corner (bounds x -1.70..0, y 0..0.907, z 0..0.747), so the top is at y 0.907 and the props sit at x 287.6..288.6 (`Roadmap_Org_Desk_Phone/Files/Notebooks/Clock`, `_Chair`).
- ✅ (2026-11-08, M1-17) The desk opens the registry ledger `LF_OrgLedger`, a
  1989 ledger page on the UI kit (the old `OrganizationMenu.layout` is gone).
  No organization: name field and "Sign and pay $250"; the fee
  (`LF_OrgRules.FOUNDING_FEE`) leaves carried MoneyStack and comes back if the
  registration is refused. Names: 3 to 32 letters, digits, spaces, `- ' & .`,
  unique ignoring case and outer spaces (`LF_OrganizationManager.IsNameTaken`).
  A member's page: name, rank, fund with deposit (and withdraw for the rank
  that may), the processing upgrade, the alley yard lease
  (`LF_OrgHideoutLease`, free, founder takes it), the member list (offline
  members by their record name), and Leave (not for the founder). Found,
  deposit, withdraw, buy, lease, and leave are refused unless an
  `LF_OrganizationDeskAction` stands within `LF_OrganizationPlayer.DESK_RANGE`
  (5 m) (`#EL-Org_TooFar`; test `security/service-range`). The page closes at
  4 m from the desk, on death, and on MenuBack. Sounds: page turn on open,
  pencil on Sign, map close on close. LOGIC `org/registry`, `org/invite-role`.
- ✅ (2026-11-08, M1-17) Invite and remove are face to face, in the `org_invite`
  slot of the player interaction menu (`LF_OrgInviteRole`, registered in
  `LF_GameModeRoleplay.OnGameStart`). A leader facing someone with no
  organization sees "Invite to <org>" (offer, `Gesture_Point`); the invitee
  facing that leader sees "Join <org>" and joins with one press (raised hand,
  hand-over sound); a leader facing a member sees "Remove from <org>"; nobody
  can remove the founder. An offer is session state (`LF_OrgInvites`, not
  saved) and lapses after 2 minutes. The offer side reads the organization
  replicated on each character (`LF_OrgReplication`: id, name, rights bits,
  held offer; RplProps written on spawn, on change, and every 10 s); the
  server decides from the registry. Two-client proof:
  `node agent-box/session.mjs org [--shot]`.
- ✅ (2026-11-23, GA-C5 #4214) Decline sits beside Join on the action list: slot `org_decline`
  (`LF_OrgDeclineRole`, `Feature/Organizations/LF_OrgInviteActions.c`), shown exactly when
  `org_invite` reads Join. `LF_OrgInvites.Decline` drops only the offer of the one faced (a
  wrong inviter or a lapsed offer is refused and logged); both players get a toast and the
  invitee's offer copy clears. All four entries (invite, join, decline, remove) are
  `LF_PlayerRoleAction` rows in the character's vanilla action list. LOGIC `org/invite-actions`.
- ✅ (2026-11-12, #750a) Ranks are a ladder with a rights bitmask
  (`LF_OrgRights`; bit = `LF_EOrganizationPermission`: withdraw, invite, kick,
  buy upgrade, manage ranks, use stash, and the reserved declare war, manage
  territory, spend fund). A new organization gets founder (every right), officer
  (invite, kick, declare war since #2769, stash) and member (stash); an invite joins on the bottom rung.
  Face to face, a member with manage ranks sees "Promote in <org>" on a member
  whose next rung up is still below them and "Demote in <org>" on one who has a
  rung below (`org_promote` / `org_demote` slots, `LF_OrgRankRole`); nobody
  reaches their own rung or the founder's. Kick also needs the actor to outrank
  the target, so an officer removes members but not another officer. Every move
  is re-checked on the server (`LF_OrganizationManager.Promote/Demote/Kick`) and
  logged with the new rights. The ledger shows the rank's own name. The view
  replicates the ladder position. LOGIC `org/rights`.
- ✅ `ExportAll` / `ApplyAll` replace the cache, so a second apply does not
  compound the fund. The game-mode serializer writes these records at version 2,
  after survival. A version 1 save has no organization payload and does not
  clear a live fund. Version 3 appends hideout ownership after these records.
  Version 4 appends owned vehicles after the hideout records. Version 5 appends
  serving jail sentences after the vehicles.
- ✅ (2026-11-12, #750a) Save version 27 appends `orgranks`: each rank's whole
  rights mask and ladder order, keyed by organization id and rank id. The
  `organizations` record layout is unchanged (its rank still saves four bools,
  bits 0-3 of the mask); the record version is 2. A version 26 or older save has
  record version 1: load turns the bools into masks (founder every right, any
  other rank its bools plus the stash), adds the officer rung, and keeps every
  member on their rank. PERSISTENCE `org/rights-persist`; `wt e2e` carries a
  founder, a promoted officer and a member across the restart.

- ✅ **World-end reset** (2026-11-17 property review): `LF_OrganizationManager_StaticResetHook` drops the
  singleton, so a world loaded after another in one process no longer keeps the last world's
  organizations, members and funds (checked by `map/org-marks-character-id`).

- 🧪 (2026-11-22, #4213, gangs C2) **Gang flag, stored and saved.** Each organization flies one of
  20 preset flags, numbered 1 to 20 (`LF_OrgFlags`, `Feature/Organizations/LF_OrgFlag.c`); 0 is no
  flag. `LF_OrgFlags.Set` (server, a registered organization, 1 to 20) picks it; `FlagOf` reads it.
  A side table keyed by organization id, so the positional `orgs` record does not move. Saved in the
  `orgflags` section (`LF_OrgFlagSavePayload`, one `LF_OrgFlagRow` per organization). After every
  load each organization flies a flag: one with no row takes the first free flag (the lowest no
  other registered organization holds), in organization id order, so a second load gives the same
  flags. A save from before the section (`OnAbsent`) keeps the live flags (none on a boot) and gives
  the rest the first free flag. With all 20 held, a new one shares flag 1 (warning). Nothing here
  refuses two organizations the same flag: the choosing rule (decision N21, the flag wall) decides.
  A row whose organization is not on the register is kept and counts for nothing. Nothing
  replicates yet. PERSISTENCE `org/flag-save`; `wt e2e` carries the e2e organization's flag 13.
- 🧪 (2026-11-23, #4220, gangs C3, decision N21) **Flag lock.** `LF_OrgFlagRules`
  (`Feature/Organizations/LF_OrgFlagRules.c`): the first gang keeps its flag. `Pick` (server) refuses a
  flag another organization holds while one of that holder's members is online; the holder offline,
  the pick goes through and both fly the flag. `CanPick` is the same check without the write, for the
  flag wall's "Taken by X (online)" line. When two organizations fly one flag and both have a member
  online, `FliesPlainCloth` is true for the later one: its poles fly a plain cloth in the flag's
  colour (the pole reads it; nothing renders yet). "Online" is a list of character ids (`PickLive` and
  `FliesPlainClothLive` read the live players). "Later" is the claim order of `Pick` in this session;
  an organization with no claim yet counts as earlier, and a tie ranks by organization id, so after a
  restart a pair sharing a flag ranks by id until someone picks again (the order is not saved).
  Re-picking its own flag changes nothing. LOGIC `org/flag-lock`.
- 🧪 (2026-11-23, #4449, gangs C4) **Flag wall.** `LF_OrgFlagWall` (`Feature/Organizations/LF_OrgFlagWall.c`,
  `LF_OrgFlagWallAction.c`, prefab `Prefabs/Organizations/LF_OrgFlagWall.et`): the wall is the menu, no
  window. It stands the 20 sample flags (each screen, never a dedicated server) and carries 20 actions,
  one per flag, "Fly the <name> flag". The action shows to a leader (the right to manage ranks, so the
  founder) and the server checks again: `Pick` returns `PICKED`, `KEPT` (own flag), `NO_ORG`,
  `NOT_LEADER`, `BAD_FLAG` or `HELD` (the holder named in the toast), reusing `LF_OrgFlagRules`
  and `LF_OrgFlags`. Samples come from prefab slots `gang_flag_01` to `gang_flag_20`, whose rows the pack
  writes (`LF_PrefabSlots_Everon1989.conf`); the core slot file lists none, so `LF_OrgFlagWall.SamplePrefab`
  reads the layered slot config itself, and the gang-pole card reuses it. Flag names are neutral core
  strings `LF-OrgFlag_Name_01..20` that the pack overrides with the real names. Placed in a grid cell
  (`flag-wall`); the Saint-Philippe registry placement is below (#4457 follow-up). WORLD `org/flag-wall-actions`, pack
  `everon/flag-wall-slots`.
- 🧪 (2026-11-23, #4457, gangs C14) **Registrar voice.** The pack's registrar, Gaspard Perrin (`LF_Npc_Townsfolk_Registrar.et`,
  dialogue `registrar`, ElevenLabs, six lines), talks like any dialogue NPC: the founding line "Name, flag, and two hundred
  fifty dollars." and how flags work. After a pick at the flag wall `LF_OrgFlagWall.PickBy` finds the registrar within 25 m
  and `LF_Dialogue.Announce`s his `for_key` line for the toast key: `PICKED` says "That is your flag", `HELD` ("another crew
  flies it") says "That one is taken". Other results stay toast-only; no registrar near logs `[LFDebug:OrgFlagWall]` and the
  toast stands alone. The voice manifest is `tools/assets/dialogue/registrar/elevenlabs.json`. Pack `everon/registrar`.
- 🧪 (2026-11-24, #4457 follow-up) **Registry placement.** The org slot of Saint-Philippe (`tools/town/kits/org.json`, cabin b49)
  now holds the registrar (`Fit_saint_philippe_org_registrar`, an `LF_NpcBaseEntity` standing behind the chair, facing the desk) and the
  flag wall (`Fit_saint_philippe_org_flag_wall`, on the open ground against the cabin's south wall; its twenty samples fill
  the grass in front of it). The wall board is about 2.5 m from the registrar and its farthest sample under 8 m, inside the 25 m a pick is voiced from. His Talk
  context is 2.4 m (counter staff, `validate-action-reach`) so the prompt shows across the desk. Session proof
  `agent-box/session.mjs registrar-proof` (talk line `[LFDebug:Dialogue] player 1 talks to 'registrar'`, then the pick logs
  `'registrar' says 'picked'` and the client plays `registrar/picked`).

### Houses — `Feature/Houses/`
- ✅ **Init runs** (2026-11-17 property review, WORLD `houses/identifier-init`): `LF_HouseManagerComponent`
  and an editor-bound `LF_KeyComponent` now set the INIT event mask, as `LF_LockComponent` and
  `LF_VehicleKeyComponent` do. Before, a building never got its identifier or synced its doors, and
  an editor-bound house key (`HouseKey_Matching_Debug`) stayed unbound.
- ✅ **A keyed open keeps the lock** (#2410, WORLD `houses/keyed-open-keeps-lock`): the owner and a
  key holder pass a locked house door and the door stays locked, so a stranger after them is still
  refused. The server decides in `SCR_DoorUserAction.CanBePerformedScript` (`LF_LockComponent.UserMayEnter`);
  the owner's character key is replicated on the door so a client's prompt matches. Only
  `LF_HouseManagerComponent.SetHouseLocked` changes a house's lock, and it re-syncs a door a breach or a
  lockpick opened. A door left open now closes itself (#2472).
- ✅ **Lock and unlock at the door** (#2471, WORLD `houses/lock-action`): `LF_HouseLockAction` on
  `EL_Door_Base.et` offers `#LF-HouseLock_Lock` / `#LF-HouseLock_Unlock` to the owner and to a carried
  key holder (`LF_LockComponent.UserMayEnter`); a stranger does not see it. The server re-checks and
  refuses a forged request with `[LFDebug:Houses]`, then flips the house through
  `LF_HouseManagerComponent.SetHouseLocked` (saved, mirrored on every door). Not offered on a hideout
  door, on a door with no house manager, or while Houses is off.
- ✅ **A locked house door left open can be closed and closes itself** (#2472, WORLD `houses/door-auto-close`):
  on a locked house anyone may close an open door, only the owner or a key holder opens it (the server
  re-checks in `PerformAction`), and the server closes a door left open after `LF_HouseDoorClose` delay
  (the owner's `houses.doorCloseDelaySeconds`, default 20 s, 0 turns it off, over 600 clamps to 600 with a warning;
  `/configreload` applies it to the next door that opens, #2505, WORLD `houses/door-delay-config`). An unlocked house's door and a
  hideout door are untouched; the lock never changes.
- ✅ **Lock state, owner and carried keys survive a restart** (#2410, PERSISTENCE `houses/registry-persist`,
  `houses/carried-key-persist`, `wt e2e`): `LF_Houses` keeps one row per house with a stable identifier
  (the editor identifier, or `BindIdentifier`) in the `houses` payload (save version 46); a carried house
  key keeps the house it opens in the `itemkeys` payload (version 47). A house with no editor identifier
  gets a per-boot id and is not saved (logged). Nothing assigns an owner in play yet (purchase flow).
- ✅ **Every house and car key shows its own name on every client** (#2470, WORLD `houses/key-item-name`):
  `LF_KeyItemUIInfo` (an `SCR_InventoryUIInfo` on `HouseKeyItem.et` and `VehicleKey.et`, so `LF_PoliceCarKey.et` too)
  builds "House Key [id]" / "Vehicle Key [id]" per item from the replicated identifier (`#LF-ItemName_HouseKeyOf`,
  `#LF-ItemName_VehicleKeyOf`); nothing writes the shared prefab `UIInfo` any more. A late joiner gets the identifier with
  the item. An unbound key shows the plain prefab name. No save change.
- 🟡 **A house key names its house** (#5335, WORLD `houses/key-item-name`, pack `everon/home-prices`): the key shows "House Key
  [name]" where name is `LF_PropertyHouseDef.m_sDisplayName` from the property catalogue (`LF_PropertyConfig.HouseDisplayName`),
  and the house identifier when the catalogue gives no name. The core names no house; the Saint-Philippe homes are named in the
  pack overlay (street or landmark style, US English, e.g. "Old Hall Lane Cottage"). The catalogue loads from the client's own
  addons (the same read the sale sign's Buy label uses), so the name resolves on every client. No save change.
- 🟡 **A house key can be held and passed with "Give item"** (#5314, WORLD `houses/key-give`): `HouseKeyItem.et`
  holds the key in the MX991 fist pose the lockpick uses; the old gauze graph with `m_eAnimVariable LF_ITEM` had no
  pose, so the take-in-hand never finished and "Give item" never saw a key. The receiver is a key holder of the
  house at once and the giver is not (the identifier is an `RplProp` on the key). The key's name still reads
  "House Key [id]": a house display name needs a catalogue field (follow-up). The hand-to-hand give between two
  players is proven by `node agent-box/session.mjs house-keys` (#5318): the give itself was refused by the inventory until
  `MoveItemToCharacter` split the move (see core.md "Give item"). Open: the proof's stranger-refused steps stay red on
  `sp-b01`, whose building an open place's marker keeps open (`LF_BuildingLocks` kept-open), so no door of it is held
  shut (harness `LockDoor_<marker>` finds the marker's building doors and logs `kept open`).
- 🟡 **A car key can be held and passed with "Give item"** (#5337, WORLD `vehicles/key-give`): `VehicleKey.et` (and
  `LF_PoliceCarKey.et` through it) had the same gauze graph with `m_eAnimVariable LF_ITEM` and now holds the key in the
  MX991 fist pose like the lockpick and the house key. The receiver is a car key holder at once and the giver is not
  (the identifier is an `RplProp` on the key). The hand-to-hand give between two players is a manual step.

### `LF_Hideout` — `Feature/Hideouts/` (verified 2026-10-11)
- ✅ One building owned by one organization. Members unlock
  `Roadmap_Hideout_Door` at `213 0 120`. A non-member is refused and the
  refusal is logged. The door is `EL_Door_Base` with the inherited
  `LF_LockComponent`. The organization id is written onto that lock. The door
  does not call `LF_Breach` and does not add a second `ActionsManagerComponent`.
- ✅ (2026-11-08, M1-17) An organization takes the yard (the door marked `m_bOrganizationHideout`, id `Roadmap_Hideout`, found through `LF_Places`;
  gate `302.4 0 288` since M1-25) with "Take the lease" on the registry ledger; taking it locks the gate.
  The gate prompt on a client compares the organization replicated on the
  character with the owner on the lock and shows `#EL-Hideout_NotMember` to a
  non-member; the server still decides from the registry.
- ✅ `Roadmap_Hideout_Machine` at `216 0 120` uses the existing
  `LF_ProcessAction` on `ItemProcessor_Base`. It runs only when the player's
  organization owns the hideout and has the processing upgrade. Otherwise it
  refuses and logs. The recipe turns one cabbage into one RowanBerries stack,
  the configured contraband prefab. A chain machine with no hideout component
  still reads `ResourceChains.conf`.
- ✅ **Hideout stash holds items** (2026-11-08, M1-15, tests `hideout/stash`,
  `hideout/stash-save`, and `e2e/pass2-verify-load` across a real two-boot
  restart). `Roadmap_Hideout_Stash` (now at `312 0 296` in the village) is an instance of the reusable
  prefab `Prefabs/Props/Hideouts/LF_HideoutStash.et` (the base-game
  `Chest_01.xob` chest, a crate was too small to notice): a real container (`LF_HideoutStashStorageComponent`,
  200 kg) whose items are entities. Open storage asks the server
  (`SCR_PlayerController.LF_RequestOpenStash`); a member of the organization that
  owns the hideout (`m_sHideoutId` on `LF_HideoutStashStorageManagerComponent`)
  gets the inventory, anyone else hears a refusal sound and gets the
  `#LF-HideoutStash_NotMember` toast, and the refusal is logged
  (`stash refused: not a member`). The server also refuses a non-member moving an
  item out (`HandleAccessValidation`) or in (`CanStoreItem`). `CanStoreItem` has no
  instigator, so it only takes an item from a living member's own inventory, the stash
  itself or a server spawn (restore, `AddAmount` seeding, a stack split, all inside
  `LF_ServerInsertScope`); an item in a vehicle, crate or body, or lying on the ground, is
  refused even for a member, who carries it first (#2574, #2584, WORLD `hideout/stash-put-carrier`;
  log `stash <id> refused <prefab> from the ground`). Membership and the
  rank's stash right (`USE_STASH`) are the key: an open or breached door does not open the stash.
- 🧪 **The server-insert bypass is per item** (#2835, WORLD `inventory/server-insert-scope-aborted`):
  `LF_ServerInsertScope.Begin(item)` opens the bypass for that one item only, and the stash and the
  locked-car gate ask `IsOpenFor(item)`. A script error between `Begin` and `End` cannot leave a locked
  car or a stash open to other items, and the frame-end sweep closes what it left open (log
  `server insert scope left open for <n> item(s) by an aborted insert; closed`).
- ✅ Stash contents survive a restart through `LF_PersistentStorageComponent`
  keyed `hideout:Roadmap_Hideout` (not an entity id), so the stash keeps its
  items wherever the layer places it. See the placed-storage row under Carried
  inventory.
- 🧪 **One members' stash per hideout** (#5296, HO-3; WORLD `hideout/stash-rights`, PERSISTENCE
  `hideout/stash-rights-restart` in `wt e2e`). Each stash saves under its own `hideout:<id>` key, so two
  hideouts of one gang, or of two gangs, never share or swap contents. A member whose rank has `USE_STASH`
  opens every stash of the gang's hideouts; a prospect is refused at each with the prospect words
  (`#LF-OrgProspect_Refused`), a stranger with `#LF-HideoutStash_NotMember`. When a lease ends (given up,
  lapsed, captured away, gang emptied) `LF_HideoutStashRights` empties that hideout's stash, stores the empty
  contents so a restart does not bring them back, and logs `stash emptied hideout=<id> org=<org> stashes=<n>
  lost=<items> reason=lease ended`; the next holder starts empty. A stash spawned at runtime takes its
  hideout with `LF_HideoutStashStorageManagerComponent.SetHideoutId` and its key with `AssignKey`.
- 🧪 **A stash with no hideout id belongs to the door beside it** (#5528; WORLD `hideouts/stash-binds-door`). A
  placed stash whose layer row sets no `m_sHideoutId` binds to the nearest hideout base door within
  `DOOR_REACH_M` (30 m), else the organization hideout as before. Until then every island stash (bunker, farm
  compound, still barn) fell back to the map's primary hideout, so the gang leasing the still barn or the farm
  could not open its own stash, the bunker's gang could open all three, and a bunker release emptied all three.
  `FindOwnedStash(characterId)` (the harness `stash` tool and the `stash=` keeps token) returns the stash that
  character may use first. Contents were never mixed: each stash saves under its own entity name.
- 🧪 **Perk: big stash** (#5298, HO-4; WORLD `hideouts/stash-size`). A stash holds `LF_HideoutStashSize.BASE_ITEMS`
  (40) items, a stack of cash or any LF stackable counting once; the stash of a hideout whose door perk is
  `BIG_STASH` (the bunker, read from `LF_HideoutRegistry.PerkOf`) holds `BIG_FACTOR` (3) times that, 120. Every
  other perk, and a site no door marks, keeps 40. The map maker sets the perk on the door and nothing else. The
  rule is a `modded LF_HideoutStashStorageComponent.CanStoreItem` after the member and carrier checks; an item
  past the count is refused with `stash <id> refused <prefab>: it holds <n> of <cap> items`. The prefab's own
  volume and weight limits still apply. The two numbers are constants, not yet owner config rows
  (`LF_OrgConfig` is outside the HO-4 card). The cap refuses only new items: a restore
  (`LF_StorageSnapshot.IsApplying`) brings back every saved item even past the cap (a perk taken off the door, a
  save from before the cap), and the stash then refuses the next item until it is under its count again
  (WORLD `hideouts/stash-size-restore`).
- ✅ `ExportAll` / `ApplyAll` put the organization id and the lock flag back,
  and a second apply does not change them. The game-mode serializer writes
  these records at version 3. A version 2 save has no hideout payload and does
  not clear a live hideout. Player strings: `#EL-Hideout_NotMember`,
  `#EL-Hideout_NoUpgrade`, `#EL-Hideout_Process`, `#LF-HideoutStash_Name`,
  `#LF-HideoutStash_Desc`, `#LF-HideoutStash_Title`, `#LF-HideoutStash_NotMember`.

- ✅ **Organisations review fixes (2026-11-17, `docs/reviews/2026-11-17-orgs.md`).** The seven ledger
  requests and the ledger reply now have a listen-host path (#2525): the host's own ask calls its
  handler and the reply is applied directly when the server owns the character. The ledger no longer
  sells extra storage or the parked vehicle (`LF_OrganizationManager.IsUpgradeWired`): nothing reads
  those flags, so a crafted request burned the fund for nothing. A deposit that would pass the fund's
  int ceiling is refused (the cash goes back). The stash checks the rank's `USE_STASH` right, which
  the rank config could already take off. A hideout gate saved open queues the relock sweep on load,
  so a restart no longer leaves it open for anyone. Tests `organization/upgrade-unwired`,
  `organization/fund-overflow`, `hideout/stash-right`, `hideout/load-relock` (LOGIC). The lease that
  never ends is #2533.

### `LF_PropertyConfig` — `Feature/Property/` (config only, #2647, slice P2 of #747)
- ✅ One config, `Configs/Property/LF_Property.conf`, describes the plot catalogue (id, tier id, price), the house
  tiers and what each build stage needs. A tier has four stages in order (excavation: work only; foundation:
  gravel and cement bags; walls and roof: planks and bricks; doors and windows: planks and a door), each with
  work units and a list of prefab and count requirements, plus `m_aShellPrefabs` (the vanilla prefab shown after
  each stage). `m_iRentIntervalHours` and `m_iGraceHours` are 0 = owned outright (no rent in M8 wave 1). The core
  ships generic example plots; 1989 plots and prices are the pack's (#808). Nothing reads it in play yet.
  Getters (`PlotPrice`, `StageCount`, `StageWork`, `RequirementCount`, `Requirement`, `ShellPrefab`, ...) return
  0, empty or null for an unknown id; a missing config logs `LF_Debug.Error("Property", ...)` and degrades to the
  same defaults. Test `property/config` (LOGIC).
- ✅ **A plot key equal to a house identifier is refused** (#2783, merged, in-dev). `LF_Properties` keys houses and
  plots in one table and a house wins, so such a plot would sell the house at the plot price. At config load
  `LF_PropertyConfig.RefuseHouseCollisions` drops every plot whose key is a known house (`LF_Houses`), and a house that
  registers later drops the loaded plot (`RefuseHouseId`, called from `LF_Houses.Register`); each logs
  `[LFDebug:Property]` at Error naming the key, and the house and the other plots are untouched. The validate check
  `validate-plot-house-ids` fails a PR whose core or pack `Configs/Property` conf names a plot like a house
  identifier set on an `LF_HouseManagerComponent` or a door `LF_LockComponent` in a layer or prefab. Test
  `property/plot-house-collision` (LOGIC).
- ✅ **Ledger asks are rate-limited; the test sign only leaves its own org** (#2536, review items 30 and 31 of #2415,
  merged, in-dev). View, Deposit, Withdraw, Leave and Lease now go through `LF_OrgLedgerGate` (`LF_OrganizationCharacter.c`)
  on the existing `PURCHASE` bucket, the same as founding and upgrades (View walks every member, so a spammed ask cost
  a pass over the whole roster). The first refusal in a window logs `[LFDebug:RateLimit]` and toasts; a refused ask
  returns no page. The dev-gated test sign's Leave refuses with `OTHER_ORG` (`#LF-TestOrgSign_OtherOrg`) unless the
  player's org is the sign's own "Test Organisation", so it can never strip a real org of its founder. Test
  `organizations/ledger-rate` (LOGIC).
- 🧪 **A hideout lease ends with its organisation's last member** (#2571, part of #2533, merged, in-dev):
  when the last member leaves or is kicked (`LF_OrganizationManager.Leave`, `LeaveDirect`, `Kick`) the
  organisation publishes `LF_OnOrganizationEmptied` (`Feature/Organizations/LF_OrganizationsEvents.c`)
  and `LF_Hideout` releases every site it leases (`ReleaseAllOf`, logged
  `[LFDebug:Hideout] released hideout=… reason=organization emptied: …`). There is no disband verb
  (#2415), so this is the disband; the organisation record stays on the register. `PushLock` now writes
  the lock's house identifier on every push, empty included: a released door reads *Unowned* to everyone
  (`LF_HideoutDoorRules.View`), former members no longer see *Open*, and an empty id matches no house in
  `LF_HouseLockAction`. The `org_base` place goes with the lease and another organisation can lease the
  site. Test `hideout/lease-empty-org` (WORLD).
- 🧪 **A hideout lease lapses after 14 real days with no member online** (#2573, part of #2533, merged, in-dev):
  each lease keeps the last time (unix seconds) a member of its organisation was connected, saved in the
  `leaseidle` payload (save version 50). A server sweep every 5 minutes (`LF_Hideout.SweepIdle`) restarts
  the clock of a lease whose organisation has a member connected (the site does not have to be visited) and
  releases a lease idle longer than `LF_OrgConfig.HideoutLeaseIdleDays()` (owner key
  `organizations.hideoutLeaseIdleDays`, default 14, 0 = never), logged
  `[LFDebug:Hideout] released hideout=… org=… reason=idle N days`; the release frees the site like the
  emptied-organisation release. An old save seeds the clock at the first load, and a saved clock already past
  the limit at load (the server was down) gets one more day. Test `persist/hideout-lease-idle` (PERSISTENCE).
- 🧪 **A base hideout lease costs rent from the gang fund** (#5293, HO-2 of #5214, merged, in-dev):
  `LF_OrgHideoutLease.Lease` (desk and lease board alike) takes the first day's rent from the fund at once
  (`LF_OrgConfig.HideoutRentPerDay()`, owner key `organizations.hideoutRentPerDay`, default 300, 0 = free); a
  fund short of it is refused and a lease refused after the charge gives it back. A server sweep every
  5 minutes (`LF_HideoutRent.Sweep`, `LF_HideoutLeaseBoardRent.c`) takes the next day once the paid time runs
  out (`[LFDebug:HideoutRent] rent paid ...`); a day the fund cannot pay is owed (since #5408, below), and
  `HideoutRentUnpaidDays()` days owed (`organizations.hideoutRentUnpaidDays`, default 2, 0 = never)
  release the hideout through `LF_Hideout.Release(id, "rent")`, so `LF_OnHideoutReleased` carries reason
  `rent`. One day at most is charged a pass, and days the server was down are not charged afterwards.
  Captured sites pay no rent. The paid-until time and unpaid days are the `hideout_rent` save section; a save
  from before it starts every base lease paying a day after the load. The **lease board**
  (`LF_HideoutLeaseBoardComponent` naming its hideout id, `LF_HideoutLeaseBoard.c`) has three action rows:
  **Lease for $300 a day**, **Give up the lease** and **Read the lease**. Tests
  `hideouts/lease-board-rent` (LOGIC) and `hideouts/lease-board-rent-save` (PERSISTENCE, restart via `wt e2e`).
- 🧪 **The lease board in the world, the lease paper, and unpaid rent as debt** (#5408, follow-up of #5293,
  merged, in-dev): the pack prefab `Prefabs/Props/Crime/LF_HideoutLeaseBoard.et` (the cork notice board,
  `RplComponent`, sign face `hideout_lease` "Lease", the three rows; a layer entry sets
  `LF_HideoutLeaseBoardComponent.m_sHideoutId`). It hangs in grid cell `slice-5408` (pack grid world, id
  `grid_lease_board`); HO-11 (#5307) and HO-12 (#5310) hang it on each hideout's lease-board wall from the
  dossiers. **Read the lease** opens the lease paper full screen (`LF_HideoutLeasePaper`,
  `LF_HideoutLeaseBoardPaper.c`, sent over `SCR_PlayerController.LF_SendLeasePaper`): the place, the holder,
  hours paid, rent owed and the terms; it spends the board-read rate limit, not the purchase bucket.
  **Give up the lease** asks first (toast) and ends the lease only on a second press within 10 s
  (`LF_HideoutLeaseBoard.ConfirmGiveUp`). Unpaid rent is a debt: each due sweep owes today's day plus the
  days owed and takes as many whole days as the fund holds, oldest first (`rent paid ... days=N` /
  `rent unpaid ... owed=N of M days`), so emptying the fund before every other sweep no longer halves the
  rent; two days owed still release the hideout. Days still owed when a lease ends (rent eviction, given
  up, captured) stay with the gang in a saved `debt|<orgId>` row of the `hideout_rent` section; its next lease
  costs the first day plus those days (`LF_HideoutRent.LeaseCost`) and settles them, so an eviction cannot
  be followed by a one-day re-lease. Every charge, short day and eviction toasts the online
  members (`LF_HideoutRentNotices`, `#LF-HideoutRent_*`) and repaints their gang ledger
  (`SCR_ChimeraCharacter.LF_RefreshOrganizationLedger`). Test `hideouts/lease-board-paper` (LOGIC) and the
  debt rows of `hideouts/lease-board-rent`.
- 🧪 **The ledger lets a holder give the lease up** (#2572, part of #2533, merged, in-dev): a member whose rank holds `BUY_UPGRADE` sees **Give up the lease** on the hideout row while the yard is theirs (`LF_OrgLedger.HideoutAction`; the same button is **Take the lease** when it is free). The ask is `LF_AskOrganizationLeaseRelease` / `RpcAsk_LF_OrganizationLeaseRelease` (`LF_OrganizationCharacter.c`, desk-only, PURCHASE rate bucket); the server calls `LF_OrgHideoutLease.Release`, which checks the right and that the organisation holds the lease and then `LF_Hideout.Release(..., "given up")` (gate shut, held ground lost). A refusal (no right, not our lease, away from the desk) toasts the player and logs `[LFDebug:Organizations] lease release refused: ...` as a warning. Test `organization/lease-release` (WORLD).
- 🧪 **Every organisation hideout door is a base site** (#3408, part of #3339, merged, in-dev): the desk lease
  no longer looks up one fixed place. Each `LF_HideoutDoorComponent` with **organization hideout** set marks
  itself through `LF_Hideout.MarkBaseDoor` (place kind `HideoutBaseDoor`, its own hideout id); the first is
  still the `OrgHideout`/`primary` place contraband starts from. The desk offers an organisation
  `LF_Hideout.BaseSiteFor`: the base it already leases, else the first free site (primary first, then by id).
  The one-base-lease limit stays (#2816; raised to two by #5291 below). Saves were already keyed by each door's
  own hideout id, so an old save loads unchanged. Test `hideout/lease-per-site` (WORLD).
- 🧪 **Hideout registry, two per gang** (#5291, epic #4146, merged, in-dev): `LF_HideoutRegistry` answers `All()`,
  `PerkOf`, `HolderOf`, `SitesOf` and `HasPerk` for every base site, found by component through `LF_Places`. Each
  base door carries one perk attribute (`LF_EHideoutPerk`: NONE, PRESS, GARAGE, BIG_STASH, RADIO_RELAY; layer data,
  never saved). An organisation leases up to `LF_Hideout.MAX_BASE_LEASES` (2, decision D4) bases at once; a third
  is refused ("... the cap", logged). Captured ground still does not count. Its `org_base` place stays on its first
  base with a door (the primary, else the lowest id), live and after a restart; when that lease ends the other base
  takes it. `LF_OnHideoutLeased` (a new lease) and `LF_OnHideoutReleased` (with the reason) are on the bus for the
  perk slices; a save load publishes neither. The holders keep saving in the `hideout` records, no new payload.
  Test `hideouts/registry-two-per-gang` (WORLD).
- 🧪 **The press, a perk station only the holder can use** (#5302, HO-6, epic #4146, merged, in-dev):
  `LF_HideoutMachineComponent` gains a required perk (`LF_EHideoutPerk`, default NONE). NONE keeps the old rule (the
  holding organisation plus its processing upgrade). PRESS lets any member of the organisation that holds the
  hideout work the station with no upgrade bought, but only when the hideout's own perk is PRESS; a member of another
  organisation, a stranger, and the same station placed in a GARAGE hideout are refused with "Only the hideout's
  holders can use the press." (`LF_EChainStation.NOT_HOLDER`, `#LF-Hideout_PressHoldersOnly`). The rule is
  `LF_HideoutPerkStation.Allows`, called by `LF_ChainStationComponent` instead of `LF_Hideout.CanProcessUser`. The
  press for chapter 5 is a chain station (chain `tobacco`, step `press`) plus `LF_HideoutMachineComponent` with the
  hideout id and required perk PRESS, so the tobacco chain only adds config rows. Test `hideouts/perk-station-press`
  (WORLD), fixture `Prefabs/Debug/LF_TestPressStation.et` on the core cider step.
- ✅ (2026-11-19, #3410) Saint-Philippe has a registry: the site cabin `b49` beside the workshop row holds a clerk's
  desk (`LF_OrganizationDeskAction`), an office chair and the war board (`LF_OrgWarBoard.et`), with a "Registry"
  plate on the outside wall (core sign `org_registry`). Fitted from the `org` kit by `town fit saint-philippe org`
  into `Place_saint-philippe_org.layer` (place kind `OrgDesk`); a gang can now form on the island, not only in
  DebugWorld and the grid.
- 🧪 (2026-11-24, #4180, town-draft-saint-philippe-org-flagwall) **The flag wall stands in even rows, upright and clear of each other.** The twenty samples were on a 1.2 m grid, closer than a waving cloth is wide (about 1.5 m), so the cloths piled into one heap and their poles read as tilted. `LF_OrgFlagWall` now sets them on a 1.9 m pitch with 2.2 m between rows, every other row slid half a pitch so the row behind shows between the cloths in front (an 8.6 x 5.9 m field, still about 12 m from the registrar at its far corner), and each sample stands on the ground under its own spot (`GetSurfaceY`) instead of at the board's height. The prefab's twenty action contexts moved to the same grid. The registry plate on the cabin wall already prints "Organization office" in a client (`look` draws it blank), so it is unchanged.
- 🔧 (2026-11-26, registrar-proof-topup, tooling) **`registrar-proof` no longer needs a newcomer's $200.** It read the carried cash and, under the $250 founding fee, topped the character up with the harness `resetplayer 300 keep` (the ATM withdrawal it used to rely on is gone); when the top-up is refused it prints `SKIP` with the reason instead of failing at the founding. `--selftest` runs the pure `topUpTarget`. Run live from a $100 character: topped up to $300, founded, $50 left, flag picked.
- 🔧 (2026-11-27, playtest-1127-r4) **The org ledger's lease row is neutral.** The row, the take toast and the give-back toast said "alley yard", the old playtest village's name, while the lease on Everon is the Farm Compound yard (the ledger's own "Held ground" line says so). The en_us rows now say "Yard lease", "The yard is yours. Members open its gate." and "You gave the yard back. Its gate is shut." (core text keeps no place names). Pictures: `website/public/docs-images/playtest-1127-r4/ledger-alley-yard-before.png`, `ledger-yard-fixed-after.png`. Merged, in-dev.
- 🧪 (2026-11-29, #5300, HO-5) **Hidden garage perk.** In a hideout whose perk is GARAGE, a member with the stash right parks their own car at the shed ("Park in the hidden garage", `LF_HideoutGarageAction` on an `LF_HideoutGarageComponent` shed that names the hideout and the pad) and takes it out again ("Take out"; only the owner, so no second key is minted). Parking is the town garage's store: the car leaves the world with its cargo, plate and key on the record, so a stop search cannot reach it. One slot per hideout; a second park is refused; a prospect is refused. The slot is the `hideout_garage` section (`LF_HideoutGarageSavePayload`, stable vehicle id) and survives a restart (`wt e2e`). While the slot is live the town garage neither lists, counts nor retrieves the car; a lost lease, a capture, the parker leaving the gang, the system off or the perk gone drops the hiding and the car is back in the owner's town garage, still stored. The shed kit is HO-9 (#5305, partial: the pack prefabs `FarmCompoundGarageBench` (garage component, one-slot pad `farm_compound_shed`, park and take-out rows, `RplComponent`), `FarmCompoundLeaseBoard` and `FarmCompoundShed` (the walled bay) are in `LF_Everon1989/Prefabs/Hideouts/`; the grid cell is HO-9b, #5417: pack cell `slice-ho-9` (c30r4, 2x2) holds the shed, the bench inside the bay with its pad 3.5 m in front (west, `m_vOffset` is a world offset, so it points the way the shed faces) and the car's angles turned to face out, the stash chest, the lease board on the back wall, a tire pile, a toolbox and a jerrycan; `grid place` now sizes a prefab whose root mesh is switched off by its visible children, which is what let the 31 x 11 m ghost measure go). Tests `LF_Test_EveronHideoutShed` (pack: the pad resolves inside the bay and faces out) and `LF_Test_HideoutGarage`; its restart line is in `RESTART_PROOFS`.
- 🧪 (2026-11-30, #5304, HO-8) **Still barn back room kit.** Grid cell `slice-ho-8` (pack grid, `Grid_slice_ho_8.layer`) dresses the room: the press (pack prefab `StillBarnPress`, a vanilla workbench carrying `RplComponent`, `LF_ChainStationComponent` chain `tobacco` step `press` with load, work and collect rows, and `LF_HideoutMachineComponent`), the members' stash (the core `LF_HideoutStash`), the lease board on a brick wall (`StillBarnLeaseBoard`, hideout id `still_barn`) and the clutter (hay, crates, barrels, a pallet box, a lamp). The press leaves the hideout id and the required perk empty: the town card HO-11 sets both when it moves the kit onto the barn. Check: `audit placement --grid --strict --layer Grid_slice_ho_8.layer`, picture `look grid:slice-ho-8`.
- 🧪 (2026-11-30, #5306, HO-10) **Bunker stash room kit.** Grid cell `slice-ho-10` (pack grid, `Grid_slice_ho_10.layer`) dresses the room for the big-stash perk: the members' stash (the core `LF_HideoutStash`) between two barracks shelves on the back wall, a row of crates (green and plain wood, a Mars box) in front, two long racks round a military kerosene lamp, and the lease board on a brick wall (pack prefab `BunkerLeaseBoard`, hideout id `bunker`). The stash is the base one; the three-times size is the perk code (HO-4), not this kit. The town card HO-12 hangs the kit on the real bunker (`docs/everon/places/bunker/`). Check: `audit placement --grid --strict --layer Grid_slice_ho_10.layer`, picture `look grid:slice-ho-10`.
- 🧪 (2026-11-30, #5310, HO-12) **Town: the bunker.** The third leasable hideout stands on the real map: `Place_bunker_1.layer` fits the `bunker` kit (`tools/town/kits/bunker.json`, cut down from the HO-10 grid room to the ground floor of the coastal `Bunker_01_3fp`, slot `bunker.1`, kind `Bunker`). The front door carries `LF_HideoutDoorComponent` (hideout id `bunker`, `m_bOrganizationHideout` 1, perk `BIG_STASH`), so the lease board on the back wall (`BunkerLeaseBoard`) lists it and the stash beside it is three times the base size for the lessee. A Mars box and a kerosene lamp (with a glow, so the room is lit at night) stand by the door. The grid cell `slice-ho-10` stays as the kit's source. Check: `audit placement --world MainWorld --layer Place_bunker_1.layer --strict`, pictures `look place:bunker/1` and `--interior`.
- 🧪 (2026-11-30, #5307, HO-11) **Town: the farm compound has its hidden garage.** `Place_farmcompound_compound.layer` (slot `farmcompound.compound`, `farm-compound` kit) gains the HO-9 kit: the barn door (hideout id `farm_compound`) now carries perk `GARAGE` (`m_ePerk` 2), the members' stash stands inside the barn, the lease board (`FarmCompoundLeaseBoard`) on the inside of the front wall, and the garage shed (`FarmCompoundShed`) with its bench (`FarmCompoundGarageBench`, the `LF_HideoutGarageComponent` hideout `farm_compound`, pad `farm_compound_shed`), a toolbox, a tire pile and a jerrycan sits just outside the yard fence. The ground heights are probed into `tools/town/terrain/farmcompound-compound.json`. The grid cell `slice-ho-9` stays as the kit's source. Check: `audit placement --world MainWorld --layer Place_farmcompound_compound.layer --strict`, pictures `look place:farmcompound/compound` and `--interior auto`.
- 🧪 (2026-11-30, #5307, HO-11) **Town: the still barn is a hideout.** `Place_stillbarn_1.layer` (slot `stillbarn.1`, `stillbarn` kit) gains the HO-8 press room: the back door on the barn's west side carries `LF_HideoutDoorComponent` (hideout id `still_barn`, `m_bOrganizationHideout` 1, perk `PRESS`), the press (`StillBarnPress`) is set to hideout id `still_barn` with required perk `PRESS` (`LF_HideoutMachineComponent`), the members' stash and the lease board (`StillBarnLeaseBoard`, id `still_barn`) stand on the front wall. The grid cell `slice-ho-8` stays as the kit's source. Check: `audit placement --world MainWorld --layer Place_stillbarn_1.layer --strict`, pictures `look place:stillbarn/1` and `--interior auto`.
- 🧪 (2026-11-30, #5322, HO-18) **Town: the hilltop mast carries the radio relay, won by capture.** The relay hut on Pick Mountain stays the contested site `hilltop_mast` (#3413) and is never leased: its door in `Place_hilltopmast_a.layer` (slot `hilltopmast.a`, kit `hilltop-mast`) sets perk `RADIO_RELAY` (`m_ePerk` 4) with no `m_bOrganizationHideout`, so it registers through `LF_Hideout.MarkPerkDoor` (place kind `HideoutPerkDoor`), never joins `BaseSiteIds`, and no desk or lease board offers it. `LF_Hideout.PerkOf` reads base and perk doors alike, so the gang that captures the site (`LF_ContestedSites` sweep, `LF_Hideout.HandOver`, CAPTURED tenancy) has the relay and a rival capture moves it; the lease and release events of the hand-over refresh the members' radios. Inside the hut, on the north wall, on the real floor: the members' stash (`LF_HideoutStash`, `m_sHideoutId` `hilltop_mast`, `validate-stash-bound`; opens for the holder) and an interior fill light; no lease board. Test `sites/capture-relay` (WORLD, red-proofed). The player manual's hideout and crime chapters and the handbook page say the mast is won by holding it.
- 🧪 **Radio relay perk** (#5322, HO-18, epic #4146, merged, in-dev): a base whose door offers `RADIO_RELAY` doubles its holder's gang radio range while leased (`LF_GangRadioRelay`, see `docs/features/gang-radio.md`). Test `comms/gang-radio-relay` (WORLD).
- 🧪 (2026-12-02, #5261 round 5b) **The lease board names the cap.** A gang that already holds two hideouts and presses "Lease" on a third now reads "No lease. Your gang already holds 2 hideouts, the most it can. Give one up first." (`LF-HideoutLease_AtCap`, `LF_Hideout.AtBaseLeaseCap`); before, it got the generic "You need the rank to buy, a free hideout and $300 in the gang fund" line, which fits none of what was wrong. The rule and the refusal log line (`assign refused: organization already leases 2 hideouts, the cap`) are unchanged. Test `hideouts/registry-two-per-gang` (the cap assertions; `--red` skips the second lease). Proof `hideout-two` (see `docs/features/agent-box.md`) plays it with a picture.

# Property

### `LF_Properties` — `Feature/Property/` (2026-11-17, #2646, spec #756)
- 🟡 The server keeps one `LF_PropertyRecord` per house or plot, keyed by its stable id (the house
  identifier or the plot key, never coordinates): owner, organisation, layout, build stage, work done,
  deposited materials (`prefab=count;...`), purchase time, rent paid until (0 = owned outright) and
  whether the owner spawns there. `Create`, `SetStage`, `SetOwner`, `GetOwnerKey`, `ExportAll`, `ApplyAll`.
- 🟡 A house's owner of record stays in the `houses` payload (`LF_Houses`); `GetOwnerKey` reads it from
  there and `SetOwner` sets it on a house in the world. A plot's owner is the property row's.
- 🟡 Saved as the `properties` sidecar payload (save version 51, `docs/persistence.md` item 38). A row
  whose property is not in the world waits and is saved again. A version 1-50 save loads an empty book.
  Proof: `property/record`, `property/persist`, `wt e2e`. No gameplay uses the book yet (later M8 slices).

### `LF_BuildStageRules` — `Feature/Property/` (2026-11-18, #2648, spec #756)
- 🟡 Pure rules for a build stage (`LF_PropertyStageDef` plus the record's `prefab=count;...` string and
  work done): `Missing` and `MissingText` per item, `ItemsMet`, `WorkRemaining`, `WorkAfter` (clamped, work
  is the site's so every worker's units add), `RoundsLeft` (reuses `LF_StationProgress.Rounds`), and
  `IsDone`, true only when items and work are both met.
- 🟡 `Deposit` accepts only the owner and invited key holders (`MayContribute`, grief rule #807). A deposit
  past the need is refused whole and names the item and the overflow; a refused try changes nothing.
- 🟡 Deposited items are counts, never entities; `Parse`, `Format` and `CountOf` read and write the string.
  Nothing calls the rules yet (later M8 slices). Proof: `property/build-stage-rules`.

### Property config reads pack overlays — `Feature/Property/LF_PropertyConfig.c` (2026-11-18, #2976)
- 🟡 `LF_PropertyConfig.Get()` merges every pack overlay the mission header lists (`m_aLF_ConfigOverlays`, load order)
  over `LF_Property.conf`: the plot catalogue is an `LF_ConfigList` keyed by `m_sPlotId`, so a pack plot with the
  same id patches the core price or tier, a new id adds a plot (needs a tier id), and `remove` takes one out
  (`docs/config/override-model.md`). Tiers stay core-only. A pack plot whose key is a house id is refused like a
  core one (#2783). A path override (tests) reads that file alone. Proof: `property/pack-overlay`.

### Saint-Philippe plot signs — `LF_Everon1989/Worlds/MainWorld/MainWorld_Layers/Plots_saint-philippe.layer` (2026-11-18, #2936)
- 🟡 The four free plots of the scout dossier (p1 to p4) each carry an `LF_PlotSign.et` on the island, keys
  `saint-philippe.p1` to `.p4`, priced by the pack overlay `Configs/Property/LF_Property_Everon1989.conf` (4500, 4000,
  3500, 2800; tier `cottage`), which the header lists. The signs rest on the terrain (contact gap under 1 mm). Proof:
  `everon/plot-prices` (pack leg), `look contact place:saint-philippe/plots`.
- 🟡 (#2918) The merged catalogue (core plots plus the pack overlay) is checked as a whole: keys unique and no house id, every
  plot names a core tier whose stages have work and item counts, prices above 0 and under ten times the priciest core plot.
  Plot labels in period words and pack-set build stages are not possible yet: `LF_PropertyPlotDef` has no label field and tiers
  are core-only (a core change, split off). Proof: `everon/plots` (pack leg).

### Plot purchase — `Feature/Property/LF_PlotComponent.c` (2026-11-18, #2649, spec #756)
- 🟡 A for-sale plot sign (`Prefabs/Props/Property/LF_PlotSign.et`, an `LF_PlotComponent` naming a
  `LF_Property.conf` plot key) shows "Buy plot ($price)". The request carries the used sign's plot key: the server sells
  it only when a live sign with that key is within 5 m of the caller's character, so a nearer neighbouring sign
  never sells instead (#2777 review). Rate-limited as a purchase; a dead or downed buyer is refused.
- 🟡 Refused, nothing taken: no sign in reach, a plot with no price, an owned plot, short carried cash, a
  cuffed buyer. Bought: exactly the price leaves the buyer's carried cash (ledger reason `property_buy`),
  the buyer's character key becomes the owner in `LF_Properties` with the purchase time, and a toast says
  so. The row rides the existing `properties` payload. Proof: `property/plot-buy`.
- 🟡 (#2780) The plot sign reads "For sale" (core sign `plot_for_sale` in `LF_Signs.conf`, neutral strings; a pack words it
  by overriding the same keys). A client has no property book, so each sign replicates one bool, `m_bOwned`
  (`RplProp` + `BumpMe` on change; a late joiner gets it with the entity). `LF_Properties.SetOwner` and `ApplyAll` refresh the
  live signs, and a sign that enters the world after a sale starts owned. `LF_PlotBuyAction` shows only when
  `LF_PlotComponent.IsForSale()` (a price and not owned), so an owned plot no longer offers Buy; the server still refuses a
  forged buy. The owner's key is never replicated. Proof: `property/plot-owned-state` (the flag drives the action with the
  book emptied, as on a client); the late-joiner view is a manual step.

### Plots for sale on the map and the town board — `Feature/Property/LF_PlotComponent.c` (2026-11-18, #2984)
- 🟡 A plot sign that is for sale (a price, nobody owns it) registers in `LF_Places` as kind `PlotForSale`, id = its plot
  key, and leaves it once the plot is owned (server: `RefreshOwned`; client: the replicated flag's callback, so a late
  joiner sees only the plots still for sale). The core POI table has a PUBLIC `PlotForSale` row ("Plot for sale", civic icon),
  so every player's map draws a mark per unowned plot and drops it when the plot is bought or comes back when the owner is cleared.
  No coordinate or map name in core: the placed signs are the plots, so a pack's plots show as soon as they are placed.
- 🟡 A town board card whose place id is `*` (`LF_TownBoard.PLACE_NEAREST`) points at the nearest place of its kind, so the
  Everon 1989 board's "Plots for sale" card (it took the rules card's slot until #3077 made room for twelve cards and the rules card came back) names the nearest
  plot still for sale and "Set waypoint" marks it. Reading it records no single plot as heard of. Proof:
  `property/plot-for-sale-marks` (owned vs unowned map marks, the card's nearest plot, a cleared owner).

### Sale percent (alpha pacing) — `Feature/Houses/LF_HousesConfig.c` (rc 0.2.0)
- 🧪 Owner key `houses.salePercent` (10 to 100, default 100) sells every house and plot at that percent of its listed price: `LF_PropertyConfig.HousePrice` and `PlotPrice` return `LF_HousesConfig.SalePrice` (int math, rounded down). The config stream carries it (`LF_ConfigStream.BuildPayload` houses section), so the client's "Buy house ($price)" and "Buy plot" labels show what the server charges. The flagship alpha sets 50: the cheapest Saint-Philippe cottage is $2000 (listed 4000) and plot p4 $1400 (listed 2800). No sell-back exists, so no loop. LOGIC `property/house-sale-percent`.

### Buy a house at its "For sale" sign — `Feature/Property/LF_HouseSaleComponent.c` (2026-11-19, #3207, chapter #3201)
- 🟡 `Prefabs/Props/Property/LF_HouseSaleSign.et` (face: core sign `house_for_sale`) names a house identifier. The house's
  price and tier label are `LF_PropertyHouseDef` rows in the property config's `m_aHouses` (`LF_Property.conf`: `sale-house-a`,
  `sale-house-b` as neutral examples); a pack prices its houses through its overlay, patching price and label by house id
  like plots. A house id equal to a plot key is refused (`RefuseHouseCollisions` works both ways).
- 🟡 "Buy house (tier, $price)" sends the used sign's house id; the server sells only when a sign of that id is within 5 m
  of a free (not cuffed), conscious buyer who carries the price (rate-limited as a purchase). Exactly the price leaves carried
  cash (ledger reason `property_buy_house`), the buyer becomes the owner (`LF_Properties.SetOwner` sets it on the live house,
  saved in `houses`; the `properties` row records the purchase time), a `HouseKeyItem` bound to the identifier goes into their
  inventory and a toast says so. Refused with nothing taken: an owned house, short cash, no sign in reach, a cuffed or downed
  buyer, a house with no price. If the owner cannot be set the cash is refunded.
- 🟡 The sign replicates one bool, `m_bOwned` (the #2780 plot-sign pattern), refreshed from `LF_Properties.SetOwner` / `ApplyAll`
  and from every `LF_HouseManagerComponent.SetOwner`; the action reads only that flag: "Buy house" while for sale, "Sold"
  (not usable) after. The owner key is never sent. Proof: `property/house-sale-buy`; the dedicated-client view of the Sold flip
  is a manual step.
- 🟡 (sold-sign-board) The board's printed face follows the same flag. It printed "FOR SALE" once and never again, so a bought
  cottage still read for sale to a passer-by while the action said Sold (playtest round 5). `LF_SignComponent.m_sSoldSignId`
  (`house_sold` on the house sign, `plot_sold` on the plot sign) makes `GetSign()` return the sold sign while the sale
  component is owned, so the face and the Read card say "Sold"; the sign's own id (`house_for_sale`) stays the place and quest
  id. The owned flag now has an `onRplName` callback that reprints the face on every client, a listen host reprints from the
  server's `RefreshOwned`, a late joiner prints from the flag it receives, and a restart's `ApplyAll` refreshes every sign.
  Proof: `property/sold-sign-face`; the pictures from a two-client island session are in the PR.

### Build site — `Feature/Property/LF_BuildSiteComponent.c` (2026-11-18, #2650, spec #756)
- 🟡 The plot sign also carries an `LF_BuildSiteComponent` and two actions. "Need N more <item>" deposits
  everything the caller carries of what the stage being built still lacks, up to what it lacks: the items leave
  the inventory and are counted in the property row's `m_sDeposited`. A stranger, someone out of reach (6 m) or
  someone carrying none of it is refused with a toast.
- 🟡 Building is cooperative (#2815): the owner and any **key holder** of the plot may deposit and work. A key
  holder is a character carrying (left hand or anywhere in the inventory) a key item (`LF_KeyComponent`) bound to the
  plot key, the same key system as a house door (`LF_BuildSiteComponent.UserHoldsKey`). The server reads the key again
  on every deposit and every work unit, so a key handed away or rebound stops working at once. A character with
  neither gets "Only the owner and key holders can build here." and nothing leaves their inventory. A plot sold or
  repossessed mid-build passes its stage, work and deposits to the next owner (they live on the property row, not on
  the owner): no refund, the old owner is refused, and the new owner continues from where it stood. Proof:
  `property/build-site-keyholder`.
- 🟡 "Build (x/y)" is a 2 s held action, offered once the items are in: one work unit per hold (a second unit
  from the same character within 1.5 s is refused). Items and work met: the stage advances, the next stage
  starts empty, and the shell swaps to the finished stage's prefab from `LF_Property.conf` (spawned at the sign's
  local `m_vShellOffset`, default 8 m in front).
- 🟡 Progress is the row (`m_iBuildStage` = finished stages, `m_iWorkDone`, `m_sDeposited`), saved by the
  existing `properties` payload; no save version change. The shell is not saved: the site re-reads the row
  every 2 s and spawns the shell after a load. Clients see a replicated mirror for the labels. A shell
  prefab with an RplComponent is spawned by the server and replicates (late joiners too); a plain prop such as
  DirtPile is spawned by every machine from the replicated stage. Shell prefabs are scenery: none carries an
  action (the stage 2 cement pile was a cement gather node and is now a plank pile; #2807 review).
  Proof: `property/build-site`, `property/build-site-persist`, `property/build-site-shell`, `wt e2e`.

### Spawn house — `Feature/Property/LF_SetHomeAction.c` (2026-11-18, #2651, spec #811)
- 🟡 The owner of a house sees "Make this my spawn" at its door (`EL_Door_Base.et`, beside the lock action).
  The server takes the house from the door used; the client sends no id. A key holder or a stranger does not see
  it, and a forged perform or a direct `LF_Properties.SetSpawnHouse` by them is refused with a logged reason.
- 🟡 The choice is `m_bOwnerSpawnsHere` on the house's `properties` row (no new payload, no version change). One
  per owner: setting a second house clears the first. `LF_Properties.SpawnHouseOf(ownerKey)` returns it while the
  owner who set it still owns the house; a sold house is never the buyer's spawn, in session or after a save. Any owner change
  (`LF_HouseManagerComponent.SetOwner`, whatever calls it) clears the flag, so buying the house back does not restore it.
- 🟡 Applies at login only (the spawn flow reads `SpawnHouseOf`); deaths still wake at hospital. Proof: `property/set-home`.
- 🟡 A dedicated client sees the offer too (#3375): the property book and `LF_Houses.Find` are server-only, so the client
  compares its key with the house's replicated `GetOwnerKey()` and skips the `SpawnHouseOf` check (`LF_SetHomeAction.OfferSet`,
  shared with the house sign, #3208). The server re-checks in `SetSpawnHouse`. Proof: `property/set-home-client-offer`
  (host test of the client branch; dedicated-client session is a manual step).

### Spawn order at login — `Feature/Character/Spawning/LF_SpawnPriority.c`, `Feature/Property/LF_HouseSpawnComponent.c` (2026-11-18, #2652, spec #747)
- 🟡 Login order: jail (the body is moved to the cell after it spawns), the hospital wake after a death, a rejoin
  spot (`LF_RejoinSpot`, off by default, #1778), the player's own spawn house, then the role's spawn point.
  `LF_SpawnPriority.Decide` is the pure order. Proof: `spawn/priority`.
- 🟡 A house is used only if it is in the world and its live owner is still the player. A dead or sold house
  logs `LF_Debug.Warn("Spawn", ...)` and the player takes the role spawn; the flag stays on the row.
- 🟡 `LF_HouseSpawnComponent` on a house holds authored points and one outside-the-door point. Points are tried in
  random order and the first with room for a person (a box trace) wins; none clear gives the outside point;
  no outside point gives the role spawn. A house with no component takes the role spawn (an Info line). The core
  authors no points; the pack adds them (#812). Port of `OVT_SpawnPointComponent` (`THIRD_PARTY.md`). Proof: `spawn/house-point`.

### Locked vanilla buildings — `Feature/Houses/LF_BuildingLocks.c` (2026-11-18, #3203, parent #3201)
- 🟡 A map maker drops `Prefabs/Systems/Houses/LF_BuildingLock.et` inside a vanilla house and nobody opens
  that building's doors. The marker (`LF_BuildingLockComponent`) finds its building the way `LF_FittedBuildings`
  does (one bounded sphere query, the building whose bounds hold the marker) and registers the building's
  `EntityID` with the marker's sign key on **every machine**; nothing replicates and nothing is saved (the markers
  load again after a restart and for a late joiner). `LF_DoorUserAction` walks the door's parents to the building:
  the prompt names the reason, and the server refuses a forged open. Closing an open door still works.
- 🟡 Sign keys: `#LF-BuildingLock_Private`, `_StaffOnly`, `_ForSaleSoon`, `_OpeningSoon`, `_Closed` (neutral core text;
  a pack rewords them by overriding the same Ids). An unmarked or unfound building stays open; no building within the
  radius logs `LF_Debug.Error("BuildingLock", ...)`.
- 🟡 Precedence: a building that also holds an open marker (a fitted place's `LF_FittedBuildingComponent`) ignores a
  plain private lock, so later shop cards never edit the lock layer. Proof: `houses/building-lock-private`.
- 🟡 (2026-11-30, #5318) A home for sale or owned always wins: a building with a house marker (`LF_HouseMarker.et`)
  keeps its house lock even when a fitted place's open marker stands in it, so its owner and key decide its doors.
  The overlap logs one `[LFDebug:BuildingLock]` warning per building ("holds a house and an open marker"). On the
  island only `saint-philippe.home.sp-b01` overlaps (the market's fitted marker). Proof:
  `houses/house-lock-beats-open-marker`.
- 🟡 Saint-Philippe lock layer (#3204): `node tools/town/locks.mjs saint-philippe` writes
  `LF_Everon1989/.../MainWorld_Layers/Locks_saint-philippe.layer` from `purpose.json` (never hand-edited): one marker per
  enterable building no fitted slot carries, at the footprint centre, with a pack sign key (`LF-Everon-Lock_*`, US English since 2026-11-22: Private
  property for homes of residents, barns, lock-ups and outbuildings; Staff only; For sale soon for the homes
  for sale; Opening soon for planned shops; Military zone; School: closed for summer; For rent soon; Closed).
  Left out: fitted or in-flight rows, the churches and chapels (D1), `sp:b49` (org registry) and side buildings of a
  fitted business. `tools\cli town doors saint-philippe --planned` shows the carriers; a shop or home card that fits
  its building needs no edit here (the open marker wins). Selftest: `node tools/town/locks.selftest.mjs`.
- 🟡 (2026-12-02, #6141) Montignac has its own table, `docs/everon/places/montignac/purpose.json` (95 enterable buildings, the
  Saint-Philippe shape and tiers): the mapping's slots (hall b02, pub b38, shop b01, garage b32, house b11, factory b41) as
  `planned` rows with their cards, the fuel depot b95 as `exists`, 25 homes for sale with a tier and a `houseId`
  (`montignac.home.sp-bNN`), 27 outbuildings sold with them, and the rest locked. Church and chapel stay locked ("Fermé")
  until a slot opens them. The lock and home layers come from cards #6154 and #6156.
- 🟡 (2026-12-03, #6160) Meaux has its own table, `docs/everon/places/meaux/purpose.json` (49 enterable buildings, the
  Saint-Philippe shape and tiers): the mapping's slots (hall b03, pub b06, shop b04, garage b35, house b02, the kiosk b01
  that carries the board and taxi) as `planned` rows with their cards, 12 homes for sale with a tier and a `houseId`
  (`meaux.home.sp-bNN`), 11 outbuildings sold with them, and the rest locked; the police villa b07 and the church b17 stay
  locked. No building slot has a layer on main yet, so no row reads `exists`. `node tools/town/locks.mjs meaux --check`
  reads the table with no error and stays red only until the lock layer exists (card #6174); `town homes meaux --dry`
  plans all 12 homes (the door probe comes with card #6172).
- 🟡 (2026-12-03, #6223) Laruns has its table, `docs/everon/places/laruns/purpose.json` (9 enterable buildings): the hall b04
  (slot, `planned`), the chapel b01 (D1, stays open), the pub b02 (no pub slot in the village template: planned, locked
  "Opening soon"), three homes for sale with a tier and a `houseId` (`laruns.home.sp-bNN`: b05 T2, b06 and b11 T3), two
  sheds sold with them (b03 with b11, b10 with b06) and the lock-up garage b09 (private). The door pieces b07, b08 and b12
  belong to the shed b10 and have no row. `node tools/town/locks.mjs laruns --check` reads it with no ERROR line (8 locks);
  the lock layer and the homes come from card #6224.
- 🟡 (2026-12-03, #6196) Chotain has its own table, `docs/everon/places/chotain/purpose.json` (34 enterable buildings, the
  Saint-Philippe shape and tiers): the pub b01 as `exists` (the bar and its barkeeper are on main; the board and taxi
  stand on its frontage), the hall b12, shop b18, garage b29 and house b05 (resident home) as `planned` rows with their
  cards, 8 homes for sale with a tier and a `houseId` (`chotain.home.sp-bNN`), 12 outbuildings sold with them, 3 side
  buildings of the resident home and 1 shed of the garage, and 4 locked outbuildings; the church b02 stays locked
  ("Fermé"). `node tools/town/locks.mjs chotain --check` reads the table with no error and stays red only until the lock
  layer exists (card #6209); `town homes chotain --dry` plans all 8 homes (the door probe comes with card #6207).
- 🟡 (2026-12-02, #6154) `tools\cli town homes montignac` ran from `ws/town-draft-montignac-homes`: all 25 homes for sale have a
  house marker, a night-lit For sale sign on the entrance wall, a price row in `LF_Property_Homes_Montignac.conf` and an
  entry in `docs/everon/places/montignac/homes.json`; the 27 outbuildings are named as sold with their home. Strict audit clean on
  `Homes_montignac.layer`. Signs were photographed by day and at 22:00 at the Hall Green town house (b03) and village house (b04).
  Montignac has no door probe yet (`tools/town/probes/doors-montignac.json`), so the sign-out-of-the-door-swing test does not run
  for these signs. `node tools/town/locks.mjs montignac` was rerun after `homes.json`, so the 25 homes lost their For sale soon locks in `Locks_montignac.layer` (#6448).
- 🟡 (2026-12-02, #6156) `Locks_montignac.layer` is generated: `node tools/town/locks.mjs montignac` writes 93 lock markers
  (54 Private property, 24 For sale soon, 5 Opening soon, 4 Staff only, 6 Closed); `--check` is the acceptance. The 24 For sale
  soon markers are the homes whose house markers (#6154, `homes.json`) have not landed: when that card merges, rerun the
  script and the markers under the new house markers drop out.
- 🟡 (2026-12-03, #6216) Entre-Deux has its own table, `docs/everon/places/entre-deux/purpose.json` (16 enterable buildings, the
  Montignac shape and tiers): the town hall b23 as the one `planned` slot (card ED2, #6214), four homes for sale with a tier
  and a `houseId` (`entre-deux.home.sp-bNN`: farmhouse b08, family house b24, village house b12, cottage b11), a shed and a
  garage sold with them (b06, b14), and the rest locked: the chapel b16 ("Fermé" until a chapel slot opens it), the occupied
  house b18, a barn, two greenhouses and three sheds. The board b01 is a door entity and the turf pole stands on a hostless
  plot, so neither has a row. `node tools/town/locks.mjs entre-deux --check` reads it with no error (16 lock markers computed:
  Private 11, For sale soon 4, Closed 1); the lock layer and the home signs come from card #6217.
- 🟡 (2026-12-03, #6224) Laruns's three homes for sale carry For sale signs and prices (`Homes_laruns.layer`,
  `LF_Property_Homes_Laruns.conf`: village house b05 $6000, family houses b06 and b11 $8000; the sheds b03 and b10 go with b11
  and b06) and the other five enterable buildings are locked with a reason (`Locks_laruns.layer`: Private 4, Opening soon 1,
  the planned pub b02). `town homes laruns` seated the signs against `tools/town/probes/doors-laruns.json` and the ground probe
  `tools/town/terrain/laruns-homes.json`; `node tools/town/locks.mjs laruns --check` reads clean.

### Homes for sale in the real town — `LF_HouseMarker.et`, `tools/town/homes.mjs` (2026-11-19, #3584, chapter #3201)
- 🟡 `Prefabs/Systems/Houses/LF_HouseMarker.et` is the lock marker plus an `LF_HouseManagerComponent` (and an `RplComponent`): dropped inside a
  vanilla building with a `m_sDebugIdentifier`, it makes that building a house. Its doors refuse a stranger; the owner (their character
  key against the replicated owner key) and anyone holding a key bound to the house id pass, on the client prompt and on the server. An
  unowned house shows the marker's `m_sSignKey`; once it has an owner a stranger sees `m_sOwnedSignKey`. A plain lock marker is unchanged.
- 🟡 `tools\cli town homes saint-philippe` (from `ws/town-draft-saint-philippe-homes`) does it for every purpose row with purpose `a`, a
  `houseId` and a tier: a house marker at the footprint centre, `LF_HouseSaleSign.et` with the same house id on the entrance wall (the
  drop planner's wall seat; a building whose entrance wall takes no sign uses another side), one `m_aHouses` row per home in
  `addons/LF_Everon1989/Configs/Property/LF_Property_Everon1989/LF_Property_Homes_SaintPhilippe.conf`, and `docs/everon/places/<place>/homes.json`,
  which `town locks` reads to drop those homes' ForSaleSoon markers. Layer `Homes_saint-philippe.layer`; a generated file, rerun the script.
  Each row also carries `m_sDisplayName` from the purpose row's `homeName` (#5335), the name the house key shows.
- 🟡 A sale sign stands beside the door frame (#3886): `town homes` takes a wall spot only when the sign is out of every door leaf's swing
  (1 m) and ground walk-up (3 m), by 0.2 m, using the door leaves in `tools/town/probes/doors-saint-philippe.json` (the audit's runtime
  dump); the planner slides the sign along the wall and tries the other sides. Selftest cases: a fixture sign beside, in front of and
  in the walk-up of a door, and every committed sign against the probe.
- 🟡 (2026-12-02, #6154) Every place with a homes layer has a door probe (`tools/town/probes/doors-<place>.json`): `tools\cli town doorprobe <place>`
  writes it from the dump the audit of `town homes <place>` leaves (leaves within 22 m of a sale sign), and `town homes` prints a
  `WARN NO DOOR PROBE` banner and ends its SUMMARY with it when the file is missing. Montignac's probe (306 leaves) moved one sign:
  `HomeSign_montignac_sp_b52` slid 3.4 m along its wall out of a door's walk-up. The homes selftest checks every committed Montignac sign
  against the probe and fails a Homes layer with no probe.
- 🟡 (2026-12-03, #6098) A sale sign stands on the ground under it: the wall seat takes the host building's dossier floor height, and on a
  slope that left `HomeSign_saint_philippe_sp_b108` 2.8 m in the air (nobody could aim at it). After seating, `town homes` probes the terrain
  under every sign (one island server boot; `--no-ground` skips it), keeps a sign whose origin is within -0.4 to +0.45 m of the terrain (a planted
  post) and resets any other to terrain + 0.25 m. The probe is committed as `tools/town/terrain/<place>-homes.json`; the homes selftest checks every
  committed sign against it. Saint-Philippe: eight signs reset (b108 2.8 m, b75 and b112 about 1.2 m, b72, b92, b40, b110, dk-b45 0.6 to 0.9 m).
  Montignac had the same cause and is regenerated (`town homes montignac`, probe `tools/town/terrain/montignac-homes.json`): seven signs reset
  (b52 stood 0.69 m in the ground, b53 0.78 m up, b43 and b57 0.64 m, b111 0.57 m, b25 0.56 m, b125 0.47 m); the other 18 stay byte for byte.
  The probe's ray starts 2 m over each sign (`probeLines` takes a third `[x, z, y]` element), not 60 m over the slot, because beside a house the
  high ray hit the roof and fell back to the terrain: it read b65 as floating 1.33 m when it stands on an `Entry_Block_Platform_01_3x12` at 169.73
  (now a surface in `SURFACE_HIT`), and resetting it to the terrain buried it on the island audit (unreachable). The homes selftest applies the
  ground rule to every Homes layer. Aimed at in an island session, all eight (the seven and b65) offer the LF_Sign context.
- 🟡 Prices by tier (a courier earns about $600 an hour, `tools\cli economy`): cottage 4000, village house 6000, family house 8000,
  town house 10000, farmhouse 13000, villa 20000. Selftest `node tools/town/homes.selftest.mjs`; in-game `houses/house-marker`.
- 🟡 The cottage's door stage asks for a door kit (`Prefabs/Items/Resources/LF_DoorKit.et`, #3172), not the structure door
  prefab (a building part nobody can pick up, so no house could be finished). The kit is a boxed item ($250 at the Everon
  1989 hardware store, `hardware` stock and `LF_ShopPrices_GeneralStore.conf`). A save that holds a half-deposited door stage
  loses that one count (deposits are counts by prefab). Proof: `property/build-door-kit` (every stage requirement loads and
  fits a character's inventory, the kit counts at a build site) and `everon/door-kit-stock` (pack leg).

- 🔧 (2026-11-27, playtest-1127-r4) **The house purchase toast no longer prints the internal house id.** `LF-Property_HouseBought` read "You bought house saint-philippe.home.sp-b83. The key is in your inventory."; the en_us text is now "You bought the house. The key is in your inventory." (the key is unchanged and the id is still passed, unused). Pictures: `website/public/docs-images/playtest-1127-r4/house-bought-raw-id-before.png`, `house-bought-fixed-after.png`. Merged, in-dev.

- (2026-11-29, #5312) **Owner actions at the house sign.** A bought vanilla house has no door actions, so its sale sign (LF_HouseSignOwner.c) gives the owner and key holders *Lock house* / *Unlock house* and the owner alone *Make this my spawn* (LF_Properties.SetSpawnHouse). A sale locks a house-marker building; unlock sets the house's replicated lock flag false and LF_BuildingLocks.HouseReason lets strangers through. A house with no LF_HouseSpawnComponent wakes its player at the sign. Strangers see only Buy/Sold. Merged, in-dev.
- (2026-11-29, #5369) **An unlocked house stays unlocked across a restart.** The lock flag already rides in the "houses" payload; the load re-applies the owner before the lock, so the sale lock that owner triggers is overridden by the saved state. `LF_Test_HouseUnlockPersist` proves it in session (both load orders) and across a real save, restart and load (`wt e2e`, restart line in `tools/test/e2e-shutdown.mjs`). Merged, in-dev.
- (2026-11-30, #5316) **Spare keys and "Change the locks" at the house sign.** The owner's *Cut a spare key ($50, n of 3 out)* (LF_HouseSpareKeys.c) takes the fee bank first, then cash (LF_LicenceFeeWallet), makes the key before any money moves and puts it in their pockets; a fourth spare is greyed with the count and refused on the server. *Change the locks* (free in 0.4.0) raises the house's lock generation: a key's identifier is the house id at generation 0 and `<house id>#k<n>` after, and one rule, `LF_LockComponent.KeyOpens`, matches doors, the house-marker gate (`LF_BuildSiteComponent.UserHoldsKey`) and the sign's lock gate, so every older key stops opening the house; the owner gets one fresh key and the spare count goes back to 0. Generation and spare count replicate on the house manager and are saved in section `housekeys`. `LF_Test_HouseSpareKey`. Merged, in-dev.
- (2026-11-30, #5316 follow-up) **A change of owner changes the locks.** When an owner gives a house up or it passes to another owner, `LF_HouseSpareKeys.OnOwnerChanged` raises its lock generation and zeroes the spares, so the previous owner's keys and spares stop opening it; restoring a saved owner on load (`ApplyLockState`) does not re-key. A buyer at the sign gets a key cut for the current lock (`LF_HouseSaleComponent.Buy`), so a house bought after a lock change opens with its purchase key. Furniture placement (`LF_PlacementPolicy.FillHouse`) and the marker gate (`LF_BuildSiteComponent.IsKeyFor`) match keys through `LF_LockComponent.KeyOpens`: a friend's fresh key may place furniture, a revoked spare may not. `LF_Test_HouseKeyOwnerChange`, `LF_Test_PlacementKeyGeneration`, restart proof `LF_Test_HouseLockChangeRestart` (`wt e2e`). Merged, in-dev.
- (2026-11-30, #5285) **The playtest town has a house for the key rows.** Grid cell `houses-keys` (GridWorld, `Grid_houses_keys.layer`) now holds a closed vanilla shed (`HouseKeys_House`), a `LF_HouseMarker` (`debug-house-keys`) inside it and a `LF_HouseSaleSign` beside it, so a player in the debug world gets the island's sign rows: Buy, then Lock / Unlock house, Make this my spawn, spare key and Change the locks, and the named giveable house key. The id is priced by a new core `LF_PropertyHouseDef` (`debug-house-keys`, $12,000) so it never meets the ids the tests own (`sale-house-a`, `-b`). Merged, in-dev.
- (2026-12-02, #6308) **Furniture items read as furniture in the inventory slot.** The house furniture items were vanilla textured meshes drawn with the camera inside them (flat pink bed, ochre cupboard block, cropped sofa). `tools/furniture/gen.mjs` now sets `CameraDistanceToItem` to 4.5x the model span (`previewFactor` per row in `items.json`), the four hand-written items (table, shelf, chair, lamp) got their own distance, and the potted plant, which drew nothing, uses the vanilla `PlantRoom_03` mesh. `shots previews` lists no CLIPPED or TINY/EMPTY furniture item. Merged, in-dev.
- (2026-12-02, #6098) **Every Saint-Philippe house sale sign is lit at dusk.** All 32 homes of the purpose table already had a marker, sign, price and unlocked door; the 22 other `a` rows are sheds, garages and greenhouses of those homes (`partOf`), named in `homes.json` `leftOut` instead of being skipped silently. A for-sale house gets no window glow, so its red plate was black at 22:00. `LF_HouseSaleSign.et` now carries its own `LF_NightLightComponent` (point light 0.4 m in front of the plate, on 18:00, off 23:00; the component builds the light, no layer rows and no extra entities in the cell budget); `homes.selftest` checks the prefab light and the leftOut list. Merged, in-dev.
- 🟡 (2026-12-03, #6217) Entre-Deux homes and locks. `town homes entre-deux` wrote `Homes_entre-deux.layer` (4 homes: farmhouse b08 $13000, cottage b11 $4000, village house b12 $6000, family house b24 $8000; each a house marker and a For sale sign on its entrance wall, the sheds b06 and b14 listed as `leftOut` in `homes.json`), the price overlay `LF_Property_Homes_EntreDeux.conf` and `Locks_entre-deux.layer` (12 locks: 11 Private, 1 Closed). The cottage sign was stood on the terrain (216.73 to 217.733). `tools/town/probes/doors-entre-deux.json` holds the 59 door leaves within 22 m of the signs, so none stands in a door's swing or walk-up. The audit's door query had a hole: `LF_PlacementAudit.DoorLines` put its sphere at y 0, so a town 215 m up (Entre-Deux) returned 0 door leaves and `town doorprobe` refused; it now centres the sphere on the ground. Proof: `island-actions --entity HomeSign_entre_deux_sp_b08,..._b11,..._b12,..._b24` aimed, 4 of 4 offer `LF_Sign`. Merged, in-dev.
- 🟡 (2026-12-03, #6207) Chotain homes for sale. `town homes chotain` wrote `Homes_chotain.layer` (8 homes, each a house marker and a For sale sign on the entrance wall: town houses b06 and b07 $10000, village houses b09, b14, b17 and b27 $6000, family house b19 $8000, cottage b31 $4000) and `LF_Property_Homes_Chotain.conf` (the price rows). The 12 outbuilding rows (sheds and barns) are not homes: each is listed in `docs/everon/places/chotain/homes.json` `leftOut` with the home it belongs to. `tools/town/probes/doors-chotain.json` holds the 115 door leaves within 22 m of the signs, so none stands in a door swing or walk-up; the b17 sign was stood on the terrain (119.03 to 118.784). Proof: `island-actions --entity HomeSign_chotain_sp_b06,_b07,_b09,_b14,_b17,_b19,_b27,_b31` aimed, 8 of 8 offer `LF_Sign`. Open: the For sale plate is dark at 22:00 (the prefab carries no light; the night-light generator never lights a for-sale house). Merged, in-dev.
- 🟡 (2026-12-03, #6209) Chotain locks follow the purpose table. `node tools/town/locks.mjs chotain` wrote `Locks_chotain.layer` (19 lock markers: 16 Private, 2 Opening soon, 1 Closed): every enterable building without a slot, a home sign (the 8 homes of #6207 carry their own marker) or an open civic purpose is locked, and the sign key says why. `locks.mjs chotain --check` passes; `town check chotain` has 0 errors. Merged, in-dev.
- 🟡 (2026-12-03, #6190, #6192) Levie homes and locks. `town doorprobe levie` then `town homes levie` wrote `Homes_levie.layer` (5 homes: farmhouse b24 $13000, town house b25 $10000, family house b32 $8000, cottage b34 $4000, family house b51 $8000; each a house marker and a For sale sign on its entrance wall; the seven outbuildings b16, b20, b28, b31, b36, b37 and b55 are `leftOut` in `homes.json`, each sold with a home), the price overlay `LF_Property_Homes_Levie.conf` and `Locks_levie.layer` (20 locks: 17 Private, 3 OpeningSoon). The farmhouse sign was stood on the terrain (136.33 to 135.607). `tools/town/probes/doors-levie.json` holds the 57 door leaves within 22 m of the signs. Proof: `island-actions --entity HomeSign_levie_sp_b24,_b25,_b32,_b34,_b51` aimed, 5 of 5 offer `LF_Sign`; pictures of b24 and b34 by day and at 22:00. Merged, in-dev.
- 🟡 (2026-12-03, #6172) Meaux's homes for sale carry For sale signs and prices. `town homes meaux` wrote `Homes_meaux.layer` (12 homes: farmhouse b05 $13000, family houses b29 and b45 $8000, village houses b10, b11, b21, b22, b23, b30, b50 and b55 $6000, cottage b61 $4000; each a house marker and a For sale sign on its entrance wall), the price overlay `LF_Property_Homes_Meaux.conf` and `Locks_meaux.layer` (37 locks from the purpose table). The 11 outbuildings are listed as `leftOut` in `homes.json`, each part of a home above. `tools/town/probes/doors-meaux.json` holds the 137 door leaves within 22 m of the signs, so none stands in a door's swing or walk-up; the b10 sign was stood on the terrain (14.23 to 13.587, `tools/town/terrain/meaux-homes.json`).
- (2026-12-03, #6617) **Every For sale sign lights its own plate at dusk (0.5.0 backport of #6098).** `LF_HouseSaleSign.et` carries an `LF_NightLightComponent` (point light 0.4 m in front of the plate, on 18:00, off 23:00); a for-sale house gets no window glow, so the red plate was black at 22:00. One prefab change covers every town; no layer rows. Merged, in-dev.
- 🟡 (2026-12-04, #6764) Gravette has a dossier, a purpose table and a proposed mapping. `scout Gravette --radius 90` wrote `docs/everon/places/gravette/dossier.{md,json}`; `purpose.json` gives all 19 enterable buildings one purpose (`town doors gravette --planned`: 0 errors): the shop house b01, the pub b02, the workshop b06 (side bay b04) and the hall b09 as `planned` slots, three homes for sale with a tier and a `houseId` (`gravette.home.sp-bNN`: village house b07, family house b14, hillside house b23), the resident home b03, and every other outbuilding locked. `mapping.json` (`proposed`: hall b09, pub b02, shop b01, garage b06, board on b01, turf pole on the hostless plot p4, street-life and parked-cars drops) passes `town map gravette --check --template village`; the lead approves it. Nothing is placed; homes and locks are #6765.
- 🟡 (2026-12-04, #6765, in-dev) Gravette's three homes for sale carry For sale signs and prices, and every other enterable building a lock. `town homes gravette` wrote `Homes_gravette.layer` (a house marker plus a sign on the entrance wall each: village houses b07 and b23 $6000, family house b14 $8000), `LF_Property_Homes_Gravette.conf` and `docs/everon/places/gravette/homes.json`; `locks.mjs gravette` wrote `Locks_gravette.layer` (16 locks: Private 12, Opening soon 4 for the planned pub, shop and hall slots). `town doorprobe gravette` kept the 49 door leaves near the signs (`tools/town/probes/doors-gravette.json`) so each sign stands clear of every door's swing; the b23 sign was stood on the terrain (`tools/town/terrain/gravette-homes.json`). `town doors gravette`: 19 buildings, 0 errors. The mapping (#6773) is `approved` (#6777). The plates have no light of their own at 22:00 yet; a night-fronts card follows (as #6218 for Entre-Deux).
- 🟡 (2026-12-04, #6762) Tyrone has a dossier, a purpose table and a proposed mapping. `scout Tyrone --radius 90` wrote `docs/everon/places/tyrone/dossier.{md,json}`; `purpose.json` gives all 21 enterable buildings one purpose (`town doors tyrone --planned`: 0 errors): the hall b23 as the one `planned` slot, five homes for sale with a tier and a `houseId` (`tyrone.home.sp-bNN`: village house b02, family houses b03 and b25, cottage b08, farmhouse b10), a shed, a garage and a greenhouse sold with them (b06, b11, b15), two resident homes (the townhouse b01, b28), and the rest locked (the occupied farmhouse b35, a garage, two greenhouses, a barn, five sheds). `mapping.json` (`proposed`: hall b23, board on b01, turf pole on the hostless lawn p1, street-life and parked-cars drops) passes `town map tyrone --check --template village`; the lead approves it. Nothing is placed; homes and locks are #6763.
- 🟡 (2026-12-04, #6763, in-dev) Tyrone's five homes for sale carry For sale signs and prices, and every other enterable building a lock. `town homes tyrone` wrote `Homes_tyrone.layer` (a house marker plus a sign on the entrance wall each: village house b02 $6000, family houses b03 and b25 $8000, cottage b08 $4000, farmhouse b10 $13000; the shed b06, shed b11 and greenhouse b15 are left out as parts of b02, b03 and b25), `LF_Property_Homes_Tyrone.conf` and `docs/everon/places/tyrone/homes.json`; `locks.mjs tyrone` wrote `Locks_tyrone.layer` (16 locks, all Private). `town doorprobe tyrone` kept the 50 door leaves near the signs (`tools/town/probes/doors-tyrone.json`) so each sign stands clear of every door's swing; the b10 and b25 signs were stood on the terrain (`tools/town/terrain/tyrone-homes.json`). `town doors tyrone`: 21 buildings, 0 errors. The mapping (#6770) is `approved` (#6777). The plates have no light of their own at 22:00 yet; a night-fronts card follows (as #6218 for Entre-Deux).
- 🟡 (2026-12-04, #6854) Figari has a dossier, a purpose table and a proposed mapping. `scout Figari --radius 120` wrote `docs/everon/places/figari/dossier.{md,json}`; `purpose.json` gives all 33 enterable buildings one purpose (`town doors figari --planned`: 0 errors): the hall b02, the food shop b11 (with its store room b08) and the garage b31 as `planned` slots, nine homes for sale with a tier and a `houseId` (`figari.home.sp-bNN`: village houses b03, b06, b14, mountain cottage b29, cottages b25 and b28, family house b30, farmhouse b10, estate house b27) with a garage and four sheds sold with them, three resident homes (b04, b05, b13), the chapel b21 and kiosk b01 fermé, and every other outbuilding locked. `mapping.json` (`proposed`: hall b02, shop b11, garage b31, board on b01, turf pole on the hostless plot p1, street-life and parked-cars drops) passes `town map figari --check --template village`; the lead approves it. Nothing is placed; the seven fit cards (#6860 to #6866), homes and locks (#6867) and residents (#6868) are filed `hold` until the mapping is approved.
- 🟡 (2026-12-04, #6855) Villeneuf has a dossier, a purpose table and a proposed mapping. `scout Villeneuve --slug villeneuf --radius 120` wrote `docs/everon/places/villeneuf/dossier.{md,json}`; `purpose.json` gives all 31 enterable buildings one purpose (`town doors villeneuf --planned`: 0 errors): the hall b06 and the garage b13 as `planned` slots, seven homes for sale with a tier and a `houseId` (`villeneuf.home.sp-bNN`: family houses b02 and b25, farmhouse b08, village houses b10, b16 and b22, cottage b34) with a garage, a workshop and three sheds sold with them, three resident homes (b15, b21, b28), the chapel b01 and kiosk b04 fermé, and every other outbuilding locked. `mapping.json` (`proposed`: hall b06, garage b13, board on the b04 kiosk, turf pole on the hostless plot p7, street-life and parked-cars drops; no pub or shop, the village has neither) passes `town map villeneuf --check --template village`; the lead approves it. Nothing is placed; the six fit cards (#6874 to #6879), homes and locks (#6880) and residents (#6881) are filed `hold` until the mapping is approved.
- 🟡 (2026-12-04, #6880, in-dev) Villeneuf's seven homes for sale carry For sale signs and prices, and every other enterable building a lock. `town homes villeneuf` wrote `Homes_villeneuf.layer` (a house marker plus a sign on the entrance wall each: cottage b34 $4000, village houses b10, b16 and b22 $6000, family houses b02 and b25 $8000, farmhouse b08 $13000), `LF_Property_Homes_Villeneuf.conf` and `docs/everon/places/villeneuf/homes.json`; the garage b11, workshop b20, garage b17 and sheds b12 and b41 are sold with their houses. `locks.mjs villeneuf` wrote `Locks_villeneuf.layer` (24 locks: Private 21, Closed 2 for the chapel b01 and the kiosk b04, Opening soon 1 for the planned garage b13); the resident homes b15, b21 and b28 are locked until the residents card. `town doorprobe villeneuf` kept the 75 door leaves near the signs (`tools/town/probes/doors-villeneuf.json`). `town doors villeneuf`: 31 buildings, 0 errors. Aim in an island session: `island-actions --area houses` offers `LF_Sign` at all seven plates. The plates have no light of their own at 22:00 yet (the village is near black, only the vanilla lamps pool light); a night-fronts card on `town-draft-villeneuf-<slot>-night` follows.
- 🟡 (2026-12-04, #6867, in-dev) Figari's nine homes for sale carry For sale signs and prices, and every other enterable building a lock. `town homes figari` wrote `Homes_figari.layer` (a house marker plus a sign on the entrance wall each: village houses b03, b06, b14 and mountain cottage b29 $6000, cottages b25 and b28 $4000, family house b30 $8000, farmhouses b10 and b27 $13000; the garage b09, garage b20 and sheds b24, b32, b33 are left out as part of a home), `LF_Property_Homes_Figari.conf` and `docs/everon/places/figari/homes.json`; `locks.mjs figari` wrote `Locks_figari.layer` (24 locks: Private 19 including the resident homes b04, b05, b13 that the residents card fills, Closed 2 for the kiosk b01 and chapel b21, Opening soon 3 for the hall, shop and garage slots). `town doorprobe figari` wrote `tools/town/probes/doors-figari.json` so each sign stands clear of every door's swing. `town doors figari`: 33 buildings, 0 errors; `locks.mjs figari --check` clean; island audit strict clean; `island-actions` aimed at all nine `HomeSign_figari_sp_bNN` rows offers `LF_Sign`.
- 🟡 (2026-12-04, #6926) Le Moule has a dossier, a purpose table and a proposed mapping. `scout "Le Moule" --slug lemoule --radius 120` wrote `docs/everon/places/lemoule/dossier.{md,json}`; `purpose.json` gives all 17 enterable buildings one purpose (`town doors lemoule --planned`: 0 errors): the hall b02 and the garage b10 as `planned` slots, three homes for sale with a tier and a `houseId` (`lemoule.home.sp-bNN`: village houses b01 and b06, farmhouse b21) with three sheds sold with them, two resident homes (b04, b13), the church b03 fermé, and every other outbuilding locked. `mapping.json` (`proposed`: hall b02, garage b10, board on the b03 church kerb, turf pole on the hostless plot p8, street-life and parked-cars drops; no pub or shop, the hamlet has neither) passes `town map lemoule --check --template village`; the lead approves it. Nothing is placed; the six fit cards (#6930 to #6935), homes and locks (#6937) and residents (#6938) are filed `hold` until the mapping is approved.
- 🟡 (2026-12-04, #6946) Lamentin has a dossier, a purpose table and a proposed mapping. `scout "Lamentin" --slug lamentin --radius 120` wrote `docs/everon/places/lamentin/dossier.{md,json}`; `purpose.json` gives all 36 enterable buildings one purpose (`town doors lamentin --planned`: 0 errors): the hall b05 (municipal office), the shop b03 and the garage b47 as `planned` slots, nine homes for sale with a tier and a `houseId` (`lamentin.home.sp-bNN`) with seven outbuildings sold with them, three resident homes (b04, b17, b34), the church b32 and the kiosk b40 fermé, and every other outbuilding locked. `mapping.json` (`proposed`: hall b05, shop b03, garage b47, board on the b01 frontage, turf pole on the hostless plot p5, street-life and parked-cars drops; no pub, fuel station or yard in the survey) passes `town map lamentin --check --template village`; the lead approves it. Nothing is placed; the seven fit cards (#6950 to #6956), homes and locks (#6957) and residents (#6958) are filed `hold` until the mapping is approved.
- 🟡 (2026-12-04, #6911) Morton has a dossier, a purpose table and a proposed mapping. `scout Morton --radius 150 --template village` wrote `docs/everon/places/morton/dossier.{md,json}` (54 buildings, 46 enterable); `purpose.json` gives all 46 one purpose (`town doors morton --planned`: 0 errors): the hall b05 (the municipal office), the pub b04 (the Mortonka), the shop b45 and the garage b12 with its twin b14 as `planned` slots, twelve homes for sale with a tier and a `houseId` (`morton.home.sp-bNN`: town house b10, village houses b17, b36, b46, b47, b51 and b53, family houses b19 and b29, cottages b21 and b34, villa b52) with a workshop, two garages and six sheds sold with them, four resident homes (b02, b09, b25, b28), the clothes store b03, kiosk b01 and church b22 fermé, and every other outbuilding and the two barns locked. `mapping.json` (`proposed`: hall b05, pub b04, shop b45, garage b12, board on the b01 kiosk, turf pole on the hostless plot p8, street-life and parked-cars drops) passes `town map morton --check --template village`; the lead approves it. Nothing is placed; the eight fit cards (#6913 to #6918, #6920, #6921), homes and locks (#6923) and residents (#6924) are filed `hold` until the mapping is approved.
- 🟡 (2026-12-04, #6923, in-dev) Morton's twelve homes for sale carry For sale signs and prices, and every other enterable building a lock. `town homes morton` wrote `Homes_morton.layer` (a house marker plus a sign on the entrance wall each: town house b10 $10000, village houses b17, b36, b46, b47, b51 and b53 $6000, family houses b19 and b29 $8000, cottages b21 and b34 $4000, villa b52 $20000), `LF_Property_Homes_Morton.conf` and `docs/everon/places/morton/homes.json` (the nine outbuildings b08, b13, b18, b26, b32, b42, b44, b48, b54 are `leftOut`, each sold with a home); `locks.mjs morton` wrote `Locks_morton.layer` (33 locks: Private 26, Closed 3, Opening soon 4). `town doorprobe morton` kept the 152 door leaves near the signs (`tools/town/probes/doors-morton.json`); the b29, b52 and b53 signs were stood on the terrain (`tools/town/terrain/morton-homes.json`). `locks.mjs` skipped `sp:b49` in every place (the Saint-Philippe org registry); it now skips it only for Saint-Philippe rows, so Morton's shed b49 gets its lock (`town doors morton`: 46 buildings, 0 errors). Proof: `island-actions --entity HomeSign_morton_sp_b10,...` aimed, 12 of 12 offer `LF_Sign`. The plates light themselves at dusk (#6617).
- 🟡 (2026-12-04, #6957, in-dev) Lamentin's nine homes for sale carry For sale signs and prices, and every other enterable building outside the three slots a lock. `town homes lamentin` wrote `Homes_lamentin.layer` (a house marker plus a sign on the entrance wall each: farmhouses b01 and b06 $13000, village houses b12, b16, b29 and b44 $6000, family houses b19 and b49 $8000, town house b25 $10000), `LF_Property_Homes_Lamentin.conf` and `docs/everon/places/lamentin/homes.json` (the seven outbuildings b15, b30, b33, b37, b41, b48, b50 are `leftOut`, each sold with a home); `locks.mjs lamentin` wrote `Locks_lamentin.layer` (24 locks: Private 22 incl. resident homes b04, b17, b34; Closed 2: church b32, kiosk b40). The hall b05, shop b03 (purpose `exists`) and garage b47 (`flight`, its card is open) carry no lock. `town doorprobe lamentin` kept the door leaves near the signs (`tools/town/probes/doors-lamentin.json`); five signs were stood on the terrain (`tools/town/terrain/lamentin-homes.json`). Proof: `island-actions --entity HomeSign_lamentin_sp_b01,...` aimed, 9 of 9 offer `LF_Sign`. `town doors lamentin --planned`: 36 buildings, 0 errors (without `--planned` the garage b47 reads NO CARRIER until its slot card lands).
- 🟡 (2026-12-04, #6923, in-dev) The Mortonka pub loses its lock marker. `Locks_morton.layer` still held `Lock_morton_sp_b04` (Opening soon) on the pub b04 although its slot is fitted (#6981), so `locks.mjs morton --check` failed; the layer was regenerated (32 locks: Private 26, Closed 3, Opening soon 3) and `--check` is clean. After a slot is fitted, rerun `node tools/town/locks.mjs <place>`. Proof: in an island session `use SCR_DoorUserAction` beside the pub swung its door (state 0 to 0.52) and the server log lists no locked building there.
- 🟡 (2026-12-04, #6923, in-dev) Laruns' fitted hall loses its lock marker. `Locks_laruns.layer` still held `Lock_laruns_sp_b04` on the village hall b04 (status `exists`), so `locks.mjs laruns --check` failed; the layer was regenerated (4 locks left: Private 3, Opening soon 1) and `--check` is clean. After a slot is fitted, rerun `node tools/town/locks.mjs <place>`. Proof: in an island session `use SCR_DoorUserAction` beside the hall swung its door and the server log lists no locked building there.
- 🟡 (2026-12-04, #6923, in-dev) A fitted building loses its lock marker. `Locks_entre-deux.layer` still held `Lock_entre_deux_sp_b23` on the town hall (status `exists` since its slot was fitted), so `locks.mjs entre-deux --check` failed; the layer was regenerated and `--check` is clean. The same pass found `Locks_laruns.layer` (hall b04) and `Locks_morton.layer` (pub b04) stale and fixed them on their own branches; every other place with a Locks layer reads clean. After a slot is fitted, rerun `node tools/town/locks.mjs <place>`. Proof: in an island session `use SCR_DoorUserAction` beside the entre-deux and Laruns halls and the Mortonka pub swung their doors, and the server log lists no locked building at any of the three.
- 🟡 (2026-12-04, #6923, in-dev) A stale lock marker now fails `validate`. `tools/validation/validate-locks-fresh.mjs` runs the logic of `locks.mjs <place> --check` for every place with a `Locks_<place>.layer` (pure file reads, about 1 s, runs on the GitHub runner) and names the place, the stale or missing marker and the fix command (`node tools/town/locks.mjs <place>`). `locks-fresh-selftest.mjs` plants a lock on a fitted slot, a missing marker, a wrong sign key and a hand edit. Main reads clean (12 places, 307 markers). Merged, in-dev.
- 🟡 (2026-12-04, #6937, in-dev) Le Moule's three homes for sale carry For sale signs and prices, and every other enterable building outside the hall and garage slots a lock. `town homes lemoule` wrote `Homes_lemoule.layer` (a house marker plus a sign on the entrance wall each: village houses b01 and b06 $6000, farmhouse b21 $13000), `LF_Property_Homes_Lemoule.conf` and `docs/everon/places/lemoule/homes.json` (the sheds b07, b08, b20 are `leftOut`, each sold with a home); `locks.mjs lemoule` wrote `Locks_lemoule.layer` (12 locks: Private 11 incl. resident homes b04, b13; Closed 1: church b03). The hall b02 (`exists`) and garage b10 (`flight`, its card is open) carry no lock. `town doorprobe lemoule` kept the door leaves near the signs (`tools/town/probes/doors-lemoule.json`); the three signs stand on probed terrain (`tools/town/terrain/lemoule-homes.json`). Proof: `island-actions --entity HomeSign_lemoule_sp_b01,_b06,_b21` aimed, 3 of 3 offer `LF_Sign`. `town doors lemoule --planned`: 17 buildings, 0 errors (without `--planned` the garage b10 reads NO CARRIER until its slot card lands).
- 🟡 (2026-12-05, #7041) Étoupe, the hamlet 1.2 km east of Saint-Philippe, has a dossier, a purpose table and a proposed mapping. `scout "Étoupe" --slug etoupe --radius 190` wrote `docs/everon/places/etoupe/dossier.{md,json}` (45 buildings incl. 12 ruins; 190 m rather than 120 so the farmhouse b17 and the fuel station b21, b32 are counted); `purpose.json` gives all 18 enterable buildings one purpose (`town doors etoupe --planned`: 0 errors): the hall b01 as a `planned` slot, two homes for sale with a tier and a `houseId` (`etoupe.home.sp-bNN`: family house b10 T3, farmhouse b17 T5) with the sheds b12 and b15 sold with them, two resident homes (b35, b44) with their sheds b45 and b36, and every other outbuilding locked. The barn b13 (shared by the `chopyard` and `stillbarn` sites) and the fuel-station kiosk b32 (`roadfuel`) keep their purpose and slots; the station shop b21 stays vanilla. `mapping.json` (`proposed`: hall b01 with the board on its kerb, turf pole on the hostless plot p3, street-life drops on b10, b17, b44, parked-cars drops on b10, b17, b35, b44; no pub, shop or garage, the hamlet has none that suits) passes `town map etoupe --check --template village`; the lead approves it. Nothing is placed; the five fit cards (#7083 to #7087), homes and locks (#7088) and residents (#7089) are filed `hold` until the mapping is approved.
- 🟡 (2026-12-05, #7043) Durras, the farm village beside Black Lake, has a dossier, a purpose table and a proposed mapping. `scout "Durras" --slug durras --radius 190 --template village` wrote `docs/everon/places/durras/dossier.{md,json}` (52 buildings incl. 5 ruins; 190 m rather than 120 so the farmhouse b44 and the garage b41 are counted); `purpose.json` gives all 31 enterable buildings one purpose (`town doors durras --planned`: 0 errors): the pub b01, the hall b02 (townhouse) and the garage b41 as `planned` slots, six homes for sale with a tier and a `houseId` (`durras.home.sp-bNN`: b05, b09, b17, b40 T2, b12 T3, b30 T5) with the sheds and barn sold with them, four resident homes (b04, b18, b36, b44) with their outbuildings, and the sheds b06, b39, b45 and the barn b51 locked. `mapping.json` (`proposed`: pub b01 with the board on its kerb, hall b02, garage b41, turf pole on the hostless plot p5, street-life drops on b04, b05, b12, parked-cars drops on b05, b09, b12, b17, b30; no shop, fuel or depot, the village has none that suits) passes `town map durras --check --template village`; the lead approves it. Nothing is placed; the seven fit cards (#7130 to #7136), homes and locks (#7137) and residents (#7138) are filed `hold` until the mapping is approved.
- 🟡 (2026-12-05, #7042, in-dev) Kermovan, the fishing hamlet on Tyrone Bay 2.2 km from Saint-Philippe, has a dossier, a purpose table and a proposed mapping. `scout "Kermovan" --slug kermovan --template village --radius 190` wrote `docs/everon/places/kermovan/dossier.{md,json}` (73 buildings incl. 47 ruins, 14 with a door and an interior, 8 free plots); `purpose.json` gives every enterable building one purpose (the 14 dossier buildings in `buildings`, the 15 boathouses and fisherman's sheds in `portBuildings`, because the scout only counts naval pieces); `mapping.json` (status `proposed`) maps the hall b08, board, garage b12, turf plot p8 and street-life and parked-cars drops on homes, and no pub, shop or fuel slot. `town doors kermovan --planned`: 14 buildings, 0 errors; `town map kermovan --check --template village` passes. Nothing is placed; the fit cards (hall #7115, board #7116, turf #7117, garage #7118, street-life #7119, parked-cars #7120), homes and locks (#7121), residents (#7122) and the scout follow-up (#7123) are filed `hold` until the mapping is approved.

# Illicit chains

### `LF_ChainCatalog` — `Feature/Chains/` (#416, M2 Underworld)
- ✅ A chain is config: `m_aChains` in `Configs/Resources/ResourceChains.conf` (the M1
  catalog, extended). A chain has a tier (1 to 5), steps in order, equipment, and heat settings.
  A step names the station type it needs, its inputs and outputs (the `LF_ProcessAction`
  recipe rows), the hands-on work units one batch takes (`m_iWork`), a licence
  (`LF_ELicenseType`, `UNEMPLOYED` = no gate), a minimum level in the job it names
  (`m_sLevelJob`, CIVILIAN by default; #749), and an equipment id.
  A pack adds a chain with an `m_aChains` row in a chain overlay listed in its mission header (#5269); there is no script.
- ✅ **A bad chain disables only itself.** `LF_ChainCatalog.Build` validates each row (no id,
  tier out of range, no steps, no station, no work, a malformed recipe, unlisted equipment,
  duplicate ids, negative heat, a prefab that does not load); a failure logs
  `[LFDebug:Chains] chain <id> disabled: <reason>` and the other chains load. Lookup is
  `FindChain` / `FindStep`; a disabled chain returns null.
- ✅ **Gates.** `LF_ChainGate.Evaluate` (pure) and `ForPlayer` (server) refuse a worker without
  the licence, below the level, or not carrying the equipment, in that order, with the keys
  `#LF-Chain_NeedLicense`, `#LF-Chain_NeedLevel`, `#LF-Chain_NeedEquipment`. Equipment is an item
  the worker carries (priced for a shop), so owning it persists with the inventory.
- ✅ **Heat settings** per chain: `m_fPerWork`, `m_fDecayPerSecond`, `m_fMax`, `m_fRangeM`.
- ✅ **Cook mistakes** (#2854, pure rules): `LF_ChainMistakes` rolls a seeded chance per work tick, keeps a hidden strike count (`LF_ChainStrikes`, session-only: a restart forgives it), ruins the batch at `maxMistakes` (0 = never fails) and gives a cue level 0/1/2. Approved chains only (moonshine, tobacco, counterfeit papers); the station wiring is #2855.
- 🧪 **A worked batch can fail** (#2855): a step's `m_iMistakeChancePct` and `m_iMaxMistakes` (both 0 by default, so a step without them runs as before; in the core config only the moonshine still has them, 6 % and 3) make each work tick at a station roll `LF_ChainMistakes`. A strike shows off-colour smoke on the station (replicated cue, thicker one strike from ruin). The ruining strike stops the station; after `m_iRuinDelayMs` (default 4 s) it blows: the batch is lost with no product, characters within `m_fBlastRadiusM` take `m_fBlastDamage` explosive damage through the base game's damage manager, a vanilla explosion effect plays on every machine, the site heat goes to its cap and the bus hears `LF_OnChainBatchRuined`. The blast has no instigator, so it checks for itself (#2882): a character standing in a safe zone (`LF_Zones.BlocksPlayerDamageAt`) is spared, a wall or ground between the still and the character's torso shields them (a trace, the first hit must be the character), and a blast still queued when an admin switches the Chains system off is cancelled (the ruined batch is dropped, no heat, no event, no damage). Test: `LF_Test_ChainCookFail`.
  `LF_ChainHeat` does the arithmetic (`AfterWork`, `AfterDecay`, `RangeAt`); the per-site number
  and the trace that reads it come with the stations (#417) and the smell (#418).
- ✅ The core ships one neutral example, `cider` (tier 1, one `barrel` step, apples to juice).
- Test: `chains/config` (LOGIC).

### Hands-on stations — `Feature/Chains/` (#417, M2 Underworld)
- ✅ **A station is a component, not a timer.** `LF_ChainStationComponent` is one shape for a barrel,
  a still, a press or a cooker; the step it runs comes from config (`m_sChainId`, `m_sStepId`).
  A worker `Load`s a batch (the step's inputs leave their inventory, all or none), `Work`s it
  with a held action that adds one unit of work, and `Collect`s the product. No menu and no
  progress bar: the offer changes with the station state, and the work prompt says in words how
  far along it is (`#LF-Chain_Work_Fresh`, `_Mid`, `_Late`).
- ✅ **Progress belongs to the station.** Every accepted unit adds to the same number, whoever does
  it, so two workers on one barrel finish it in half the time, and three workers on three barrels
  clear three batches in the time one worker clears one. The server rate-limits each worker per
  station (`m_iMinTickMs`, 1200 ms against a 2 s hold), checks reach (`m_fReach`, 3.5 m), the
  hideout access when the barrel carries `LF_HideoutMachineComponent`, and the licence, level and
  equipment gates. Refusals toast `#LF-Chain_*` keys and log `[LFDebug:Chains]`.
- ✅ **Site heat** (`LF_ChainSites`): stations with the same `m_sSiteId` share a number that rises
  with accepted work (`m_fPerWork`), fades with time (`m_fDecayPerSecond`, computed when read) and
  caps at `m_fMax`. `GetHeat`, `GetRange` and `GetWarmSites` are what the smell and smoke trace
  (#418) reads. Heat is not saved; a restart starts every site cold.
- ✅ **Bus events** `LF_OnChainStep` (load, ready, collect) and `LF_OnChainWork` (each accepted
  unit, with the site heat and smell range). See `docs/architecture/events.md`.
- ✅ **A half-finished batch survives a restart.** Payload `chainstations`, save version 20,
  matched by the station's `m_sStationKey` (unique and stable, not the entity id). A saved batch
  that arrives before its station waits and is applied when the station registers; a batch for a
  chain or step the station no longer runs is dropped and logged. Loading twice converges.
- 🧪 **Timed steps** (#5519; WORLD `chains/timed-step`, PERSISTENCE `persist/chain-timed-restart`). A step row with `m_iCureSeconds` above 0 is timed: the load takes the inputs and starts a clock (server unix seconds), Work is refused (`WRONG_STATE`), and the batch is ready once the seconds have passed; anyone in reach collects. The station holds the seconds passed as its progress (needed = the cure), so the `chainstations` save keeps the time left across a restart, keyed by `m_sStationKey` or the `name:` fallback; downtime does not count. A row saved under another need (the rack was 6 Work presses before) restores as the same share of the cure; a finished one stays finished. A 10 s server tick per curing station reads the clock (the ready flip, the replicated percent, `ready` on the bus once); a collect and a save read it too. The WORK row stays on a curing station, greyed (`#LF-Chain_Curing`), named `#LF-Chain_Cure_Left` ("Ready in about N min", whole minutes rounded up: exact on the server, from the replicated percent on a client). Hands-on steps (`m_iCureSeconds` 0, the default) run exactly as before. Harness: `chainclock skip <seconds>` (dev-gated) moves every timed station's clock on; smoke-run uses it for the rack.
- 🧪 **Aging steps** (#5715, D18; PERSISTENCE `persist/chain-aging-real-time`). A timed step row with `m_bAging 1` counts real time, server downtime included: a barrel set at night is ready in the morning. The `chainstations` payload still restores the seconds the batch had at the save; the `chain_aging` save section (`LF_ChainAgingSavePayload`, read after it) holds the unix second each curing aging station was saved and moves its clock back by the downtime, so the batch settles at once and is ready if its time passed while the server was down (`[LFDebug:Chains] station <key> aged N s while the server was down`). A save stamped in the future counts no downtime; a station that registers after the load picks its row up on its own restore; a save without the section counts none (the #5519 rule). `m_bAging 0` (the default; the tobacco rack) keeps the #5519 rule: the time left at the save is the time left after the restart. The moonshine, juice and timber rows turn it on in their own cards (SC-2 to SC-4).
- 🧪 **Moonshine ages 8 hours in a barrel and sells 25% higher** (#5716, D18; pack test `everon/moonshine-aging`, PERSISTENCE, pack leg of `wt e2e`). The core `moonshine` chain stays as it is (a pack overlay cannot rewrite a core chain id). The pack adds the chain `moonshine_aged` (`LF_Everon1989/Configs/Chains/LF_Chain_Moonshine_Everon1989.conf`, listed in the Everon header and the playtest-town header): one step `age` at a barrel, 6 moonshine bottles in, 6 aged bottles (`Prefabs/Items/Contraband/LF_MoonshineAged.et`, the plain bottle with its own name) out after 28800 s, with no work, an aging step (#5715: the clock runs while the server is down). The buyer pays $100 for an aged bottle against $80 for a plain one (`Configs/Crime/LF_BuyerPrices_Everon1989.conf`, +25%). The restart leg seeds a batch with 600 s on its clock in `Annex_Chains_Aging_Barrel` (grid cell `chain-barrels`, chain `moonshine_aged`) and checks after the reload that the batch is further along than the 600 s it had at the save. ⚠️ No barrel in the still barn runs `moonshine_aged` yet (the barn layer is a fitted town place; a station row there is its own card), so players cannot age a batch until one is placed. The economy line is SC-12's.
- 🧪 **Juice ferments 2 hours in a barrel and sells about 25% higher** (#5717, D18; pack test `everon/juice-aging`, LOGIC). The pack adds the chain `juice_aged` (`LF_Everon1989/Configs/Chains/LF_Chain_Juice_Everon1989.conf`, listed in the Everon and playtest-town headers; the core `cider` chain is untouched): one step `ferment` at a barrel, 6 apple juice in, 6 aged juice (`Prefabs/Items/Drinks/LF_AppleJuiceAged.et`, the plain bottle with its own name) out after 7200 s, with no work, an aging step (#5715: the clock runs while the server is down). The market stall trader (`LF_UniversalTrader_Everon1989.et`) takes the aged bottle and pays $23 against $18 for fresh juice (+28%, D18's 22.5 rounded up to whole dollars); the price board posts it. The Saint-Philippe orchard now stands a `LF_ChainBarrel` (kit row `orchard-ferment-barrel`, station key `Orchard_Ferment`, site `orchard_site`, chain `juice_aged`, step `ferment`) 2.4 m from the juicer, so players press juice at the stall and ferment a batch there; no restart leg of its own, the aging clock is proved by `persist/chain-aging-real-time`. The economy line is SC-12's.
- 🧪 **A placed station with no key is saved under its entity name** (#5529; PERSISTENCE
  `persist/chain-station-name-key`). The drying racks of both leaf clearings and the still-barn press set no
  `m_sStationKey`, so a loaded batch was never saved and a restart lost the leaves. A station with an empty key
  now takes `name:` plus its layer entity name (unique in the world, stable across restarts, as placed storages
  already do; the prefix keeps it apart from row keys); a key set on the row still wins. Play mode only. A station spawned in script has no name and stays unsaved, as before.
- ✅ The core ships `Prefabs/Chains/LF_ChainBarrel.et` (the vanilla open metal barrel with the
  station component, the sound data and the three actions) and three of them on DebugWorld at
  `300 0 322`, `304 0 322` and `308 0 322` (`Street_Chains.layer`, site `Chains_Site`, chain
  `cider`: 4 apples to 1 apple juice, 8 units of work). Work plays the vanilla pick-up gesture and
  `SOUND_PICK_UP`; better animation and sound follow the animation pipeline (#340).
- ✅ `LF_ProcessAction.TryConsumeInputs` / `RestoreInputs` are the all-or-nothing input removal the
  instant processors already did, extracted so the stations share it.
- Tests: `stations/progress` (LOGIC), `stations/world` (WORLD), `persist/chain-stations-roundtrip`
  (PERSISTENCE). The suite's version checks now read 20.
- ✅ **Moonshine (#420, tier 1, config only).** `moonshine` in `ResourceChains.conf`: `mash` at a
  barrel (4 plums and 2 cabbages to 2 water bottles of wash, 12 work), then `distill` at a still
  (2 bottles of wash to 1 `Moonshine` bottle, #2001, 16 work). No gate; heat 3 per work, range 60 m.
  A third step, `pack` (#2441, station type `bench`, 6 bottles to 1 `LF_ContrabandCrate`, 10 work), makes the crate the
  convoy (barn to pub) carries; a bench is a `LF_ChainBarrel` placed with `m_sChainId "moonshine"` and `m_sStepId "pack"`
  (grid cell `slice-2441`; the town bench is #1935). Steps carry `m_bGoods`: `distill` sets it so the bottle stays
  chain goods for an officer search now that the crate is the last step. `Prefabs/Chains/LF_ChainStill.et`
  is the barrel prefab with the boiler mesh and `distill`. The hidden DebugWorld site
  (`Street_Moonshine.layer`, site `Moonshine_Site`) has three barrels at `380/384/388 0 300`
  and a still at `384 0 305`, about 150 m from the police station. Test: `chains/moonshine`
  (WORLD); `chains/moonshine-crate-pack` (WORLD) drives the bench. No save change.
- ✅ **Smoke and smell (#418).** `LF_ChainTrace` (server): the first accepted work wakes one 5 s
  timer that runs only while a site is warm or a station still smokes; nothing is checked per frame.
  Each sweep sets every station's smoke level from its site heat (`LF_ChainTrace.SmokeLevel`:
  none, then thirds of `m_fMax`; the level is a replicated int on `LF_ChainStationComponent`, so it
  changes only at a threshold and a late joiner sees it) and lets every player inside the
  heat-scaled range (`LF_ChainSites.GetRange`) notice the smell: on-duty officers get
  `#LF-Chain_Smell_Officer`, everyone else `#LF-Chain_Smell_Witness`, once per listener and site per
  60 s. Smoke is the vanilla `Smoke_Smokestack_Medium` (levels 1 and 2, scaled 0.5 and 1) or
  `_Big` (level 3), a local particle on every non-dedicated machine. Each notice is an
  `LF_OnChainSmell` on the bus; `LF_ChainSmellLead` turns it into a police service call
  (`#LF-Chain_SmellLead`, one per site per 5 min) so dispatch logs and radios it and the service
  board pins it. NPC witnesses do not smell yet. Test: `chains/trace` (LOGIC). Heat is still not
  saved; no save change.
- ⚠️ Not built: nothing in this section. Manual: three
  players on three barrels, see the PR.


- **Moonshine barn in the hills (#3402).** Place `stillbarn` (a lone vanilla barn about 1 km from Saint-Philippe, no sign, no POI) holds three mash barrels, a still and a packing barrel on one site id (`stillbarn_site`, shared heat), plus a laundering bench with its own site id, with hay, crates and two lamps. Kit `stillbarn`, layer `Place_stillbarn_1.layer`. Manual: run one batch mash to a packed crate, see the PR.

- **Amount class on goods (#4201, CR-F1).** `LF_GoodsClass.FromUnits(units)` maps a load to `LF_EGoodsClass`: A is 1 to 2 units, B is 3 to 10, C is 11 and up, NONE for zero or less; `Letter` gives "A", "B" or "C" for a charge sheet line. Pure rules and no player-visible change yet: the law book (Police, PO-L) reads the class and decides the charge, and a later card tags the pharmacy stock. Test: `chains/goods-class` (LOGIC).

- **Leaf stages, dried leaf and drying rack (#5263, 0.4.0 SO-8).** Pack props for the untaxed-tobacco chain (D6): three plant stages `LF_TobaccoLeaf_Stage1..3` (vanilla burdock meshes at 0.5, 0.8 and 1.3 scale, each with the plant Harvest and Inspect actions, like the cabbage stages), the item `LF_TobaccoLeafDried` (tobacco contraband marker, so a stop search lists and seizes it) and the wooden `LF_DryingRack` (vanilla clothesline frame, `LF_ChainStationComponent` for chain `tobacco` step `dry`, `RplComponent`, Load / Work / Collect rows). The chain and crop rows that use them are SO-7 and SO-9; until SO-9 adds the `tobacco` chain, the rack refuses work and logs `LF_Debug.Error` (the station key is set per placed rack). Test: `everon/drying-rack` (WORLD, pack). Look: `tools\cli look grid:slice-5263`.
- **Leaf: the illicit crop (#5266, 0.4.0 SO-7).** The pack crop catalogue (`LF_Crops_Everon1989.conf`) adds `tobacco_leaf` on the existing free planting (open ground, `LF_Plants.PlantAs`): `m_bLegal 0`, seed `LF_TobaccoSeeds`, harvest four `LF_TobaccoLeaf` (green leaf, tobacco contraband marker like the carton), the three SO-8 stage prefabs, ripe in 25 minutes (1500 s since #5611; it was 40), a watering every 5 to 15 minutes (so at least one watering before ripe), ripe for 60 minutes before it rots. With the 15 minute rack the first carton sells about 45 minutes after planting. A packet of seeds is the `leaf_seeds` row of the south outpost stock table, $15 for anyone. `m_bLegal` is still read nowhere, and the hidden-crop spec (#809) stays open. Test: `everon/tobacco-crop` (WORLD, pack).
- **Two hidden leaf clearings: sites chosen, not yet fitted (#5278, 0.4.0 SO-12, part 1).** The places `leaf-clearing-1` and `leaf-clearing-2` (template `leaf-clearing`, one hostless slot `plot`, `poi` none: no sign, no map marker) are scouted and mapped, with the kit `tools/town/kits/leaf-clearing.json` (a 14 x 12 m planting patch, a water barrel and bucket, an `LF_DryingRack`, every row `"mount": "terrain"`). Sites were found by scanning the island's trees for open ground ringed by woods with no building within 110 m: clearing 1 is on plot p1 of the survey at x 5021, z 9490, about 530 m south-west of the still barn; clearing 2 is on plot p1 at x 6518, z 4950, about 250 m north-east of the south outpost barn. Dossiers and mappings in `docs/everon/places/leaf-clearing-1/` and `-2/`. The layers `Place_leaf-clearing-N_plot.layer`, the vegetation clearing, the look pictures and the audit come in the two `town-draft-leaf-clearing-N-plot` cards.
- **Leaf clearing 1 fitted (#5278, SO-12).** `Place_leaf-clearing-1_plot.layer` puts the water barrel, bucket and `LF_DryingRack` on the probed ground of plot p1 (kit `leaf-clearing-1`, cut from `leaf-clearing` so each clearing keeps its own tree list), and the kit's 3 boxed `clear` entries hide the 5 trees and the stump in the 20 x 18 m planting patch. Hidden: no sign, no map marker. A cabbage seed plants on the patch (`plantsync plant`); the forest boulder 0.6 m from the patch's west edge refuses a seed on its own spot (open-ground rule). `town vegetation` now sizes its scan sphere by the ground height (the scan is centred at y 0, so on a 46 m hill a radius of 18 found no trees).
- **Leaf clearing 1 registers its place (#5244).** The `leaf-clearing` template lists the kind `LeafClearing`, so `town fit --refit` adds a hidden `LF_PlaceComponent` (id `leaf-clearing-1.plot`, no sign, no map marker) to `Place_leaf-clearing-1_plot.layer`; the kit rows and the boxed tree clearing are unchanged. Rumor rows can now name the clearing as a place.
- **Tobacco chain rows (#5269, 0.4.0 SO-9).** The pack overlay `Configs/Chains/LF_Chain_Tobacco_Everon1989.conf` (listed in both pack mission headers) adds chain `tobacco`, tier 1, `m_bContraband 1`, bulk 1: step `dry` at station type `drying_rack` turns 8 green leaves into 8 dried leaves (a 900 s timed step: #5519 made it timed at 1800 s, #5611 cut it to 900 s; no work), step `press` at the HO-6 hideout press (`hideout_press`, `StillBarnPress.et`) turns 4 dried leaves into 1 `LF_CigaretteCarton` (8 work units), the carton the bar buyers already take. `LF_ResourceChainCatalog` now merges an overlay's `m_aChains` rows like its machines (an id the config already has is refused and logged). Drying is a timed step since #5519: 15 minutes on the rack with no work (#5611). Test: `everon/tobacco-chain` (WORLD, pack).
- **Leaf clearing 2 fitted (#5278, SO-12).** `Place_leaf-clearing-2_plot.layer` puts the water barrel, bucket and `LF_DryingRack` on the probed ground of plot p1 (kit `leaf-clearing-2`, cut from `leaf-clearing`; the plot slopes 69 to 85 m but the 14 x 12 m patch rests within 1.5 m), and the kit's 12 boxed `clear` entries hide the 28 trees and bushes of the hedgerow in the planting patch. Hidden: no sign, no map marker. A cabbage seed plants on the patch (`plantsync plant`).
- **Leaf clearing 2 registers its place (#5244).** The same `LeafClearing` kind from the `leaf-clearing` template: `town fit --refit` adds a hidden `LF_PlaceComponent` (id `leaf-clearing-2.plot`, no sign, no map marker) to `Place_leaf-clearing-2_plot.layer`; the kit rows and the boxed hedgerow clearing are unchanged.
- 🧪 **Watchdog farmer at leaf clearing 2 (#5289, crime C4, 2026-11-30).** Kit `leaf-clearing-2` gains the row `leaf-watcher-farmer` (`LF_Watcher_Farmer`, class `LF_NpcBaseEntity`, mounted on the probed ground): one farmer stands on the farm track beside the wheat field west of the meadow (10 m west, 14 m north of the plot centre, facing east); about 17 m from the patch centre, so the patch and the open meadow round it are in his sight. He carries `LF_WatcherComponent`, so a player who plants, waters or harvests leaf within 30 m of him with a clear line is reported to the police (one lead per clearing per 30 min); a player who works out of his sight or beyond 30 m is not. Refitted with `town fit --refit --terrain`; strict placement audit 0 findings, busiest cell 3 of 150.
- 🧪 **Watchdog farmer at leaf clearing 1 (#5289, crime C4, 2026-11-30).** Kit `leaf-clearing-1` gains the row `leaf-watcher-farmer` (`LF_Watcher_Farmer`, class `LF_NpcBaseEntity`, mounted on the probed ground): one farmer stands on the footpath east of the patch (15 m east, 1 m south of the plot centre, facing west across the clearing), the edge of the pines beside the wheat field. He carries `LF_WatcherComponent`, so a player who plants, waters or harvests leaf within 30 m of him with a clear line is reported to the police (one lead per clearing per 30 min); a player who works out of his sight or beyond 30 m is not. Refitted with `town fit --refit --terrain`; strict placement audit 0 findings, busiest cell 3 of 150.
- 🧪 **An aging barrel in the still barn (#5716, merged, in-dev).** Kit `stillbarn` gains the row `source-still-barn-aging` (`LF_ChainBarrel`, station key `StillBarn_Aging`, site `stillbarn_site`, chain `moonshine_aged`, step `age`) on the back wall between the third mash barrel and the still, inside the hideout, so a player can put 6 moonshine in and collect 6 aged bottles 8 real hours later. #5796 added the chain but no barrel on the island ran it. Refitted with `town fit --refit`: `Place_stillbarn_1.layer` gains `Fit_stillbarn_1_source_still_barn_aging`; strict placement audit 0 findings; look interior before and after in `website/public/docs-images/5716/place-stillbarn-1-interior-*.png`.

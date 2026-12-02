# Island polish: the whole of Everon, playable and marketable

**Direction (maintainer, 2026-12-02).** No new features. Make the entire Everon island very playable, polished and
marketable with what already exists: placements, interactions and user interfaces finished. Populate every town,
village and site with our existing props, NPCs, shops, signs and lights (not only fixes of what is there); rebuild in
Blender any model that looks janky; go deep on placement so nothing floats, sinks, clips or blocks a door; every
interaction works on a dedicated server; every UI screen is polished. The 0.6.0 plan is dropped
([next-release-0.6.0.md](next-release-0.6.0.md)).

**How it runs.** One epic, one chapter per area, slice cards of 30 to 45 minutes in the format of
[slice-card.md](../process/slice-card.md), dispatched from `tools\cli slice list <chapter> --ready`
([roadmap-pipeline.md](../process/roadmap-pipeline.md)). An island slot card works in its own
`town-draft-<place>-<slot>` worktree (the card's `worktree:` field; `tools\cli brief town`), one slot per branch. No card
carries `hold`.

**The bar every slot card meets** (acceptance on each card):

- `tools\cli look place:<place>/<slot>` before and after, outside and `--interior auto`, plus one look at 22:00; the
  `polish` checklist ticked against the pictures in the PR.
- `tools\cli audit placement --world MainWorld --strict` reports nothing on the slot's layer: no floating or sunk prop, no
  clip through a wall, no prop in a door swing or doorway lane, no action standing off its mesh, nothing unreachable.
- `town fit <place> <slot> --check` clean; every action row offered from where a player stands
  (`interaction-points-proof`).
- Populated with what exists: vanilla props first (`docs/everon/catalog-props.md`), then our kits and prefabs. A prop
  that looks wrong goes to the Assets chapter; it is never a reason to leave a slot bare.
- Lit at night: lamp meshes get `LF_LanternGlow`, fires `LF_CampFlame`, fronts get `Lights_<place>.layer` rows.

## Survey (2026-12-02, `origin/main` e653f4c3)

Sources: every `docs/everon/places/*/mapping.json` against `tools/town/claims/` (128 claims), `tools\cli town check
saint-philippe`, the main guard's island audit of the same head (`audit placement --world MainWorld --strict`: 0 new
findings, 31 in the baseline), `docs/everon/places/saint-philippe/purpose.json`, `docs/asset-inventory.md`, the UI sweep
of 2026-11-27 and the playtest rounds in `docs/playtest/rounds/`. No new `look` was queued for the survey; each card
takes its own before picture.

| Area | Fitted slots | Mapped, not fitted | Homes / locks / night fronts | Open findings |
|---|---|---|---|---|
| Saint-Philippe (town, 128 buildings) | 63 | bins, loot, tow-yard (b29), memorial (b07), fuel-run (b107), night-lights | homes 32 of 55; locks, residents and night fronts layers exist | 1 budget error, 14 audit warnings, 4 slots "needs-hook" |
| Saint-Philippe harbour (47) | 8 | fish-counter, chandler, lockers, quay-fishing / fishing-quay, taxi | in Saint-Philippe's tables | 2 baseline findings |
| Saint-Philippe districts (77) | 1 (garage) | house (b14), fuel (b09) | in Saint-Philippe's tables | |
| Saint-Philippe farm west (51) | 0 | no mapping | none | |
| Montignac (164, mapping proposed) | depot, turf | hall, pub, shop, garage, house, factory, board, taxi | none | |
| Meaux (61) | speedtrap, turf | hall, pub, shop, garage, house, board, taxi | none | |
| Levie (56) | pub, turf | hall, shop, garage, house, depot, board, taxi | none | |
| Chotain (37) | pub, turf | hall, shop, garage, house, board, taxi | none | |
| Entre-Deux (24), Laruns (12), mappings proposed | turf | hall, board | none | |
| Provins (8) | 0 | no mapping | none | |
| Work sites (17 places) | 17 slots | scrapyard dealer (b11), dump (p3) | n/a | sawmill sunk desk and clipping boards; road fuel payphone through the roof; cove bench sunk |
| Outlaw, prison, law (9 places) | 20 slots | none | n/a | prison work hall stations at bare walls (#5939) |
| Coast and air | airfield 3, lighthouses 5, mast 1 | none | n/a | hangar pad decal and windsock (#5387) |

**Every building has a purpose.** Only Saint-Philippe has a purpose table (`purpose.json`: a home for sale, b store,
c resident, d civic, e locked). Its 130 rows still say `planned` for nine stores that are fitted now. No other place has
one, so every village house is an unpurposed open door today: each village chapter starts with its table, then homes,
residents, locks and night fronts follow it.

**Static check, Saint-Philippe.** `town check saint-philippe`: 63 of 69 mapped slots fitted, 2,767 entities, 4 lights
plus 216 unshadowed fills; ERROR `general-store` over the building budget (325 > 300 entities); `bar`, `square-life`,
`bank-beat` and `helipads` have destruction "needs-hook" (no place marker to carry `LF_FittedBuildingComponent`, D15).
The other 52 warnings say a kind is in no system's `m_aPlaces` (layer right, nothing looks it up): not a player defect.

**Island audit warnings (all in the baseline, so the gate does not stop them; the cards burn them down).**

| Slot | Finding |
|---|---|
| saint-philippe/arrival | the town hall clerk clips the shell (the first NPC a new player meets) |
| saint-philippe/board | the town map sign's action stands 2.7 m from any mesh: never offered |
| saint-philippe/cafe | the till's action 1.41 m off its mesh: never offered |
| saint-philippe/taxi | the taxi pad's action 1.18 m off: never offered |
| saint-philippe/fuel | the kiosk shop row 0.65 m off; something stands in the kiosk doorway (twice) |
| saint-philippe/org | the registry desk in the cabin door's swing; the cabin doorway blocked |
| saint-philippe/parcel | the post office sign in the kiosk door's swing |
| saint-philippe/parcel-drops | drop b05 unreachable |
| saint-philippe/newsagent | the till hangs off the pavement edge (1.21 m drop) |
| saint-philippe/pond | the bench hovers 3.4 cm |
| saint-philippe barn shop (seed-feed or farm-supply) | props on 48% of the floor (limit 30%) |
| everon-sawmill/yard | the desk sunk 7.4 cm; a board stack clips and stands through a surface |
| fishermansbay/cove | the bench sunk 3.7 cm; the cove pitch black at night, the spot marker a bucket |
| roadfuel/fuel | the payphone through the station roof; the kit drifts from its layer on a refit (#5499) |

## Priorities, by area

Player value first: the spawn town and the places used in the first hours, then the work sites of hours 2 to 20, then
every other town, then the outlaw and remote sites. Assets, interactions and UI run beside the areas from day one.

### 1. Saint-Philippe: the first hours (chapter C1)

The first two hours: hostel, clerk, the town board and map, general store, café, bank and ATMs, clinic, police, labour
office, car lot, fuel station, orchard, market, farm, wheat field, woodlot and timber merchant, parcel and postal drops,
taxi and bus stops, newsagent, pond, org registry. Fix order: the arrival clerk clip, the town map sign that never offers
its row, the general store over budget, the café, taxi and fuel tills that are never offered, the kiosk and cabin
doorways, the labour counter nobody could reach (#4684), then the deep pass of each other slot.

### 2. Saint-Philippe: the rest of town (C2)

The 37 other fitted slots (shops, range, jail, churches, decoration slots), the six mapped and empty slots (tow yard and
impound pad #5471, fuel run, memorial, bins, loot, night lights), then the purpose table refresh, the 23 homes not yet
for sale, residents' houses, locks and night fronts.

### 3. Harbour, districts and farm west (C3)

The harbour's fish counter, chandler, lockers, quay fishing and taxi are mapped and empty; the eight fitted harbour
slots get the deep pass; the districts' house and fuel get fitted; the farm west gets its first mapping.

### 4. Work sites (C4)

Coalman's Brow (dress the grass into a quarry, #4906), East Rise (car access #5501), Highstone, the smelter, the power
plant buyer (#4907), the sawmill (sunk desk, clipping boards), both leaf clearings, the NE truck yard, the farm compound,
the road farm, the road fuel stop (payphone through the roof, #5499, crew till #5448), Fisherman's Bay (sunk bench, dark
cove), Black Lake, the scrapyard (plus its empty dealer and dump slots).

### 5 to 8. Montignac, Meaux, Levie, Chotain (C5 to C8)

Each village: approve the mapping and add street-life and parked-cars slots; a purpose for every building; fit the hall,
bar, shop, garage, house, board and taxi slots from existing kits; deep pass of what is fitted (Levie's and Chotain's
bars, Montignac's fuel depot, Meaux's speed trap, the turf poles); homes for sale, residents, locks, night fronts; a
ready gate (`town check --complete`, `town-reach`).

### 9. Hamlets (C9)

Entre-Deux and Laruns (mappings proposed: approve, fit hall and board, homes and locks, night fronts) and Provins (map
it, fit a board).

### 10. Outlaw, prison and law sites (C10)

Both rebel outposts (the south quartermaster, #4684), the chop yard, still barn, bunker, boat contact, the Correctional
Center (the work hall stations at bare walls, #5939), the reserve depot (a truck lane for the hoist, #5950) and the six
prison-break pull-offs.

### 11. Coast, airfield and lighthouses (C11)

The flight school desk (#5373), hangar, apron (pad decal and windsock, #5387), the hilltop mast and the four lighthouses
with their drop.

## Assets (C12)

The jank list, from `docs/asset-inventory.md` (rows `placeholder` or `check`) and the rounds. Source order for each:
a vanilla asset first, then CC0 or CC-BY, then our own Blender build; Meshy only for fish and masks. Each card runs the
full pipeline and puts `look item` before and after in its PR. A first card sweeps every mod item and island prop on
contact sheets and files the rest.

| Item | Looks like now | Should be |
|---|---|---|
| Police tow truck | the Ural repair truck's green box body | a 1989 wrecker bed with boom and wheel lift |
| Moonshine still (in website shots) | barrel station, boiler tank, furnace | copper pot still with coil |
| Taser and cartridge | Meshy box; the M9 magazine | a boxy 1980s dart stun gun; a two-dart cartridge |
| Spike strip, deployed and folded | seven Meshy links | a hinged stinger; a folded one in its bag |
| Evidence footprint card, witness statement | floor-litter documents | numbered tent card and boot print; carbon-copy form |
| Fence keycard, breaching charge | stand-in meshes | plastic card; improvised charge |
| Seed packet | the personal-papers mesh | a printed paper packet |
| Bank teller window | a clerk behind the building's counter | a teller cage with a brass grille |
| Reserve cash box | the core stand-in mesh | a banded steel box |
| Scanner, cash van box, handcuffs, drill, evidence marker, pager and lockpick hold | `check` rows (Meshy or unjudged) | judged by `look item`; rebuilt in Blender where they read wrong |

DebugWorld-only stand-ins (the hideout machine, the medicine cabinet, the lock-up door, the quarry barrier and hut, the
chop shop annex, the crime-site annex) are not on the island and are left out.

## Interactions (C13)

A new proof (`island-actions`) walks every placed action row of a place on a dedicated-server island session, stands
beside it as a player, reads what the interact key offers and performs it. Then one card per system family runs it and
fixes what fails: shops and tills, vehicles (lot, garage store #5384, impound #5471), houses (unlock not saved #5369, late
joiner #5819), gathering jobs (sacks #5397, boat crate #5925), processing and chains (station keys #5529), civic desks,
police and law (#5814, #5938), clinic (#5473), boards and payphones and the labour counter (#4684), NPC talk reach,
crime and outlaw rows (#5528, #5533, #5504), market, parcel, taxi and bus.

## UI (C14)

From the UI sweep of 2026-11-27 (`docs/playtest/ui-sweep-2026-11-27.md`), the rounds and the PR pictures under
`website/public/docs-images/` (`shop-ui-polish-1127`, `player-menu`, `map-markers-waypoint`, `fix-hud-atm`,
`lot-sheet-title`, `atm-intuitive`). A fresh sweep comes first and reaches the four screens the last one did not.

| Screen | Visible issues |
|---|---|
| Shop sheets | the list shows about two rows at a time (`LF_ShopPriceList.LIST_HEIGHT` 170: a 33-row list takes sixteen scrolls); pharmacy lists Gauze and Tourniquet twice; mixed case ("Gravel Bag" beside "Wooden plank"); the order slip picture crops the axe head; every tool tier read "Pickaxe" on the miners' till (#4717) |
| F2 player menu | "My file" never reached by a sweep; a checkpoint character opens on "get your papers" (#5981, a fixture fault, but the empty state must still read well) |
| F3 welcome guide, quest list | F3 placed the starter car "beside the town hall" while the garage is elsewhere (round 2026-11-24); the pages of #5920 not replayed in a full session (#5926) |
| Map | after the rework: every place this plan fits must show, with its card and name |
| HUD | the "Next:" hint after a checkpoint (#5612); clocks, waypoint and level card overlapping the vanilla HUD |
| Dialogue | menu keys do not pick a reply in the choosing phase (#4720): a gamepad player |
| ATM | the 17-character screen after #5088: recheck every refusal line |
| Toasts | an "[INFO]" title on the bed toast (round 2026-11-25); several toasts stacking |
| Car lot and truck yard | the lock row cut the plate ("CD MU 36" for "CD MU 3665", round 2026-11-25) |
| Boards and sign faces | faces are blank in `look` by design (#3075): judged in session pictures |
| Character creation, barber, death screen | the first screen every player sees; the welcome sheet's first open in a real client (#4645) |
| Paper sheets | flight written sheet picture (#5373), rota papers (#5790), quiz, licence seizure, give cash, ID, org war |
| Chat, inventory, split dialog | wrap and fit at 1280x720 and 1920x1080 |
| Pause handbook, credits | paging and fit |

## Cards

Keys are the plan keys; issue numbers are in the epic. Dependencies are within a chapter.

Epic: #6012. 277 cards in 14 chapters.

| Chapter | Issue | Cards |
|---|---|---|
| C1: Saint-Philippe: the first hours | #6013 | 26 |
| C2: Saint-Philippe: the rest of town | #6014 | 48 |
| C3: Saint-Philippe harbour, districts and farm west | #6015 | 18 |
| C4: Work sites | #6016 | 19 |
| C5: Montignac | #6017 | 19 |
| C6: Meaux | #6018 | 18 |
| C7: Levie | #6019 | 18 |
| C8: Chotain | #6020 | 17 |
| C9: Hamlets: Entre-Deux, Laruns, Provins | #6021 | 16 |
| C10: Outlaw, prison and law sites | #6022 | 20 |
| C11: Coast, airfield and lighthouses | #6023 | 9 |
| C12: Assets: rebuild what looks janky | #6024 | 21 |
| C13: Interactions on a dedicated server | #6025 | 13 |
| C14: UI: every screen polished | #6026 | 15 |

### C1: Saint-Philippe: the first hours (#6013)

The spawn town and every place a player uses in hours 0 to 2 (hostel, clerk, car, apples, juice, market, the F2 starter jobs). Each card is one slot in its own town-draft branch.

| Card | Issue | Depends |
|---|---|---|
| SP1: Saint-Philippe: arrival deep pass (placement, night, actions) | #6027 |  |
| SP2: Saint-Philippe: hostel deep pass (placement, night, actions) | #6028 |  |
| SP3: Saint-Philippe: board deep pass (placement, night, actions) | #6029 |  |
| SP4: Saint-Philippe: general-store deep pass (placement, night, actions) | #6030 |  |
| SP5: Saint-Philippe: cafe deep pass (placement, night, actions) | #6031 |  |
| SP6: Saint-Philippe: bank deep pass (placement, night, actions) | #6032 |  |
| SP7: Saint-Philippe: atms deep pass (placement, night, actions) | #6033 |  |
| SP8: Saint-Philippe: clinic deep pass (placement, night, actions) | #6034 |  |
| SP9: Saint-Philippe: police deep pass (placement, night, actions) | #6035 |  |
| SP10: Saint-Philippe: labour deep pass (placement, night, actions) | #6036 |  |
| SP11: Saint-Philippe: carlot deep pass (placement, night, actions) | #6037 |  |
| SP12: Saint-Philippe: fuel deep pass (placement, night, actions) | #6038 |  |
| SP13: Saint-Philippe: orchard deep pass (placement, night, actions) | #6039 |  |
| SP14: Saint-Philippe: market deep pass (placement, night, actions) | #6040 |  |
| SP15: Saint-Philippe: farm deep pass (placement, night, actions) | #6041 |  |
| SP16: Saint-Philippe: wheatfield deep pass (placement, night, actions) | #6042 |  |
| SP17: Saint-Philippe: woodlot deep pass (placement, night, actions) | #6043 |  |
| SP18: Saint-Philippe: merchant-timber deep pass (placement, night, actions) | #6044 |  |
| SP19: Saint-Philippe: parcel deep pass (placement, night, actions) | #6045 |  |
| SP20: Saint-Philippe: parcel-drops deep pass (placement, night, actions) | #6046 |  |
| SP21: Saint-Philippe: postal-drops deep pass (placement, night, actions) | #6047 |  |
| SP22: Saint-Philippe: taxi deep pass (placement, night, actions) | #6048 |  |
| SP23: Saint-Philippe: bus-stops deep pass (placement, night, actions) | #6049 |  |
| SP24: Saint-Philippe: newsagent deep pass (placement, night, actions) | #6050 |  |
| SP25: Saint-Philippe: pond deep pass (placement, night, actions) | #6051 |  |
| SP26: Saint-Philippe: org deep pass (placement, night, actions) | #6052 |  |

### C2: Saint-Philippe: the rest of town (#6014)

Every other fitted slot of the town gets the same deep pass; the six mapped-but-empty slots get fitted; homes, locks, residents and night fronts follow the purpose table.

| Card | Issue | Depends |
|---|---|---|
| SR1: Saint-Philippe: supermarket deep pass (placement, night, actions) | #6053 |  |
| SR2: Saint-Philippe: hardware deep pass (placement, night, actions) | #6054 |  |
| SR3: Saint-Philippe: pharmacy deep pass (placement, night, actions) | #6055 |  |
| SR4: Saint-Philippe: clothing deep pass (placement, night, actions) | #6056 |  |
| SR5: Saint-Philippe: gun-counter deep pass (placement, night, actions) | #6057 |  |
| SR6: Saint-Philippe: range deep pass (placement, night, actions) | #6058 |  |
| SR7: Saint-Philippe: bakery deep pass (placement, night, actions) | #6059 |  |
| SR8: Saint-Philippe: butcher deep pass (placement, night, actions) | #6060 |  |
| SR9: Saint-Philippe: barber deep pass (placement, night, actions) | #6061 |  |
| SR10: Saint-Philippe: seed-feed deep pass (placement, night, actions) | #6062 |  |
| SR11: Saint-Philippe: farm-supply deep pass (placement, night, actions) | #6063 |  |
| SR12: Saint-Philippe: furniture deep pass (placement, night, actions) | #6064 |  |
| SR13: Saint-Philippe: fence deep pass (placement, night, actions) | #6065 |  |
| SR14: Saint-Philippe: jail deep pass (placement, night, actions) | #6066 |  |
| SR15: Saint-Philippe: chess deep pass (placement, night, actions) | #6067 |  |
| SR16: Saint-Philippe: church deep pass (placement, night, actions) | #6068 |  |
| SR17: Saint-Philippe: chapel deep pass (placement, night, actions) | #6069 |  |
| SR18: Saint-Philippe: chapel-pink deep pass (placement, night, actions) | #6070 |  |
| SR19: Saint-Philippe: residents deep pass (placement, night, actions) | #6071 |  |
| SR20: Saint-Philippe: safe-zone deep pass (placement, night, actions) | #6072 |  |
| SR21: Saint-Philippe: harbour deep pass (placement, night, actions) | #6073 |  |
| SR22: Saint-Philippe: buyer-spots deep pass (placement, night, actions) | #6074 |  |
| SR23: Saint-Philippe: fuel-drops deep pass (placement, night, actions) | #6075 |  |
| SR24: Saint-Philippe: helipads deep pass (placement, night, actions) | #6076 |  |
| SR25: Saint-Philippe: bar deep pass (placement, night, actions) | #6077 |  |
| SR26: Saint-Philippe: square-life deep pass (placement, night, actions) | #6078 |  |
| SR27: Saint-Philippe: square-evening deep pass (placement, night, actions) | #6079 |  |
| SR28: Saint-Philippe: street-life deep pass (placement, night, actions) | #6080 |  |
| SR29: Saint-Philippe: anniversary deep pass (placement, night, actions) | #6081 |  |
| SR30: Saint-Philippe: czech-signs deep pass (placement, night, actions) | #6082 |  |
| SR31: Saint-Philippe: hours-plates deep pass (placement, night, actions) | #6083 |  |
| SR32: Saint-Philippe: road-signs deep pass (placement, night, actions) | #6084 |  |
| SR33: Saint-Philippe: payphones deep pass (placement, night, actions) | #6085 |  |
| SR34: Saint-Philippe: parked-cars deep pass (placement, night, actions) | #6086 |  |
| SR35: Saint-Philippe: police-cars deep pass (placement, night, actions) | #6087 |  |
| SR36: Saint-Philippe: cashvan deep pass (placement, night, actions) | #6088 |  |
| SR37: Saint-Philippe: bank-beat deep pass (placement, night, actions) | #6089 |  |
| SU1: Saint-Philippe: fit the tow-yard slot (b29) | #6090 |  |
| SU2: Saint-Philippe: fit the fuel-run slot (b107) | #6091 |  |
| SU3: Saint-Philippe: fit the memorial slot (b07) | #6092 |  |
| SU4: Saint-Philippe: fit the bins slot | #6093 |  |
| SU5: Saint-Philippe: fit the loot slot | #6094 |  |
| SU6: Saint-Philippe: fit the night-lights slot | #6096 |  |
| SH1: Saint-Philippe: refresh the building purpose table | #6097 |  |
| SH2: Saint-Philippe: every home row for sale | #6098 | #6097 |
| SH3: Saint-Philippe: locks follow the purpose table | #6099 | #6098 |
| SH4: Saint-Philippe: residents live in their own houses | #6100 | #6097 |
| SH5: Saint-Philippe: front and window lights for every fitted front | #6101 | #6098 |

### C3: Saint-Philippe harbour, districts and farm west (#6015)

The harbour players reach in the first hours by the fishing and wholesale loop, the districts garage and fuel, and the unmapped farm west.

| Card | Issue | Depends |
|---|---|---|
| HB1: Saint-Philippe harbour: wholesale deep pass (placement, night, actions) | #6102 |  |
| HB2: Saint-Philippe harbour: warehouse deep pass (placement, night, actions) | #6103 |  |
| HB3: Saint-Philippe harbour: smokehouse deep pass (placement, night, actions) | #6104 |  |
| HB4: Saint-Philippe harbour: dock deep pass (placement, night, actions) | #6105 |  |
| HB5: Saint-Philippe harbour: containers deep pass (placement, night, actions) | #6106 |  |
| HB6: Saint-Philippe harbour: shipment deep pass (placement, night, actions) | #6107 |  |
| HB7: Saint-Philippe harbour: harbor-life deep pass (placement, night, actions) | #6108 |  |
| HB8: Saint-Philippe harbour: raid deep pass (placement, night, actions) | #6109 |  |
| HU1: Saint-Philippe harbour: fit the fish-counter slot (b28) | #6110 |  |
| HU2: Saint-Philippe harbour: fit the chandler slot (b03) | #6111 |  |
| HU3: Saint-Philippe harbour: fit the lockers slot (b03) | #6112 |  |
| HU4: Saint-Philippe harbour: fit the quay-fishing slot (b01) | #6113 |  |
| HU5: Saint-Philippe harbour: fit the fishing-quay slot (b01) | #6114 | #6113 |
| HU6: Saint-Philippe harbour: fit the taxi slot (b01) | #6115 |  |
| DI1: Saint-Philippe districts: garage deep pass (placement, night, actions) | #6116 |  |
| DI2: Saint-Philippe districts: fit the house slot (b14) | #6117 |  |
| DI3: Saint-Philippe districts: fit the fuel slot (b09) | #6118 |  |
| FW1: Saint-Philippe farm west: map the slots | #6120 |  |

### C4: Work sites (#6016)

The mines, smelter, power plant, sawmill, lumber clearings, truck yard, farms, roadside fuel and fishing spots that carry the hours-2-to-20 economy.

| Card | Issue | Depends |
|---|---|---|
| WS1: Coalman's Brow: mine deep pass (placement, night, actions) | #6121 |  |
| WS2: East Rise: mine deep pass (placement, night, actions) | #6122 |  |
| WS3: Highstone: mine deep pass (placement, night, actions) | #6123 |  |
| WS4: Highstone: supply-drop deep pass (placement, night, actions) | #6124 |  |
| WS5: East compound smelter: smelter deep pass (placement, night, actions) | #6125 |  |
| WS6: Power plant: buyer deep pass (placement, night, actions) | #6126 |  |
| WS7: Everon sawmill: yard deep pass (placement, night, actions) | #6127 |  |
| WS8: Leaf clearing 1: plot deep pass (placement, night, actions) | #6128 |  |
| WS9: Leaf clearing 2: plot deep pass (placement, night, actions) | #6129 |  |
| WS10: NE truck yard: truckyard deep pass (placement, night, actions) | #6130 |  |
| WS11: Farm compound: compound deep pass (placement, night, actions) | #6131 |  |
| WS12: Road farm: a deep pass (placement, night, actions) | #6132 |  |
| WS13: Road fuel stop: fuel deep pass (placement, night, actions) | #6133 |  |
| WS14: Fisherman's Bay: cove deep pass (placement, night, actions) | #6134 |  |
| WS15: Fisherman's Bay: supply-drop deep pass (placement, night, actions) | #6135 |  |
| WS16: Black Lake: shore deep pass (placement, night, actions) | #6136 |  |
| WS17: Scrapyard: recycler deep pass (placement, night, actions) | #6137 |  |
| WS18: Scrapyard: fit the dealer slot (b11) | #6138 |  |
| WS19: Scrapyard: fit the dump slot (p3) | #6139 |  |

### C5: Montignac (#6017)

The biggest village (164 buildings): fuel depot work site, bar, shop, garage, factory and homes.

| Card | Issue | Depends |
|---|---|---|
| MOM: Montignac: approve the mapping and add the populate slots | #6140 |  |
| MOP: Montignac: a purpose for every building | #6141 | #6140 |
| MOF1: Montignac: depot deep pass (placement, night, actions) | #6142 | #6140 |
| MOF2: Montignac: turf deep pass (placement, night, actions) | #6143 | #6140 |
| MOU1: Montignac: fit the hall slot (b02) | #6144 | #6140 |
| MOU2: Montignac: fit the pub slot (b38) | #6145 | #6140 |
| MOU3: Montignac: fit the shop slot (b01) | #6146 | #6140 |
| MOU4: Montignac: fit the garage slot (b32) | #6147 | #6140 |
| MOU5: Montignac: fit the house slot (b11) | #6148 | #6140 |
| MOU6: Montignac: fit the factory slot (b41) | #6149 | #6140 |
| MOU7: Montignac: fit the board slot (b01) | #6150 | #6140 |
| MOU8: Montignac: fit the taxi slot (b01) | #6151 | #6140 |
| MOS: Montignac: fit the street-life slot | #6152 | #6140 |
| MOC: Montignac: fit the parked-cars slot | #6153 | #6140 |
| MOH: Montignac: homes for sale | #6154 | #6141 |
| MOR: Montignac: residents in their houses | #6155 | #6141 |
| MOL: Montignac: locks follow the purpose table | #6156 | #6154, #6155, #6142, #6143, #6144, #6145, #6146, #6147, #6148, #6149, #6150, #6151, #6152, #6153 |
| MON: Montignac: night fronts | #6157 | #6154, #6142, #6143, #6144, #6145, #6146, #6147, #6148, #6149, #6150, #6151, #6152, #6153 |
| MOZ: Montignac: ready gate | #6158 | #6156, #6157 |

### C6: Meaux (#6018)

A 61-building village with a speed trap and turf pole and nothing else fitted yet.

| Card | Issue | Depends |
|---|---|---|
| MEM: Meaux: approve the mapping and add the populate slots | #6159 |  |
| MEP: Meaux: a purpose for every building | #6160 | #6159 |
| MEF1: Meaux: speedtrap deep pass (placement, night, actions) | #6161 |  |
| MEF2: Meaux: turf deep pass (placement, night, actions) | #6162 |  |
| MEU1: Meaux: fit the hall slot (b03) | #6163 | #6159 |
| MEU2: Meaux: fit the pub slot (b06) | #6164 | #6159 |
| MEU3: Meaux: fit the shop slot (b04) | #6165 | #6159 |
| MEU4: Meaux: fit the garage slot (b35) | #6166 | #6159 |
| MEU5: Meaux: fit the house slot (b02) | #6167 | #6159 |
| MEU6: Meaux: fit the board slot (b01) | #6168 | #6159 |
| MEU7: Meaux: fit the taxi slot (b01) | #6169 | #6159 |
| MES: Meaux: fit the street-life slot | #6170 | #6159 |
| MEC: Meaux: fit the parked-cars slot | #6171 | #6159 |
| MEH: Meaux: homes for sale | #6172 | #6160 |
| MER: Meaux: residents in their houses | #6173 | #6160 |
| MEL: Meaux: locks follow the purpose table | #6174 | #6172, #6173, #6161, #6162, #6163, #6164, #6165, #6166, #6167, #6168, #6169, #6170, #6171 |
| MEN: Meaux: night fronts | #6175 | #6172, #6161, #6162, #6163, #6164, #6165, #6166, #6167, #6168, #6169, #6170, #6171 |
| MEZ: Meaux: ready gate | #6176 | #6174, #6175 |

### C7: Levie (#6019)

56 buildings, the barkeeper Josselin Vidal and a turf pole; the rest is mapped and empty.

| Card | Issue | Depends |
|---|---|---|
| LEM: Levie: approve the mapping and add the populate slots | #6177 |  |
| LEP: Levie: a purpose for every building | #6178 | #6177 |
| LEF1: Levie: pub deep pass (placement, night, actions) | #6179 |  |
| LEF2: Levie: turf deep pass (placement, night, actions) | #6180 |  |
| LEU1: Levie: fit the hall slot (b45) | #6181 | #6177 |
| LEU2: Levie: fit the shop slot (b02) | #6182 | #6177 |
| LEU3: Levie: fit the garage slot (b53) | #6183 | #6177 |
| LEU4: Levie: fit the house slot (b10) | #6184 | #6177 |
| LEU5: Levie: fit the depot slot (b42) | #6185 | #6177 |
| LEU6: Levie: fit the board slot (b01) | #6186 | #6177 |
| LEU7: Levie: fit the taxi slot (b01) | #6187 | #6177 |
| LES: Levie: fit the street-life slot | #6188 | #6177 |
| LEC: Levie: fit the parked-cars slot | #6189 | #6177 |
| LEH: Levie: homes for sale | #6190 | #6178 |
| LER: Levie: residents in their houses | #6191 | #6178 |
| LEL: Levie: locks follow the purpose table | #6192 | #6190, #6191, #6179, #6180, #6181, #6182, #6183, #6184, #6185, #6186, #6187, #6188, #6189 |
| LEN: Levie: night fronts | #6193 | #6190, #6179, #6180, #6181, #6182, #6183, #6184, #6185, #6186, #6187, #6188, #6189 |
| LEZ: Levie: ready gate | #6194 | #6192, #6193 |

### C8: Chotain (#6020)

37 buildings, a 53-row bar and a turf pole; the rest is mapped and empty.

| Card | Issue | Depends |
|---|---|---|
| CHM: Chotain: approve the mapping and add the populate slots | #6195 |  |
| CHP: Chotain: a purpose for every building | #6196 | #6195 |
| CHF1: Chotain: pub deep pass (placement, night, actions) | #6197 |  |
| CHF2: Chotain: turf deep pass (placement, night, actions) | #6198 |  |
| CHU1: Chotain: fit the hall slot (b12) | #6199 | #6195 |
| CHU2: Chotain: fit the shop slot (b18) | #6200 | #6195 |
| CHU3: Chotain: fit the garage slot (b29) | #6201 | #6195 |
| CHU4: Chotain: fit the house slot (b05) | #6202 | #6195 |
| CHU5: Chotain: fit the board slot (b01) | #6203 | #6195 |
| CHU6: Chotain: fit the taxi slot (b01) | #6204 | #6195 |
| CHS: Chotain: fit the street-life slot | #6205 | #6195 |
| CHC: Chotain: fit the parked-cars slot | #6206 | #6195 |
| CHH: Chotain: homes for sale | #6207 | #6196 |
| CHR: Chotain: residents in their houses | #6208 | #6196 |
| CHL: Chotain: locks follow the purpose table | #6209 | #6207, #6208, #6197, #6198, #6199, #6200, #6201, #6202, #6203, #6204, #6205, #6206 |
| CHN: Chotain: night fronts | #6210 | #6207, #6197, #6198, #6199, #6200, #6201, #6202, #6203, #6204, #6205, #6206 |
| CHZ: Chotain: ready gate | #6211 | #6209, #6210 |

### C9: Hamlets: Entre-Deux, Laruns, Provins (#6021)

The small places on the roads between towns: a board, a hall front, homes and locks, lights, so a driver passing through sees a lived-in hamlet.

| Card | Issue | Depends |
|---|---|---|
| EDM: Entre-Deux: approve the mapping | #6212 |  |
| ED1: Entre-Deux: turf deep pass (placement, night, actions) | #6213 |  |
| ED2: Entre-Deux: fit the hall slot (b23) | #6214 | #6212 |
| ED3: Entre-Deux: fit the board slot (b01) | #6215 | #6212 |
| EDP: Entre-Deux: a purpose for every building | #6216 | #6212 |
| EDL: Entre-Deux: homes and locks | #6217 | #6216 |
| EDN: Entre-Deux: night fronts | #6218 | #6217, #6214, #6215 |
| LAM: Laruns: approve the mapping | #6219 |  |
| LA1: Laruns: turf deep pass (placement, night, actions) | #6220 |  |
| LA2: Laruns: fit the hall slot (b04) | #6221 | #6219 |
| LA3: Laruns: fit the board slot (b01) | #6222 | #6219 |
| LAP: Laruns: a purpose for every building | #6223 | #6219 |
| LAL: Laruns: homes and locks | #6224 | #6223 |
| LAN: Laruns: night fronts | #6225 | #6224, #6221, #6222 |
| PV1: Provins: map the slots | #6226 |  |
| PV2: Provins: fit the board slot | #6227 | #6226 |

### C10: Outlaw, prison and law sites (#6022)

The rebel outposts, chop yard, still barn, bunker, boat contact, the Correctional Center, the reserve depot and the prison-break pull-offs.

| Card | Issue | Depends |
|---|---|---|
| OL1: North outpost: camp deep pass (placement, night, actions) | #6228 |  |
| OL2: North outpost: supply-drop deep pass (placement, night, actions) | #6229 |  |
| OL3: South outpost: camp deep pass (placement, night, actions) | #6230 |  |
| OL4: Chop yard: yard deep pass (placement, night, actions) | #6231 |  |
| OL5: Still barn: 1 deep pass (placement, night, actions) | #6232 |  |
| OL6: Bunker: 1 deep pass (placement, night, actions) | #6233 |  |
| OL7: Boat contact: south-cove deep pass (placement, night, actions) | #6234 |  |
| OL8: Correctional Center: gate deep pass (placement, night, actions) | #6235 |  |
| OL9: Correctional Center: cells deep pass (placement, night, actions) | #6236 |  |
| OL10: Correctional Center: work deep pass (placement, night, actions) | #6237 |  |
| OL11: Correctional Center: visit deep pass (placement, night, actions) | #6238 |  |
| OL12: Correctional Center: bay deep pass (placement, night, actions) | #6239 |  |
| OL13: Reserve depot: vault deep pass (placement, night, actions) | #6240 |  |
| OL14: Reserve depot: substation deep pass (placement, night, actions) | #6241 |  |
| OL15: Prison-break pull-offs: airfield-pulloff deep pass (placement, night, actions) | #6242 |  |
| OL16: Prison-break pull-offs: crabapple-ramp deep pass (placement, night, actions) | #6243 |  |
| OL17: Prison-break pull-offs: highstone-pulloff deep pass (placement, night, actions) | #6244 |  |
| OL18: Prison-break pull-offs: meaux-farm-track deep pass (placement, night, actions) | #6245 |  |
| OL19: Prison-break pull-offs: powerplant-pulloff deep pass (placement, night, actions) | #6246 |  |
| OL20: Prison-break pull-offs: stillbarn-track deep pass (placement, night, actions) | #6247 |  |

### C11: Coast, airfield and lighthouses (#6023)

The flight school and helicopter dealer, the hilltop mast and the four lighthouses with their drops.

| Card | Issue | Depends |
|---|---|---|
| AC1: Airfield: desk deep pass (placement, night, actions) | #6248 |  |
| AC2: Airfield: hangar deep pass (placement, night, actions) | #6249 |  |
| AC3: Airfield: apron deep pass (placement, night, actions) | #6250 |  |
| AC4: Hilltop mast: a deep pass (placement, night, actions) | #6251 |  |
| AC5: Lighthouses: north deep pass (placement, night, actions) | #6252 |  |
| AC6: Lighthouses: south deep pass (placement, night, actions) | #6253 |  |
| AC7: Lighthouses: east deep pass (placement, night, actions) | #6254 |  |
| AC8: Lighthouses: west deep pass (placement, night, actions) | #6255 |  |
| AC9: Lighthouses: depot deep pass (placement, night, actions) | #6256 |  |

### C12: Assets: rebuild what looks janky (#6024)

Every placeholder, Meshy stand-in or vanilla mesh that reads wrong gets its real model through the full pipeline: vanilla first, then CC0, then our own Blender build; Meshy only for fish and masks.

| Card | Issue | Depends |
|---|---|---|
| AS0: Jank sweep: contact sheets of every mod item and island prop | #6257 |  |
| AS1: Police tow truck: a wrecker body, not the green repair box | #6258 |  |
| AS2: Police tow truck: fit the wrecker body and livery | #6259 | #6258 |
| AS3: Moonshine still: a copper pot still | #6260 |  |
| AS4: Taser: our own 1980s dart stun gun | #6261 |  |
| AS5: Taser cartridge: a two-dart cartridge | #6262 |  |
| AS6: Spike strip, deployed | #6263 |  |
| AS7: Spike strip, folded | #6264 | #6263 |
| AS8: Evidence: footprint card and boot print | #6265 |  |
| AS9: Evidence: witness statement form | #6266 |  |
| AS10: Fence keycard | #6267 |  |
| AS11: Fence breaching charge | #6268 |  |
| AS12: Seed packet | #6269 |  |
| AS13: Bank teller window | #6270 |  |
| AS15: Reserve cash box | #6271 |  |
| AS16: Police scanner (check row) | #6272 |  |
| AS17: Cash van box (check row) | #6273 |  |
| AS18: Handcuffs (check row, Meshy-made) | #6274 |  |
| AS19: Fence drill (check row, Meshy-made) | #6275 |  |
| AS20: Pager and lockpick hand offsets (check rows) | #6276 |  |
| AS21: Evidence marker (check row) | #6277 |  |

### C13: Interactions on a dedicated server (#6025)

Every action row on the island is offered from where a player stands and works on a dedicated server; one proof walks them, one card per system family fixes what fails.

| Card | Issue | Depends |
|---|---|---|
| IA0: Proof island-actions: every placed action row, on a dedicated server | #6278 |  |
| IA1: Shops and tills on a dedicated server | #6280 | #6278 |
| IA2: Vehicles: lot, garage, lock, store, impound | #6281 | #6278 |
| IA3: Houses: sale signs, keys and doors | #6282 | #6278 |
| IA4: Gathering jobs: orchard, wheat, woodlot, mines, fishing | #6283 | #6278 |
| IA5: Processing and chains: juicer, smelter, still, smokehouse, racks | #6284 | #6278 |
| IA6: Civic desks: clerk, licence, ID, bank teller | #6285 | #6278 |
| IA7: Police and law: duty desk, booking, jail, wanted board | #6286 | #6278 |
| IA8: Clinic and medic rows | #6287 | #6278 |
| IA9: Boards, payphones and the labour counter | #6288 | #6278 |
| IA10: NPC talk reach: clerks, residents, foremen | #6289 | #6278 |
| IA11: Crime and outlaw rows: fence, outposts, hideouts, turf, robbery | #6290 | #6278 |
| IA12: Market, delivery, parcel, taxi and bus | #6291 | #6278 |

### C14: UI: every screen polished (#6026)

Every sheet, HUD element, F2/F3 page, board and map screen a player sees, from one fresh sweep, one card per screen family.

| Card | Issue | Depends |
|---|---|---|
| UI0: UI sweep: every player screen, photographed and linted | #6292 |  |
| UI1: Shop sheets | #6293 | #6292 |
| UI2: F2 player menu | #6294 | #6292 |
| UI3: F3 welcome guide and quest list | #6295 | #6292 |
| UI4: Map: icons, cards, search and waypoint | #6296 | #6292 |
| UI5: HUD: survival, waypoint, level card, clocks | #6297 | #6292 |
| UI6: Dialogue screen | #6298 | #6292 |
| UI7: ATM and bank screens | #6299 | #6292 |
| UI8: Toasts and notifications | #6300 | #6292 |
| UI9: Car lot and truck yard sheet, plates | #6301 | #6292 |
| UI10: Boards and sign faces | #6302 | #6292 |
| UI11: Character creation, barber, death screen | #6303 | #6292 |
| UI12: Paper sheets: quiz, flight test, licence seizure, give cash, ID, org war, rota | #6304 | #6292 |
| UI13: Chat, inventory slot and split dialog | #6305 | #6292 |
| UI14: Pause handbook and credits | #6306 | #6292 |

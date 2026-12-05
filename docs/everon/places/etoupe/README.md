# Étoupe: what a player finds there

Ready gate #7218 under the island-polish chapter #6012. Étoupe is the first village east of the spawn: a loose hamlet on
the main road, 1.2 km from the Saint-Philippe square, with a village hall in the big house at the t-junction, a fuel
station and the two backyard sites a gang finds later. The survey is [dossier.md](dossier.md), the slot mapping
[mapping.json](mapping.json), the building purposes [purpose.json](purpose.json); the map is
[overview-top-labelled.jpg](img/overview-top-labelled.jpg).
`tools\cli town check etoupe --complete` passes (5 of 5 mapped slots fitted), `tools\cli town doors etoupe` passes (18
buildings, each with a purpose and a carrier), `town-reach --place etoupe` walks every slot from the arrival, and every
action row listed below was aimed at in an island session (`island-actions`, 31 of 31 rows offered; Mrs. Garnier's Talk
offered by `npc-talk-reach-proof`).

![from above, north up, mapped buildings and slots labelled](img/overview-top-labelled.jpg)

## Arrival and the walk

A hamlet has no arrival desk: a player comes by the road and starts at the **town board** on the kerb of the hall b01,
beside the street bench. The hall front is the same frontage, so the hall is a few metres from the board. The turf pole
is 90 m to the east on open ground. `town-reach --place etoupe` (a civilian walker paths from the board to each slot)
passes both walks: board to hall 0 m walked (the walker starts 1 m from the hall's entrance point), board to turf 114 m (1.27 times the
straight line). No walk stalled and none needed a `reach.json` waypoint.

## The slots

| Slot | Building | What is there |
|---|---|---|
| hall | b01, the big Mountain house at the t-junction (333 m2) | Town Hall: a clerk behind a long desk, two chairs, ceiling lamps, a green TOWN HALL fascia on the street wall, a lit front window and a street lamp by the fascia at 22:00. |
| board | b01 kerb | The town map board on two posts beside the hall wall and the street bench. |
| turf | open plot p3, east of the road | A turf pole on the grass with a green bench, a bin, two begonia pots and a street lamp: the one lit spot on the plot at night. |
| street-life | b10, b17, b44 | A bin, flower box and lamp at b10, a bench and a lamp at b17, a bench, bin and lamp at b44. |
| parked-cars | b10, b17, b35, b44 | Four cars parked outside the homes, each under a street lamp, so every approach to the hamlet has one. |

The three sites that were here before the island polish stand as they were: the `chopyard` yard and the `stillbarn`
gang press share the barn b13 on the south road (a chop bench with three bench, barrel and wreck lamps; the still barn
with its mash, still, aging, pack, launder and press stations, a hideout door, stash and board, and a door lamp), and the
`roadfuel` fuel station south of the hamlet has its kiosk b32 (a payphone, a fuel drop, a crew till and a sign).

## Homes and locks

Two homes are for sale, each with a For sale sign on the entrance wall: b10 (Étoupe North Lane House, a family house,
$8,000) and b17 (Étoupe Green Farmhouse, $13,000). The shed b12 sells with b10 and the greenhouse b15 with b17. Two homes
have residents, each with a brass name plate on the entrance wall and a lit doorstep: Mrs. F. Garnier (b35, the Village
house beside the fuel station) and Mr. B. Renaud (b44, the Village house on the south approach). The fuel station's shop
b21 is closed (fermé), and the barns b05 and b41, the greenhouse b07 and the sheds b08, b14 and b19 read as private
property. Nothing in the hamlet is an open house.

## Checks and known gaps

- 22:00 looks (`look place:etoupe/<slot> --hour 22`) for hall, board, turf, street-life and parked-cars: the lit hall
  window, the fascia lamp, the board, the turf pole lamp and the lit spots at every home are findable in the dark.
  Pictures: [hall](../../../../website/public/docs-images/7218/hall-22h-after.png),
  [board](../../../../website/public/docs-images/7218/board-22h-after.png),
  [turf](../../../../website/public/docs-images/7218/turf-22h-after.png),
  [street life](../../../../website/public/docs-images/7218/street-life-22h-after.png),
  [parked cars](../../../../website/public/docs-images/7218/parked-cars-22h-after.png).
- `island-actions`: 31 of 31 rows. The two for-sale signs (b10, b17), the two resident plates (b35, b44), the board card,
  the hall clerk and fascia, the two street-life benches (b17, b44), the turf pole and bench, the four chopyard rows
  (chop bench and three lamps), the four roadfuel rows (payphone, fuel drop, crew till, sign) and the twelve stillbarn
  rows (the six chain stations, the launder station, the hideout door, press, stash and board, and the door lamp).
- `npc-talk-reach-proof --resident etoupe_garnier,etoupe_renaud`: Talk offered on all four sides of Mr. Renaud at 1 m,
  and on three of four sides of Mrs. Garnier (east, west, south); the proof needs three. #7199 could not prove Mrs.
  Garnier.
- The turf pole id is `etoupe` in the layer and in the pack's turf table.
- The four place-kind warnings of `town check` (Hall, Clerk, turf-pole, TownBoard in no system's `m_aPlaces`) are the
  pack's kinds, found by their own components.
- The two begonia pots at the turf stand in knee-high grass and read as nothing in the 22:00 close-up
  ([picture](../../../../website/public/docs-images/7218/turf-flowers-22h-after.png)); the shared turf kits do this in
  every hamlet: #7222.
- The `chopyard` yard and the `stillbarn` press share one barn (b13); the survey suggested moving one to the barn b41.
  Left as is: both stations work and are lit.

## Survey notes (card #7041)

Slice card #7041 under the island-polish chapter #6021. The machine survey
is [dossier.md](dossier.md) / [dossier.json](dossier.json) (`tools\cli scout "Étoupe" --slug etoupe --radius 190
--template village`, Everon build 26639613, centre (5357.9, 9971.9) from the map's own `Étoupe` label). The radius is
190 m, wider than [Le Moule](../lemoule/README.md)'s 120 m: Étoupe is a loose string of buildings along the main road,
and the farmhouse b17 (129 m north), the fuel station (139 and 153 m south) and the south-west houses are all part of
the hamlet a driver passes. The pictures are `look` shots of vanilla `CoreOnEveron`.
[overview-top-labelled.jpg](img/overview-top-labelled.jpg) marks the mapped buildings and slots.

## What is there

The closest hamlet to the spawn: 1.2 km east of the Saint-Philippe square, on the N-S main road r01 that runs out of
Saint-Philippe, with a t-junction 27 m north of the centre (5347.6, 9944.6) and a bend at the centre. At the middle the
big Mountain house b01 (333.5 m2, 14 door entities) stands on the road with a street bench on its kerb; north-east
along the lane the Village family house b10 (390 m2) and its shed b12; at the north end the green farmhouse b17 with a
greenhouse and a shed; a barn b05 and a greenhouse b07 with a shed b08 are tucked behind the middle. South, the road
passes the Barn_E_01 b13 (the `chopyard` yard and the `stillbarn` press, see below), the Étoupe-road fuel station
(shop b21, kiosk b32, the `roadfuel` site), two Village houses b35 and b44 and a row of sheds and barns. 45 buildings
in 190 m (five homes, a farmhouse, a fuel station, three barns, 18 sheds, five greenhouses and henhouses, 12 ruins),
18 with a door and an interior that is not ruled out. 10 roads, 5 junctions, 8 free plots.

![from above, north up, mapped buildings and slots labelled](img/overview-top-labelled.jpg)

## Three sites already sit here

`chopyard` (#3403), `stillbarn` (#3402) and `roadfuel` (#3379) were fitted before this survey. Their buildings keep
their purpose and slots; the survey card wrote no layer, lock or sign on them:

- **b13**, `Barn_E_01` at (5361.3, 9900), carries both the `chopyard` yard slot (`Place_chopyard_yard.layer`) and the
  `stillbarn` slot 1 / gang press (`Place_stillbarn_1.layer`, the hideout door). The two sites share one barn; the lead
  may want to move one of them (the barn b41 at (5234.8, 9851.9) is the other `Barn_E_02`-class barn nearby, and the
  `stillbarn` mapping's own search rule asked for a barn with no road within 40 m).
- **b32**, the fuel-station kiosk (`Place_roadfuel_fuel.layer`).
- **b21**, the station shop, stays vanilla: the `roadfuel` mapping says it "stays vanilla and is left alone". It is
  enterable, so it has a purpose row (d, civic, no slot) and a flagged decision: unless the roadfuel site opens it, the
  homes card puts a Closed lock on it. The lead decides.

## The mapping (`mapping.json`, status `approved`)

`tools\cli town map etoupe --check --template village` passes. Five entries: the two required slots (hall, board), the
turf pole and the two outposts drops, the shape of [Le Moule](../lemoule/mapping.json).

| Slot | Where | Why |
|---|---|---|
| hall | b01, `House_Mountain_E_1I01` (5344.5, 9977.1) | 333.5 m2, 14 doors, 14 m from the centre at the t-junction: the hamlet's middle, the first house a driver reaches. The tool picked b10 (0.810, off the main road); b10 stays a home. The hall kit is a cut of `lemoule-hall`, the same shell. |
| board | b01 kerb (shared) | The same frontage, beside the street bench. Matches the tool. |
| turf | free plot p3, hostless (5443.9, 10006.9) | 72 x 74 m, ground 16.8 to 21.2 m, 47 m off the road r04, 42 m from the shed b11. Every plot is 93 m or more from the centre, so the pole stands at the settlement's edge; the tool's p2 is 110 m out and 73 m off any road. |
| street-life | drops on b10, b17, b44 | One bench, bin or flower-box drop per house on the north lane, the north end and the south approach. |
| parked-cars | drops on b10, b17, b35, b44 | One car outside each home, so every approach is occupied. |

Left unmapped on purpose: pub, shop, fuel, garage, house, depot, factory, farm-plot, speedtrap and taxi. The tool put a
pub on b01 (a hamlet of homes has no tavern; b01 is the hall), a garage on the lean-to b36 (three doors, no walkable
floor), a depot on the barn b41, and a fuel slot on the station shop b21 that belongs to `roadfuel`. The farm slots
(`farm-plot` p5, `speedtrap` p3) are 164 m and 93 m out and stay unmapped.

## The purpose table (`purpose.json`)

Every enterable building has one row, so no door is left open and empty (`tools\cli town doors etoupe`: 18
buildings, 0 errors; every row now has its carrier).

| Purpose | Buildings | Notes |
|---|---|---|
| a, for sale | b10 family house T3 $12000, b17 farmhouse T5 $20000 | Two homes nobody lives in. The shed b12 is sold with b10 and the greenhouse b15 with b17. |
| b, slot | hall b01, barn b13, kiosk b32 | b01 is the fitted hall; b13 and b32 are the existing `chopyard`/`stillbarn` and `roadfuel` sites (`exists`). |
| c, resident | b35 Village house (Mrs. F. Garnier), b44 Village house (Mr. B. Renaud) | Locked to players, a brass name plate on the entrance wall. Their sheds b45 and b36 are locked with them. |
| d, civic | fuel-station shop b21 | The `roadfuel` site's vanilla shop; no slot or business invented. |
| e, locked | barns b05 and b41, greenhouse b07, sheds b08, b14, b19 | Propriété privée. |

Tiers and prices come from the Saint-Philippe table in the file. Home names are neutral descriptions (pack strings come
with the homes card).

## Cards filed

The mapping is approved and every card below has merged. Fit cards under #6012: hall #7083, board #7084, turf #7085,
street-life #7086, parked-cars #7087, night fronts #7209 and this gate #7218. Under #6021: homes and locks #7088,
residents #7089. No garage, shop or pub card: no building suits.

# Étoupe: survey, purpose table and slot mapping for island polish

Slice card #7041 under the island-polish chapter #6021. Nothing is placed and no world file changed. The machine survey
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
their purpose and slots; no row of this card writes a layer, lock or sign on them:

- **b13**, `Barn_E_01` at (5361.3, 9900), carries both the `chopyard` yard slot (`Place_chopyard_yard.layer`) and the
  `stillbarn` slot 1 / gang press (`Place_stillbarn_1.layer`, the hideout door). The two sites share one barn; the lead
  may want to move one of them (the barn b41 at (5234.8, 9851.9) is the other `Barn_E_02`-class barn nearby, and the
  `stillbarn` mapping's own search rule asked for a barn with no road within 40 m).
- **b32**, the fuel-station kiosk (`Place_roadfuel_fuel.layer`).
- **b21**, the station shop, stays vanilla: the `roadfuel` mapping says it "stays vanilla and is left alone". It is
  enterable, so it has a purpose row (d, civic, no slot) and a flagged decision: unless the roadfuel site opens it, the
  homes card puts a Closed lock on it. The lead decides.

## The mapping (`mapping.json`, status `proposed`)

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

Every enterable building has one row, so no door is left open and empty (`tools\cli town doors etoupe --planned`: 18
buildings, 0 errors; the carriers are #7088's job, so each new row warns `NO CARRIER` until then).

| Purpose | Buildings | Notes |
|---|---|---|
| a, for sale | b10 family house T3 $12000, b17 farmhouse T5 $20000 | Two homes nobody lives in. The shed b12 is sold with b10 and the greenhouse b15 with b17. |
| b, slot | hall b01, barn b13, kiosk b32 | b01 is `planned` (the hall card fits it); b13 and b32 are the existing `chopyard`/`stillbarn` and `roadfuel` sites (`exists`). |
| c, resident | b35 Village house (Mrs. F. Garnier), b44 Village house (Mr. B. Renaud) | Locked to players, a brass name plate on the entrance wall. Their sheds b45 and b36 are locked with them. |
| d, civic | fuel-station shop b21 | The `roadfuel` site's vanilla shop; no slot or business invented. |
| e, locked | barns b05 and b41, greenhouse b07, sheds b08, b14, b19 | Propriété privée. |

Tiers and prices come from the Saint-Philippe table in the file. Home names are neutral descriptions (pack strings come
with the homes card).

## Cards filed

All labelled `hold` until the mapping is approved (the lead flips `status` to `approved`). Fit cards under #6012: hall
#7083, board #7084, turf #7085, street-life #7086 (after #6955), parked-cars #7087 (after #6956). Under #6021: homes
and locks #7088, residents #7089. No garage, shop or pub card: no building suits.

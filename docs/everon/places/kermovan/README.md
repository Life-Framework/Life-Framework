# Kermovan: survey, purpose table and slot mapping for island polish

Slice card #7042 under the island-polish chapter #6021. Nothing is placed and no world file changed. The machine survey
is [dossier.md](dossier.md) / [dossier.json](dossier.json) (`tools\cli scout "Kermovan" --slug kermovan --template
village --radius 190`, Everon build 26639613, centre (6367.4, 9664.1) from the map's own `Kermovan` label). The radius is
190 m, wider than [Le Moule](../lemoule/README.md)'s 120 m, to take the east lane (the works cabin b36) and the far west
shore. The pictures are `look` shots of vanilla `CoreOnEveron`.
[overview-top-labelled.jpg](img/overview-top-labelled.jpg) marks the mapped buildings and slots.

## What is there

A fishing hamlet on the north shore of Tyrone Bay, 2.2 km from the Saint-Philippe square and 550 m from the power plant
and reserve depot sites, so its houses are the workers' homes and its harbour the hamlet's one trade. A well stands at
the centre (9 m), with a vanilla notice board and two benches 18 to 26 m west. The big farmhouse b08 (343.4 m2, two
floors, 7 doors) faces them. South of the road r06 the ground falls to the water: the wooden houses b11 and b14, the
workshop b12, the cottage b15 and a barn b25 stand on the quay lane, and the harbour is a string of piers with 15
enterable boathouses and fisherman's sheds. A second cottage b45 sits at the west end of the lane. 73 buildings in
190 m (two wooden houses, a farmhouse, two cottages, a workshop, four sheds, two barns, a greenhouse, a works cabin and
47 ruins: the brick block 20 m east of the well and a ruined row 170 m north), 14 with a door and an interior that is
not ruled out. 11 roads, 2 junctions, 8 free plots, 58 quay and pier pieces counted.

![from above, north up, mapped buildings and slots labelled](img/overview-top-labelled.jpg)

## Why the dossier is short of boathouses

The Everon catalog counts **27** enterable buildings in 230 m: the 12 on land, the 2 barns (doors, no walkable floor) and
**15 naval sheds** (`PierShed_01`, three `BoatShed_01`, four `FishermanShed_01` and five `FishermanShed_02`). `tools\cli
scout` keeps naval pieces out of the building table (`COUNTED_TYPES`: `port`, `waterworks`) because a harbour is
hundreds of quay pieces, so the dossier has 14 enterable buildings and no id for a boathouse. `town doors` and
`locks.mjs` read only the dossier, so they cannot see them. This card does not widen the scout (it owns only this
folder): `purpose.json` gives the 15 sheds one row each in `portBuildings` (ids `kp:p01` to `kp:p15`, from the catalog,
coordinates and door counts included) and the follow-up card **#7123** makes the scout list the enterable ones and moves
those rows into `buildings`. Until then the homes and locks card #7121 writes their Private locks by hand.

## The mapping (`mapping.json`, status `proposed`)

`tools\cli town map kermovan --check --template village` passes. Four mapped slots plus two drop lists: the two required
slots (hall, board), a garage, the turf pole and the street-life and parked-cars drops, the shape of
[Le Moule](../lemoule/mapping.json).

| Slot | Where | Why |
|---|---|---|
| hall | b08, `FarmHouse_E_1L01` (6341.5, 9672.2) | 343.4 m2, 7 doors, 27 m from the centre and 22 m from the notice board: the tool's own pick (0.729), the one big building at the middle. The hall kit is a variant cut for the farmhouse shell. b11 and b14 stay homes. |
| board | b08 frontage (shared) | Beside the vanilla notice board and the bench. The tool picked the greenhouse b01 (16 m2) by the well; the hamlet's one public frontage is the hall. |
| garage | b12, `Workshop_02` (6349.5, 9624.1) | The tool's pick (0.766): 138 m2, one floor, 4 doors, a real bay on the lane to the piers. The only workshop, so it invents no business. |
| turf | free plot p8, hostless (6306.4, 9698.1) | 38 x 28 m, ground 6.1 to 9.3 m, 70 m out, 32 m off the road r02, 17 m from the shed b17. The tool's pick; p4 (57 m east, beside the ruin block) is the alternative. |
| street-life | drops on b11, b14, b15 | One bench, bin or flower-box drop per house on the south road, the west piers and the quay. |
| parked-cars | drops on b11, b14, b45 | One car outside each home, so each approach is occupied. |

Left unmapped on purpose: pub, shop, fuel, house, depot, factory, farm-plot, speedtrap and taxi. The tool put a pub on b14
and a shop on b11 (two wooden houses, not a tavern or a store: they stay homes for sale), a depot on the barn b33 (doors
but no walkable floor) and a taxi on the 16 m2 greenhouse b01. Kermovan has no building that suits a business, so no slot
invents one.

## The purpose table (`purpose.json`)

Every enterable building has one row, so no door is left open and empty (`tools\cli town doors kermovan --planned`: 14
buildings, 0 errors; the carriers are #7121's and #7122's job, so each new row warns `NO CARRIER` until then).

| Purpose | Buildings | Notes |
|---|---|---|
| a, for sale | b11 wooden house T1 $4000, b14 small wooden house T1 $4000 | Two homes nobody lives in. The shed b22 is sold with b11 and the shed b24 with b14. The Saint-Philippe table prices a Wooden 1I01 or 1I02 cottage T1. |
| b, slot | hall b08, garage b12 | Both `planned`: the hall card #7115 and the garage card #7118 fit them. |
| c, resident | b15 cottage (Mr. J. Le Goff), b45 cottage (Mrs. M. Kerbrat) | Locked to players, a brass name plate on the entrance wall: the power-plant and depot workers. |
| e, locked | greenhouse b01, sheds b13 and b17, barns b25 and b33, works cabin b36, and all 15 boathouses and fisherman's sheds | Propriété privée. |

Tiers and prices come from the Saint-Philippe table in the file. Home names are neutral descriptions (pack strings come
with the homes card).

## A call for the lead

The pier shed `kp:p01` (`PierShed_01` at (6339.1, 9607.2), 202 m2, 10 doors) is the largest building of the harbour and
stands on the main pier. It is locked like the others; if the power-plant workers' fishing spot should have a landing,
this is where it fits. No card is filed for it.

## Cards filed

All labelled `hold` until the mapping is approved (the lead flips `status` to `approved`). Fit cards under #6012: hall
#7115, board #7116, turf #7117, garage #7118, street-life #7119 (after #7086), parked-cars #7120 (after #7087). Under
#6021: homes and locks #7121, residents #7122 and the scout follow-up #7123 (tooling: list enterable naval sheds).
No shop or pub card: no building suits.

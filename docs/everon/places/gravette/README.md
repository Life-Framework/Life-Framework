# Gravette: survey, purpose table and slot mapping for island polish

Slice card #6764 under the island-polish epic #6021. Nothing is placed and no world file changed. The machine survey is
[dossier.md](dossier.md) / [dossier.json](dossier.json) (`tools\cli scout Gravette --radius 90 --template village`,
Everon build 26639613, centre (4121, 7796) from the map's own `Gravette` label; the west-coast village of
`docs/architecture/everon-world.md`). The radius is 90 m, the same as [Tyrone](../tyrone/README.md): the houses sit
22 to 69 m out, so 60 m would have cut off the hillside house b23 and most outbuildings. The pictures are `look` shots of vanilla
`CoreOnEveron`, including the pub's interior (`interior-b02-*`).

## What is there

A small coast village with a working centre: a village pub b02 (304 m2, 10 doors) and a market-stand row beside the
notice board, phone booth, well and benches on the road east of the centre, a house at the crossroads that can be a
shop (b01), a workshop (b06 and its side bay b04, with the lock-up garage b05 near the shop), and five more houses,
one of them the 663 m2 house b09. 33 buildings in 90 m (6 houses, the pub, 3 garage pieces, 10 sheds, 6 greenhouses
and henhouses, a barn, a site cabin and 5 ruined piles), 19 enterable. 18 roads, 9 junctions, 7 free plots. The
ground falls 4.3 degrees to the west (16 m of relief, 23% under 3 degrees, the steepest slope 22 degrees at
4081, 7776 outside every slot). It is 3.0 km from the Saint-Philippe safe zone (4503, 10772): no overlap.

![from above, north up](img/overview-top.jpg)

![the pub from the east](img/civic-b02-ob090.jpg)

## The mapping (`mapping.json`, status `proposed`)

`tools\cli town map gravette --check --template village` passes. Six slots are mapped, plus the two outposts drops,
the shape of [Chotain](../chotain/mapping.json) and [Levie](../levie/mapping.json) (villages with a real pub).

| Slot | Where | Why |
|---|---|---|
| hall | b09, `House_Village_E_1L03t` (4075.8, 7819.9) | The one house big enough (663 m2, 13 doors), 51 m west of the centre on the coast road. |
| pub | b02, `PubVillage_E_2L01_V1` | The village's own pub and the slot template's own prefab; the pub kit is cut for it by the pub card. |
| shop | b01, `House_Village_E_1I02_Furniture` | The shop house at the crossroads, 22 m from the centre. The town board is on its frontage (`board`, shared). |
| garage | b06, `Workshop_01_Main` | The village workshop with its side bay b04. |
| turf | free plot p4, hostless (4134, 7834) | The free plot nearest the centre (26 x 16 m, flat), 40 m out beside the road. |
| street-life, parked-cars | drops on b03, b07, b14 / b02, b03, b07, b05 | Lived-in props and parked cars on the homes and the kerbs. |

Left unmapped on purpose: fuel, factory, house, depot, farm-plot, speedtrap and taxi (no station or farm; the houses
are homes).

## The purpose table (`purpose.json`)

Every enterable building has one row (`tools\cli town doors gravette --planned`: 19 buildings, 0 errors; the carriers
are #6765's job, so each row warns `NO CARRIER` until then).

| Purpose | Buildings | Notes |
|---|---|---|
| a, for sale | b07 village house T2 $8000, b14 family house T3 $12000, b23 hillside house T2 $8000 | The three homes nobody lives in. |
| b, slot | shop b01, pub b02, workshop b06 with side bay b04 | All `planned`: a slot card fits each. |
| c, resident | b03 (Mr. P. Lambert) | Locked to players, a brass name plate on the entrance wall. |
| d, civic | b09 village hall | The hall slot. |
| e, locked | b05 garage, b20 barn, b33 cabin, sheds b15, b21, b30 and greenhouses b11, b28, b31, b32 | Propriété privée. |

Tiers and prices come from the Saint-Philippe table in the file.

## Hand-off

- #6765 (homes and locks) reads `purpose.json`: `town homes gravette` for the three homes, `locks.mjs gravette` for the rest.
- The lead approves `mapping.json` (flip `status` to `approved`); the hall, pub, shop, garage and turf cards follow, one slot per branch.
- The pub b02 and the shop b01 each need a kit cut for their prefab (`brief town`, "A kit is cut for one building prefab").

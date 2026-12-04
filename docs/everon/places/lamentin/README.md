# Lamentin: survey, purpose table and slot mapping for island polish

Slice card #6946 under the island-polish epic #6021. Nothing is placed and no world file changed. The machine survey is
[dossier.md](dossier.md) / [dossier.json](dossier.json) (`tools\cli scout "Lamentin" --slug lamentin --radius 120
--template village`, Everon build 26639613, centre (1279.7, 5940.5) from the map's own `Lamentin` label, the crossroads
below the belfry shrine). The radius is 120 m, as at [Le Moule](../lemoule/README.md). The pictures are `look` shots of
vanilla `CoreOnEveron`. [overview-top-labelled.jpg](img/overview-top-labelled.jpg) marks the mapped buildings and slots;
the blue boxes are the alternatives the mapping lists.

## What is there

A west-coast town on a hillside: a four-way crossroads (the roads r01 to r04) with a belfry shrine on its south-west
corner; the municipal office b05 (429 m2, three floors) 43 m north with the old notice board and the hose hanger b07
beside it; the modern shop b03 (483 m2, two floors, eight doors) 33 m south with benches on its forecourt; the weathered
parish church b32 and a newspaper kiosk b40 at the north end, 92 to 102 m out; and the main street r07 running
north-west to south-east through a line of village houses, town houses, barns and farm sheds. 51 buildings
in 120 m (nine village houses, three town houses, 19 sheds, five garages and workshops, seven small farm buildings, three
barns, a shop, a municipal office, a church, a kiosk, a fire-station hose hanger, no ruins), 36 with a door and an
interior that is not ruled out. 24 roads, 8 junctions, 8 free plots. The ground falls 4.7 degrees to the west (34 m of
relief). The harbour of the world bible (1024, 6043) lies about 255 m west, outside the survey, and is not part of this
card.

![from above, north up, mapped buildings and slots labelled](img/overview-top-labelled.jpg)

## The mapping (`mapping.json`, status `proposed`)

`tools\cli town map lamentin --check --template village` passes. Seven entries: the two required slots (hall, board), a
shop, a garage, the turf pole and the two outposts drops.

| Slot | Where | Why |
|---|---|---|
| hall | b05, `MunicipalOffice_E_01` (1286.3, 5982.9) | The town office itself: 429 m2, three floors, 14 doors, 43 m north of the crossroads. The hall kit is a cut of `gravette-hall` for this shell. Matches the tool. |
| shop | b03, `ShopModern_E_01` (1277.4, 5907.8) | 483 m2, two floors, eight doors, 33 m south: the same prefab the Meaux and Morton shop kits are cut for. The tool put a pub here and the shop on the house b01; Lamentin has no pub, and a shop house is a shop. |
| garage | b47, `Workshop_01_Garage` (1346.6, 6028) | 48.1 m2, three doors, on the main street 110 m out; the shell the Levie garage kit is cut for. Matches the tool. The nearer workshop b02 is 17 m from the hall and stays locked. |
| board | b01 frontage (shared) | The corner house on the west side of the crossroads, 25 m out. Matches the tool. |
| turf | free plot p5, hostless (1266.7, 5883.5) | 38 x 10 m, 58.5 m out and 14 m off the road r20: the nearest plot inside the slot's reach. Narrow: keep the pole clear of the shed b15. Matches the tool. |
| street-life | drops on b01, b04, b06 | The three homes nearest the crossroads. |
| parked-cars | drops on b01, b04, b06, b12 | The west, north-west, east and south approaches. |

Left unmapped on purpose: pub, fuel, house, depot, factory, farm-plot, speedtrap and taxi. The tool put a depot on the
barn b39 (no walkable floor, 101 m out), a farm plot on p3 (79 m out, among the east farm sheds) and a speed trap on p1
(40 m from any road); there is no tavern, fuel station, yard or factory in the survey, so no slot invents one.

## The purpose table (`purpose.json`)

Every enterable building has one row, so no door is left open and empty (`tools\cli town doors lamentin --planned`:
36 buildings, 0 errors; the carriers are #6957's job, so each row warns `NO CARRIER` until then). The door-less sheds,
henhouses and shed doors, and the hose hanger b07, have no door entity and are left out.

| Purpose | Buildings | Notes |
|---|---|---|
| a, for sale | b01 and b06 farmhouses T5 $20000; b12, b16, b29 and b44 village houses T2 $8000; b19 and b49 family houses T3 $12000; b25 town house T4 $15000 | Nine homes nobody lives in. Sold with them: the shed b15 (with b12), the garage b33 and shed b37 (b19), the shed b30 and greenhouse b48 (b25), the shed b41 (b29) and the workshop b50 (b44). |
| b, slot | hall b05, shop b03, garage b47 | `planned`: the hall, shop and garage cards fit them. |
| c, resident | b04 green cottage (Mr. T. Lefevre), b17 town house (Mme. N. Aubert), b34 town house (Mr. D. Giraud) | Locked to players, a brass name plate on the entrance wall. |
| d, civic | church b32 | Fermé until a chapel slot opens it. |
| e, locked | kiosk b40 (fermé); workshops b02 and b14; barns b11, b27, b38, b39; greenhouses b18, b42; sheds b08, b45, b46, b51 | Propriété privée. |

Tiers and prices come from the Saint-Philippe table in the file. Home names are neutral descriptions (pack strings come
with the homes card).

## Cards filed

All labelled `hold` until the mapping is approved (the lead flips `status` to `approved`). Fit cards under #6012: hall
#6950, shop #6951, garage #6952, board #6953, turf #6954, street-life #6955 (after #6934), parked-cars #6956 (after
#6935). Under #6021: homes and locks #6957, residents #6958.

# Figari: survey, purpose table and slot mapping for island polish

Slice card #6854 under the island-polish epic #6021. Nothing is placed and no world file changed. The machine survey is
[dossier.md](dossier.md) / [dossier.json](dossier.json) (`tools\cli scout Figari --radius 120 --template village`,
Everon build 26639613, centre (5251, 5338) from the map's own `Figari` label). The radius is 120 m, the scout default,
not the 90 m of [Gravette](../gravette/README.md) and [Tyrone](../tyrone/README.md): Figari is a long north-south street
and the north gate with its chapel, garage and the 663 m2 house b27 sits 98 to 119 m from the centre, so 90 m would have
cut off six buildings. The pictures are `look` shots of vanilla `CoreOnEveron`, including the shop's and the chapel's
interiors (`interior-b11-*`, `interior-b21-*`); [overview-top-labelled.jpg](img/overview-top-labelled.jpg) marks the
mapped buildings and slots.

## What is there

A road village 785 m south of Provins (5486, 6087) on the road south, and 5.5 km from the Saint-Philippe safe zone
(4503, 10772), so there is no overlap. Along the N-S main street r02: a newspaper kiosk b01 on the square
beside a well, a soldier statue and benches, the big 663 m2 house b02 beside it, a food shop-house b11 (3 floors, 14 doors)
at the south end of the street, a wayside chapel b21 and a lock-up garage b31 at the north gate, and twelve houses
(village houses, a townhouse, two farmhouses, a mountain cottage) on the main street and the west and east roads.
34 buildings in 120 m (13 homes, the shop house, the kiosk, the chapel, 4 garages, a barn and 13 sheds, no ruins), 33
enterable. 34 roads, 27 junctions, 8 free plots. The ground falls 3.7 degrees to the north-west (23 m of relief). A pond
lies 98 m to the south-west.

![from above, north up, mapped buildings and slots labelled](img/overview-top-labelled.jpg)

![the food shop-house from the front](img/civic-b11-wide.jpg)

## The mapping (`mapping.json`, status `proposed`)

`tools\cli town map figari --check --template village` passes. Seven entries: the two required slots (hall, board), the
shop the village really has, a garage, the turf pole and the two outposts drops, the shape of
[Gravette](../gravette/mapping.json) without a pub.

| Slot | Where | Why |
|---|---|---|
| hall | b02, `House_Village_E_1L03t` (5239.7, 5351.6) | The big house on the square (663 m2, 13 doors), 18 m from the well and the statue. The tool's own first pick was b27, the same house 98 m out at the north gate; it is better a home for sale. |
| shop | b11, `ShopHouse_E_2I01t_foodstore` (5287.1, 5298.3) | The village's one shop house (208 m2, 3 floors). The tool had put the shop on the hall house and a pub on this building; Figari has no pub. A shop kit is cut for this prefab by the shop card. |
| garage | b31, `Garage_E_01` (5306.4, 5430.4) | The same lock-up shell as the Meaux, Chotain and Montignac garages, at the north gate where the road from Provins comes in. |
| board | b01 frontage (shared) | The kiosk kerb on the square, beside the well, the statue and the benches. |
| turf | free plot p1, hostless (5221.8, 5404.8) | 34 x 30 m, the largest free plot within the slot's 80 m reach, 24 m off the road r18. |
| street-life | drops on b03, b04, b05, b13 | One bench, bin or flower-box drop per home within 60 m of the centre. |
| parked-cars | drops on b11, b06, b14, b13 | The shop kerb and the driveways of three homes. |

Left unmapped on purpose: pub, fuel, house, depot (the barn b22 stays a locked barn), factory, farm-plot (no yard worth
a plot beside Provins), speedtrap and taxi. No building is a pub or a station, so no slot invents one; the houses are homes.

## The purpose table (`purpose.json`)

Every enterable building has one row, so no door is left open and empty (`tools\cli town doors figari --planned`:
33 buildings, 0 errors; the carriers are #6867's job, so each row warns `NO CARRIER` until then). b15 (a shed with no
door) is left out.

| Purpose | Buildings | Notes |
|---|---|---|
| a, for sale | b03 village house T2 $8000, b06 village house T2 $8000, b14 village house T2 $8000, b29 mountain cottage T2 $8000, b25 cottage T1 $4000, b28 cottage T1 $4000, b30 family house T3 $12000, b10 farmhouse T5 $20000, b27 estate house T5 $20000 | Nine homes nobody lives in. The garage b20 and the sheds b09, b24, b32 and b33 are sold with b25, b03, b14, b30 and b28. |
| b, slot | shop b11 with its store room b08, garage b31 | All `planned`: a slot card fits each. |
| c, resident | b04 townhouse (Mme. L. Garnier), b05 (Mr. G. Perrin), b13 (Mr. H. Duval) | Locked to players, a brass name plate on the entrance wall. |
| d, civic | b02 village hall, b21 wayside chapel | The hall slot; the chapel is fermé until a chapel slot opens it, as at Entre-Deux and Montignac. |
| e, locked | kiosk b01 (fermé, the board stands on its frontage), barn b22, sheds b07, b12, b16, b17, b18, b19, b23, b26, b34 | Propriété privée. |

Tiers and prices come from the Saint-Philippe table in the file. Home names are neutral descriptions (pack strings come
with the homes card). Nine of twelve homes for sale is deliberate: Figari sits beside Provins, where players already
work, so it is where they live.

## Hand-off

Nine cards are filed `hold` (release them when the mapping is approved):

- Fit cards under #6012: hall #6860, shop #6861, garage #6862, board #6863, turf #6864, street-life #6865, parked-cars #6866.
- Under #6021: homes and locks #6867 (`town homes figari`, `locks.mjs figari`, `town doorprobe figari`), residents #6868.
- The lead approves `mapping.json` (flip `status` to `approved`, a reviewed PR holding only that file, label `town-mapping`),
  then releases the cards, one slot per branch.
- The shop b11 and the garage b31 each need a kit cut for their prefab (`brief town`, "A kit is cut for one building prefab").

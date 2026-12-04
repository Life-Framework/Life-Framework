# Le Moule: survey, purpose table and slot mapping for island polish

Slice card #6926 under the island-polish epic #6021. Nothing is placed and no world file changed. The machine survey is
[dossier.md](dossier.md) / [dossier.json](dossier.json) (`tools\cli scout "Le Moule" --slug lemoule --radius 120
--template village`, Everon build 26639613, centre (2616.0, 5378.8) from the map's own `Le Moule` label, the Calvary
shrine at the crossroads). The radius is 120 m, as at [Villeneuf](../villeneuf/README.md): the hamlet is a church, a
crossroads and a loose ring of farms, and the farmhouse b21 sits 105 m north. The pictures are `look` shots of vanilla
`CoreOnEveron`. [overview-top-labelled.jpg](img/overview-top-labelled.jpg) marks the mapped buildings and slots; the blue
boxes are the alternatives the mapping lists.

## What is there

A hamlet 1 km south-south-west of [Villeneuf](../villeneuf/README.md), 5.7 km from the Saint-Philippe safe zone (4503, 10772), so there is no
overlap. A five-way crossroads with a Calvary shrine on its corner; the small parish church b03 (346 m2, two
doors) in a fenced churchyard on the north-east corner, with a well and a bench on its forecourt; a notice board, two
mailboxes and a bus stop 15 m east at the r11 junction; and a south side of three small houses (b01, b04, the garage
b10). 21 buildings in 120 m (five houses, a farmhouse, a garage, a barn, six sheds, two greenhouses, four henhouses, a
church, no ruins), 17 with a door and an interior that is not ruled out. 19 roads, 10 junctions, 8 free plots. The
ground falls 4 degrees to the south-west (20 m of relief).

![from above, north up, mapped buildings and slots labelled](img/overview-top-labelled.jpg)

## The mapping (`mapping.json`, status `proposed`)

`tools\cli town map lemoule --check --template village` passes. Six entries: the two required slots (hall, board), a
garage, the turf pole and the two outposts drops, the shape of [Villeneuf](../villeneuf/mapping.json).

| Slot | Where | Why |
|---|---|---|
| hall | b02, `House_Mountain_E_1I01` (2580.2, 5395.9) | The village's one big house (333.5 m2, 13 doors), 40 m north-west of the crossroads. The hall kit is a cut of `gravette-hall` for this shell. The tool picked the church b03 (0.901); the church stays the church. |
| garage | b10, `Garage_E_01` (2642.4, 5326.7) | 48.5 m2, two doors, on the east road; the same shell as the Meaux, Figari and Morton garages (`montignac-garage`). Matches the tool. The barn b12 has door entities but no walkable floor, so it cannot hold a bay. |
| board | b03 church kerb (shared) | The forecourt with the well and the bench is where a hamlet gathers. The tool picked the house b01 on the south road. |
| turf | free plot p8, hostless (2613.0, 5357.8) | 58 x 10 m, the only free plot inside the slot's 80 m reach (every other plot is 86 m or more out); 13 m off the road r11. Narrow: the fit card keeps the pole clear of b01. Matches the tool. |
| street-life | drops on b01, b04, b06 | One bench, bin or flower-box drop per house within 60 m of the crossroads. |
| parked-cars | drops on b01, b04, b06, b13 | The south, east, north and west approaches. |

Left unmapped on purpose: pub, shop, fuel, house, depot, factory, farm-plot, speedtrap and taxi. The tool put a pub on
b01, a shop on b02 and a depot on the barn b12, but Le Moule has no shop house, no tavern and no yard: its one public
building is the church, so no slot invents a business and the houses are homes. If the lead wants a shop, b01 (225 m2,
seven doors, 36 m south) is the best host and it would come out of the homes for sale. The farm slots (`farm-plot` p1,
`speedtrap` p3) are 86 to 97 m out and stay unmapped.

## The purpose table (`purpose.json`)

Every enterable building has one row, so no door is left open and empty (`tools\cli town doors lemoule --planned`:
17 buildings, 0 errors; the carriers are #6937's job, so each row warns `NO CARRIER` until then). The four henhouses
(b09, b11, b14, b19) have no door and are left out.

| Purpose | Buildings | Notes |
|---|---|---|
| a, for sale | b01 village house T2 $8000, b06 village house T2 $8000, b21 farmhouse T5 $20000 | Three homes nobody lives in. The sheds b08, b07 and b20 are sold with b01, b06 and b21. |
| b, slot | hall b02, garage b10 | `planned`: the hall and garage cards fit them. |
| c, resident | b04 cottage (Mr. E. Bertrand), b13 wooden cottage (Mrs. A. Chevalier) | Locked to players, a brass name plate on the entrance wall. |
| d, civic | church b03 | Fermé until a chapel slot opens it; the board stands on its kerb. |
| e, locked | barn b12, greenhouses b16 and b18, sheds b05, b15, b17 | Propriété privée. |

Tiers and prices come from the Saint-Philippe table in the file. Home names are neutral descriptions (pack strings come
with the homes card).

## Cards filed

All labelled `hold` until the mapping is approved (the lead flips `status` to `approved`). Fit cards under #6012: hall
#6930, garage #6931, board #6932, turf #6933, street-life #6934 (after #6920), parked-cars #6935 (after #6921). Under
#6021: homes and locks #6937, residents #6938.

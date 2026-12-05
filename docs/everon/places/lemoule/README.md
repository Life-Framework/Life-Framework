# Le Moule: what a player finds there

Ready gate #7046 under the island-polish chapter #6012. Le Moule is a hamlet on the real Everon map, 1 km south-south-west
of [Villeneuf](../villeneuf/README.md): a crossroads with a Calvary shrine, a churchyard and a loose ring of farms (survey
[dossier.md](dossier.md), slot mapping [mapping.json](mapping.json), building purposes [purpose.json](purpose.json); the
pictures in `img/` are the survey's `look` shots, the map is [overview-top-labelled.jpg](img/overview-top-labelled.jpg)).
`tools\cli town check lemoule --complete` passes (6 of 6 mapped slots fitted), `tools\cli town doors lemoule` passes (17
buildings, each with a purpose and a carrier), `town-reach --place lemoule` walks every slot from the arrival, and every
action row listed below was aimed at in an island session (`island-actions`, 18 of 18 rows offered).

![from above, north up, mapped buildings and slots labelled](img/overview-top-labelled.jpg)

## Arrival and the walk

A hamlet has no arrival desk: a player comes by the road and starts at the **town board** on the church kerb of b03, by
the churchyard wall. From the board the village hall is 75 m to the west, the garage 69 m to the south-south-west and the
turf pole 68 m to the south-west. `town-reach --place lemoule` (a civilian walker paths from the board to each slot)
passes all three: hall 105 m walked, garage 84 m, turf 79 m (1.1 to 1.4 times the straight line). No walk stalled and none
needed a `reach.json` waypoint.

## The slots

| Slot | Building | What is there |
|---|---|---|
| hall | b02, the big house north-west of the crossroads (333 m2) | Town Hall: a clerk behind a desk, chairs and chandeliers on the ground floor, a lit fascia and a glowing front window at 22:00. |
| garage | b10, the lock-up on the east road | Le Moule Garage: the mechanic, a till, a livery bay for repaints, a respray sign and a bay lantern, a lit LE MOULE fascia and a yard light at 22:00. |
| board | b03, the church kerb | Town board (map card) on the forecourt wall beside a mailbox, under a street lamp. |
| turf | open plot p8, south of the crossroads | A turf pole on the grass with a green bench, a bin, two pots of begonias and a lit street lamp: the one lit spot on the plot at night. |
| street-life | b01 and b04 frontages | A bench, a bin and a lamp at b01, a bench and a lamp at b04. |
| parked-cars | b01, b04, b21 and b13 | Four cars parked on the drives, each under a street lamp. |

## Homes and locks

Three homes are for sale, each with a For sale sign on the entrance wall and a lamp over it at 22:00: b01 (Le Moule South
Road House) and b06 (Le Moule North Road House) $6,000, and b21 (Le Moule Farmhouse) $13,000. Their sheds b08, b07 and b20
sell with them. Two homes have residents, each with a brass name plate on the entrance wall and a lit doorstep: Mr. E.
Bertrand (b04, the cottage on the east road) and Mrs. A. Chevalier (b13, the wooden cottage on the west lane). The parish
church b03 is closed (fermé), and the barn, greenhouses and other sheds read as private property. Nothing in the hamlet is
an open house.

## Checks and known gaps

- 22:00 looks (`look place:lemoule/<slot> --hour 22`) for hall, garage, board, turf, street-life and parked-cars: the
  fascias, the board, the turf pole, the sale and resident plates, the benches and the cars are findable in the dark. The
  hall is the quietest front (a lit window and the front lamp; its fascia plate is lit from above). Pictures:
  [hall](../../../../website/public/docs-images/7046/hall-22h-after.jpg),
  [garage](../../../../website/public/docs-images/7046/garage-22h-after.jpg),
  [board](../../../../website/public/docs-images/7046/board-22h-after.jpg),
  [turf](../../../../website/public/docs-images/7046/turf-22h-after.jpg),
  [street life](../../../../website/public/docs-images/7046/street-life-22h-after.jpg),
  [parked cars](../../../../website/public/docs-images/7046/parked-cars-22h-after.jpg).
- `island-actions`: 18 of 18 rows: the three for-sale signs, the two resident plates (b04 and b13), the board card, the
  garage till, mechanic, fascia, livery bay, respray sign and bay lantern, the hall clerk and fascia, the two street-life
  benches, the turf pole and the turf bench. The two resident plates are the ones the residents PR (#7029) could not aim
  at.
- The turf pole id is `lemoule` in both the layer (`m_sPoleId`) and the pack's turf table
  (`LF_TurfPoles_Everon1989.conf`, hideout `lemoule`), as PR #7022 assumed.
- The island gate stopped the turf and street-life ships on one finding in the parked-cars slot (the b13 car hung two
  corners off the ground with one of its two random models); PR #7093 nudged it 1.2 m and both shipped.
- The five place-kind warnings of `town check` (Hall, Clerk, Garage, turf-pole, TownBoard in no system's `m_aPlaces`) are
  the pack's kinds, found by their own components.
- b06 (a for-sale house) and the resident home b13 have no bench or flower box on their fronts: #7128.

## Survey notes (card #6926)

The machine survey is [dossier.md](dossier.md) / [dossier.json](dossier.json) (`tools\cli scout "Le Moule" --slug lemoule
--radius 120 --template village`, Everon build 26639613, centre (2616.0, 5378.8) from the map's own `Le Moule` label, the
Calvary shrine at the crossroads). The radius is 120 m, as at [Villeneuf](../villeneuf/README.md): the hamlet is a church,
a crossroads and a loose ring of farms, and the farmhouse b21 sits 105 m north. The pictures are `look` shots of vanilla
`CoreOnEveron`; the blue boxes on the labelled overview are the alternatives the mapping lists.

### What is there

A hamlet 5.7 km from the Saint-Philippe safe zone (4503, 10772), so there is no overlap. A five-way crossroads with a
Calvary shrine on its corner; the small parish church b03 (346 m2, two doors) in a fenced churchyard on the north-east
corner, with a well and a bench on its forecourt; a notice board, two mailboxes and a bus stop 15 m east at the r11
junction; and a south side of three small houses (b01, b04, the garage b10). 21 buildings in 120 m (five houses, a
farmhouse, a garage, a barn, six sheds, two greenhouses, four henhouses, a church, no ruins), 17 with a door and an
interior that is not ruled out. 19 roads, 10 junctions, 8 free plots. The ground falls 4 degrees to the south-west (20 m
of relief).

### The mapping (`mapping.json`, status `approved`)

Six entries: the two required slots (hall, board), a garage, the turf pole and the two outposts drops, the shape of
[Villeneuf](../villeneuf/mapping.json).

| Slot | Where | Why |
|---|---|---|
| hall | b02, `House_Mountain_E_1I01` (2580.2, 5395.9) | The village's one big house (333.5 m2, 13 doors), 40 m north-west of the crossroads. The hall kit is a cut of `gravette-hall` for this shell. The tool picked the church b03 (0.901); the church stays the church. |
| garage | b10, `Garage_E_01` (2642.4, 5326.7) | 48.5 m2, two doors, on the east road; the same shell as the Meaux, Figari and Morton garages (`montignac-garage`). Matches the tool. The barn b12 has door entities but no walkable floor, so it cannot hold a bay. |
| board | b03 church kerb (shared) | The forecourt with the well and the bench is where a hamlet gathers. The tool picked the house b01 on the south road. |
| turf | free plot p8, hostless (2613.0, 5357.8) | 58 x 10 m, the only free plot inside the slot's 80 m reach (every other plot is 86 m or more out); 13 m off the road r11. Narrow: the pole stands clear of b01. Matches the tool. |
| street-life | drops on b01, b04 | One bench, bin or flower-box drop per house within 60 m of the crossroads; b06 was tried and refused by the island gate (#7128). |
| parked-cars | drops on b01, b04, b21, b13 | The south, east, north and west approaches. |

Left unmapped on purpose: pub, shop, fuel, house, depot, factory, farm-plot, speedtrap and taxi. The tool put a pub on
b01, a shop on b02 and a depot on the barn b12, but Le Moule has no shop house, no tavern and no yard: its one public
building is the church, so no slot invents a business and the houses are homes. If the lead wants a shop, b01 (225 m2,
seven doors, 36 m south) is the best host and it would come out of the homes for sale. The farm slots (`farm-plot` p1,
`speedtrap` p3) are 86 to 97 m out and stay unmapped.

### The purpose table (`purpose.json`)

Every enterable building has one row, so no door is left open and empty (`tools\cli town doors lemoule`: 17 buildings, 0
errors). The four henhouses (b09, b11, b14, b19) have no door and are left out.

| Purpose | Buildings | Notes |
|---|---|---|
| a, for sale | b01 village house, b06 village house, b21 farmhouse | Three homes nobody lives in. The sheds b08, b07 and b20 are sold with b01, b06 and b21. Shipped prices ($6,000, $6,000, $13,000) are the ones in `LF_Property_Homes_Lemoule.conf`; `purpose.json` still carries the survey's first-tier prices. |
| b, slot | hall b02, garage b10 | Fitted by the hall and garage cards. |
| c, resident | b04 cottage (Mr. E. Bertrand), b13 wooden cottage (Mrs. A. Chevalier) | Locked to players, a brass name plate on the entrance wall. |
| d, civic | church b03 | Fermé; the board stands on its kerb. |
| e, locked | barn b12, greenhouses b16 and b18, sheds b05, b15, b17 | Propriété privée. |

# Lamentin: what a player finds there

Ready gate #7027 under the island-polish chapter #6012. Lamentin is a small village on the real Everon map, on the
coast road south-west of Montignac (survey [dossier.md](dossier.md), slot mapping [mapping.json](mapping.json), building
purposes [purpose.json](purpose.json); the pictures in `img/` are the survey's `look` shots, the map is
[overview-top-labelled.jpg](img/overview-top-labelled.jpg)). `tools\cli town check lamentin --complete` passes (7 of 7
mapped slots fitted), `tools\cli town doors lamentin` passes (36 buildings, each with a purpose and a carrier), and every
action row listed below was aimed at in an island session (`island-actions`, 28 of 28 rows offered).

![from above, north up, mapped buildings and slots labelled](img/overview-top-labelled.jpg)

## Arrival and the walk

A village has no arrival desk: a player comes by the road and starts at the **town board** on the frontage of the
farmhouse b01, a few metres west of the crossroads. From there the hall is 20 m north, the shop 29 m south, the turf pole
86 m south-south-west and the garage 150 m east-north-east at the end of the east lane. `town-reach --place lamentin` (a
civilian walker paths from the board to each slot) walks all four and passes: hall 20 m, shop 29 m, turf 86 m, garage
150 m (the garage walk is 1.45 times the straight line, round the farm plots). No walk stalled and none needed a
`reach.json` waypoint.

## The slots

| Slot | Building | What is there |
|---|---|---|
| hall | b05, the municipal office (429 m2, three floors) | Town Hall: a voiced clerk behind a counter, lamps on every floor, a lit TOWN HALL fascia and glowing windows at 22:00. |
| shop | b03, the modern shop on the south side of the crossroads | Lamentin General Store: shelves, a till, a shopkeeper, a lit fascia and window glows. The dimmest front on the street at 22:00; the windows and the lamp at the forecourt bench are what you find it by. |
| garage | b47, the workshop at the end of the east lane | Lamentin Garage: the mechanic, a till, a livery bay for repaints, a respray sign and a bay lantern, a lit fascia and yard light at 22:00. |
| board | farmhouse b01 frontage | Town board (map card) with a glow at the foot, under a street lamp. |
| turf | open plot p5, south-west of the crossroads | A turf pole on the grass with a bench, a bin, flowers and a lit lamp: the one lit spot on the hillside at night. |
| street-life, parked-cars | b01 and b04 frontages and four driveways | Benches, flower boxes and a bin on the fronts of b01 and b04, a yard lamp for each; four cars parked on the drives, each under a lamp. |

## Homes and locks

Nine homes are for sale, each with a For sale sign on the entrance wall and a lamp over it at 22:00: b12, b16, b29 and b44
village houses $6,000; b19 and b49 family houses $8,000; b25 town house $10,000; b01 and b06 farmhouses $13,000. Their
sheds, garage and workshop (b15, b30, b33, b37, b41, b48, b50) sell with them. Three homes have residents, each with a
brass name plate on the entrance wall and a lit doorstep: Mr. T. Lefevre (b04, the green cottage north-west of the
crossroads), Mrs. N. Aubert (b17, the townhouse on the main street) and Mr. D. Giraud (b34, the townhouse on the west
lane). The parish church b32 and the kiosk b40 are closed (fermé), and the barns, greenhouses and other sheds read as
private property. Nothing in the village is an open house.

## Checks and known gaps

- 22:00 looks (`look place:lamentin/<slot> --hour 22`) for hall, shop, garage, turf, board and street-life: fascias,
  the board, the turf pole, the sale and resident plates and the street-life benches are findable in the dark. The nine
  sale-plate lamps and the b01 bench lamp came with #7017 (PR #7028).
- `island-actions`: 28 of 28 rows: 9 for-sale signs, 3 resident plates, the board card, the garage till, mechanic, fascia,
  livery bay, respray sign and bay lantern, the hall clerk and fascia, the shop till, clerk and fascia, two street-life
  benches, the turf pole and the turf bench.
- `town-reach --place lamentin`: green on the first run (2026-12-04).
- The six place-kind warnings of `town check` (Hall, Clerk, StoreCounter, Garage, turf-pole, TownBoard in no system's
  `m_aPlaces`) are the pack's kinds, found by their own components; they predate this gate.
- `purpose.json` still carries the survey's first tier prices (b01 and b06 $20,000, and so on); the shipped prices are
  the ones in `LF_Property_Homes_Lamentin.conf`, listed above.
- The resident homes b17 and b34 have no bench or flower box on their fronts (only b01 and b04 do): #7033.

## Survey notes (card #6946)

The machine survey is [dossier.md](dossier.md) / [dossier.json](dossier.json) (`tools\cli scout "Lamentin" --slug
lamentin --radius 120 --template village`, Everon build 26639613, centre (1279.7, 5940.5) from the map's own `Lamentin`
label, the crossroads below the belfry shrine). The radius is 120 m, as at [Le Moule](../lemoule/README.md). The
pictures are `look` shots of vanilla `CoreOnEveron`; the blue boxes on the labelled overview are the alternatives the
mapping lists.

### What is there

A west-coast town on a hillside: a four-way crossroads (the roads r01 to r04) with a belfry shrine on its south-west
corner; the municipal office b05 (429 m2, three floors) 43 m north with the old notice board and the hose hanger b07
beside it; the modern shop b03 (483 m2, two floors, eight doors) 33 m south with benches on its forecourt; the weathered
parish church b32 and a newspaper kiosk b40 at the north end, 92 to 102 m out; and the main street r07 running
north-west to south-east through a line of village houses, town houses, barns and farm sheds. 51 buildings in 120 m
(nine village houses, three town houses, 19 sheds, five garages and workshops, seven small farm buildings, three barns, a
shop, a municipal office, a church, a kiosk, a fire-station hose hanger, no ruins), 36 with a door and an interior that is
not ruled out. 24 roads, 8 junctions, 8 free plots. The ground falls 4.7 degrees to the west (34 m of relief). The harbour
of the world bible (1024, 6043) lies about 255 m west, outside the survey, and is not part of this place.

### The mapping (`mapping.json`, status `approved`)

Seven entries: the two required slots (hall, board), a shop, a garage, the turf pole and the two outposts drops.

| Slot | Where | Why |
|---|---|---|
| hall | b05, `MunicipalOffice_E_01` (1286.3, 5982.9) | The town office itself: 429 m2, three floors, 14 doors, 43 m north of the crossroads. The hall kit is a cut of `gravette-hall` for this shell. |
| shop | b03, `ShopModern_E_01` (1277.4, 5907.8) | 483 m2, two floors, eight doors, 33 m south: the same prefab the Meaux and Morton shop kits are cut for. The tool put a pub here; Lamentin has no pub, and a shop house is a shop. |
| garage | b47, `Workshop_01_Garage` (1346.6, 6028) | 48.1 m2, three doors, on the main street 110 m out; the shell the Levie garage kit is cut for. The nearer workshop b02 is 17 m from the hall and stays locked. |
| board | b01 frontage (shared) | The corner house on the west side of the crossroads, 25 m out. |
| turf | free plot p5, hostless (1266.7, 5883.5) | 38 x 10 m, 58.5 m out and 14 m off the road r20: the nearest plot inside the slot's reach. Narrow: the pole stands clear of the shed b15. |
| street-life | drops on b01, b04 | The two homes nearest the crossroads that take a bench and a flower box. |
| parked-cars | drops on the four approaches | The west, north-west, east and south drives. |

Left unmapped on purpose: pub, fuel, house, depot, factory, farm-plot, speedtrap and taxi. The tool put a depot on the
barn b39 (no walkable floor, 101 m out), a farm plot on p3 (79 m out, among the east farm sheds) and a speed trap on p1
(40 m from any road); there is no tavern, fuel station, yard or factory in the survey, so no slot invents one.

### The purpose table (`purpose.json`)

Every enterable building has one row, so no door is left open and empty. The door-less sheds, henhouses and shed doors,
and the hose hanger b07, have no door entity and are left out.

| Purpose | Buildings | Notes |
|---|---|---|
| a, for sale | b01 and b06 farmhouses; b12, b16, b29 and b44 village houses; b19 and b49 family houses; b25 town house | Nine homes nobody lives in. Sold with them: the shed b15 (with b12), the garage b33 and shed b37 (b19), the shed b30 and greenhouse b48 (b25), the shed b41 (b29) and the workshop b50 (b44). |
| b, slot | hall b05, shop b03, garage b47 | Fitted. |
| c, resident | b04 green cottage (Mr. T. Lefevre), b17 town house (Mrs. N. Aubert), b34 town house (Mr. D. Giraud) | Locked to players, a brass name plate on the entrance wall. |
| d, civic | church b32 | Fermé until a chapel slot opens it. |
| e, locked | kiosk b40 (fermé); workshops b02 and b14; barns b11, b27, b38, b39; greenhouses b18, b42; sheds b08, b45, b46, b51 | Propriété privée. |

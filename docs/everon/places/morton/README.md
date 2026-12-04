# Morton: what a player finds there

Ready gate #7026 under the island-polish epic #6012. Morton is the harbour town on the south coast of the real Everon
map, 6.8 km from the Saint-Philippe safe zone (survey [dossier.md](dossier.md), approved slot mapping
[mapping.json](mapping.json), building purposes [purpose.json](purpose.json), homes [homes.json](homes.json), resident
homes [resident-homes.json](resident-homes.json)). `tools\cli town check morton --complete` passes (8 of 8 mapped slots
fitted), `tools\cli town doors morton` passes (46 enterable buildings, each with a purpose and a carrier),
`town-reach --place morton` passed on its first run, and 35 of the 36 action rows below were aimed at in an island
session (`island-actions`). The 36th, the shop fascia, is out of reach from the street (#7030).

![from above, north up, mapped buildings and slots labelled](img/overview-top-labelled.jpg)

## Arrival and the walk

There is no desk to arrive at. A player comes by road or on foot to the **town board** on the kerb in front of the
newspaper kiosk, south-east of the fountain square, beside the phone booth and the bus shelter (the map card).
`town-reach --place morton` walks from the board to the other slots in one run:

| Walk | Walked | Straight line |
|---|---|---|
| board to the hall door | 35 m | 35 m |
| board to the pub | 106 m | 70 m |
| board to the shop | 111 m | 109 m |
| board to the garage | 100 m | 86 m |
| board to the turf pole plot | 119 m | 102 m |

Five walks arrived, none stalled and none ran past 1.6 times its straight line; the pub walk follows the main road
round the square. The turf plot has a wooden fence along the road side; the walk arrives, so a way in exists.

## The slots

| Slot | Building | What is there |
|---|---|---|
| board | kiosk b01 kerb | The town board with the map card and a lantern glow over it. The kiosk itself is closed. |
| hall | b05, the municipal office on the main road | Town hall: a voiced clerk behind the long glazed counter, five ceiling lamps over the lobby and stairs, two window glows, a green "Town Hall" fascia lit from the wall. No till, no safe. |
| pub | b04, `Mortonka`, on the north-west corner of the square | A bar with a till and a barkeeper, tables laid with cloths, five ceiling lamps, three window glows and the `MORTONKA PUB` fascia under the building's own yellow `MORTONKA` board. |
| shop | b45, the modern shop house on the south-west road | General store: a till on the host's counter, a clerk, goods on the shelves, six ceiling lamps and a green `MORTON GENERAL STORE` fascia on the east wall. No safe, no robbable till. |
| garage | b12, the lock-up on the north lane beside a well | Garage with a mechanic behind the counter, a plain shop till, parts shelves, tyres, three ceiling lamps, a respray livery bay in the yard with its sign and a bay lantern, and a red `MORTON GARAGE` fascia. |
| turf | free plot p8, west-south-west of the fountain | A turf pole with Status and Take-down rows, a green bench with a Sit row, a street lamp, two flower tufts and a bin beside a log pile. |
| street-life | houses b02, b09, b10, b19 | 12 props: three benches (b02, b09, b10), three bins (b09, b10, b19), two flower boxes (b09, b10) and four yard lamps. The benches carry the Sit row. |
| parked-cars | b04, b21, b25, b34 drives | Four parked cars on the pub kerb, the cottage lane and the east roads, each with a street lamp beside it so it reads lit at 22:00. |

## Homes, residents and locks

Twelve homes for sale, each with a For sale sign on the entrance wall and its price on the sign's own action row:
cottages b21 and b34 $4,000; village houses b17, b36, b46, b47, b51 and b53 $6,000; family houses b19 and b29 $8,000;
town house b10 $10,000; villa b52 $20,000. Their garages, workshop and sheds sell with them.

Four homes have a resident, a locked door, a brass name plate on the entrance wall and a porch light: b02 (Mrs. H.
Girard), b09 (Mr. P. Dubois), b25 (Mr. L. Fontaine) and b28 (Mrs. S. Bernard). The church b22, the kiosk b01, the clothes
store b03, the two barns b37 and b50 (no walkable floor), the lock-up garages and the other sheds read as private
property. Nothing in the town is an open house.

## At 22:00

Street lamps stand beside the sale plates, the hall, pub, garage and shop fronts and the turf pole, the pub, hall and
shop carry window glows, and the b09 and b10 benches have yard lamps. The look at 22:00 (`look place:morton/<slot>
--hour 22`) finds every front and sign a player walks to: [hall](img/night-hall.jpg), [pub](img/night-pub.jpg),
[shop](img/night-shop.jpg), [garage](img/night-garage.jpg), [turf](img/night-turf.jpg), [board](img/night-board.jpg),
[homes and street life](img/night-homes-street-life.jpg) and [parked cars](img/night-cars.jpg). The wide and aerial
shots flag DARK because the town is a loose spread of houses and every lamp is a small pool; the shop sheet's lamp
close-ups say NOT-FOUND because a lamp is an invisible light, not a mesh. The shop fascia and the garage fascia read
clearly lit in their close-ups.

## Checks and known gaps

- Aimed actions (`island-actions --entity <every row>`): sale signs b10, b17, b19, b21, b29, b34, b36, b46, b47, b51,
  b52, b53; resident plates b02, b09, b25, b28; board map card; garage till, mechanic, fascia, livery bay, respray sign,
  bay lantern; hall clerk and fascia; pub till, barkeeper and fascia; shop till and clerk; street-life benches b02, b09,
  b10; turf pole and bench. 35 of 36 offered.
- **The shop fascia's Read row cannot be reached from the street**: the plate is 3.55 m above the shop floor and the
  road below it is lower, so all 96 standing spots are out of reach in height (`no_spot ... height=78 clear=18`). The
  plate itself is visible and lit; filed as #7030.
- The seven place-kind warnings of `town check` (Hall, Clerk, PubBar, StoreCounter, Garage, turf-pole, TownBoard in no
  system's `m_aPlaces`) are the pack's kinds, found by their own components; they predate this gate.
- The clothes store b03 on the square (208 m2, three floors, `clothing-store.json` is cut for it) stays closed: the
  village template has one shop slot and b45 holds it. A second shop slot would open it.
- The harbour (piers and quay, 137 to 151 m south of the square) and the cement works (#3251) are a separate job; there
  is no taxi, speed trap, depot or fuel slot here (see the mapping's unmapped notes).

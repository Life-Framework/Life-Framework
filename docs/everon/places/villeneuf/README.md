# Villeneuf: what a player finds there

Ready gate #6947 under the island-polish epic #6012. Villeneuf is a road village down the coast road from
[Gravette](../gravette/README.md) on the real Everon map (survey [dossier.md](dossier.md), approved slot mapping
[mapping.json](mapping.json), building purposes [purpose.json](purpose.json), homes [homes.json](homes.json); the
folder keeps the project's spelling `villeneuf`). `tools\cli town check villeneuf --complete` passes (6 of 6 mapped
slots fitted), `tools\cli town doors villeneuf` passes (31 enterable buildings, each with a purpose and a carrier),
`town-reach --place villeneuf` passed on its first run, and every action row listed below was aimed at in an island
session (`island-actions`, 24 of 24 rows offered).

![from above, north up](img/overview-top.jpg)

## Arrival and the walk

There is no desk to arrive at. A player comes by road or on foot to the **town board** on the paved kerb in front of
the newspaper kiosk, just north of the small plaza (the map card), with a phone booth, mailboxes, a notice board and
a fountain a few steps south. `town-reach --place villeneuf` walks from the board to the other slots in one run:

| Walk | Walked | Straight line |
|---|---|---|
| board to the hall door | 143 m | 65 m |
| board to the garage | 111 m | 87 m |
| board to the turf pole plot | 64 m | 58 m |

The hall walk is the longest detour (2.2 times the straight line, following the roads), but all three arrive in one
run; nothing stalls on a prop.

## The slots

| Slot | Building | What is there |
|---|---|---|
| board | kiosk b04 kerb | The town board with the map card, one lantern glow over it and a street lamp at the kiosk's west end. The kiosk itself is closed. |
| hall | b06, the big 663 m2 house across from the chapel | Town hall: a clerk (voiced, talk row) behind a long desk, two waiting chairs, two ceiling lamps, a bench by the door, a green "Town Hall" fascia lit from two window glows. No till, no safe. |
| garage | b13, the workshop on the lane west of the plaza | Garage with a mechanic behind the counter, a plain shop till, parts shelves, a tool rack, tyres, four ceiling lamps, a respray livery bay in the yard with its sign, and a fascia reading `VILLENEUF`. |
| turf | free plot p7, the grass beside the barn b14, west of the plaza | A turf pole with Status and Take-down rows, a green bench with two sit places, a street bin, two begonia pots and a street lamp that lights all of it. |
| street-life | houses b02, b08, b10, b15 | 12 props: three benches (b02, b08, b10), two bins (b02, b15), three flower boxes (b02, b08, b10) and four yard lamps. The benches carry the Sit row. |
| parked-cars | b02, b16, b25, b34 drives | Four parked cars along the south-east lane, the east road and the bus stop, each with a yard lamp 3.8 m past it so it reads lit at 22:00. |

## Homes, residents and locks

Seven homes for sale, each with a For sale sign on the entrance wall and its price on the sign's own action row:
cottage b34 $4,000; village houses b10, b16 and b22 $6,000; family houses b02 and b25 $8,000; farmhouse b08 $13,000.
Their garages, workshop and sheds (b11, b12, b17, b20, b41) sell with them.

Three homes have a resident, a locked door, a brass name plate on the entrance wall and a porch light:
b15 the wooden cottage by the well (Armand Lefort), b21 the mountain cottage on the west road (Claire Rousseau) and
b28 the village house at the south-west end of the main road (Jules Marchand). Each has a day of door and bench lines.

The chapel b01 and the kiosk b04 are closed; the barn b14, the east workshop yard, the lock-up garages and sheds read
as private property. Nothing in the village is an open house.

## At 22:00

Eleven street lamps stand beside the seven sale plates, the hall's north wall, the garage's front door, the kiosk's
west end and the b02 lawn bench; the two resident homes with walls to light carry window glows. The look at 22:00
(`look place:villeneuf/<slot> --hour 22`) finds every front and sign: the pictures are
[hall](img/night-hall.jpg), [garage](img/night-garage.jpg), [turf](img/night-turf.jpg), [board](img/night-board.jpg)
and [homes, street life and cars](img/night-homes-cars.jpg). The wide shots flag DARK because the village is a loose
spread of farms and the lamps are small pools; every front a player walks to is lit.

## Checks and known gaps

- Aimed actions (`island-actions --entity <every row>`): sale signs b02, b08, b10, b16, b22, b25, b34; resident plates
  b15, b21, b28; board map card; garage till, mechanic, fascia, livery bay, respray sign; hall fascia, clerk, bench;
  street-life benches b02, b08, b10; turf pole and turf bench. 24 of 24 offered.
- The kiosk b04 still shows its base-game fascia text `OBCERSTVENI` (Czech for refreshments), against the US English
  rule; filed as #6967.
- The five place-kind warnings of `town check` (Hall, Clerk, Garage, turf-pole, TownBoard in no system's `m_aPlaces`)
  are the pack's kinds, found by their own components; they predate this gate.
- A shop would fit in b10 (193 m2, three floors) if the lead wants one: Villeneuf has none on purpose, the one
  commercial building is a newspaper booth (see `mapping.json`).

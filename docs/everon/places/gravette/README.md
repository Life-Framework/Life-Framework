# Gravette: what a player finds there

Ready gate #6942 under the island-polish chapter #6021 (scout card #6764). Gravette is a small west-coast village on the
real Everon map, 3.0 km from the Saint-Philippe safe zone (survey [dossier.md](dossier.md), approved slot mapping
[mapping.json](mapping.json), building purposes [purpose.json](purpose.json)). `tools\cli town check gravette
--complete` passes (8 of 8 mapped slots fitted), `tools\cli town doors gravette` passes (19 enterable buildings, each
with a purpose and a carrier), and every action row listed below was aimed at in an island session (`island-actions`,
23 of 23 rows offered: the board card, the garage till, mechanic, fascia, livery bay and respray sign, the hall clerk,
fascia and bench, the pub till, barkeeper and fascia, the shop till, clerk and fascia, two street benches, the turf pole
and bench, three For sale signs and one resident plate).

![from above, north up](img/overview-top.jpg)

## Arrival and the walk

A player has no arrival desk here: they come by the coast road or on foot and start at the **town board**, on the grass
in front of the shop house b01 at the crossroads. From there every slot is a short walk: the shop is 12 m, the pub 43 m,
the turf 29 m, the garage 61 m and the hall about 80 m by the road round the shop house (`town-reach --place gravette`,
below).

## The slots

| Slot | Building | What is there |
|---|---|---|
| board | b01 frontage, the crossroads | Town board (map card) on the grass beside the shop door, with a lantern glow. |
| shop | b01, the house at the crossroads | Gravette General Store: a counter with a till and a shopkeeper, two shelves and stocked goods, a lit fascia and door and window glows at 22:00. |
| pub | b02, the village pub (304 m2) | Gravette Pub: a barkeeper and a till behind the bar, five lamps over the tables, a terrace with umbrellas and a lit fascia. |
| garage | b06, the workshop with its side bay | Gravette Garage: the mechanic, a till, a livery bay for repaints with a respray sign, tyres, oil and tool racks, and a lit fascia. |
| hall | b09, the 663 m2 house 51 m west of the centre | Town hall with a clerk and licence desk, chairs, carpet, shelves and lamps; a "TOWN HALL" fascia and a bench on the lawn. |
| turf | open plot p4 beside the road, 40 m out | A turf pole on the grass with a bench, a lit lamp, a bin and flowers. |
| street-life, parked-cars | homes and kerbs | Benches at b07 and b14 and street lamps at b03, b07 and b14; four parked cars (b02, b03, b05, b07). |

## Homes and locks

Three homes for sale, each with a For sale sign on the entrance wall: b07 village house $6,000, b23 hillside cottage
$6,000, b14 family house $8,000. Mr. P. Lambert lives in b03: locked to players, with a brass name plate on the entrance
wall. The garage b05, the barn b20, the cabin b33, the sheds b15, b21 and b30 and the greenhouses read as private
property. Nothing in the village is an open house.

## Checks and known gaps

- `town-reach --place gravette`: PASS twice in a row, all five walks. The first run failed one walk: the proof started the walker on
  the board sign's own point, and it moved 0.5 m in 41 s toward the hall, while the same walk from the road 7 m away
  arrived. The proof now starts 2.5 m in front of the sign, where a player reads it. The hall is the longest walk (80 m
  for a 34 m straight line) because the shop house stands between the board and the hall.
- 22:00 looks (`look place:gravette/<slot> --hour 22`) for board, hall, pub, shop, garage and turf: the shop, garage and
  pub fronts, the board and the turf pole are findable. Three things a player will notice are filed: the hall fascia
  reads "TOW" because the plate is clipped (#6964), the vanilla Czech "HOSTINEC" plate hangs over our GRAVETTE PUB fascia
  (#6965), and the hall front is dark from the road apart from its plate (#6966, Tyrone first).
- The seven place-kind warnings of `town check` (Hall, Clerk, PubBar, StoreCounter, Garage, turf-pole, TownBoard in no
  system's `m_aPlaces`) are the pack's kinds, found by their own components; they predate this gate.

## Survey

Radius 90 m (`tools\cli scout Gravette --radius 90 --template village`, Everon build 26639613, centre (4121, 7796)):
33 buildings in 90 m (6 houses, the pub, 3 garage pieces, 10 sheds, 6 greenhouses and henhouses, a barn, a site cabin and
5 ruined piles), 19 enterable; 18 roads, 9 junctions, 7 free plots; the ground falls 4.3 degrees to the west (16 m of
relief).

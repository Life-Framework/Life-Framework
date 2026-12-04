# Tyrone: what a player finds there

Ready gate #6942 under the island-polish chapter #6021 (scout card #6762). Tyrone is a road village on the real Everon
map, 554 m south-east of Meaux (survey [dossier.md](dossier.md), approved slot mapping [mapping.json](mapping.json),
building purposes [purpose.json](purpose.json)). `tools\cli town check tyrone --complete` passes (5 of 5 mapped slots
fitted), `tools\cli town doors tyrone` passes (21 enterable buildings, each with a purpose and a carrier), and every
action row listed below was aimed at in an island session (`island-actions`, 18 of 18 rows offered: the board card and bench, the hall clerk, fascia and bench, the turf pole and its benches, the
street-life benches, five For sale signs and two resident plates).

![from above, north up, mapped buildings and slots labelled](img/overview-top-labelled.jpg)

## Arrival and the walk

A player has no arrival desk here: they come by road or on foot and start at the **town board** on the crossroads
kerb, in front of the townhouse b01, with a green bench beside it. The walk from the board to the hall and the turf pole
is `town-reach --place tyrone` (below). Tyrone has no pub, shop or garage: the village is a hall, a turf pole, homes for
sale and two residents' houses. It is 1.7 km from the Saint-Philippe safe zone.

## The slots

| Slot | Building | What is there |
|---|---|---|
| hall | b23, the 663 m2 village house on the main street | Town hall with a clerk at a desk, two chairs, carpet, shelves and lamps. A lit "TOWN HALL" fascia and a bench on the front lawn. |
| board | b01 frontage, the crossroads | Town board (map card) on the kerb with a bench and a lantern glow. |
| turf | open lawn east of the main street, 53 m from the hall | A turf pole on the grass with two benches, a lit lamp, a bin and flowers, so it is found at 22:00. |
| street-life, parked-cars | homes and kerbs | Benches on the fronts of b03, b08 and b10, street lamps at b02 and b10; four parked cars (b02, b03, b08 and the garage b11). |

## Homes and locks

Five homes for sale, each with a For sale sign on the entrance wall: b08 cottage $4,000; b02 village house $6,000;
b03 and b25 family houses $8,000; b10 farmhouse $13,000. Their sheds, garage and greenhouses sell with them. The
townhouse b01 (Mme. C. Roux) and b28 (Mr. J. Moreau) are residents' homes, locked to players, each with a brass name
plate on the entrance wall. The occupied farmhouse b35, the garage b14, the barn b20 and the sheds and greenhouses read
as private property. Nothing in the village is an open house.

## Checks and known gaps

- `town-reach --place tyrone`: PASS twice in a row, both walks (board to hall 97 m walked, board to turf 92 m). The first runs failed:
  the proof started the walker at b01's entrance, and that door is no place a player stands (a resident home, locked).
  A 10 m hop from it to the road walked 5.3 m and closed 0 m, while the same walk from the road arrived. The proof now
  starts a locked board house's walks 2.5 m in front of the board sign, where a player reads it.
- 22:00 looks (`look place:tyrone/<slot> --hour 22`) for board, hall and turf: the board, its bench, the hall
  fascia and the turf lamp and pole are findable. The hall front is dark from the road apart from its fascia (#6966).
- The four place-kind warnings of `town check` (Hall, Clerk, turf-pole, TownBoard in no system's `m_aPlaces`) are the
  pack's kinds, found by their own components; they predate this gate.

## Survey

Radius 90 m (`tools\cli scout Tyrone --radius 90 --template village`, Everon build 26639613, centre (4928, 9093)): the
houses spread out along two roads, so 60 m would have missed four of the nine homes. 40 buildings in 90 m (9 homes,
5 ruins, 18 sheds), 21 enterable; 19 roads, 4 junctions, 6 free plots; the ground is flat (7 m of relief).

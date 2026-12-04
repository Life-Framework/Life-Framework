# Figari: what a player finds there

Ready gate #6948 under the island-polish chapter #6012. Figari is a road village on the real Everon map, 785 m south of
Provins on the road south and 5.5 km from the Saint-Philippe safe zone (survey [dossier.md](dossier.md), slot mapping
[mapping.json](mapping.json), building purposes [purpose.json](purpose.json); the pictures in `img/` are the survey's
`look` shots, the map is [overview-top-labelled.jpg](img/overview-top-labelled.jpg)). `tools\cli town check figari
--complete` passes (7 of 7 mapped slots fitted), `tools\cli town doors figari` passes (33 enterable buildings, each with
a purpose and a carrier), and every action row listed below was aimed at in an island session (`island-actions`, 30 of
30 rows offered).

![from above, north up, mapped buildings and slots labelled](img/overview-top-labelled.jpg)

## Arrival and the walk

A village has no arrival desk: a player comes by the road from Provins and starts at the **town board** on the square,
on the frontage of the red-and-white newspaper kiosk b01, beside a well, a soldier statue and benches. From there the
hall is 20 m west, the shop 50 m south-east, the garage 100 m north at the north gate and the turf 70 m north-west.
`town-reach --place figari` (a civilian walker paths from the board to each slot) walks all four slots and passes. The
turf walk goes through two road waypoints (`reach.json`): the straight navmesh route runs NW up a gap between the hall b02
and the house b03 that is a pocket, solid walls 0.45 to 0.8 m away on the west, north-west and north at every height up
to 3 m, so neither the walker nor a player gets out of it at (5252.9, 5360.3). A player takes the road: west along r16,
north up the track r18.

## The slots

| Slot | Building | What is there |
|---|---|---|
| hall | b02, the big house on the square (663 m2) | Village hall: a clerk behind a desk, chairs, a carpet, shelves and a bench on the grass strip along its north-east wall. Lit fascia and window glows at 22:00. |
| shop | b11, the three-storey food shop-house | Figari Food Store: shelves, a counter, a till and a shopkeeper. Lit fascia, door glow and window glow at 22:00, so it is the brightest front on the street. |
| garage | b31, the lock-up at the north gate | Figari Garage: the mechanic, a till, a livery bay for repaints, a respray sign and a bay lantern; the fascia is lit at 22:00. |
| board | kiosk b01 frontage | Town board (map card) on the square, with a lantern glow. |
| turf | open plot p1, north-west of the square | A turf pole on the grass with two benches, a bin, flowers and a lit lamp, so it is found at 22:00. |
| street-life, parked-cars | homes and kerbs | Benches, bins and flower boxes on the fronts of the three resident homes; cars parked at the shop kerb and on three driveways. |

## Homes and locks

Nine homes are for sale, each with a For sale sign on the entrance wall: b25 and b28 cottages $4,000; b03, b06, b14 and
b29 village and mountain houses $6,000; b30 family house $8,000; b10 farmhouse and b27 estate house $13,000. Their garage
and sheds (b09, b20, b24, b32, b33) sell with them. Three homes have residents, each with a brass name plate on the
entrance wall: Mme. L. Garnier (b04 townhouse), Mr. G. Perrin (b05) and Mr. H. Duval (b13). The wayside chapel b21 is
closed (fermé), the kiosk b01 is closed (the board stands on its frontage) and the barn b22 and the other sheds read as
private property. Nothing in the village is an open house.

## Checks and known gaps

- 22:00 looks (`look place:figari/<slot> --hour 22`) for hall, shop, garage, board, turf and street-life: fascias, the
  board, the turf pole, the resident plates and the for-sale signs are findable in the dark. The night lamps for the nine
  sale plates, the garage door and the b13 yard came with #6925.
- `island-actions`: 12 of 12 home and resident plates, 18 of 18 slot rows (board card, garage till, mechanic, fascia,
  livery bay, respray sign and bay lantern, hall fascia, clerk and bench, shop till, clerk and fascia, two street-life
  benches, turf pole and two turf benches).
- `town-reach --place figari`: green twice in a row (2026-12-04). Hall: the proof aims at 2.5 m outside the wall when the
  dossier has no entrance (#6970, PR #6974). Turf: the walk is routed over the road by `reach.json` (#6971); the strip
  beside the hall is not a route, see "Arrival and the walk".
- The six place-kind warnings of `town check` (Hall, Clerk, StoreCounter, Garage, turf-pole, TownBoard in no system's
  `m_aPlaces`) are the pack's kinds, found by their own components; they predate this gate.

## How the place was chosen

The scout used a 120 m radius (not the 90 m of [Gravette](../gravette/README.md) and [Tyrone](../tyrone/README.md)):
Figari is a long north-south street and its north gate sits 98 to 119 m from the centre, so 90 m would have cut off six
buildings (34 buildings, 13 homes, the shop house, the kiosk, the chapel, 4 garages, a barn and 13 sheds). The mapping
puts the hall on the big house by the square (the tool's first pick, b27 at the north gate, is a better home for sale),
the shop in the village's one shop house, the garage in the lock-up at the north gate and the turf on the largest free
plot in reach. Pub, fuel, depot, factory, farm-plot, speedtrap and taxi are unmapped on purpose: Figari sits beside
Provins, where players already work, so it is where they live (nine of twelve homes are for sale).

# Levie: what a player finds there

Ready gate #6194 under the island-polish chapter #6019. Levie is a village on the real Everon map (survey
[dossier.md](dossier.md), approved slot mapping [mapping.json](mapping.json), building purposes
[purpose.json](purpose.json)). `tools\cli town check levie --complete` passes (11 of 11 mapped slots fitted),
`tools\cli town doors levie` passes (27 buildings, each with a purpose and a carrier), and every action row listed
below was aimed at in an island session (`island-actions`, 45 of 45 rows offered).

![from above, north up](img/overview-top.jpg)

## Arrival and the walk

A player has no arrival desk here: they come by the taxi or on foot and start at the **town board** on the frontage of
the Faure house (b01), with the **taxi rank** and its yellow cab beside it. `town-reach --place levie` starts at the
board sign and walks to every other slot; it passed in one run (8 walks, 40 m to 160 m each, none more than 1.4 times
the straight line). The one walk that reads "path found" rather than "arrived" is the one to the rank's own building:
b01 is a locked resident home, so the walker stops at its front wall, 12 of the 17 m to the middle of the house.

## The slots

| Slot | Building | What is there |
|---|---|---|
| pub | b03, the village's evening room | Levie Pub. Barkeeper Josselin Vidal behind a yellow counter with stools, two tables, a plant and bottles; bar staff pass tips once the town knows you. A lit green fascia and window glow at 22:00. |
| hall | b45, the mairie | Town hall with a clerk behind a desk, chairs, carpet and a bookcase, and a street bench. Lit fascia at 22:00. |
| shop | b02, the village shop | Levie General Store: shelves of stock, two tables, a till and a shopkeeper. Lit fascia and a glowing window at 22:00. |
| garage | b53, a workshop garage | Levie Garage: the mechanic and a till inside, a livery bay for repaints and a respray sign out on the grass, a lamp on a pole. |
| depot | b42, the collective-farm barn | A fuel yard: tanker, tanks and drums, a fuel pump, a fence, a sign and a board, four lamps on drums. |
| house | b10 | The Garnier home: locked to players, a brass name plate on the entrance wall, a porch lantern and two benches. |
| board, taxi | frontage of b01 | Town board (map card) and bench; taxi rank (start a taxi run, parked cab, stand sign, glow). |
| turf | open plot between the sheds | A turf pole on the grass with a lamp, a bench, a bin and old tyres, found at night by the lamp's light. |
| street-life, parked-cars | homes and kerbs | Benches, bins, flower boxes and lamps on the fronts of the five homes for sale; five parked cars along the street. |

## Homes and locks

Five homes for sale, each with a For sale sign: b34 cottage $4,000; b32 and b51 family houses $8,000; b25 town house
$10,000; b24 farmhouse $13,000. Their sheds, garages and greenhouses sell with them. The Faure home (b01) and the
Garnier home (b10) are resident homes, locked to players. Every other shed, barn, greenhouse and workshop reads as
private property. Nothing in the village is an open house.

## Checks and known gaps

- 22:00 looks (`look place:levie/<slot> --hour 22`) for pub, hall, shop, garage, house, depot, turf and board: fascias,
  windows, the board and the turf lamp are findable in the dark.
- The turf bench stood inside a rose bush and hazels because the kit had no clear rows; it now stands on open grass
  (turf PR for #6194, `town vegetation levie turf --write`).
- The ten place-kind warnings of `town check` (Hall, Clerk, PubBar, StoreCounter, Garage, House, FuelDepot, turf-pole,
  TownBoard, TaxiRank in no system's `m_aPlaces`) are the pack's kinds, found by their own components; they predate
  this gate.
- `look` draws no sign faces: the fascia and plate texts are judged in a session.

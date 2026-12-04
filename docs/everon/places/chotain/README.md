# Chotain: what a player finds there

Ready gate #6211 under the island-polish chapter #6020. Chotain is a village on the real Everon map (survey
[dossier.md](dossier.md), approved slot mapping [mapping.json](mapping.json), building purposes
[purpose.json](purpose.json)). `tools\cli town check chotain --complete` passes (10 of 10 mapped slots fitted),
`tools\cli town doors chotain` passes (34 enterable buildings, each with a purpose and a carrier), and every
action row listed below was aimed at in an island session (`island-actions`, 12 of 12 offered).

![from above, north up](img/overview-top.jpg)

## Arrival and the walk

A player has no arrival desk here: they come by the taxi or on foot and start at the **town board** on the pub's
frontage (the map card), with the **taxi rank** and its yellow cab beside it. The walk from the pub door to every
other slot is `town-reach --place chotain`, and it passed three runs in a row (#6896). Every walk from the pub door
rounds the pub's east corner along the kerb, and the parked cab stood on that line: the walker bumped its hull and
wedged at its nose beside the stand pole, one walk per run. The cab now stands in the lane, 3.4 m out from the
kerb, so the pavement past the stand pole is clear for a player too.

## The slots

| Slot | Building | What is there |
|---|---|---|
| pub | b01, the largest house, centre of the village | Chotain Pub. Barkeeper Josselin Vidal behind a yellow counter with stools; bar staff pass tips once the town knows you. A lit fascia at 22:00. |
| hall | b12, a large house (663 m2) | Town hall with a clerk and licence desk, chairs, carpet, shelves. Lit fascia. |
| shop | b18, the converted modern shop | Chotain General Store: shelves, crates, a till and a shopkeeper. Lit fascia, door glow and chandeliers at 22:00. |
| garage | b29 | Chotain Garage: the mechanic, a till, a livery bay for repaints and a respray sign. |
| house | b05 | The Besson family home: locked to players, with a brass name plate on the entrance wall, porch lantern and two benches. |
| board, taxi | pub frontage | Town board (map card) and the taxi rank (start a taxi run, parked cab, stand sign, lantern glow). |
| turf | open plot east of the church | A turf pole on the grass with a stool, a lit lamp and a bench, so it is found at 22:00. |
| street-life, parked-cars | homes and kerbs | Benches, flower boxes and bins on the homes' fronts; six parked cars along the roads. |

## Homes and locks

Eight homes for sale, each with a For sale sign on the entrance wall: b31 cottage $4,000; b09, b14, b17 and b27 village
houses $6,000; b19 family house $8,000; b06 and b07 town houses $10,000. Their sheds, garages and greenhouses sell
with them. The church b02 is closed, and the lock-up garage b20, the workshop b23 and the outbuildings b32 and b36 read
as private property. Nothing in the village is an open house.

## Checks and known gaps

- 22:00 looks (`look place:chotain/<slot> --hour 22`) for pub, hall, shop, garage, house and turf: fronts, signs and
  the turf pole are findable in the dark.
- `town-reach --place chotain`: see "Arrival and the walk" above. The turf walk is fixed: the plot has no `y` in the
  dossier, so the proof now aims at the middle of its ground range (118 m) instead of `y 0`.
- The nine place-kind warnings of `town check` (Hall, Clerk, PubBar, StoreCounter, Garage, House, turf-pole, TownBoard,
  TaxiRank in no system's `m_aPlaces`) are the pack's kinds, found by their own components; they predate this gate.

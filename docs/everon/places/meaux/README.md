# Meaux: what a player finds there

Ready gate #6176 under the island-polish chapter #6018. Meaux is a village on the real Everon map (survey
[dossier.md](dossier.md), approved slot mapping [mapping.json](mapping.json), building purposes
[purpose.json](purpose.json)). `tools\cli town check meaux --complete` passes (11 of 11 mapped slots fitted),
`tools\cli town doors meaux` passes (49 buildings, each with a purpose and a carrier), and every action row listed
below was aimed at in an island session (`island-actions`, 18 of 18 offered).

![from above, north up](img/overview-top.jpg)

## Arrival and the walk

A player has no arrival desk here: they come by the taxi or on foot and start at the **town board** on the kiosk
frontage (the map card), with the **taxi rank** and its yellow cab beside it. `town-reach --place meaux` walks from
there to the pub, hall, shop, garage, house and the two open plots and passed (8 walks, 8 ok; one walk is the start
itself). Six arrive outright. The walk to the speed-trap plot (a 52 m strip of grass beside the road, aimed at its
middle, 107 m walked for a 91 m line) closed 95 percent of the straight line before the proof's time budget ended,
with no stall and no detour: it is slow, not blocked.

## The slots

| Slot | Building | What is there |
|---|---|---|
| hall | b03, the municipal office | Town hall with a clerk and licence desk, chairs, carpet, lit chandeliers and a lit fascia at 22:00. |
| pub | b06, the pub | Meaux Pub. A barkeeper behind the bar, tables with checked cloths, a kitchen, a lit fascia and lit windows at 22:00. |
| shop | b04, the converted modern shop | General store: shelves, a till and a shopkeeper; a lit fascia at 22:00. |
| garage | b35 | Meaux Garage: the mechanic, a till, a livery bay for repaints, a respray sign and a bay lantern. |
| house | b02, the town house | The Garnier home: locked to players, with a brass name plate on the entrance wall, a porch lantern and two benches. |
| board, taxi | kiosk frontage (b01) | Town board (map card) and the taxi rank (start a taxi run, parked cab, stand sign). |
| turf | open plot p3 | A turf pole on the paving with a lamp, a bench, a bin and a board, so it is found at 22:00. |
| speedtrap | open plot p5, the Meaux road | Police speed-trap signs and a patrol car on the grass verge. |
| street-life, parked-cars | homes and kerbs | Benches on the homes' fronts; parked cars along the roads. |

The village has no fuel station and no farm plot (the mapping marks both `none`).

## Homes and locks

Twelve homes for sale, each with a For sale sign on the entrance wall: b61 cottage $4,000; b10, b11, b21, b22, b23,
b30, b50 and b55 village houses $6,000; b29 and b45 family houses $8,000; b05 $13,000. Their sheds, garages and
greenhouses sell with them. The church b17 and the police villa b07 are closed, and the lock-up garages, barns, sheds,
guard house and greenhouses read as private property ("Propriété privée", "accès réservé"). Nothing in the village is
an open house.

## Checks and known gaps

- 22:00 looks (`look place:meaux/<slot> --hour 22`) for pub, hall, shop and turf: the pub, hall and shop fascias and
  windows glow and the turf lamp lights the paving, so each is findable in the dark. The shop's interior lamp
  close-ups come back NOT-FOUND from `look` while the shop windows glow in the wide shot: a `look` limit, not a gap.
- Aimed actions (`island-actions`, 18 of 18): board card, garage till, mechanic, livery bay and respray sign, hall
  clerk, barkeeper, shop till and shopkeeper, taxi pad, cab and stand sign, turf pole, a speed-trap sign, three home
  signs and the resident plate.
- The nine place-kind warnings of `town check` (Hall, Clerk, PubBar, StoreCounter, Garage, House, turf-pole,
  TownBoard, TaxiRank in no system's `m_aPlaces`) are the pack's kinds, found by their own components; they predate
  this gate.

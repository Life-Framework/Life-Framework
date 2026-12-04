# Montignac: what a player finds there

Ready gate #6158 under the island-polish chapter #6017. Montignac is a village on the real Everon map (survey
[dossier.md](dossier.md), approved slot mapping [mapping.json](mapping.json), building purposes
[purpose.json](purpose.json)). `tools\cli town check montignac --complete` passes (12 of 12 mapped slots fitted),
`tools\cli town doors montignac` passes (95 buildings, each with a purpose and a carrier), and every action row listed
below was aimed at in an island session (`island-actions`, 26 of 26 offered).

![from above, north up](img/overview-top.jpg)

## Arrival and the walk

A player has no arrival desk here: they come by the taxi or on foot and start at the **town board** on the frontage
of the largest house (b01, the shop), with the **taxi rank** and its yellow cab beside it.
`town-reach --place montignac` walks from there to the hall, pub, garage, house, factory, depot and turf plot and
passed (9 walks, 9 ok; two walks are the start itself). Six arrive outright; the 98 m walk to the garage closed 95
percent of the straight line (103 m walked) before the proof's time budget ended, with no stall and no detour. The
depot (157 m straight) and the turf plot (189 m) are real walks of 190 to 200 m.

## The slots

| Slot | Building | What is there |
|---|---|---|
| shop | b01, the largest house (663 m2), centre of the village | Montignac General Store: shelves, a till and a shopkeeper; a lit fascia at 22:00. |
| hall | b02, the municipal office | Town hall with a clerk and licence desk and a lit fascia. |
| pub | b38 | Montignac Pub: a barkeeper and a till behind the bar, tables, a lit fascia and lit windows at 22:00. |
| garage | b32 | Montignac Garage: the mechanic, a till, a livery bay, a respray sign and a bay lantern. |
| house | b11 | A locked house with a porch lantern and two benches. |
| factory | b41, the one industrial building, 90 m west | Montignac Works: a foreman clerk at a desk with a typewriter, chairs, lockers and stock crates; a lit fascia. |
| depot | b95, a barn cluster 180 m south-west | The fuel depot yard: a locked tanker, a load barrel, a sign and board, jerrycans and four lanterns. |
| board, taxi | b01 frontage | Town board (map card) and the taxi rank (start a taxi run, parked cab, stand sign). |
| turf | open plot p5, north of the village | A turf pole on the grass with a lamp, a bench, a bin and a board. |
| street-life, parked-cars | homes and kerbs | Benches and lamps on the homes' fronts; parked cars along the roads. |

The village has no fuel station and no farm plot (the mapping marks both `none`).

## Homes and locks

Twenty-five homes for sale, each with a For sale sign on the entrance wall: b77 $4,000; b04, b26, b36, b39, b46, b49,
b57, b58, b59, b111 and b125 $6,000; b43, b52 and b71 $8,000; b03, b25, b65, b68 and b70 $10,000; b14, b48, b53,
b62 and b102 $13,000. Their sheds, garages and greenhouses sell with them. Four resident homes (b146 Mr. J. Fabre, b151
Mr. A. Vidal, b155 Mr. H. Costa, b159 Mr. L. Perrin) are locked to players with a brass name plate on the entrance
wall. The wayside chapel b144 is closed, and the barns, sheds, lock-up garages, works cabin, shop b101 and newspaper
kiosk read as private property ("Propriété privée", "fermé", "staff only"). Nothing in the village is an open house.

## Checks and known gaps

- 22:00 looks (`look place:montignac/<slot> --hour 22`) for pub, hall, shop, depot, factory and turf. Pub, hall, shop
  and factory fronts and fascias glow and are findable. Two are weak and have cards: the depot's sign is half hidden
  by a bush and the yard is a black block from the approach (#6960), and the turf pole is findable only up close
  because the plot is far from the road (#6961).
- Aimed actions (`island-actions`, 26 of 26): board card, tanker, depot load barrel, sign and board, foreman, garage
  till, mechanic, livery bay and respray sign, hall clerk, pub till and barkeeper, shop till and shopkeeper, taxi pad,
  cab and stand sign, turf pole, three home signs and the four resident plates. The two depot tanks are vanilla props
  whose only context is a hatch 7.6 m up; the proof skips them.
- The eleven place-kind warnings of `town check` (Hall, Clerk, PubBar, StoreCounter, Garage, House, FuelDepot,
  Workplace, turf-pole, TownBoard, TaxiRank in no system's `m_aPlaces`) are the pack's kinds, found by their own
  components; they predate this gate.

# Entre-Deux: what a player finds there

Ready gate #7032 under the island-polish epic #6012. Entre-Deux is a hill hamlet on the real Everon map, a road fork
with a calvary shrine, a wayside chapel, a town hall, four homes for sale and a ring of barns and sheds (survey
[dossier.md](dossier.md), approved slot mapping [mapping.json](mapping.json), building purposes
[purpose.json](purpose.json), homes [homes.json](homes.json)). `tools\cli town check entre-deux --complete` passes (5
of 5 mapped slots fitted), `tools\cli town doors entre-deux` passes (16 enterable buildings, each with a purpose and a
carrier), and every action row listed below was aimed at in an island session (`island-actions`, 12 of 12 rows
offered). `town-reach --place entre-deux` does **not** pass: the turf walk stalls (see Known gaps, #7144).

![from above, north up](img/overview-top.jpg)

## Arrival and the walk

There is no desk to arrive at. A player comes by road or on foot to the **town board** on the lawn beside the farmhouse
b08, at the r01/r07 road fork. `town-reach --place entre-deux` walks from the board to the other slots:

| Walk | Walked | Straight line | Result |
|---|---|---|---|
| board to the town hall door | 59.6 m | 51.6 m | arrived |
| board to the turf pole plot | 60.6 m, then stuck | 51.6 m | stalls 25.5 m along |

The turf walk is a real obstacle, not a flaky run. The navmesh route runs into the garden fence of the cottage b11
(solid at 0.5 to 1 m on three sides at every height from the ground to 2 m, at (5740, 7054)), and the plot itself is
ringed by a continuous fence and hedge on all four sides (east at x 5726, south at z 7018, west at x 5701 to 5710,
north the house b18). A scan every 0.75 to 3 m found no gate. A client placed on the plot by `stand` is offered the
pole and bench rows, so the slot works; only the walk in is closed. Filed as #7144 with the options (open a stretch
of the east fence with a kit `clear` box and add a `reach.json` via, or move the pole to the scout's preferred spot,
the grass triangle at the fork).

## The slots

| Slot | Building | What is there |
|---|---|---|
| board | lawn by the farmhouse b08, at the fork | The town board with the map card and a bench, in the street lamp's light. |
| hall | b23, the farmhouse-style house on the north side | Town hall (mairie): a voiced clerk (talk row) and licence desk, chairs, ceiling lamps, a bench by the door and a green "Town Hall" fascia lit from window glows. |
| turf | free plot p1, the lawn west of the cottage b11 and beside the house b18 | A turf pole with Status and Take-down rows, a green bench, a bin and a street lamp. Fenced in, see above. |
| street-life | houses b08, b11, b18, b24 | 8 props: one bench (b18, with the Sit row), three bins (b08, b18, b24), one flower box (b18) and three yard lamps (b08, b11, b18). Filed in #7036. |
| parked-cars | b08 lawn kerb, b11 and b18 drives, b14 garage | Four parked cars along the road fork and the south road, each with a yard lamp about 4 m along the road so it reads lit at 22:00 (#7038). |

## Homes and locks

Four homes for sale, each with a For sale sign on the entrance wall and its price on the sign's own action row: the
cottage b11 (Calvary Cottage) $4,000, the village house b12 (South Road) $6,000, the family house b24 (Chapel Lane)
$8,000 and the farmhouse b08 (Crossroads) $13,000. The shed b06 sells with b08 and the garage b14 with b24.

The wayside chapel b16 is locked ("Fermé") until a chapel slot opens it, the barn b07, the two greenhouses, the
sheds and the occupied house b18 read as private property ("Propriété privée"). Nothing in the hamlet is an open
house.

## At 22:00

The sale plates of b08, b11, b12 and b24 stand lit, the hall carries its glows and fascia, the cars sit in their
lamps' pools and the b18 bench stands in its yard lamp. The 22:00 looks (`look place:entre-deux/<slot> --hour 22`)
are the contact sheet [night-slots](img/night-slots.jpg), [street life](img/night-street-life.jpg) and [the cars
from above](img/night-cars.png). The wide shots flag DARK; every front a player walks to is lit except the board
bench.

## Checks and known gaps

- Aimed actions (`island-actions --entity <every row>`): sale signs b08, b11, b12, b24; board map card and bench; hall
  fascia, clerk, bench; street-life bench b18; turf pole and turf bench. 12 of 12 offered.
- The turf plot cannot be walked to (#7144, above).
- The board bench reads dark at 22:00 (only the board face is lit); filed with the Laruns b11 bench as #7145.
- The b24 bench and flower box were dropped from the street-life plan (they stood through the town hall's wall) and the
  b11 bench, bin and flower box (no level ground by the steps, sunk into the slope); b08 has a bin and a lamp only.
- The four place-kind warnings of `town check` (Hall, Clerk, turf-pole, TownBoard in no system's `m_aPlaces`) are the
  pack's kinds, found by their own components; they predate this gate.

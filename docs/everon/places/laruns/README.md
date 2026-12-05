# Laruns: what a player finds there

Ready gate #7032 under the island-polish epic #6012. Laruns is a hillside hamlet on the real Everon map, a white
chapel on a stone terrace at the fork of the village roads, with a pub, four houses and a garage around it (survey
[dossier.md](dossier.md), approved slot mapping [mapping.json](mapping.json), building purposes
[purpose.json](purpose.json), homes [homes.json](homes.json)). `tools\cli town check laruns --complete` passes (5 of 5
mapped slots fitted), `tools\cli town doors laruns` passes (9 enterable buildings, each with a purpose and a carrier),
`town-reach --place laruns` passed on its first run, and every action row listed below was aimed at in an island
session (`island-actions`, 12 of 12 rows offered).

![from above, north up](img/overview-top.jpg)

## Arrival and the walk

There is no desk to arrive at. A player comes by road or on foot to the **town board** on the chapel's frontage, at
the fork of the village roads, with a phone booth, mailboxes, benches and flower planters around it.
`town-reach --place laruns` walks from the board to the other slots in one run:

| Walk | Walked | Straight line |
|---|---|---|
| board to the hall door | 51.5 m | 46.8 m |
| board to the turf pole plot | 50.3 m | 34.8 m |

Both arrive; nothing stalls on a prop. The hamlet has no garage, shop or depot slot.

## The slots

| Slot | Building | What is there |
|---|---|---|
| board | chapel b01 frontage | The town board with the map card and a bench beside it, lit at night. The chapel itself is open and a landmark; the board stands against its kerb. |
| hall | b04, the 527 m2 village house east of the chapel | Town hall: a voiced clerk (talk row) behind a desk, two waiting chairs, ceiling lamps, a bench by the door, a green "Town Hall" fascia lit from two window glows. |
| turf | free plot p1, the village lawn below the chapel terrace | A turf pole with Status and Take-down rows, a green bench, a street bin, flower pots and a street lamp that lights all of it. |
| street-life | houses b05, b06, b11 | 8 props: two benches (b05, b11, both with the Sit row), three bins (b05, b06, b11), two flower boxes (b05, b11) and one yard lamp (b05). Filed in #7034. |
| parked-cars | b02 pub kerb, b05 and b11 drives, b09 garage | Four parked cars along the village roads, each with a yard lamp 4 m along the road so it reads lit at 22:00 (#7035). |

## Homes and locks

Three homes for sale, each with a For sale sign on the entrance wall and its price on the sign's own action row: the
village house b05 $6,000, the family houses b06 and b11 $8,000 each. The garden shed b03 sells with b11 and the tool
shed b10 with b06.

The pub b02 is locked behind an "Opening soon" sign until a pub card fits it; the lock-up garage b09 reads as private
property; the chapel and the hall are the open civic buildings. Nothing in the hamlet is an open house.

## At 22:00

The for-sale plates of b05, b06 and b11 stand lit, the pub door and the hall's north wall carry light, the hall
fascia reads green from its window glows, the turf pole stands in its street lamp's pool and the four parked cars sit
in their lamps' pools. The 22:00 looks (`look place:laruns/<slot> --hour 22`) are the contact sheet
[night-slots](img/night-slots.jpg) (board, hall, turf, sale plates, parked-car lamps), [street life](img/night-street-life.jpg)
and [the cars from above](img/night-cars.png). The wide shots flag DARK because the hamlet is a loose spread of
roads with small lamp pools; every front a player walks to is lit.

## Checks and known gaps

- Aimed actions (`island-actions --entity <every row>`): sale signs b05, b06, b11; board map card and bench; hall
  fascia, clerk, bench; street-life benches b05, b11; turf pole and turf bench. 12 of 12 offered.
- The b11 street-life bench stands outside any lamp's pool at 22:00 (its yard lamp finds no clear spot: both lanes
  are carriageway); filed with the Entre-Deux board bench as #7145.
- The b06 bench and flower box were dropped from the street-life plan (they stood through the hall's wall); b06 keeps
  its bin.
- The four place-kind warnings of `town check` (Hall, Clerk, turf-pole, TownBoard in no system's `m_aPlaces`) are the
  pack's kinds, found by their own components; they predate this gate.
- A shop would fit in the pub b02 if the lead wants one: Laruns has none on purpose.

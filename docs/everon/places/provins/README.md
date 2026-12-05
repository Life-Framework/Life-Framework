# Provins: what a player finds there

Ready gate #7047 under the island-polish chapter #6021. Provins is a ribbon village in the island's centre, 1.2 km from
Montignac and 1.0 km from Entre-Deux: eight buildings along one through road (survey [dossier.md](dossier.md), slot
mapping [mapping.json](mapping.json), building purposes [purpose.json](purpose.json)).

**Gate status: not ready yet.** Only the board slot is fitted, so the full gate cannot pass; the rest is on cards
(below). Written down on 2026-12-05 from `tools\cli town check provins --complete` (fails: 1 of 5 mapped slots fitted,
hall, turf, street-life and parked-cars missing), `town doors provins --planned` (ok: 8 buildings, 0 errors, 7 buildings
with no marker yet) and one `look place:provins/board --hour 22`.

## What stands today

| Slot | Building | What is there |
|---|---|---|
| board | b01, the big house (663 m2); the kit sets it against the kerb on its frontage | Town board (map card) on the kerb, a street lamp and a board glow: findable in the dark. |

![board 22:00](../../../website/public/docs-images/7047/place-provins-board-after.png)

At 22:00 the board plate is lit and the road beside it has a warm patch of lamp light; the village around it is dark
(no windows lit, no fronts), which is what the fit cards below fix. Nothing else in the village is a placed slot: the
homes carry no sale plates and the outbuildings no locks, so every door is still the vanilla default.

## What the purpose table says it will be

Every enterable building has one purpose ([purpose.json](purpose.json), card #7248):

- **b01** (13 doors, 663 m2): the village hall, with the board on its frontage.
- **b02** family house, **b04** town house (by the bus stop row), **b06** farmhouse: three homes for sale.
- **b03** workshop, **b05** and **b08** sheds, **b07** greenhouse: private property, locked (Propriété privée).

Provins has no pub, shop, church or fuel station inside the survey and no slot invents one. The turf pole stands on the
free plot p1 (or the bus-stop verge) and street life and parked cars dress the homes and the workshop.

## Left to do before the gate can run

| Card | What | Worktree |
|---|---|---|
| #7250 | fit the hall slot (b01) | `town-draft-provins-hall` |
| #7251 | fit the turf slot (plot p1) | `town-draft-provins-turf` |
| #7252 | fit the street-life slot | `town-draft-provins-street-life` |
| #7253 | fit the parked-cars slot | `town-draft-provins-parked-cars` |
| #7249 | homes for sale and locks | `town-draft-provins-homes` |

When those have merged, #7047 reruns: `town check provins --complete`, `town doors provins`, `town-reach --place
provins` from the board to every slot, an `island-actions` aim at every row, a 22:00 `look` of each slot, and this page
gets the full "what a player finds" table (as Le Moule's did in #7129).

## Survey for the turf pole (scouting card #5686, TU-9, parent #5645)

Nothing was placed by the survey and no world file changed. The machine survey is
[dossier.md](dossier.md) / [dossier.json](dossier.json) (`tools\cli scout Provins --radius 60 --template village`,
Everon build 26639613). The radius is the 60 m the 0.5 plan fixes for the two new villages; the pictures are `look`
shots of vanilla `CoreOnEveron`.

## Verdict: suits a pole, with one caution

Provins is a small ribbon village: 8 buildings in 60 m (4 homes, 3 sheds and a garage, no civic building), one
through road (r03, NW-SE) with a crossroads and two T-junctions. That is enough for a pole: a pole needs a square a
crew can stand in and a rival can see, not a shop. It is thin on things to do, which is the point of a contest
village: the prize is the street tax. The dossier shows the village furniture a pole would sit among (mailboxes, bus
stop sign, phone booth, benches).

Caution: the village is 1.2 km from Montignac and 1.0 km from Entre-Deux, so Montignac, Provins
and Entre-Deux form a tight triangle in the island centre. Holding all three is one crew's short loop, which suits the
"hold three villages" beat in the 0.5 plan but leaves the east (Chotain, Levie) and the north (Meaux) as the spread.
It is 4.8 km straight line from the Saint-Philippe safe zone (4503, 10772), so no safe-zone overlap.

## Where the square is

| Fact | Value |
|---|---|
| Survey centre | x 5486.5, z 6087.4, ground 96.1 m (the map label; the T-junction r01/r02/r03 is 5 m away at 5491, 6091) |
| Village furniture | mailboxes, bus stop sign, green bench and phone booth in a row at x 5509 to 5525, z 6089 to 6095 (24 to 38 m E of centre) |
| Crossroads | 5525.5, 6072.8 (r03 with r06 and r07), 4 arms |
| Houses | b04 (townhouse, 3 floors, 4 entrances) is 5 m from the row, b01 (house) 15 m; b02 and b06 are across r03 |
| Ground | 47% under 3 degrees, 41% 3 to 8, none over 15 except one slope at 5451, 6107 (16.9 degrees, outside the furniture row) |
| Free plots | five; the best for a pole (open, flat) are p1 at 5450, 6073 (32 x 32 m, 39 m W, ground 89.5 to 94.7) and p2 at 5498, 6041 (40 x 12 m, 47 m N) |
| Distance to the safe zone | 4.8 km from Saint-Philippe |

![from above, north up](img/overview-top.jpg)

The top-down picture is the useful one: the road fork and the long roofed row of buildings along the north-east
side of the road are clear. Candidate pole spots for TU-10 to choose from, all inside 60 m and none on a road:

1. **The verge beside the bus stop row**, x 5512 to 5520, z 6093 to 6097: the village's own gathering spot, close to
   b04 and the crossroads. Preferred.
2. **The green triangle inside the r01/r02/r03 T-junction**, within 10 m of the survey centre: central, but small.
3. **p1** (5450, 6073): the biggest flat lot, but about 60 m west of the furniture row, off the village's centre.

TU-10 and the fit card measure these with `tools\cli place`; the numbers above come from the dossier, not a walk.

## Limits

- Ground-level pictures here (`overview-wide`, `main-street-wide`) are mostly foliage: the machine camera
  stood in a hedge and a tree. Use `overview-top.jpg` and the dossier tables; the fit card re-shoots from the verge.
- The dossier lists no civic building. Provins has the fuel station that `docs/architecture/everon-world.md` mentions
  outside the 60 m radius (not surveyed, by design: the radius stays tight, PR #5491).
- Interiors were not shot: a pole needs none.

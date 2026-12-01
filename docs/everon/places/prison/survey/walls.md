# Correctional Center: wall survey and barracks interiors

Scouting card #5653 (0.5 epic #5642, parent #5644), building on the [site survey](../README.md) (#5626). Nothing is
placed and no world file changed. The 100 m radius of the [dossier](../dossier.md) around (7447, 6705) is kept (PR
#5491); nothing was scouted wider. The data below is the engine's own entity dump of vanilla `CoreOnEveron` (build
26639613) at that radius; segment coordinates come from each piece's position, yaw and bounds, so they are good to
about 1 m. Pictures are `look` shots. The raw pieces are in [walls-segments.json](walls-segments.json) (106 rows with
prefab, both ends, length, height); the plan is [img/walls-plan.svg](img/walls-plan.svg).

## Verdict

1. **The wall is a real, nearly closed ring and it already encloses b39, b40 and b75.** The README said the two
   garages sat outside it; that was a guess from the missing wall data. The west wall runs from (7416, 6800) to
   (7353, 6713), 6 to 20 m west of the garages, so b39 (7385, 6730) and b75 (7365, 6713) are inside. D6 holds: the
   wall is not grown. Open questions 2 and 4 of the README are answered.
2. **The ring has three real openings and one soft side.** Two gates (west gatehouse, main barrier), a 47 m open quay
   apron on the south-east, and a 4 m hole in a small netted yard. The north and the north-east corner were cut by the
   100 m radius, not open (see "Where the radius cuts the wall").
3. **b32 and b35 have usable rooms.** Both are furnished dormitories (bunk beds, lockers, a stove, a chair, doors
   between rooms). The cell plan keeps the shell and its rooms and puts `DoorSet_PrisonCell_L_EXT_B` on the room
   doors; no interior kit is needed to get started.

## What stands in the radius

Vanilla names its walls `ConcreteWall_01` and `_02` (under `Prefabs/Structures/Walls/Concrete/`), `NetFence_04`
(`Walls/Net/`), `ConcreteRetainingWall_02` and `BarGate_01`, not `Wall_*`.

| Prefab family | Pieces | Length | Height (bounds) | Role |
|---|---|---|---|---|
| `ConcreteWall_01` (6 m A, B, D_A, D_B; 3 m; pole) | 58 | 346 m | about 3.8 m | the perimeter: west, south-west, south and east walls |
| `NetFence_04` (2, 4, 8 m, `_D`, pole) | 20 | 114 m | 4.3 to 5.5 m with the barbed top | the south fence beside the road, a stub by the main gate, a small netted yard |
| `DoorSet_MetalGate_01` (Short_S, Long, Small) | 3 | 13 m | about 5 m | west vehicle gate (two leaves) and a 2 m pedestrian gate |
| `BarGate_01` | 1 | one barrier arm | | main gate, on road r02 beside sentry box b33 |
| `ConcreteWall_02_4m` | 20 | 88 m | about 3.6 m | short yard walls in pairs and runs of 2 to 4, not boundary |
| `ConcreteRetainingWall_02_8m` and `_End`; `PipeRailing_02_End` | 2; 2 | 24 m; 6 m | 6.5 m; 1.6 m | terrace beside the office b10 (7443, 6684) |
| `ConcretePanel_01` (Base 10, B 1, stack 3), `BarbedTape_Coil` 6 | 20 | n/a | | loose barrier props, not wall |

359 `ConcreteKerb_01` pieces are in the radius too; they are the thin line along the yard edges, not a wall.

![the walls and gaps on one plan](img/walls-plan.svg)

![the walled compound from above, 120 m view](img/walls-overview-top.jpg)

## The runs, by segment

Bearings are compass degrees along the run; pieces within 1.6 m of each other are one run. `cut` marks an end that
stops at the 100 m radius.

| Run | From | To | Pieces | Length | Notes |
|---|---|---|---|---|---|
| West wall | (7416, 6800) cut | (7353, 6713) | 18 x `ConcreteWall_01` | 113 m | bearing 216, 3.8 m |
| West wall, return | (7353, 6713) | (7374, 6697) | 5 + pole | 28 m | bearing 127; ends in a `ConcreteWall_01_Pole` beside the gatehouse |
| West gate | (7379, 6694) | (7388, 6688) | `DoorSet_MetalGate_01_Short_S` + `_Long` | 11 m | vehicle gate beside gatehouse b42 |
| South-west wall | (7388, 6688) | (7426, 6659) | 8 | 50 m | meets the south corner |
| South corner stub | (7426, 6659) | (7437, 6650) | 3 x `NetFence_04` | 15 m | net fence leading to the main gate |
| Main gate barrier | (7445, 6650) | (7445, 6644) | `BarGate_01`, `NetFence_04_2m` | one arm | the red-white barrier on r02 |
| South fence | (7445, 6644) to (7462, 6631) to (7497, 6645) | | 10 x `NetFence_04` | 62 m | on the sea side of the road, 12 to 15 m south of the wall |
| South wall | (7425, 6659) | (7499, 6692) | 14 | 84 m | bearing 246 from the quay corner; hides the road from the yard |
| East wall | (7499, 6692) | (7540, 6742) cut | 11 | 69 m | bearing 39; runs up to the east corner |
| Netted yard | (7521, 6770) to (7513, 6765) to (7503, 6771) to (7507, 6778) | | 7 | 34 m | 8 m fence, a 2 m pedestrian gate (`DoorSet_MetalGate_01_Small`), a `_D` end |
| Netted yard stub | (7509, 6782) | (7511, 6786) | 1 x `NetFence_04_4m` | 4 m | one loose piece |

The short yard walls (`ConcreteWall_02_4m`) sit at about (7442 to 7453, 6716 to 6721), (7456 to 7460, 6723 to 6725),
(7421 to 7434, 6768 to 6778), (7427 to 7436, 6670 to 6674) and (7441 to 7443, 6710 to 6714). They are inside the ring,
break no line, and are listed in the JSON.

## Gaps over 2 m

| # | Where | Size | What it is | Pictures |
|---|---|---|---|---|
| 1 | west gate, (7374.5, 6697.5) to (7378.7, 6693.9) | 5.5 m | the wall stops at a pole; gatehouse b42 (8 x 9 m, one door) fills the opening, and the vehicle gate (11 m) follows | ![west gate from outside](img/gap1-west-gate.jpg) ![west gate from inside](img/gap1-west-gate-inside.jpg) |
| 2 | main gate, (7437.1, 6650.4) to (7444.9, 6649.5) | 7.9 m | road r02 passes between the net-fence stub and the `BarGate_01` arm; sentry box b33 beside it; nothing but the barrier closes it | ![main gate](img/gap2-main-gate.jpg) ![main gate from the east](img/gap2-main-gate-from-east.jpg) |
| 3 | quay side, (7497.3, 6645.2) to (7499.4, 6691.8) | 47 m | the south fence ends and the south wall turns into the east wall; the road runs out onto the concrete quay and pier between them with no wall | ![quay from above](img/gap3-quay-top.jpg) ![quay from the north](img/gap3-quay-from-north.jpg) |
| 4 | netted yard, (7506.9, 6777.5) to (7509.3, 6781.8) | 4.3 m | one fence piece missing between the `_D` end and the loose 4 m stub; the yard is 18 m across, it is not a boundary | ![netted yard](img/gap4-fuel-fence.jpg) ![netted yard from above](img/gap4-fuel-fence-top.jpg) |

Gap 1 and 2 are the entrances and need no new wall. Gap 3 is the seaward side: it is an open apron, 47 m of concrete
quay, so prisoners cannot walk out (sea on three sides) but they can swim or take a boat. Closing it means new wall
across the quay; D6 says do not grow the wall, so the answer for 0.5 is a guard post and fence on the apron, or leave
it as the prisoner-boat dock (README question 9). Gap 4 is a visual hole in a fence no one needs sealed.

### Where the radius cuts the wall

The west wall at (7416, 6800) and the east wall at (7540, 6742) both end exactly 100 m from the survey centre. They are
not free ends; the wall continues beyond them. The top view shows an unbroken line from the north corner to the east
corner, so the ring closes on the north-east side, 60 to 100 m outside the dossier radius. That side was not measured
and no gap is claimed for it. If the build needs its exact length, a follow-up scout card runs `scout 7480,6790
--radius 60` over just the north corner (see "Next").

![the east corner, wall running on past the radius](img/edge-east-corner-top.jpg)

![the north end of the west wall](img/edge-north-wall-end.jpg)

![the north side from above, wall line continuous to the east corner](img/edge-north-side-top.jpg)

### Both garages are inside

![hangars b39 and b40, the wall behind them](img/garages-inside-wall.jpg)

![the same from above: wall line west of both hangars, road outside it](img/garages-top.jpg)

## Gate camera walk

Stops in order, from the road to the yard, shot with `look` (wide shot of each area; the two extra angles are in the
gap pictures above).

| Stop | At | What the camera sees |
|---|---|---|
| 1. Road approach | (7430, 6652) | the road bends past the south corner; the concrete wall beyond the grass; the red-white barrier at the right edge; the corner is overgrown, so the wall is half hidden from the road |
| 2. The barrier | (7441, 6648) | the barrier arm and sentry box b33 on the road, wall and fence either side, nothing else at the gate |
| 3. Through the gate | (7448, 6666) | a 3.8 m wall with the three-storey office b10 above it; the yard is not visible from the road |
| 4. The yard | (7458, 6700) | open asphalt, a pylon, the floodlight mast, the barracks and the sea in the far right |
| West gate | (7377, 6696) | a paved forecourt, gatehouse b42 with the steel vehicle gate beside it, wall running off both ways |

![1. the road approach](img/walk1-road-approach.jpg)

![2. at the barrier](img/walk2-at-the-barrier.jpg)

![3. inside the gate](img/walk3-inside-the-gate.jpg)

![4. the yard](img/walk4-the-yard.jpg)

## Barracks interiors (b32, b35)

`look` with `--interior x,y,z --radius 9` at each building's centre on its floor: b32 at (7486.2, 7.1, 6750.7) and b35
at (7464.6, 8.0, 6766.0). `--interior auto` is for fitted slots, not vanilla buildings, so the room position came from
the dump (footprint centre, the door entities' height).

The dump shows eight door entities per barracks: two front and two back pairs (the entrances) and two interior doors
6.9 m apart that bracket the centre, so each barracks has at least three rooms. In both, the camera stands in a
furnished room: a four-bunk frame with green mattresses, steel lockers, a wood stove with a pipe, a wooden chair, a door
with a handle and a parquet floor. Both barracks are the same prefab (`Barracks_01_military_camo`), so b35 reads like
b32.

![b32 interior, four views](img/b32-interior.jpg)

![b35 interior, four views](img/b35-interior.jpg)

**Verdict: rooms usable.** Each barracks is a shell with real dormitory rooms. For the cell plan:

- Put `DoorSet_PrisonCell_L_EXT_B` on the interior doors of the rooms you want as cells; the doors exist, so a cell
  needs no new wall.
- The bunks, lockers and stove are already in the room. A cell kit only adds what is missing (a toilet, a sign, a
  cell number). Whether the bunks are part of the vanilla building or separate world entities was not checked, and
  nothing else of the layout (room size and count, the 4 outside doors) was measured; the planner checks that on one
  barracks before drawing cells.
- If a room count turns out too small, an interior kit inside the shell is the fallback; this card did not need it.

## Corrections to the site README

- b39, b40 and b75 are inside the wall (README "Building table" and "What 0.5 needs to build" item 1 say outside).
- "Fence line: the extent is open" becomes: 346 m of concrete wall in the radius, a 47 m open quay, and the north-east
  side beyond the radius.
- The one tower b90 (7536, 6750) stands at the east corner, just inside the wall's end.

## What was not checked

- The north-east wall (60 to 100 m outside the radius); it is clearly continuous in the top view but unmeasured.
  **Now measured:** see "North-east stretch" below.
- Whether the wall or the netted yard is destructible in a way that matters (`SCR_DestructibleEntity` is the class of
  both); a wall that can be shot down needs a ruling before prisoners rely on it.
- Interior room sizes, room counts beyond the door count, and whether the vanilla bunks can be edited or only
  replaced (see the verdict above).
- Wall heights are the bounds of each piece on the slope, so 3.8 m and 5 m include terrain; the real wall is about 3.5 m.

## Next

Follow-up cards if the planner wants them: (a) scout the north corner at radius 60 for the exact ring length (done,
see "North-east stretch" below); (b) walk
one barracks with the harness to measure the rooms; (c) a ruling on the destructible wall. If the compound fails (D11),
the fallback is the 5355, 10543 site.

## North-east stretch (follow-up scout, 2026-12-01)

The stretch the first survey did not measure: the west wall's north end, the north corner, the whole north-east wall,
the east corner and the last pieces of the east wall. Scouted with `tools\cli scout 7482,6793 --radius 80 --slug
prison-north --out docs/everon/places/prison/survey/north-corner --civic 0 --interiors 0`, a dossier at its own centre
([north-corner/dossier.md](north-corner/dossier.md)), because the corner turned out to be 122 m from (7447, 6705)
and a radius of 60 around the first guess, (7478, 6771), left it on the edge of the dump (that run is overwritten). 80 m
is the upper end of the 60 to 80 m tight radius; the island audit sweeps road clutter inside it (PR #5491), and nothing
is placed. Method and accuracy as above (engine entity dump, about 1 m); the raw rows, 71 wall pieces in the 80 m
radius with a flag for the ones the first survey already held, are in
[north-corner/walls-segments-north.json](north-corner/walls-segments-north.json); the plan is
[north-corner/img/north-plan.svg](north-corner/img/north-plan.svg).

![the north-east stretch on one plan](north-corner/img/north-plan.svg)

### Verdict

**The ring is closed on the north-east side, with one 2.7 m hole.** The wall is `ConcreteWall_01` the whole way, 3.8 m
by bounds, 27 pieces joined end to end within 1.6 m between the north corner and the east corner, with one break in them. Nothing
else opens the north or the north-east, and no gate stands on it.

| Run | From | To | Pieces | Length | Notes |
|---|---|---|---|---|---|
| West wall, north end | (7415.9, 6799.9) | north corner (7440.3, 6833.5) | 7 new, bearing 216 | 43 m | continues the 113 m west wall of the first survey up to the corner |
| North corner | (7442.7, 6831.8) | (7440.2, 6833.6) | 1 x `ConcreteWall_01_3m` | 3 m | the turn: 216 to 304, an inner angle of about 88 degrees |
| North-east wall | (7447.7, 6828.6) | gap (7521.2, 6779.6) | 19, bearing 304 | 95 m | 6 m and 3 m pieces, one `_D_B` (damaged end) at (7457.5, 6822) |
| **Gap** | **(7521.2, 6779.6)** | **(7518.9, 6781.1)** | none | **2.7 m** | see below |
| North-east wall, east part | (7523.8, 6777.8) | east corner (7553.4, 6758.3) | 7, bearing 304 | 40 m | the transformer yard of the first survey (the netted yard) sits against its inside |
| East corner | (7551.4, 6755.9) | (7553.4, 6758.3) | 1 x `ConcreteWall_01_3m` | 3 m | the turn: 304 to 40 |
| East wall, last pieces | (7540.4, 6742.4) | (7551.6, 6756.0) | 3, bearing 40 | 15 m | the first survey's "East wall" run ends at its radius cut; these three finish it |
| Corner fence stub | (7553.3, 6758.2) | (7559.9, 6753.4) | 1 x `NetFence_03_8m` | 8 m | a net fence leaves the east corner towards the sea and ends free |

Total new concrete wall: 37 pieces, about 196 m (43 m west end, 138 m north-east, 15 m east end). The corner to corner
chord of the north-east wall is 136 m. With the first survey's 346 m of `ConcreteWall_01` the wall is about 540 m.

![the walled compound from above, 80 m view, centred on the north corner](north-corner/img/overview-top.jpg)

### The gap

One real opening, a 2.7 m hole in the north-east wall at about (7520, 6780), 40 m from the east corner and 96 m from
the north corner. Both sides end in the damaged-end pieces of the vanilla set: `ConcreteWall_01_D` at (7523.8, 6777.8)
on the east side and `ConcreteWall_01_6m_D_A` at (7518.9, 6781.1) on the west. The wide shot shows the opening with the
sea beyond it; the top view shows the wall line stepping at the same spot. It is behind the netted yard of the first
survey (gap 4), which is a transformer substation yard (`TransformerSubstation_01_Base` at 7511.1, 6773.3): the yard's
pedestrian gate (7512, 6765) leads in from the compound, so a prisoner crosses the yard and walks out through this hole onto the grass strip (15 to 25 m of rough ground), then a beach and rocks, then the
sea. A wall piece or a gate across it closes the ring; that is the only wall work the north-east needs.

![the gap, wide: the opening and the sea](north-corner/img/gap-ne-wide.jpg)

![the gap from above: the wall line stepping at centre, the transformer substation in the yard at lower left](north-corner/img/gap-ne-top.jpg)

### Corners

![the north corner from above: the wall turns 88 degrees, a guard tower stands inside it](north-corner/img/corner-north-top.jpg)

![the north corner from inside](north-corner/img/corner-north-wide.jpg)

![the east corner from above: the wall turns, the guard tower b90 and a paved pad inside it at left](north-corner/img/corner-east-top.jpg)

![the east corner from inside: the wall, and the net fence stub leaving it towards the sea](north-corner/img/corner-east-wide.jpg)

### What else is on this side

- Outside the wall there is grass, then a shingle beach and rocks; no road, no building. The only things inside the 80 m
  radius that are not part of the compound are the beach and a stand of pines at the north-west.
- Inside, along the north-east wall: a guard tower (`GuardTower_01`, 10.8 m) at (7443.7, 6818.3), 15 m inside the north
  corner, with a dump beside it (fuel barrels, pallets, three Czech hedgehogs, a UAZ wreck); the transformer yard against
  the east part; and the east tower b90 (7536, 6750) at the east corner. So the two corners of the north-east wall each
  have a tower.
- Wall heights are bounds on the slope, as above; the real wall is about 3.5 m.
- The same unanswered question stands: all of it is `SCR_DestructibleEntity`, so whether it can be shot down still
  needs a ruling.

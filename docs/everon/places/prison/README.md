# Correctional Center site: survey for 0.5

Scouting card #5330 (BB-15, parent #5215). Nothing is placed and no world file changed. The 0.5 build (PO-P1 to P11,
[police experience scope](../../../roadmap/scopes/police/experience-scope.md)) starts from this page. The machine
survey is [dossier.md](dossier.md) / [dossier.json](dossier.json) (`tools\cli scout 7447,6705 --radius 100 --view 80`,
Everon build 26639613); the pictures are `look` shots of vanilla `CoreOnEveron`.

## Verdict

The scope's first pick (7447, 6705) is a real, fenced vanilla military compound on the east coast, and it fits. It is
not inland: the sea is 79 m south-east of the survey centre and the compound has its own concrete quay. That helps (a
prisoner boat is possible, nobody can walk out), but the scope text "inland, between Montignac and Chotain" is wrong
and should say "east coast, 0.8 km north-north-east of Chotain". The fallback (5355, 10543) was not surveyed.

## Location

| Fact | Value |
|---|---|
| Survey centre | x 7447, z 6705, ground 7.9 m |
| Compound centre (by the pictures) | about x 7450, z 6735, roughly 120 m across inside the wall |
| Map label | four `Military Base` labels within 26 m (no unique name; the 0.5 pack names it) |
| Nearest places | Chotain 0.8 km SSW (7086, 6012), Montignac 2.7 km W (4773, 7094) |
| From the Saint-Philippe station jail (4556, 10751) | 5.0 km straight line (road length not measured) |
| Ground | 52% under 3 degrees, 27% 3 to 8, steepest 37.6 degrees at 7517, 6655 (the quay rocks, outside the wall) |
| Sea | open water 79 m SE; the compound's east side is quay, rubble breakwater and a pier with a light |

![the compound from above, north up](img/overview-top.jpg)

![the walled compound from the west, sea behind](img/overview-ob270.jpg)

## What is already on the map

Counts inside the 100 m survey radius: 90 building rows, 34 road pieces, 731 trees, 8 free plots. Most rows are not
usable: 33 are `HouseRuin_01_BrickPile_Small` rubble heaps (24 in a ruined hamlet 55 to 70 m west of the compound, x 7394 to
7406, z 6763 to 6780, and 9 at 7436 to 7441, 6720 to 6724) and 39 are anti-tank dragon's teeth (a row along the south
edge, z 6621 to 6634, and a diagonal line on the west side). The wall itself is not a building row, so its length and gaps are
open question 2.

### Building table

Purposes are proposals for 0.5, read from the footprint, floors and the pictures; no interior was walked
(`Interior yes` is the catalog heuristic). Ids are the dossier's `b##`.

| Id | Prefab | x, z | Footprint, floors | Reads as | Proposed 0.5 purpose |
|---|---|---|---|---|---|
| b32 | Barracks_01_military_camo | 7485, 6750 | 16 x 30 m, 1, 4 doors | camo hut barracks | **Cell block A** (the scope's existing-barracks plan; swap the doors for `DoorSet_PrisonCell_L_EXT_B`) |
| b35 | Barracks_01_military_camo | 7464, 6765 | 16 x 30 m, 1, 4 doors | camo hut barracks | **Cell block B** or the **visitor hall** and **property room** at the front |
| b39 | Garage_E_02 | 7385, 6730 | 28 x 19 m, 3, 14 doors | hangar-like garage | **Workshop** (license plates), prison work site; outside the wall on the west side, so decide if the wall grows |
| b40 | Garage_E_02 | 7407, 6760 | 28 x 19 m, 3, 14 doors | hangar-like garage | **Laundry and kitchen** (3 floors, many bays) |
| b10 | Office_E_01 | 7443, 6684 | 17 x 15 m, 3, 2 doors | three-storey concrete office, window holes | **Admin, guard room and the intake desk**; the commissary hatch fits its ground floor |
| b42 | GuardHouse_01_beige | 7379, 6698 | 8 x 9 m, 2, 1 door | gate house | **Guard post** at the west road; one door |
| b33 | GuardBox_01_beige | 7452, 6645 | 2 x 2 m | sentry box beside a red-white barrier | **Main gate checkpoint** on road r02 (barrier already there) |
| b90 | GuardTower_01 | 7536, 6750 | 8 x 9 m | tower | **Guard tower**, east corner; the scope's second tower is new |
| b43 | Workshop_02 | 7520, 6696 | 9 x 16 m, 1, 1 door | long shed on the quay | **Boat dock store** or quay shed for the prisoner-boat transfer |
| b13, b14 | Workshop_01_Side / _Main | 7453, 6734; 7446, 6739 | 5 x 6 m; 12 x 8 m, 1 | small workshops in the yard centre | **Infirmary** and **laundry**, or the **visitor phone** room |
| b75 | Workshop_01_Garage | 7365, 6713 | 8 x 6 m, 1, 3 doors | garage far west | Staff garage or the **transport van bay**; outside the wall |
| b58 | PortableCabin_E_01_yellow | 7510, 6657 | 4 x 6 m, 2 | site cabin by the quay | Boat-crew or contractor cabin |
| b88 | ShedMetal_02_long_nowalls | 7431, 6795 | 31 x 11 m, 1, open | open metal shed, north | Covered **exercise** or **work yard**; no door entities |
| b89 | FuelTank_02_green | 7491, 6786 | 9 x 3 m | fuel tank | Keep as background; generator fuel |
| b01, b30 | LightTower_01 | 7453, 6696; 7485, 6729 | 2 x 2 m | floodlight masts | The scope's floodlights, already two on site |
| b62, b66 | FlagPole_01_empty | 7446, 6785 | 0.1 m | empty flagpole | Keep (the flag is a pack choice) |
| 39 teeth | Dragontooth_01 / Dragonsteeth_01 | various | 1 x 1.5 m | anti-tank teeth | Perimeter dressing; they sit outside the fence and read as a military past |
| 33 rubble | HouseRuin_01_BrickPile_Small | see above | 3 x 3 m | rubble | Leave; hides a free plot at 7396, 6767 only if cleared |

Notable props: two `BenchStreet_02` in the yard (7474, 6741 and 7456, 6751) are the exercise yard benches already.
Free plots in or beside the compound: p8 (7462, 6700, 14 x 22 m), p2 (7488, 6710, 34 x 34 m) and p1 (7412, 6684, 34 x 42
m), the last two big enough for a **visitor yard** or a second yard; p4 (7538, 6697) is on the quay.

![the yard and barracks from the west, near](img/compound-ob270.png)

![the camo barracks and hangars, ground level](img/compound-wide.png)

![from above, the barracks side](img/compound-top.png)

## The road in

- One real road, `r02`, runs along the compound's south side from the north-west (7333, 6711), through the gate zone
  (7415 to 7435, 6646) and east to the quay (7510, 6674). The barrier and sentry box `b33` stand on it.
- A junction at 7416, 6646 puts `r17` south (7401, 6602 and on): the likely road to Chotain and the main island
  network. The route from Saint-Philippe (5 km) was not walked; the transport van needs it driven end to end first.
- The other 32 road pieces (`r03` to `r36`, 6 to 46 m each) are short stubs; the pictures show a yard loop and drive
  lanes, but which stub is which was not checked.
- Dossier main street: `r02`, 17 buildings within 25 m.

![the gate and wall from the road](img/main-street-wide.jpg)

## What 0.5 needs to build

1. A **proper fence line**: a concrete panel wall exists on part of the perimeter (seen in the pictures; its extent is open question 2) and may not enclose the garages (b39, b75) or
   the quay. Choose between a bigger wall and moving the workshop use to b13/b14 and b40 inside it. All on the
   town-pass rules (`validate-world-zones`).
2. **Cell doors** (`DoorSet_PrisonCell_L_EXT_B`) and bunks inside b32/b35, reached by the interior kit.
3. A **second guard tower** and gate lights; the site has one tower and two floodlight masts.
4. The **gate block** at b33: a barrier that opens, the property room, the visitor phone and commissary hatch
   (in-world action rows, no pop-ups).
5. A `Restricted` gated zone on the map (everon-map.md section 7) and the place in `LF_Places` by component, not by
   coordinate.
6. The **transport** path: van route into the gate; optionally the quay for a boat (see questions).
7. A pack place file, the prison kit `tools/town/kits/prison.json` and claim (PO-P8), and strings for the site in
   the pack table.

## Open questions for 0.5

1. **Name and kind.** The map labels it `Military Base`; do we call it Everon Correctional Center and mark it
   `Restricted`, or keep the name and mark it only as a gated zone?
2. **The wall.** Its real length, gaps and height are not in any dump (it is not a building). Next scout: a wall
   survey with the island dump by prefab (`Wall_*`, fence pieces), or a walk with the gate camera.
3. **Interiors.** Do b32/b35 have rooms we can use? Run `look --interior auto` on both before any cell plan; the
   dossier only has door counts (4 each).
4. **Wall inclusion for the garages.** b39 (28 x 19, 3 floors) and b75 sit outside the wall: expand the wall or use
   them as outside work buildings with a guard walk?
5. **Escape path.** The compound is beside the sea. Can a prisoner swim out, and should a boat pick-up be a
   break option, or is the water a hard no-go (kill zone, map edge)?
6. **Sentence cut-off.** The scope says terms over 10 min. Which is shorter at the Saint-Philippe station cell and
   which goes to the compound, and what stops a player being driven 5 km for a 2-minute term?
7. **Dragon's teeth and rubble.** The ruined hamlet 60 m west and the teeth lines are clutter the island audit sweeps
   within the dossier radius (PR #5491). Keep them as dressing, or clear them when the wall is settled?
8. **Fallback.** If this site fails the placement audit, is 5355, 10543 (near the hub, not surveyed) the answer?
9. **Boat or van.** Is the quay a real transport route (boat) or just scenery?
10. **Free plots.** Is p1/p2 (34 m square) a visitor yard, a car park or a second yard?

## What was not checked

- No interior, wall piece or fence prefab was read; only the 90 building rows, the 34 roads and the pictures.
- The road to Chotain and Saint-Philippe is inferred from the road splines' direction, not driven.
- Building purposes above are suggestions, not a layout; the 0.5 slice cards (PO-P8 onwards) settle them.

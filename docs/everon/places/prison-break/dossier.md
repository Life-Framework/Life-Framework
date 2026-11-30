# prison-break: the six extraction points

Generated 2026-11-30 from the six per-site scouts (`tools\cli scout <x,z> --radius 100 --quick --out docs/everon/places/prison-break/<id>`). The machine-readable twin is `dossier.json`; the slot -> plot choice is `mapping.json`.

The break (#5215, BB-6 extraction) names six getaway points in the pack conf `LF_PrisonBreak_Everon1989.conf`, each 1 to 5 km from the Saint-Philippe station jail (about 4556, 10751). The game picks one at random when the escape phase starts, so each has to be a believable pick-up spot a car can reach, and the six together cover the arc of land around the jail (the sea is west of it, so the arc runs from the north-east round to the south-south-west).

| Slot id | Scout centre x, z | From the jail | Direction (bearing) | Kind | Plot |
| --- | --- | --- | --- | --- | --- |
| `airfield-pulloff` | 5216, 12120 | 1520 m | NNE (26) | pull-off | p3 |
| `powerplant-pulloff` | 6083, 9970 | 1715 m | ESE (117) | pull-off | p5 |
| `stillbarn-track` | 5475, 9321 | 1700 m | SSE (147) | farm track | p7 |
| `highstone-pulloff` | 5316, 8509 | 2367 m | SSE (161) | pull-off | p1 |
| `meaux-farm-track` | 4463, 9040 | 1714 m | S (183) | farm track | p4 |
| `crabapple-ramp` | 4186, 9791 | 1029 m | SSW (201) | ramp | p2 |

Each site is outside every town and every other dossiered place (five of the six surveys hold no building at all; at Crabapple ramp the nearest, a barn, is 146 m from the chosen plot), on or beside a road or track of the island's road splines that connects back to the jail, and not on a slope: the chosen plot of each is the open ground nearest the road.

## How the sites were chosen

1. A `look --dump` of the island within 2.8 km of the jail gave every road spline, building and tree.
2. The road splines were joined into a network (crossings within 9 m) and walked from the road at the jail door; a point counts only when a car can drive there (about 1.3 to 3 km by road).
3. Points were kept 1 to 5 km from the jail (as the crow flies), 110 m or more from any building, outside every existing place's dossier radius, then grouped by bearing.
4. One point per pack id was chosen near the place the id names (the airfield, the power plant, the still barn, Highstone, Meaux, Crabapple Bay), different directions first, and scouted. Two first picks were dropped after the overhead picture: a rocky headland north of the airfield (sea on three sides) and a steep forest bend south of Highstone (34% of the ground over 15 degrees).

## The six sites

### Airfield pull-off (`airfield-pulloff`)

a coastal track along a dry-stone wall on the north-east shore, 460 m beyond the airfield's east edge (clear of every airfield building). Scout centre 5216, 12120; 1520 m NNE of the jail. Nearby: Helmsman's Sip 293 m N, Northern Shoals 324 m E, military site 345 m SW, Airport 458 m SW. ground 0 to 19.6 m (19.6 m of relief) within 100 m; mean 4.6 m; 33% of the ground is under 3 degrees, 27% 3 to 8, 10% over 15; overall the ground falls 5.1 degrees toward the E; steepest ground 24.4 degrees at 5146, 12090.

![airfield-pulloff from above, north up](airfield-pulloff/img/overview-top.jpg)

![from the south](airfield-pulloff/img/overview-wide.jpg)

Full dossier: [airfield-pulloff/dossier.md](airfield-pulloff/dossier.md).

### Power plant pull-off (`powerplant-pulloff`)

a shore track north-east of the power plant, a bay of rough grass beside the road with the sea 25 m to the north. Scout centre 6083, 9970; 1715 m ESE of the jail. Nearby: power plant 359 m SW, Kermovan 418 m SE, Lighthouse 509 m SE, Tyrone Bay 676 m S, Boulder Cape 698 m SE. ground 0 to 13.5 m (13.5 m of relief) within 100 m; mean 5.6 m; 20% of the ground is under 3 degrees, 55% 3 to 8, 8% over 15; overall the ground falls 4.1 degrees toward the N; steepest ground 34.1 degrees at 6098, 9945.

![powerplant-pulloff from above, north up](powerplant-pulloff/img/overview-top.jpg)

![from the south](powerplant-pulloff/img/overview-wide.jpg)

Full dossier: [powerplant-pulloff/dossier.md](powerplant-pulloff/dossier.md).

### Still barn track (`stillbarn-track`)

open meadow beside two grass tracks south-east of the still barn, a wood to the south-west. Scout centre 5475, 9321; 1700 m SSE of the jail. Nearby: Lacan's Head 214 m SE, power plant 538 m NE, Tyrone 593 m SW, Étoupe 661 m N. ground 27.6 to 45.9 m (18.3 m of relief) within 100 m; mean 34.7 m; 23% of the ground is under 3 degrees, 42% 3 to 8, 1% over 15; overall the ground falls 4.3 degrees toward the W; steepest ground 23 degrees at 5560, 9361.

![stillbarn-track from above, north up](stillbarn-track/img/overview-top.jpg)

![from the south](stillbarn-track/img/overview-wide.jpg)

Full dossier: [stillbarn-track/dossier.md](stillbarn-track/dossier.md).

### Highstone pull-off (`highstone-pulloff`)

a forest track at the foot of Highstone's east side, a meadow on the west and pines on the east. Scout centre 5316, 8509; 2367 m SSE of the jail. Nearby: HIGHSTONE 304 m W, TYRONE RIDGE 441 m W, Raccoon Rock 625 m SW, Gorey 632 m SW. ground 11.1 to 53.2 m (42.2 m of relief) within 100 m; mean 29.7 m; 1% of the ground is under 3 degrees, 16% 3 to 8, 25% over 15; overall the ground falls 11.4 degrees toward the E; steepest ground 28 degrees at 5261, 8579.

![highstone-pulloff from above, north up](highstone-pulloff/img/overview-top.jpg)

![from the south](highstone-pulloff/img/overview-wide.jpg)

Full dossier: [highstone-pulloff/dossier.md](highstone-pulloff/dossier.md).

### Meaux farm track (`meaux-farm-track`)

a grass farm track between two woods south of Meaux, a verge of rough grass on the track's west side. Scout centre 4463, 9040; 1714 m S of the jail. Nearby: Meaux 432 m N, Tyrone 468 m E, harbor 510 m N, TYRONE RIDGE 621 m SE, Crabapple Bay 659 m NW. ground 20.5 to 47.9 m (27.4 m of relief) within 100 m; mean 33.1 m; 3% of the ground is under 3 degrees, 40% 3 to 8, 2% over 15; overall the ground falls 6.8 degrees toward the N; steepest ground 26.1 degrees at 4398, 9115.

![meaux-farm-track from above, north up](meaux-farm-track/img/overview-top.jpg)

![from the south](meaux-farm-track/img/overview-wide.jpg)

Full dossier: [meaux-farm-track/dossier.md](meaux-farm-track/dossier.md).

### Crabapple ramp (`crabapple-ramp`)

a flat shingle shore at the head of Crabapple Bay, a track along the top of the beach. Scout centre 4186, 9791; 1029 m SSW of the jail. Nearby: Crabapple Bay 279 m SW, harbor 292 m SE, power plant 350 m NE, Meaux 465 m SE, Coalman's Brow 578 m N. ground 0 to 17.6 m (17.6 m of relief) within 100 m; mean 5.7 m; 16% of the ground is under 3 degrees, 43% 3 to 8, 8% over 15; overall the ground falls 5.3 degrees toward the SW; steepest ground 24.4 degrees at 4186, 9781.

![crabapple-ramp from above, north up](crabapple-ramp/img/overview-top.jpg)

![from the south](crabapple-ramp/img/overview-wide.jpg)

Full dossier: [crabapple-ramp/dossier.md](crabapple-ramp/dossier.md).

## For BB-13 split 4

Each point is one hostless slot of the `prison-break` template (`tools/town/templates/prison-break.json`, kit `extract-point`: the `LF_PrisonBreakExtractPoint` marker prefab, an S105 and two cones, no coordinates). One `town-draft-prison-break-<slot>` branch per slot.

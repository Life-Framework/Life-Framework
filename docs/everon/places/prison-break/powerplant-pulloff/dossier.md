# xz-6083-9970: location dossier

Generated 2026-11-30 by `tools\cli scout`. Do not edit by hand; run `tools\cli scout 6083,9970 --radius 100` to refresh. The machine-readable twin is `dossier.json`.

- **Place:** xz-6083-9970, from coordinates
- **Centre:** x 6083, z 9970, ground 1.4 m; **radius** 100 m
- **World:** Worlds/CoreOnEveron/CoreOnEveron.ent, Arma Reforger build 26639613 (installed 2026-11-27)
- **Other labels nearby:** power plant (urban, 359 m SW); Kermovan (urban, 418 m SE); Lighthouse (other, 509 m SE); Tyrone Bay (aquatic, 676 m S); Boulder Cape (natural, 698 m SE)

## At a glance

0 buildings (0 homes, 0 civic, 0 ruins), 0 enterable (a door entity below them), 0 entrances from outside among 0 door entities; 4 road(s), 1 junction(s); 0 notable props; 33 trees, bushes and other generated vegetation; 8 free plot(s).

_none_

## Overview

![from above, north up](img/overview-top.jpg)

![wide, from the south](img/overview-wide.jpg)

![from the west](img/overview-ob270.jpg)

![from the north](img/overview-ob000.jpg)

![from the east](img/overview-ob090.jpg)

## Terrain

- ground 0 to 13.5 m (13.5 m of relief) within 100 m; mean 5.6 m
- 20% of the ground is under 3 degrees, 55% 3 to 8, 8% over 15
- overall the ground falls 4.1 degrees toward the N
- steepest ground 34.1 degrees at 6098, 9945
- open water (the sea or a lake) is 25.5 m away to the N (24% of the circle is water)

## Roads and junctions

**Main street:** E-W road r01, 0 buildings within 25 m of it; its busiest stretch is at x 6083.1, z 9969.7.

| Id | Road | Length in radius (m) | Points |
| --- | --- | --- | --- |
| r01 | E-W road r01 | 225.9 | 22 |
| r03 | N-S road r03 | 86.7 | 6 |
| r04 | N-S road r04 | 72.3 | 7 |
| r05 | NW-SE road r05 | 33.5 | 2 |

| x | z | Kind | Arms | Roads |
| --- | --- | --- | --- | --- |
| 6030.2 | 9990.9 | t-junction | 3 | r01, r04 |

## Civic candidates

Public-facing buildings a town plan would use (church, chapel, government, police, fire, pub, shop, fuel station, hotel, recreation), nearest first. Each links its pictures.

_none_

## All buildings

_none_

Footprint: `catalog` and `measure` are the model's own extents turned by the yaw; `world-bounds` is the engine's axis-aligned box. Yaw is Enfusion's (0 faces +z north, 90 faces +x east). Interior `yes` means door entities and a walkable floor (a heuristic, not walked); `unknown` means door entities but no walkable floor. Entrances are the doors on the outline; `?` means the building was not found in the engine dump. Furniture is the count of furnishing props inside the footprint where the place file has it.

## Notable props

_none_

## Free plots

| Id | x | z | Size (m) | Area (m2) | Ground (m) | Nearest road | Nearest building | From centre |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| p1 | 6083 | 9911 | 124 x 42 | 5208 | 6.7 to 12.2 | E-W road r01 58 m | - | 59 m |
| p2 | 6020 | 9953 | 62 x 38 | 2356 | 4.7 to 9.7 | N-S road r04 35.3 m | - | 65.3 m |
| p3 | 6083 | 9881 | 64 x 14 | 896 | 10.3 to 13.5 | E-W road r01 87.9 m | - | 89 m |
| p4 | 6067 | 9946 | 28 x 24 | 672 | 5.2 to 7.4 | E-W road r01 24.3 m | - | 28.8 m |
| p5 | 6125 | 9950 | 40 x 16 | 640 | 0.8 to 3.8 | E-W road r01 21.5 m | - | 46.5 m |
| p6 | 6048 | 10008 | 22 x 28 | 616 | 0.8 to 2.8 | N-S road r04 17 m | - | 51.7 m |
| p7 | 6115 | 9983 | 60 x 10 | 600 | -0.2 to 1.1 | E-W road r01 11.7 m | - | 34.5 m |
| p8 | 6005 | 9980 | 40 x 12 | 480 | 4.1 to 9.1 | E-W road r01 11.8 m | - | 78.6 m |

plots are open rectangles at least 10 m on the short side, kept 2.5 m off buildings, 4.5 m off a road's centre line, 2 m off a tree, on ground under 12 degrees; axis aligned, not the best use of the land

## Limits of this dossier

- buildings (types, footprints, floors, interiors) are read from the Everon catalog, docs/everon/catalog-buildings.json; 0 of 0 matched an entity of the engine dump, which adds the door positions

## Prefab references

Every distinct building prefab, as the world file refers to it.

_none_

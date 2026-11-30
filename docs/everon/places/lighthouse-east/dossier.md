# xz-11380-11197: location dossier

Generated 2026-11-30 by `tools\cli scout`. Do not edit by hand; run `tools\cli scout 11380,11197 --radius 100` to refresh. The machine-readable twin is `dossier.json`.

- **Place:** xz-11380-11197, from coordinates
- **Centre:** x 11380, z 11197, ground 69.4 m; **radius** 100 m
- **World:** Worlds/CoreOnEveron/CoreOnEveron.ent, Arma Reforger build 26639613 (installed 2026-11-27)
- **Other labels nearby:** Erquy (other, 687 m NW)

## At a glance

5 buildings (2 homes, 0 civic, 0 ruins), 4 enterable (a door entity below them), 4 entrances from outside among 13 door entities; 3 road(s), 2 junction(s); 5 notable props; 179 trees, bushes and other generated vegetation; 8 free plot(s).

| Type | Count |
| --- | --- |
| shed | 3 |
| house | 1 |
| farmhouse | 1 |

## Overview

![from above, north up](img/overview-top.jpg)

![wide, from the south](img/overview-wide.jpg)

![from the west](img/overview-ob270.jpg)

![from the north](img/overview-ob000.jpg)

![from the east](img/overview-ob090.jpg)

## Terrain

- ground 54.7 to 69.5 m (14.8 m of relief) within 100 m; mean 63.6 m
- 33% of the ground is under 3 degrees, 34% 3 to 8, 10% over 15
- the ground is level overall
- steepest ground 42.8 degrees at 11370, 11222

## Roads and junctions

**Main street:** NE-SW road r03, 3 buildings within 25 m of it; its busiest stretch is at x 11330.9, z 11196.9.

![NE-SW road r03 (NE-SW), looking along it](img/main-street-wide.jpg)

![from the east](img/main-street-ob090.jpg)

| Id | Road | Length in radius (m) | Points |
| --- | --- | --- | --- |
| r01 | N-S road r01 | 102.8 | 5 |
| r03 | NE-SW road r03 | 127.1 | 6 |
| r04 | E-W road r04 | 87.2 | 4 |

| x | z | Kind | Arms | Roads |
| --- | --- | --- | --- | --- |
| 11359.2 | 11242.6 | t-junction | 3 | r04, r01 |
| 11347.3 | 11218.5 | bend-or-join | 2 | r01, r03 |

## Civic candidates

Public-facing buildings a town plan would use (church, chapel, government, police, fire, pub, shop, fuel station, hotel, recreation), nearest first. Each links its pictures.

_none_

## All buildings

| Id | Type | Vanilla prefab | x | z | Yaw | Facing | Footprint (m) | Floors | Interior | Entrances | Furniture |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| b01 | shed | Shed_01 | 11380.6 | 11197.2 | 86 | E | 3.6 x 2.7 (9.7 m2) | 1 | yes | 1 | - |
| b02 | house | House_Village_E_1I01 | 11388.5 | 11209.6 | -5 | N | 9.9 x 12.5 (123.8 m2) | 2 | yes | 2 | - |
| b03 | farmhouse | FarmHouse_E_1L01 | 11327.1 | 11226.2 | 172 | S | 16.2 x 21.2 (343.4 m2) | 2 | yes | - | - |
| b04 | shed | Shed_01 | 11306.9 | 11197.9 | 80 | E | 3.6 x 2.7 (9.7 m2) | 1 | yes | 1 | - |
| b05 | shed | Shed_03 | 11306.7 | 11202.9 | 84 | E | 6.8 x 3.9 (26.5 m2) | 0 | no | - | - |

Footprint: `catalog` and `measure` are the model's own extents turned by the yaw; `world-bounds` is the engine's axis-aligned box. Yaw is Enfusion's (0 faces +z north, 90 faces +x east). Interior `yes` means door entities and a walkable floor (a heuristic, not walked); `unknown` means door entities but no walkable floor. Entrances are the doors on the outline; `?` means the building was not found in the engine dump. Furniture is the count of furnishing props inside the footprint where the place file has it.

## Notable props

| Kind | Vanilla prefab | x | z | Distance |
| --- | --- | --- | --- | --- |
| bench | BenchStreet_02 | 11391.3 | 11176.2 | 23.7 m |
| notice-board | MessageBoardSmall_01_pole_filled_V2 | 11361.9 | 11221.5 | 30.5 m |
| pier-or-dock | Pier_01 | 11318.2 | 11230.7 | 70.4 m |

Counted, not listed: 2 street-lamp.

## Free plots

| Id | x | z | Size (m) | Area (m2) | Ground (m) | Nearest road | Nearest building | From centre |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| p1 | 11403 | 11260 | 66 x 42 | 2772 | 62.2 to 64.3 | N-S road r01 42.2 m | b02 house 44.9 m | 67.1 m |
| p2 | 11375 | 11122 | 74 x 34 | 2516 | 59 to 64.7 | NE-SW road r03 59.1 m | b01 shed 73.4 m | 75.2 m |
| p3 | 11294 | 11197 | 20 x 64 | 1280 | 59.5 to 63.5 | NE-SW road r03 35 m | b05 shed 11.4 m | 86 m |
| p4 | 11385 | 11183 | 94 x 12 | 1128 | 65.6 to 69.4 | N-S road r01 51.8 m | b01 shed 12.8 m | 14.9 m |
| p5 | 11335 | 11262 | 34 x 30 | 1020 | 59.3 to 62.2 | E-W road r04 20.8 m | b03 farmhouse 25 m | 79.1 m |
| p6 | 11460 | 11202 | 36 x 26 | 936 | 63.5 to 66 | N-S road r01 106.7 m | b02 house 66 m | 80.2 m |
| p7 | 11449 | 11242 | 22 x 34 | 748 | 62.5 to 63.7 | N-S road r01 88.4 m | b02 house 61.7 m | 82.4 m |
| p8 | 11392 | 11167 | 40 x 16 | 640 | 67.7 to 69.4 | NE-SW road r03 67.2 m | b01 shed 30.2 m | 32.3 m |

plots are open rectangles at least 10 m on the short side, kept 2.5 m off buildings, 4.5 m off a road's centre line, 2 m off a tree, on ground under 12 degrees; axis aligned, not the best use of the land

## Limits of this dossier

- buildings (types, footprints, floors, interiors) are read from the Everon catalog, docs/everon/catalog-buildings.json; 5 of 5 matched an entity of the engine dump, which adds the door positions
- 3 quay, pier and waterworks pieces are counted, not listed

## Prefab references

Every distinct building prefab, as the world file refers to it.

| Prefab | Type | Count |
| --- | --- | --- |
| `{F08D8E78433D713A}Prefabs/Structures/Houses/Shed/Shed_01/Shed_01.et` | shed | 2 |
| `{EDBC0E94793BA9F1}Prefabs/Structures/Houses/Village/House_Village_E_1I01/House_Village_E_1I01.et` | house | 1 |
| `{CD370ECB385DE67A}Prefabs/Structures/Houses/Farm/FarmHouse_E_1L01/FarmHouse_E_1L01.et` | farmhouse | 1 |
| `{8597237EA3C59701}Prefabs/Structures/Houses/Shed/Shed_03/Shed_03.et` | shed | 1 |

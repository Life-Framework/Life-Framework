# xz-4032-9119: location dossier

Generated 2026-11-29 by `tools\cli scout`. Do not edit by hand; run `tools\cli scout 4031.5,9119 --radius 80` to refresh. The machine-readable twin is `dossier.json`.

- **Place:** xz-4032-9119, from coordinates
- **Centre:** x 4031.5, z 9119, ground 8.3 m; **radius** 80 m
- **World:** Worlds/CoreOnEveron/CoreOnEveron.ent, Arma Reforger build 26639613 (installed 2026-11-27)
- **Other labels nearby:** Crabapple Bay (aquatic, 431 m N); harbor (urban, 491 m NE); Meaux (other, 601 m NE)

## At a glance

1 buildings (0 homes, 0 civic, 0 ruins), 1 enterable (a door entity below them), 6 entrances from outside among 7 door entities; 1 road(s), 0 junction(s); 0 notable props; 0 trees, bushes and other generated vegetation; 8 free plot(s).

| Type | Count |
| --- | --- |
| military | 1 |

## Overview

![from above, north up](img/overview-top.jpg)

![from above, north up, the mapped buildings labelled](img/overview-top-labelled.jpg)

![wide, from the south](img/overview-wide.jpg)

![from the west](img/overview-ob270.jpg)

![from the north](img/overview-ob000.jpg)

![from the east](img/overview-ob090.jpg)

## Terrain

- ground 0.1 to 22.6 m (22.5 m of relief) within 80 m; mean 10 m
- 12% of the ground is under 3 degrees, 26% 3 to 8, 12% over 15
- overall the ground falls 9.1 degrees toward the NW
- steepest ground 38.9 degrees at 4041.5, 9119
- open water (the sea or a lake) is 60.2 m away to the NW (6% of the circle is water)

## Roads and junctions

**Main street:** NE-SW road r01, 0 buildings within 25 m of it; its busiest stretch is at x 3981.9, z 9155.2.

![NE-SW road r01 (NE-SW), looking along it](img/main-street-wide.jpg)

![from the east](img/main-street-ob090.jpg)

| Id | Road | Length in radius (m) | Points |
| --- | --- | --- | --- |
| r01 | NE-SW road r01 | 102.2 | 3 |

_none_

## Civic candidates

Public-facing buildings a town plan would use (church, chapel, government, police, fire, pub, shop, fuel station, hotel, recreation), nearest first. Each links its pictures.

_none_

## All buildings

| Id | Type | Vanilla prefab | x | z | Yaw | Facing | Footprint (m) | Floors | Interior | Entrances | Furniture |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| b01 | military | Bunker_01_3fp | 4031.5 | 9119 | -46 | NW | 5.9 x 6.3 (37.2 m2) | 2 | yes | 6 | - |

Footprint: `catalog` and `measure` are the model's own extents turned by the yaw; `world-bounds` is the engine's axis-aligned box. Yaw is Enfusion's (0 faces +z north, 90 faces +x east). Interior `yes` means door entities and a walkable floor (a heuristic, not walked); `unknown` means door entities but no walkable floor. Entrances are the doors on the outline; `?` means the building was not found in the engine dump. Furniture is the count of furnishing props inside the footprint where the place file has it.

## Notable props

_none_

## Free plots

| Id | x | z | Size (m) | Area (m2) | Ground (m) | Nearest road | Nearest building | From centre |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| p1 | 4020.5 | 9070 | 58 x 42 | 2436 | 8.9 to 19.4 | NE-SW road r01 91.4 m | b01 military 46.1 m | 50.2 m |
| p2 | 4093.5 | 9119 | 20 x 72 | 1440 | 12 to 21.4 | NE-SW road r01 117 m | b01 military 57.7 m | 62 m |
| p3 | 4016.5 | 9171 | 26 x 48 | 1248 | 0.1 to 1.6 | NE-SW road r01 25.9 m | b01 military 49.9 m | 54.1 m |
| p4 | 4061.5 | 9166 | 36 x 30 | 1080 | 5 to 11 | NE-SW road r01 69.4 m | b01 military 52.3 m | 55.8 m |
| p5 | 3993.5 | 9133 | 40 x 24 | 960 | 0 to 2.7 | NE-SW road r01 24.7 m | b01 military 36.4 m | 40.5 m |
| p6 | 3961.5 | 9112 | 16 x 30 | 480 | 0 to 2.4 | NE-SW road r01 22.5 m | b01 military 66.1 m | 70.3 m |
| p7 | 4073.5 | 9067 | 20 x 20 | 400 | 19.2 to 22.2 | NE-SW road r01 127.2 m | b01 military 63.4 m | 66.8 m |
| p8 | 3979.5 | 9077 | 20 x 20 | 400 | 7.8 to 11.5 | NE-SW road r01 61.5 m | b01 military 63.6 m | 66.8 m |

plots are open rectangles at least 10 m on the short side, kept 2.5 m off buildings, 4.5 m off a road's centre line, 2 m off a tree, on ground under 12 degrees; axis aligned, not the best use of the land

## Limits of this dossier

- buildings (types, footprints, floors, interiors) are read from the Everon catalog, docs/everon/catalog-buildings.json; 1 of 1 matched an entity of the engine dump, which adds the door positions

## Prefab references

Every distinct building prefab, as the world file refers to it.

| Prefab | Type | Count |
| --- | --- | --- |
| `{EE5219B38424AB12}Prefabs/Structures/Military/Bunkers/Bunker_01/Bunker_01_3fp.et` | military | 1 |

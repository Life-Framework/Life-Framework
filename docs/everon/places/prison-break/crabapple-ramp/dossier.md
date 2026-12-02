# xz-4186-9791: location dossier

Generated 2026-11-30 by `tools\cli scout`. Do not edit by hand; run `tools\cli scout 4186,9791 --radius 100` to refresh. The machine-readable twin is `dossier.json`.

- **Place:** xz-4186-9791, from coordinates
- **Centre:** x 4186, z 9791, ground 5.7 m; **radius** 100 m
- **World:** Worlds/CoreOnEveron/CoreOnEveron.ent, Arma Reforger build 26639613 (installed 2026-11-27)
- **Other labels nearby:** Crabapple Bay (aquatic, 279 m SW); harbor (urban, 292 m SE); power plant (other, 350 m NE); Meaux (other, 465 m SE); Coalman's Brow (natural, 578 m N)

## At a glance

4 buildings (0 homes, 0 civic, 0 ruins), 0 enterable (a door entity below them), 4 entrances from outside among 4 door entities; 3 road(s), 1 junction(s); 2 notable props; 17 trees, bushes and other generated vegetation; 4 free plot(s).

| Type | Count |
| --- | --- |
| shed | 3 |
| farm | 1 |

## Overview

![from above, north up](img/overview-top.jpg)

![wide, from the south](img/overview-wide.jpg)

![from the west](img/overview-ob270.jpg)

![from the north](img/overview-ob000.jpg)

![from the east](img/overview-ob090.jpg)

## Terrain

- ground 0 to 17.6 m (17.6 m of relief) within 100 m; mean 5.7 m
- 16% of the ground is under 3 degrees, 43% 3 to 8, 8% over 15
- overall the ground falls 5.3 degrees toward the SW
- steepest ground 24.4 degrees at 4186, 9781
- open water (the sea or a lake) is 50.2 m away to the S (26% of the circle is water)

## Roads and junctions

**Main street:** E-W road r02, 4 buildings within 25 m of it; its busiest stretch is at x 4115.1, z 9861.4.

| Id | Road | Length in radius (m) | Points |
| --- | --- | --- | --- |
| r01 | NE-SW road r01 | 20.8 | 4 |
| r02 | E-W road r02 | 218.7 | 47 |
| r03 | E-W road r03 | 229.8 | 8 |

| x | z | Kind | Arms | Roads |
| --- | --- | --- | --- | --- |
| 4127.2 | 9859.2 | t-junction | 3 | r01, r02 |

## Civic candidates

Public-facing buildings a town plan would use (church, chapel, government, police, fire, pub, shop, fuel station, hotel, recreation), nearest first. Each links its pictures.

_none_

## All buildings

| Id | Type | Vanilla prefab | x | z | Yaw | Facing | Footprint (m) | Floors | Interior | Entrances | Furniture |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| b01 | shed | Door_HouseAddon_Shed_E_R_EXT_COV_02 | 4111.8 | 9854.2 | 50 | NE | 1.6 x 0.1 (0.2 m2) | - | no | ? | - |
| b02 | farm | Barn_E_02 | 4114.2 | 9857.8 | 50 | NE | 9.5 x 8.5 (80.8 m2) | 0 | unknown | 4 | - |
| b03 | shed | Door_HouseAddon_Shed_E_R_EXT_COV_01 | 4110.9 | 9855.3 | -130 | SW | 1.7 x 0.1 (0.2 m2) | - | no | ? | - |
| b04 | shed | Door_HouseAddon_Shed_E_R_EXT_COV_02 | 4116.3 | 9861.3 | -130 | SW | 1.6 x 0.1 (0.2 m2) | - | no | ? | - |

Footprint: `catalog` and `measure` are the model's own extents turned by the yaw; `world-bounds` is the engine's axis-aligned box. Yaw is Enfusion's (0 faces +z north, 90 faces +x east). Interior `yes` means door entities and a walkable floor (a heuristic, not walked); `unknown` means door entities but no walkable floor. Entrances are the doors on the outline; `?` means the building was not found in the engine dump. Furniture is the count of furnishing props inside the footprint where the place file has it.

## Notable props

| Kind | Vanilla prefab | x | z | Distance |
| --- | --- | --- | --- | --- |
| pier-or-dock | PierWooden_01_10m | 4110.2 | 9852.1 | 97.4 m |
| pier-or-dock | PierWooden_01_10m | 4102.3 | 9845.7 | 100 m |

## Free plots

| Id | x | z | Size (m) | Area (m2) | Ground (m) | Nearest road | Nearest building | From centre |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| p1 | 4204 | 9846 | 112 x 26 | 2912 | 5.4 to 15.6 | E-W road r02 52.8 m | b02 farm 84.2 m | 57.9 m |
| p2 | 4226 | 9756 | 96 x 26 | 2496 | 0.2 to 1.8 | E-W road r03 24.4 m | b02 farm 146 m | 53.2 m |
| p3 | 4230 | 9811 | 104 x 16 | 1664 | 5.5 to 9.3 | E-W road r02 17.7 m | b02 farm 118.7 m | 48.3 m |
| p4 | 4153 | 9763 | 46 x 20 | 920 | 0.4 to 2.1 | E-W road r03 16.1 m | b02 farm 96.6 m | 43.3 m |

plots are open rectangles at least 10 m on the short side, kept 2.5 m off buildings, 4.5 m off a road's centre line, 2 m off a tree, on ground under 12 degrees; axis aligned, not the best use of the land

## Limits of this dossier

- buildings (types, footprints, floors, interiors) are read from the Everon catalog, docs/everon/catalog-buildings.json; 1 of 4 matched an entity of the engine dump, which adds the door positions, and the other 3 have no entrances listed
- 2 quay, pier and waterworks pieces are counted, not listed

## Prefab references

Every distinct building prefab, as the world file refers to it.

| Prefab | Type | Count |
| --- | --- | --- |
| `{4B531C06224FA250}Prefabs/Structures/BuildingParts/Doors/Door_HouseAddon_Shed_E_R_EXT_COV_02.et` | shed | 2 |
| `{F5A2DC0597B53E19}Prefabs/Structures/Agriculture/Barn/Barn_E_02/Barn_E_02.et` | farm | 1 |
| `{270728E69E8B2D7E}Prefabs/Structures/BuildingParts/Doors/Door_HouseAddon_Shed_E_R_EXT_COV_01.et` | shed | 1 |

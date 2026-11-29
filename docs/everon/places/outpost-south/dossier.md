# xz-6333-4780: location dossier

Generated 2026-11-29 by `tools\cli scout`. Do not edit by hand; run `tools\cli scout 6333,4780 --radius 150` to refresh. The machine-readable twin is `dossier.json`.

- **Place:** xz-6333-4780, from coordinates
- **Centre:** x 6333, z 4780, ground 81 m; **radius** 150 m
- **World:** Worlds/CoreOnEveron/CoreOnEveron.ent, Arma Reforger build 26639613 (installed 2026-11-27)
- **Other labels nearby:** Simon's Wood (natural, 389 m NW)

## At a glance

6 buildings (0 homes, 0 civic, 0 ruins), 1 enterable (a door entity below them), 5 entrances from outside among 5 door entities; 3 road(s), 1 junction(s); 1 notable props; 2 trees, bushes and other generated vegetation; 8 free plot(s).

| Type | Count |
| --- | --- |
| shed | 5 |
| farm | 1 |

## Overview

![from above, north up](img/overview-top.jpg)

![wide, from the south](img/overview-wide.jpg)

![from the west](img/overview-ob270.jpg)

![from the north](img/overview-ob000.jpg)

![from the east](img/overview-ob090.jpg)

## Terrain

- ground 39 to 96.4 m (57.4 m of relief) within 150 m; mean 76.1 m
- 4% of the ground is under 3 degrees, 25% 3 to 8, 22% over 15
- overall the ground falls 10.1 degrees toward the S
- steepest ground 30.4 degrees at 6308, 4675

## Roads and junctions

**Main street:** NE-SW road r01, 6 buildings within 25 m of it; its busiest stretch is at x 6341.2, z 4802.5.

![NE-SW road r01 (NE-SW), looking along it](img/main-street-wide.jpg)

![from the east](img/main-street-ob090.jpg)

| Id | Road | Length in radius (m) | Points |
| --- | --- | --- | --- |
| r01 | NE-SW road r01 | 355.7 | 14 |
| r03 | NW-SE road r03 | 94.6 | 4 |
| r04 | NW-SE road r04 | 159.1 | 30 |

| x | z | Kind | Arms | Roads |
| --- | --- | --- | --- | --- |
| 6423.9 | 4881.8 | t-junction | 3 | r01, r03 |

## Civic candidates

Public-facing buildings a town plan would use (church, chapel, government, police, fire, pub, shop, fuel station, hotel, recreation), nearest first. Each links its pictures.

_none_

## All buildings

| Id | Type | Vanilla prefab | x | z | Yaw | Facing | Footprint (m) | Floors | Interior | Entrances | Furniture |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| b01 | farm | Barn_E_02 | 6332.8 | 4779.5 | 144 | SE | 9.5 x 8.5 (80.8 m2) | 0 | unknown | 4 | - |
| b02 | shed | Door_HouseAddon_Shed_E_R_EXT_COV_01 | 6330.5 | 4782.9 | -36 | NW | 1.7 x 0.1 (0.2 m2) | - | no | ? | - |
| b03 | shed | Door_HouseAddon_Shed_E_R_EXT_COV_02 | 6329.5 | 4782.1 | 144 | SE | 1.6 x 0.1 (0.2 m2) | - | no | ? | - |
| b04 | shed | Door_HouseAddon_Shed_E_R_EXT_COV_02 | 6336.2 | 4777.1 | -36 | NW | 1.6 x 0.1 (0.2 m2) | - | no | ? | - |
| b05 | shed | Door_HouseAddon_Shed_E_L_EXT_COV_01 | 6333.3 | 4784.9 | 144 | SE | 1.9 x 0.1 (0.2 m2) | - | no | ? | - |
| b06 | shed | Shed_02_big_V2 | 6401.6 | 4885.5 | -145 | SW | 7 x 3.7 (25.9 m2) | 2 | yes | 1 | - |

Footprint: `catalog` and `measure` are the model's own extents turned by the yaw; `world-bounds` is the engine's axis-aligned box. Yaw is Enfusion's (0 faces +z north, 90 faces +x east). Interior `yes` means door entities and a walkable floor (a heuristic, not walked); `unknown` means door entities but no walkable floor. Entrances are the doors on the outline; `?` means the building was not found in the engine dump. Furniture is the count of furnishing props inside the footprint where the place file has it.

## Notable props

| Kind | Vanilla prefab | x | z | Distance |
| --- | --- | --- | --- | --- |
| shrine | CalvarySmall_01 | 6409.1 | 4740.2 | 85.9 m |

## Free plots

| Id | x | z | Size (m) | Area (m2) | Ground (m) | Nearest road | Nearest building | From centre |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| p1 | 6302 | 4861 | 110 x 86 | 9460 | 82.4 to 96.2 | NE-SW road r01 70.3 m | b01 farm 81.8 m | 86.7 m |
| p2 | 6263 | 4799 | 84 x 34 | 2856 | 76.5 to 82.7 | NE-SW road r01 38.8 m | b01 farm 66.2 m | 72.5 m |
| p3 | 6421 | 4787 | 88 x 30 | 2640 | 77.2 to 86.7 | NW-SE road r04 41 m | b01 farm 82.3 m | 88.3 m |
| p4 | 6375 | 4870 | 32 x 56 | 1792 | 88.8 to 92.7 | NE-SW road r01 34.5 m | b06 shed 27.7 m | 99.3 m |
| p5 | 6427 | 4822 | 76 x 20 | 1520 | 82.4 to 89 | NE-SW road r01 36.2 m | b06 shed 64.5 m | 103 m |
| p6 | 6321 | 4915 | 68 x 18 | 1224 | 93.1 to 95.7 | NW-SE road r03 31.3 m | b06 shed 82 m | 135.5 m |
| p7 | 6236 | 4771 | 50 x 18 | 900 | 72.5 to 76.1 | NE-SW road r01 24.2 m | b01 farm 90.9 m | 97.4 m |
| p8 | 6438 | 4857 | 30 x 30 | 900 | 87.1 to 89.5 | NE-SW road r01 24.7 m | b06 shed 42.7 m | 130.2 m |

plots are open rectangles at least 10 m on the short side, kept 2.5 m off buildings, 4.5 m off a road's centre line, 2 m off a tree, on ground under 12 degrees; axis aligned, not the best use of the land

## Limits of this dossier

- buildings (types, footprints, floors, interiors) are read from the Everon catalog, docs/everon/catalog-buildings.json; 2 of 6 matched an entity of the engine dump, which adds the door positions, and the other 4 have no entrances listed

## Prefab references

Every distinct building prefab, as the world file refers to it.

| Prefab | Type | Count |
| --- | --- | --- |
| `{F5A2DC0597B53E19}Prefabs/Structures/Agriculture/Barn/Barn_E_02/Barn_E_02.et` | farm | 1 |
| `{270728E69E8B2D7E}Prefabs/Structures/BuildingParts/Doors/Door_HouseAddon_Shed_E_R_EXT_COV_01.et` | shed | 1 |
| `{4B531C06224FA250}Prefabs/Structures/BuildingParts/Doors/Door_HouseAddon_Shed_E_R_EXT_COV_02.et` | shed | 2 |
| `{9D6C69116A1DE3B0}Prefabs/Structures/BuildingParts/Doors/Door_HouseAddon_Shed_E_L_EXT_COV_01.et` | shed | 1 |
| `{03F1BFA3E3AD3E57}Prefabs/Structures/Houses/Shed/Shed_02/Shed_02_big_V2.et` | shed | 1 |

# Provins: location dossier

Generated 2026-12-01 by `tools\cli scout`. Do not edit by hand; run `tools\cli scout "Provins" --radius 60` to refresh. The machine-readable twin is `dossier.json`.

- **Place:** Provins (other), from the map's own label
- **Centre:** x 5486.487, z 6087.399, ground 96.127 m; **radius** 60 m
- **World:** Worlds/CoreOnEveron/CoreOnEveron.ent, Arma Reforger build 26639613 (installed 2026-11-27)
- **Other labels nearby:** Cowbell Pond (aquatic, 358 m NW); Upper Fields (natural, 511 m SE); Alder Pond (aquatic, 545 m SE)

## At a glance

8 buildings (4 homes, 0 civic, 0 ruins), 8 enterable (a door entity below them), 10 entrances from outside among 50 door entities; 8 road(s), 3 junction(s); 13 notable props; 876 trees, bushes and other generated vegetation; 5 free plot(s).

| Type | Count |
| --- | --- |
| house | 3 |
| shed | 2 |
| garage | 1 |
| townhouse | 1 |
| farm-small | 1 |

## Overview

![from above, north up](img/overview-top.jpg)

![wide, from the south](img/overview-wide.jpg)

![from the west](img/overview-ob270.jpg)

![from the north](img/overview-ob000.jpg)

![from the east](img/overview-ob090.jpg)

## Terrain

- ground 89 to 97.4 m (8.4 m of relief) within 60 m; mean 94.7 m
- 47% of the ground is under 3 degrees, 41% 3 to 8, 0% over 15
- overall the ground falls 3.1 degrees toward the SW
- steepest ground 16.9 degrees at 5451.5, 6107.4

## Roads and junctions

**Main street:** NW-SE road r03, 4 buildings within 25 m of it; its busiest stretch is at x 5512.8, z 6080.

![NW-SE road r03 (NW-SE), looking along it](img/main-street-wide.jpg)

![from the east](img/main-street-ob090.jpg)

| Id | Road | Length in radius (m) | Points |
| --- | --- | --- | --- |
| r01 | N-S road r01 | 128.6 | 4 |
| r02 | NW-SE road r02 | 117.5 | 3 |
| r03 | NW-SE road r03 | 88.6 | 2 |
| r04 | NE-SW road r04 | 43.2 | 12 |
| r05 | NW-SE road r05 | 75.4 | 6 |
| r06 | NW-SE road r06 | 22.9 | 5 |
| r07 | NW-SE road r07 | 20.9 | 4 |
| r11 | N-S road r11 | 42.7 | 4 |

| x | z | Kind | Arms | Roads |
| --- | --- | --- | --- | --- |
| 5525.5 | 6072.8 | crossroads | 4 | r06, r03, r07 |
| 5491.4 | 6091.1 | t-junction | 3 | r01, r02, r03 |
| 5545.9 | 6062.4 | t-junction | 3 | r06, r03 |

## Civic candidates

Public-facing buildings a town plan would use (church, chapel, government, police, fire, pub, shop, fuel station, hotel, recreation), nearest first. Each links its pictures.

_none_

## All buildings

| Id | Type | Vanilla prefab | x | z | Yaw | Facing | Footprint (m) | Floors | Interior | Entrances | Furniture |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| b01 | house | House_Village_E_1L03t | 5501.3 | 6109.3 | 32 | NE | 25.9 x 25.6 (663 m2) | 2 | yes | - | - |
| b02 | house | House_Village_E_1I03_Furniture | 5505.1 | 6063 | -56 | NW | 15.3 x 25.5 (390.2 m2) | 2 | yes | ? | - |
| b03 | garage | Workshop_01_Garage | 5485.3 | 6118.9 | 120 | SE | 8.3 x 5.8 (48.1 m2) | 1 | yes | 3 | - |
| b04 | townhouse | House_Town_E_2I02_v2 | 5521.1 | 6099.1 | -148 | SW | 18.5 x 13.4 (247.9 m2) | 3 | yes | 4 | - |
| b05 | shed | Shed_01 | 5509.9 | 6134.8 | 124 | SE | 3.6 x 2.7 (9.7 m2) | 1 | yes | 1 | - |
| b06 | house | House_Village_E_1L01_Furniture | 5540.7 | 6081 | -59 | NW | 20.2 x 19.3 (389.9 m2) | 2 | yes | ? | - |
| b07 | farm-small | Greenhouse_01 | 5530.9 | 6124.5 | 33 | NE | 3.8 x 4.2 (16 m2) | 1 | yes | 1 | - |
| b08 | shed | Shed_01 | 5497.4 | 6029.3 | 26 | NE | 3.6 x 2.7 (9.7 m2) | 1 | yes | 1 | - |

Footprint: `catalog` and `measure` are the model's own extents turned by the yaw; `world-bounds` is the engine's axis-aligned box. Yaw is Enfusion's (0 faces +z north, 90 faces +x east). Interior `yes` means door entities and a walkable floor (a heuristic, not walked); `unknown` means door entities but no walkable floor. Entrances are the doors on the outline; `?` means the building was not found in the engine dump. Furniture is the count of furnishing props inside the footprint where the place file has it.

## Notable props

| Kind | Vanilla prefab | x | z | Distance |
| --- | --- | --- | --- | --- |
| mailbox | Mailbox_02 | 5508.9 | 6095.2 | 23.7 m |
| mailbox | Mailbox_02 | 5509.4 | 6095 | 24.1 m |
| bus-shelter | SignBusStop_01 | 5510.1 | 6094.6 | 24.6 m |
| bench | BenchStreet_01_green | 5515.5 | 6095 | 30 m |
| phone-booth | PhoneBooth_E_01 | 5524.5 | 6089.2 | 38 m |
| well | Well_02_blue | 5525.9 | 6115.1 | 48.2 m |
| well | Well_02_blue | 5524 | 6052.8 | 51 m |
| bench | BenchStreet_01_green | 5522.2 | 6124.5 | 51.4 m |

Counted, not listed: 3 street-lamp, 2 manhole.

## Free plots

| Id | x | z | Size (m) | Area (m2) | Ground (m) | Nearest road | Nearest building | From centre |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| p1 | 5450.5 | 6073.4 | 32 x 32 | 1024 | 89.5 to 94.7 | N-S road r11 24.1 m | b02 house 40.9 m | 38.6 m |
| p2 | 5498.5 | 6041.4 | 40 x 12 | 480 | 93.1 to 95.1 | N-S road r01 26.3 m | b08 shed 10.3 m | 47.5 m |
| p3 | 5439.5 | 6100.4 | 18 x 18 | 324 | 90.2 to 93.7 | NW-SE road r02 26.9 m | b01 house 44.3 m | 48.8 m |
| p4 | 5453.5 | 6049.4 | 18 x 12 | 216 | 90.6 to 92.4 | N-S road r11 13.6 m | b02 house 39.5 m | 50.3 m |
| p5 | 5498.5 | 6138.4 | 20 x 10 | 200 | 96.4 to 97.1 | NE-SW road r04 14.4 m | b05 shed 10.2 m | 52.4 m |

plots are open rectangles at least 10 m on the short side, kept 2.5 m off buildings, 4.5 m off a road's centre line, 2 m off a tree, on ground under 12 degrees; axis aligned, not the best use of the land

## Limits of this dossier

- buildings (types, footprints, floors, interiors) are read from the Everon catalog, docs/everon/catalog-buildings.json; 6 of 8 matched an entity of the engine dump, which adds the door positions, and the other 2 have no entrances listed
- 4 quay, pier and waterworks pieces are counted, not listed

## Prefab references

Every distinct building prefab, as the world file refers to it.

| Prefab | Type | Count |
| --- | --- | --- |
| `{B2172573ED15AA82}Prefabs/Structures/Houses/Village/House_Village_E_1L03/House_Village_E_1L03t.et` | house | 1 |
| `{366759CF520BC4CA}Prefabs/Structures/Houses/Village/House_Village_E_1I03/Furniture/House_Village_E_1I03_Furniture.et` | house | 1 |
| `{5F00FD9BDAD8C1A5}Prefabs/Structures/Industrial/Houses/Workshop_01/Workshop_01_Garage.et` | garage | 1 |
| `{27CC3110521583D6}Prefabs/Structures/Houses/Town/House_Town_E_2I02/House_Town_E_2I02_v2.et` | townhouse | 1 |
| `{F08D8E78433D713A}Prefabs/Structures/Houses/Shed/Shed_01/Shed_01.et` | shed | 2 |
| `{AAF978B0E605529F}Prefabs/Structures/Houses/Village/House_Village_E_1L01/Furniture/House_Village_E_1L01_Furniture.et` | house | 1 |
| `{3299E6F34CE40185}Prefabs/Structures/Agriculture/Greenhouse/Greenhouse_01/Greenhouse_01.et` | farm-small | 1 |

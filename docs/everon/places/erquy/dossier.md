# Erquy: location dossier

Generated 2026-12-05 by `tools\cli scout`. Do not edit by hand; run `tools\cli scout "Erquy" --radius 200` to refresh. The machine-readable twin is `dossier.json`.

- **Place:** Erquy (other), from the map's own label
- **Centre:** x 10918.685, z 11706.151, ground 24.915 m; **radius** 200 m
- **World:** Worlds/CoreOnEveron/CoreOnEveron.ent, Arma Reforger build 26639613 (installed 2026-11-27)
- **Other labels nearby:** harbor (urban, 269 m W); harbor (urban, 269 m W); Lighthouse (other, 687 m SE)

## At a glance

58 buildings (9 homes, 1 civic, 0 ruins), 27 enterable (a door entity below them), 58 entrances from outside among 131 door entities; 9 road(s), 5 junction(s); 26 notable props; 1553 trees, bushes and other generated vegetation; 8 free plot(s).

| Type | Count |
| --- | --- |
| shed | 28 |
| garage | 7 |
| farm-small | 7 |
| house | 6 |
| farm | 6 |
| farmhouse | 2 |
| villa | 1 |
| chapel | 1 |

## Overview

![from above, north up](img/overview-top.jpg)

![from above, north up, the mapped buildings labelled](img/overview-top-labelled.jpg)

![wide, from the south](img/overview-wide.jpg)

![from the west](img/overview-ob270.jpg)

![from the north](img/overview-ob000.jpg)

![from the east](img/overview-ob090.jpg)

## Terrain

- ground 0.6 to 35.4 m (34.9 m of relief) within 200 m; mean 22.4 m
- 35% of the ground is under 3 degrees, 45% 3 to 8, 7% over 15
- overall the ground falls 1.6 degrees toward the W
- steepest ground 54.9 degrees at 10743.7, 11611.2
- open water (the sea or a lake) is 196 m away to the SW

## Roads and junctions

**Main street:** NW-SE road r01, 18 buildings within 25 m of it; its busiest stretch is at x 10908, z 11719.6.

![NW-SE road r01 (NW-SE), looking along it](img/main-street-wide.jpg)

![from the east](img/main-street-ob090.jpg)

| Id | Road | Length in radius (m) | Points |
| --- | --- | --- | --- |
| r01 | NW-SE road r01 | 442.4 | 11 |
| r02 | NE-SW road r02 | 263.9 | 3 |
| r03 | NW-SE road r03 | 208.3 | 4 |
| r04 | NE-SW road r04 | 204.2 | 10 |
| r05 | E-W road r05 | 280.1 | 17 |
| r06 | NW-SE road r06 | 36.8 | 7 |
| r08 | NE-SW road r08 | 111.3 | 4 |
| r10 | NE-SW road r10 | 17.7 | 3 |
| r11 | NE-SW road r11 | 16.8 | 3 |

| x | z | Kind | Arms | Roads |
| --- | --- | --- | --- | --- |
| 10903.5 | 11725.8 | crossroads | 4 | r01, r06 |
| 10897.9 | 11735.9 | t-junction | 3 | r06, r01 |
| 10917.5 | 11705 | t-junction | 3 | r06, r01 |
| 10937.2 | 11811.1 | t-junction | 3 | r03, r02 |
| 10822 | 11702.8 | bend-or-join | 2 | r11, r10 |

## Civic candidates

Public-facing buildings a town plan would use (church, chapel, government, police, fire, pub, shop, fuel station, hotel, recreation), nearest first. Each links its pictures.

| Id | Type | Vanilla prefab | Distance | Footprint | Floors | Interior | Entrances |
| --- | --- | --- | --- | --- | --- | --- | --- |
| b47 | chapel | Chapel_01_base | 106.6 m N | 4.7 x 4.7 m (22.1 m2) | 1 | yes | front/S |

### b47 chapel: Chapel_01_base

`{0E9DBC9B70C345F3}Prefabs/Structures/Cultural/Chapels/Chapel_01/Chapel_01_base.et` at x 10908.1, z 11812.3, facing SW; footprint 4.7 x 4.7 m; interior yes (catalog: 1 door entity and a walkable floor (1 floor)).

![chapel, from the front](img/civic-b47-wide.jpg)

![chapel, from the east](img/civic-b47-ob090.jpg)

## All buildings

| Id | Type | Vanilla prefab | x | z | Yaw | Facing | Footprint (m) | Floors | Interior | Entrances | Furniture |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| b01 | house | House_Village_E_1I01 | 10900.4 | 11706 | 59 | NE | 9.9 x 12.5 (123.8 m2) | 2 | yes | 2 | - |
| b02 | house | House_Village_E_1I03_Furniture | 10913.7 | 11675.8 | 48 | NE | 15.3 x 25.5 (390.2 m2) | 2 | yes | ? | - |
| b03 | farmhouse | FarmHouse_E_1L01_Green | 10950.8 | 11703.7 | -131 | SW | 16.2 x 21.2 (343.4 m2) | 2 | yes | - | - |
| b04 | shed | Shed_02_big_V1 | 10886.8 | 11697.6 | 138 | SE | 6.5 x 3.7 (24.1 m2) | 2 | yes | 2 | - |
| b05 | shed | Shed_02_square | 10925.3 | 11670.3 | -50 | NW | 4.4 x 3.7 (16.3 m2) | 2 | yes | 1 | - |
| b06 | villa | Villa_E_2I01 | 10880.9 | 11709.9 | 47 | NE | 15.3 x 12.7 (194.3 m2) | 5 | yes | 1 | - |
| b07 | house | House_Mountain_E_1I01_short | 10925.2 | 11743.7 | -130 | SW | 17.5 x 11.6 (203 m2) | 2 | yes | - | - |
| b08 | shed | Shed_02_small | 10957.6 | 11715.4 | 132 | SE | 3.5 x 2.6 (9.1 m2) | 1 | yes | 1 | - |
| b09 | shed | Shed_03 | 10922.2 | 11666.3 | -48 | NW | 6.8 x 3.9 (26.5 m2) | 0 | no | - | - |
| b10 | garage | HouseAddon_Garage_E_01 | 10890.2 | 11675 | 52 | NE | 7 x 8.2 (57.4 m2) | 1 | yes | 3 | - |
| b11 | garage | HouseAddon_Garage_E_01 | 10920 | 11749 | -133 | SW | 7 x 8.2 (57.4 m2) | 1 | yes | 3 | - |
| b12 | shed | Shed_02_line | 10937.7 | 11748.9 | -133 | SW | 6.6 x 2.8 (18.5 m2) | 1 | yes | 1 | - |
| b13 | farm-small | Greenhouse_01 | 10967.1 | 11722.7 | -139 | SW | 3.8 x 4.2 (16 m2) | 1 | yes | 1 | - |
| b14 | farm-small | Henhouse_01 | 10912.7 | 11654.5 | -46 | NW | 3.3 x 1.2 (4 m2) | - | no | - | - |
| b15 | house | House_Village_E_1I01 | 10927.3 | 11650.6 | 108 | E | 9.9 x 12.5 (123.8 m2) | 2 | yes | 2 | - |
| b16 | farm-small | Henhouse_01 | 10976.6 | 11708.1 | -43 | NW | 3.3 x 1.2 (4 m2) | - | no | - | - |
| b17 | house | House_Village_E_1L01_Furniture | 10946.6 | 11655.3 | 16 | N | 20.2 x 19.3 (389.9 m2) | 2 | yes | ? | - |
| b18 | shed | Door_HouseAddon_Shed_E_R_EXT_COV_02 | 10943 | 11647.4 | 106 | E | 1.6 x 0.1 (0.2 m2) | - | no | ? | - |
| b19 | farm | Barn_E_01 | 10984.9 | 11705 | 46 | NE | 15.1 x 10.8 (163.1 m2) | 0 | unknown | 4 | - |
| b20 | house | House_Village_E_1L03t | 10863.1 | 11742.9 | -142 | SW | 25.9 x 25.6 (663 m2) | 2 | yes | - | - |
| b21 | shed | HouseAddon_Shed_E_01 | 10946.6 | 11645.6 | -74 | W | 4.9 x 8.5 (41.7 m2) | 0 | unknown | 3 | - |
| b22 | shed | Door_HouseAddon_Shed_E_R_EXT_COV_02 | 10970.5 | 11662.1 | -169 | S | 1.6 x 0.1 (0.2 m2) | - | no | ? | - |
| b23 | shed | Door_HouseAddon_Shed_E_R_EXT_COV_01 | 10951 | 11646.3 | 106 | E | 1.7 x 0.1 (0.2 m2) | - | no | ? | - |
| b24 | shed | Door_HouseAddon_Shed_E_R_EXT_COV_01 | 10971.8 | 11661.8 | 11 | N | 1.7 x 0.1 (0.2 m2) | - | no | ? | - |
| b25 | farm-small | Henhouse_01 | 10849.7 | 11713.2 | 36 | NE | 3.3 x 1.2 (4 m2) | - | no | - | - |
| b26 | shed | Door_HouseAddon_Shed_E_L_EXT_COV_01 | 10950 | 11643.1 | -74 | W | 1.9 x 0.1 (0.2 m2) | - | no | ? | - |
| b27 | shed | Shed_01 | 10850.7 | 11687.3 | 136 | SE | 3.6 x 2.7 (9.7 m2) | 1 | yes | 1 | - |
| b28 | farm | Barn_E_02 | 10970.9 | 11657.9 | -169 | S | 9.5 x 8.5 (80.8 m2) | 0 | unknown | 4 | - |
| b29 | shed | Shed_02_big_V2 | 10923.6 | 11635.1 | 23 | NE | 7 x 3.7 (25.9 m2) | 2 | yes | 1 | - |
| b30 | shed | Door_HouseAddon_Shed_E_L_EXT_COV_01 | 10975.2 | 11661.2 | -169 | S | 1.9 x 0.1 (0.2 m2) | - | no | ? | - |
| b31 | shed | Door_HouseAddon_Shed_E_L_EXT_COV_01 | 10846.5 | 11715.1 | -142 | SW | 1.9 x 0.1 (0.2 m2) | - | no | ? | - |
| b32 | shed | Door_HouseAddon_Shed_E_R_EXT_COV_02 | 10971.5 | 11653.8 | 11 | N | 1.6 x 0.1 (0.2 m2) | - | no | ? | - |
| b33 | shed | Door_HouseAddon_Shed_E_R_EXT_COV_01 | 10843.8 | 11717.2 | 38 | NE | 1.7 x 0.1 (0.2 m2) | - | no | ? | - |
| b34 | shed | Door_HouseAddon_Shed_E_R_EXT_COV_02 | 10850.5 | 11672.7 | -43 | NW | 1.6 x 0.1 (0.2 m2) | - | no | ? | - |
| b35 | shed | HouseAddon_Shed_E_01 | 10842.8 | 11712.9 | -142 | SW | 4.9 x 8.5 (41.7 m2) | 0 | unknown | 3 | - |
| b36 | shed | Door_HouseAddon_Shed_E_L_EXT_COV_01 | 10846.6 | 11680 | 137 | SE | 1.9 x 0.1 (0.2 m2) | - | no | ? | - |
| b37 | farm | Barn_E_02 | 10846.8 | 11674.6 | 137 | SE | 9.5 x 8.5 (80.8 m2) | 0 | unknown | 4 | - |
| b38 | shed | Door_HouseAddon_Shed_E_R_EXT_COV_02 | 10839.8 | 11710.2 | 38 | NE | 1.6 x 0.1 (0.2 m2) | - | no | ? | - |
| b39 | shed | Door_HouseAddon_Shed_E_R_EXT_COV_01 | 10844.1 | 11677.6 | -43 | NW | 1.7 x 0.1 (0.2 m2) | - | no | ? | - |
| b40 | shed | Door_HouseAddon_Shed_E_R_EXT_COV_02 | 10843.1 | 11676.7 | 137 | SE | 1.6 x 0.1 (0.2 m2) | - | no | ? | - |
| b41 | farm-small | Henhouse_01 | 10970 | 11641 | -73 | W | 3.3 x 1.2 (4 m2) | - | no | - | - |
| b42 | farm | Barn_E_01 | 10835.3 | 11718.6 | 38 | NE | 15.1 x 10.8 (163.1 m2) | 0 | unknown | 4 | - |
| b43 | farm-small | Henhouse_01 | 10957.3 | 11786.1 | 47 | NE | 3.3 x 1.2 (4 m2) | - | no | - | - |
| b44 | farm-small | Greenhouse_01 | 10824.6 | 11695.4 | -139 | SW | 3.8 x 4.2 (16 m2) | 1 | yes | 1 | - |
| b45 | garage | Workshop_01_Side | 10959.4 | 11797.7 | -134 | SW | 5.4 x 5.8 (31.3 m2) | 1 | yes | 1 | - |
| b46 | garage | Workshop_01_Garage | 10954.9 | 11802.4 | -134 | SW | 8.3 x 5.8 (48.1 m2) | 1 | yes | 3 | - |
| b47 | chapel | Chapel_01_base | 10908.1 | 11812.3 | -139 | SW | 4.7 x 4.7 (22.1 m2) | 1 | yes | 1 | - |
| b48 | shed | Door_HouseAddon_Shed_E_R_EXT_COV_02 | 10843.5 | 11791.6 | 21 | N | 1.6 x 0.1 (0.2 m2) | - | no | ? | - |
| b49 | shed | Door_HouseAddon_Shed_E_R_EXT_COV_01 | 10842.2 | 11792 | -159 | S | 1.7 x 0.1 (0.2 m2) | - | no | ? | - |
| b50 | farmhouse | FarmHouse_E_1L01 | 10811 | 11662.8 | 132 | SE | 16.2 x 21.2 (343.4 m2) | 2 | yes | - | - |
| b51 | farm | Barn_E_02 | 10843.8 | 11795.8 | 21 | N | 9.5 x 8.5 (80.8 m2) | 0 | unknown | 4 | - |
| b52 | shed | Door_HouseAddon_Shed_E_L_EXT_COV_01 | 10839 | 11793.3 | 21 | N | 1.9 x 0.1 (0.2 m2) | - | no | ? | - |
| b53 | shed | Shed_02_square | 11028.2 | 11752.5 | 41 | NE | 4.4 x 3.7 (16.3 m2) | 2 | yes | 1 | - |
| b54 | shed | Door_HouseAddon_Shed_E_R_EXT_COV_02 | 10844 | 11799.9 | -159 | S | 1.6 x 0.1 (0.2 m2) | - | no | ? | - |
| b55 | farm | Hayloft_E_01_wood | 10999.6 | 11811.7 | -54 | NW | 24.9 x 18.7 (465.6 m2) | 2 | yes | ? | - |
| b56 | garage | Workshop_01_Main | 10977.4 | 11834.7 | -49 | NW | 12.2 x 7.6 (92.7 m2) | 1 | yes | 3 | - |
| b57 | garage | Workshop_01_Main | 10985.4 | 11840.4 | 41 | NE | 12.2 x 7.6 (92.7 m2) | 1 | yes | 2 | - |
| b58 | garage | Workshop_02 | 10778 | 11811.1 | -93 | W | 8.9 x 15.5 (138 m2) | 1 | yes | 1 | - |

Footprint: `catalog` and `measure` are the model's own extents turned by the yaw; `world-bounds` is the engine's axis-aligned box. Yaw is Enfusion's (0 faces +z north, 90 faces +x east). Interior `yes` means door entities and a walkable floor (a heuristic, not walked); `unknown` means door entities but no walkable floor. Entrances are the doors on the outline; `?` means the building was not found in the engine dump. Furniture is the count of furnishing props inside the footprint where the place file has it.

## Notable props

| Kind | Vanilla prefab | x | z | Distance |
| --- | --- | --- | --- | --- |
| bench | BenchStreet_01_yellow_red | 10902.8 | 11702.3 | 16.4 m |
| notice-board | MessageBoard_01_filled_V4 | 10889.2 | 11713.8 | 30.5 m |
| bench | BenchStreet_01_green | 10915.8 | 11669.4 | 36.9 m |
| bench | BenchStreet_02 | 10933.4 | 11742.8 | 39.4 m |
| phone-booth | PhoneBooth_E_01 | 10882.6 | 11722.5 | 39.6 m |
| bench | BenchStreet_02 | 10932.1 | 11744.4 | 40.5 m |
| pier-or-dock | Pier_02 | 10961.8 | 11698.4 | 43.8 m |
| pier-or-dock | Pier_01 | 10964 | 11706.3 | 45.3 m |
| well | Well_02_blue | 10963.5 | 11714.8 | 45.6 m |
| pier-or-dock | Pier_02 | 10965.5 | 11701.7 | 47 m |
| bench | BenchStreet_01_green | 10930 | 11654.7 | 52.7 m |
| well | Well_02_blue | 10933 | 11757.2 | 53 m |
| well | Well_02_blue | 10899.8 | 11656.2 | 53.5 m |
| bench | BenchStreet_01_red | 10955 | 11655.9 | 62 m |
| bench | BenchStreet_01_red | 10954.3 | 11653.9 | 63.3 m |
| well | Well_02_blue | 10933.1 | 11641.6 | 66.2 m |
| pier-or-dock | Pier_01 | 10856.3 | 11732.5 | 67.7 m |
| well | Well_02_red | 10835 | 11710.6 | 83.8 m |
| shrine | CalvarySmall_02 | 10868 | 11776.5 | 86.7 m |
| bench | BenchStreet_02 | 10900.3 | 11798 | 93.6 m |
| well | Well_02_blue | 10917.1 | 11804.6 | 98.4 m |

Counted, not listed: 5 street-lamp.

## Free plots

| Id | x | z | Size (m) | Area (m2) | Ground (m) | Nearest road | Nearest building | From centre |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| p1 | 10916.7 | 11557.2 | 80 x 94 | 7520 | 20 to 27.5 | E-W road r05 67.2 m | b29 shed 75.4 m | 149 m |
| p2 | 10779.7 | 11711.2 | 38 x 146 | 5548 | 16.7 to 21.2 | NE-SW road r10 33.7 m | b44 farm-small 45.1 m | 139.1 m |
| p3 | 10979.7 | 11754.2 | 74 x 56 | 4144 | 21.2 to 24.6 | NE-SW road r04 49.7 m | b13 farm-small 31.3 m | 77.6 m |
| p4 | 10931.7 | 11875.2 | 78 x 50 | 3900 | 24 to 27.4 | NW-SE road r03 47 m | b56 garage 57.3 m | 169.5 m |
| p5 | 11012.7 | 11624.2 | 72 x 44 | 3168 | 26.4 to 32.4 | NW-SE road r01 39.1 m | b41 farm-small 45.4 m | 124.7 m |
| p6 | 10838.7 | 11843.2 | 60 x 50 | 3000 | 17.2 to 25 | NW-SE road r03 42.3 m | b51 farm 41.8 m | 158.6 m |
| p7 | 11036.7 | 11817.2 | 44 x 66 | 2904 | 21.1 to 23.9 | NE-SW road r04 39.5 m | b55 farm 22.2 m | 162 m |
| p8 | 10996.7 | 11559.2 | 72 x 38 | 2736 | 26.2 to 33.8 | E-W road r05 23.8 m | b41 farm-small 85.1 m | 166.4 m |

plots are open rectangles at least 10 m on the short side, kept 2.5 m off buildings, 4.5 m off a road's centre line, 2 m off a tree, on ground under 12 degrees; axis aligned, not the best use of the land

## Limits of this dossier

- buildings (types, footprints, floors, interiors) are read from the Everon catalog, docs/everon/catalog-buildings.json; 37 of 58 matched an entity of the engine dump, which adds the door positions, and the other 21 have no entrances listed
- 16 quay, pier and waterworks pieces are counted, not listed (the enterable ones, such as a boathouse, are listed as buildings)
- picture `interior b47` missing: look --interior returned no pictures (exit 3)

## Prefab references

Every distinct building prefab, as the world file refers to it.

| Prefab | Type | Count |
| --- | --- | --- |
| `{EDBC0E94793BA9F1}Prefabs/Structures/Houses/Village/House_Village_E_1I01/House_Village_E_1I01.et` | house | 2 |
| `{366759CF520BC4CA}Prefabs/Structures/Houses/Village/House_Village_E_1I03/Furniture/House_Village_E_1I03_Furniture.et` | house | 1 |
| `{87D032F62D9FF82F}Prefabs/Structures/Houses/Farm/FarmHouse_E_1L01/FarmHouse_E_1L01_Green.et` | farmhouse | 1 |
| `{6FA58B435F69B179}Prefabs/Structures/Houses/Shed/Shed_02/Shed_02_big_V1.et` | shed | 1 |
| `{D61A7F2891D457C6}Prefabs/Structures/Houses/Shed/Shed_02/Shed_02_square.et` | shed | 2 |
| `{5CADC96916FF1CC4}Prefabs/Structures/Houses/Villa/Villa_E_2I01/Villa_E_2I01.et` | villa | 1 |
| `{678574044F58E1CA}Prefabs/Structures/Houses/Village/House_Mountain_E_1I01/House_Mountain_E_1I01_short.et` | house | 1 |
| `{8590602F727399F4}Prefabs/Structures/Houses/Shed/Shed_02/Shed_02_small.et` | shed | 1 |
| `{8597237EA3C59701}Prefabs/Structures/Houses/Shed/Shed_03/Shed_03.et` | shed | 1 |
| `{448D2BD96AA205E4}Prefabs/Structures/Houses/Village/HouseAddon_Garage_E_01/HouseAddon_Garage_E_01.et` | garage | 2 |
| `{24BA2E136E8815C2}Prefabs/Structures/Houses/Shed/Shed_02/Shed_02_line.et` | shed | 1 |
| `{3299E6F34CE40185}Prefabs/Structures/Agriculture/Greenhouse/Greenhouse_01/Greenhouse_01.et` | farm-small | 2 |
| `{E005876522A8CE1D}Prefabs/Structures/Agriculture/Henhouse/Henhouse_01/Henhouse_01.et` | farm-small | 5 |
| `{AAF978B0E605529F}Prefabs/Structures/Houses/Village/House_Village_E_1L01/Furniture/House_Village_E_1L01_Furniture.et` | house | 1 |
| `{4B531C06224FA250}Prefabs/Structures/BuildingParts/Doors/Door_HouseAddon_Shed_E_R_EXT_COV_02.et` | shed | 8 |
| `{99F6E8E52B71B137}Prefabs/Structures/Agriculture/Barn/Barn_E_01/Barn_E_01.et` | farm | 2 |
| `{B2172573ED15AA82}Prefabs/Structures/Houses/Village/House_Village_E_1L03/House_Village_E_1L03t.et` | house | 1 |
| `{325991D9993FA95B}Prefabs/Structures/Houses/Village/HouseAddon_Shed_E_01/HouseAddon_Shed_E_01.et` | shed | 2 |
| `{270728E69E8B2D7E}Prefabs/Structures/BuildingParts/Doors/Door_HouseAddon_Shed_E_R_EXT_COV_01.et` | shed | 5 |
| `{9D6C69116A1DE3B0}Prefabs/Structures/BuildingParts/Doors/Door_HouseAddon_Shed_E_L_EXT_COV_01.et` | shed | 5 |
| `{F08D8E78433D713A}Prefabs/Structures/Houses/Shed/Shed_01/Shed_01.et` | shed | 1 |
| `{F5A2DC0597B53E19}Prefabs/Structures/Agriculture/Barn/Barn_E_02/Barn_E_02.et` | farm | 3 |
| `{03F1BFA3E3AD3E57}Prefabs/Structures/Houses/Shed/Shed_02/Shed_02_big_V2.et` | shed | 1 |
| `{F9F2F6D2BD65B719}Prefabs/Structures/Industrial/Houses/Workshop_01/Workshop_01_Side.et` | garage | 1 |
| `{5F00FD9BDAD8C1A5}Prefabs/Structures/Industrial/Houses/Workshop_01/Workshop_01_Garage.et` | garage | 1 |
| `{0E9DBC9B70C345F3}Prefabs/Structures/Cultural/Chapels/Chapel_01/Chapel_01_base.et` | chapel | 1 |
| `{CD370ECB385DE67A}Prefabs/Structures/Houses/Farm/FarmHouse_E_1L01/FarmHouse_E_1L01.et` | farmhouse | 1 |
| `{0C55DFF2B0385FFE}Prefabs/Structures/Agriculture/Hayloft/Hayloft_E_01/Hayloft_E_01_wood.et` | farm | 1 |
| `{CFF7F6F7042AFFEF}Prefabs/Structures/Industrial/Houses/Workshop_01/Workshop_01_Main.et` | garage | 2 |
| `{4DC0293EF161C898}Prefabs/Structures/Industrial/Houses/Workshop_02/Workshop_02.et` | garage | 1 |

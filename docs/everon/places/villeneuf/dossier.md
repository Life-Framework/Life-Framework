# Villeneuve: location dossier

Generated 2026-12-04 by `tools\cli scout`. Do not edit by hand; run `tools\cli scout "Villeneuve"` to refresh. The machine-readable twin is `dossier.json`.

- **Place:** Villeneuve (other), from the map's own label
- **Centre:** x 2838.686, z 6339.803, ground 86.345 m; **radius** 120 m
- **World:** Worlds/CoreOnEveron/CoreOnEveron.ent, Arma Reforger build 26639613 (installed 2026-11-27)
- **Other labels nearby:** Guillaume's Dip (aquatic, 163 m NE); NEW WOOD (natural, 667 m E)

## At a glance

41 buildings (11 homes, 1 civic, 0 ruins), 28 enterable (a door entity below them), 57 entrances from outside among 132 door entities; 18 road(s), 11 junction(s); 32 notable props; 1638 trees, bushes and other generated vegetation; 8 free plot(s).

| Type | Count |
| --- | --- |
| shed | 17 |
| house | 11 |
| garage | 6 |
| farm-small | 3 |
| chapel | 1 |
| kiosk | 1 |
| farm | 1 |
| industrial | 1 |

## Overview

![from above, north up](img/overview-top.jpg)

![from above, north up, the mapped buildings labelled](img/overview-top-labelled.jpg)

![wide, from the south](img/overview-wide.jpg)

![from the west](img/overview-ob270.jpg)

![from the north](img/overview-ob000.jpg)

![from the east](img/overview-ob090.jpg)

## Terrain

- ground 77.5 to 100.5 m (23 m of relief) within 120 m; mean 86.9 m
- 33% of the ground is under 3 degrees, 45% 3 to 8, 5% over 15
- overall the ground falls 4.2 degrees toward the NW
- steepest ground 29.3 degrees at 2843.7, 6244.8

## Water

| Id | Name | Kind | Centre x | Centre z | Area (m2) | Surface y (m) | From centre |
| --- | --- | --- | --- | --- | --- | --- | --- |
| w1 | Lake_Villeneuve | pond | 2954.2 | 6456.5 | 1253 | 76.6 | 164.2 m |

Shore points (dry ground a step from the outline, facing the water):

| Water | x | z | Ground y (m) | Faces | Yaw | From centre |
| --- | --- | --- | --- | --- | --- | --- |
| w1 | 2932.4 | 6450.7 | 77.7 | E | 75 | 145.2 m |
| w1 | 2956.1 | 6436.3 | 77.1 | N | 355 | 151.9 m |

lakes and ponds are the closed outlines of the dump's water shapes (the sea probe cannot see them); the grid, the terrain share and the free plots count the cells inside them as water. Shore points are dry ground 2.5 m outside an outline, not checked against trees or props

## Roads and junctions

**Main street:** NE-SW road r04, 11 buildings within 25 m of it; its busiest stretch is at x 2844.6, z 6426.4.

![NE-SW road r04 (NE-SW), looking along it](img/main-street-wide.jpg)

![from the east](img/main-street-ob090.jpg)

| Id | Road | Length in radius (m) | Points |
| --- | --- | --- | --- |
| r02 | NW-SE road r02 | 64.2 | 5 |
| r04 | NE-SW road r04 | 262.8 | 5 |
| r05 | N-S road r05 | 16 | 3 |
| r07 | E-W road r07 | 34.2 | 14 |
| r08 | NE-SW road r08 | 13.6 | 3 |
| r09 | NW-SE road r09 | 16.5 | 6 |
| r10 | E-W road r10 | 92.9 | 5 |
| r11 | E-W road r11 | 155.3 | 9 |
| r12 | NW-SE road r12 | 44.5 | 4 |
| r14 | NW-SE road r14 | 31.6 | 3 |
| r15 | E-W road r15 | 39.5 | 6 |
| r16 | NW-SE road r16 | 13.6 | 5 |
| r17 | NW-SE road r17 | 13.5 | 5 |
| r18 | E-W road r18 | 14.6 | 3 |
| r19 | E-W road r19 | 119.5 | 8 |
| r20 | NW-SE road r20 | 58.3 | 3 |
| r21 | N-S road r21 | 62.6 | 29 |
| r22 | N-S road r22 | 53.1 | 6 |

| x | z | Kind | Arms | Roads |
| --- | --- | --- | --- | --- |
| 2863.7 | 6435.6 | crossroads | 4 | r07, r04, r14 |
| 2938.9 | 6317.6 | t-junction | 3 | r11, r02 |
| 2836.4 | 6418.2 | t-junction | 3 | r15, r04 |
| 2730.8 | 6360.4 | t-junction | 3 | r04, r19 |
| 2795.4 | 6396.8 | t-junction | 3 | r04, r20 |
| 2859.3 | 6274.7 | t-junction | 3 | r21, r11 |
| 2903.5 | 6338.8 | bend-or-join | 2 | r02, r10 |
| 2822.2 | 6353.2 | bend-or-join | 2 | r10, r20 |
| 2802.1 | 6263.1 | bend-or-join | 2 | r11, r22 |
| 2759.5 | 6353.7 | bend-or-join | 2 | r16, r17 |
| 2768.1 | 6343.1 | bend-or-join | 2 | r17, r16 |

## Civic candidates

Public-facing buildings a town plan would use (church, chapel, government, police, fire, pub, shop, fuel station, hotel, recreation), nearest first. Each links its pictures.

| Id | Type | Vanilla prefab | Distance | Footprint | Floors | Interior | Entrances |
| --- | --- | --- | --- | --- | --- | --- | --- |
| b01 | chapel | Chapel_01_base | 16.8 m W | 4.7 x 4.7 m (22.1 m2) | 1 | yes | front/NE |

### b01 chapel: Chapel_01_base

`{0E9DBC9B70C345F3}Prefabs/Structures/Cultural/Chapels/Chapel_01/Chapel_01_base.et` at x 2823.1, z 6333.5, facing E; footprint 4.7 x 4.7 m; interior yes (catalog: 1 door entity and a walkable floor (1 floor)).

![chapel, from the front](img/civic-b01-wide.jpg)

![chapel, from the east](img/civic-b01-ob090.jpg)

## All buildings

| Id | Type | Vanilla prefab | x | z | Yaw | Facing | Footprint (m) | Floors | Interior | Entrances | Furniture |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| b01 | chapel | Chapel_01_base | 2823.1 | 6333.5 | 78 | E | 4.7 x 4.7 (22.1 m2) | 1 | yes | 1 | - |
| b02 | house | House_Village_E_1I05s | 2859.7 | 6322.1 | 168 | S | 26.7 x 11.2 (299 m2) | 2 | yes | 4 | - |
| b03 | shed | Shed_01 | 2831.1 | 6312.1 | 78 | E | 3.6 x 2.7 (9.7 m2) | 1 | yes | 1 | - |
| b04 | kiosk | NewspaperBooth_E_01_redyellow | 2847.2 | 6370.2 | -105 | W | 4.1 x 5 (20.5 m2) | 2 | yes | 1 | - |
| b05 | shed | Shed_02_line | 2840.1 | 6374.7 | -14 | N | 6.6 x 2.8 (18.5 m2) | 1 | yes | 1 | - |
| b06 | house | House_Village_E_1L03t | 2815 | 6311.7 | 168 | S | 25.9 x 25.6 (663 m2) | 2 | yes | - | - |
| b07 | farm-small | Henhouse_01 | 2852.2 | 6302.1 | 74 | E | 3.3 x 1.2 (4 m2) | - | no | - | - |
| b08 | house | House_Village_E_1L02t | 2868.8 | 6371.6 | -12 | N | 20.6 x 25.6 (527.4 m2) | 2 | yes | 1 | - |
| b09 | farm-small | Henhouse_01 | 2845.8 | 6295.4 | -103 | W | 3.3 x 1.2 (4 m2) | - | no | - | - |
| b10 | house | House_Village_E_1I08t | 2881.4 | 6325.3 | -1 | N | 18.9 x 10.2 (192.8 m2) | 3 | yes | 5 | - |
| b11 | garage | Workshop_01_Garage | 2868.9 | 6302.6 | -99 | W | 8.3 x 5.8 (48.1 m2) | 1 | yes | 3 | - |
| b12 | shed | Shed_02_line | 2878.7 | 6308.2 | -5 | N | 6.6 x 2.8 (18.5 m2) | 1 | yes | 1 | - |
| b13 | garage | Workshop_01_Main | 2823.3 | 6289.4 | 168 | S | 12.2 x 7.6 (92.7 m2) | 1 | yes | 2 | - |
| b14 | farm | Barn_E_01 | 2784.5 | 6346.7 | -23 | NW | 15.1 x 10.8 (163.1 m2) | 0 | unknown | 4 | - |
| b15 | house | House_Wooden_E_1I01 | 2826.5 | 6397.3 | 152 | SE | 13.5 x 7.1 (95.9 m2) | 2 | yes | 1 | - |
| b16 | house | House_Village_E_1I04sr_green | 2888.5 | 6374.5 | 174 | S | 21.1 x 11.1 (234.2 m2) | 2 | yes | 7 | - |
| b17 | garage | Garage_E_01 | 2860.2 | 6398.4 | 169 | S | 4.9 x 9.9 (48.5 m2) | 2 | yes | 2 | - |
| b18 | shed | Shed_03 | 2877.3 | 6389.1 | -102 | W | 7.8 x 4.4 (34.5 m2) | 0 | no | - | - |
| b19 | shed | Shed_01 | 2877.5 | 6397.8 | 80 | E | 3.6 x 2.7 (9.7 m2) | 1 | yes | 1 | - |
| b20 | shed | HouseAddon_Workshop_E_01 | 2912.3 | 6357.5 | -56 | NW | 8.1 x 7 (56.7 m2) | 1 | yes | 2 | - |
| b21 | house | House_Mountain_E_1I01_short | 2757.6 | 6358.7 | 51 | NE | 17.5 x 11.6 (203 m2) | 2 | yes | - | - |
| b22 | house | House_Village_E_1I02_Furniture | 2917.1 | 6305.5 | -144 | SW | 11 x 20.5 (225.5 m2) | 2 | yes | ? | - |
| b23 | shed | Door_HouseAddon_Shed_E_R_EXT_COV_02 | 2876.1 | 6418.3 | 75 | E | 1.6 x 0.1 (0.2 m2) | - | no | ? | - |
| b24 | shed | Door_HouseAddon_Shed_E_R_EXT_COV_01 | 2875.7 | 6419.6 | -105 | W | 1.7 x 0.1 (0.2 m2) | - | no | ? | - |
| b25 | house | House_Village_E_1I03_Furniture | 2926.4 | 6348.6 | 125 | SE | 15.3 x 25.5 (390.2 m2) | 2 | yes | ? | - |
| b26 | shed | HouseAddon_Shed_E_01 | 2880.1 | 6418.7 | -105 | W | 4.9 x 8.5 (41.7 m2) | 0 | unknown | 3 | - |
| b27 | industrial | PortableCabin_E_01_beige | 2805.3 | 6257 | -10 | N | 3.8 x 6.4 (24.3 m2) | 2 | yes | 1 | - |
| b28 | house | House_Village_E_1I02_Furniture | 2796 | 6419.1 | 58 | NE | 11 x 20.5 (225.5 m2) | 2 | yes | ? | - |
| b29 | shed | Door_HouseAddon_Shed_E_L_EXT_COV_01 | 2874.8 | 6422.9 | 75 | E | 1.9 x 0.1 (0.2 m2) | - | no | ? | - |
| b30 | shed | Door_HouseAddon_Shed_E_L_EXT_COV_01 | 2884.4 | 6418.3 | -105 | W | 1.9 x 0.1 (0.2 m2) | - | no | ? | - |
| b31 | shed | HouseAddon_Shed_E_01 | 2879.1 | 6422.5 | 75 | E | 4.9 x 8.5 (41.7 m2) | 0 | unknown | 3 | - |
| b32 | shed | Door_HouseAddon_Shed_E_R_EXT_COV_01 | 2883.5 | 6421.6 | 75 | E | 1.7 x 0.1 (0.2 m2) | - | no | ? | - |
| b33 | shed | Door_HouseAddon_Shed_E_R_EXT_COV_02 | 2883.1 | 6422.9 | -105 | W | 1.6 x 0.1 (0.2 m2) | - | no | ? | - |
| b34 | house | House_Village_E_1I01 | 2836.4 | 6438 | -121 | SW | 9.9 x 12.5 (123.8 m2) | 2 | yes | 2 | - |
| b35 | garage | Workshop_01_Garage | 2805.2 | 6436 | 59 | NE | 8.3 x 5.8 (48.1 m2) | 1 | yes | 3 | - |
| b36 | shed | Shed_02_square | 2771.5 | 6417.4 | 57 | NE | 4.4 x 3.7 (16.3 m2) | 2 | yes | 1 | - |
| b37 | garage | Workshop_01_Main | 2937.6 | 6369.5 | -120 | SW | 12.2 x 7.6 (92.7 m2) | 1 | yes | 3 | - |
| b38 | farm-small | Henhouse_01 | 2784.7 | 6435.3 | 56 | NE | 3.3 x 1.2 (4 m2) | - | no | - | - |
| b39 | garage | Workshop_01_Side | 2944.6 | 6369.8 | 150 | SE | 5.4 x 5.8 (31.3 m2) | 1 | yes | 1 | - |
| b40 | shed | Shed_01 | 2950.7 | 6363 | -122 | SW | 3.6 x 2.7 (9.7 m2) | 1 | yes | 1 | - |
| b41 | shed | Shed_02_big_V1 | 2841.2 | 6455 | -136 | SW | 6.5 x 3.7 (24.1 m2) | 2 | yes | 2 | - |

Footprint: `catalog` and `measure` are the model's own extents turned by the yaw; `world-bounds` is the engine's axis-aligned box. Yaw is Enfusion's (0 faces +z north, 90 faces +x east). Interior `yes` means door entities and a walkable floor (a heuristic, not walked); `unknown` means door entities but no walkable floor. Entrances are the doors on the outline; `?` means the building was not found in the engine dump. Furniture is the count of furnishing props inside the footprint where the place file has it.

## Notable props

| Kind | Vanilla prefab | x | z | Distance |
| --- | --- | --- | --- | --- |
| phone-booth | PhoneBooth_E_01 | 2845.5 | 6353.1 | 14.9 m |
| mailbox | Mailbox_02 | 2848.8 | 6353.8 | 17.2 m |
| mailbox | Mailbox_02 | 2849.2 | 6353.8 | 17.5 m |
| notice-board | MessageBoard_01_filled_V2 | 2850.8 | 6354.2 | 18.8 m |
| fountain | Fountain_01 | 2860.5 | 6345.6 | 22.6 m |
| bench | BenchStreet_01_green | 2860.4 | 6316.6 | 31.7 m |
| shrine | CalvarySmall_01 | 2874.4 | 6347.5 | 36.5 m |
| bench | BenchStreet_01_red | 2869.3 | 6366.3 | 40.4 m |
| bench | BenchStreet_01_green | 2809.4 | 6294 | 54.4 m |
| well | Well_02_blue | 2842.6 | 6394.6 | 55 m |
| bench | BenchStreet_01_green | 2867.2 | 6386.9 | 55 m |
| bench | BenchStreet_01_green | 2811.3 | 6291.4 | 55.7 m |
| well | Well_02_blue | 2888.8 | 6313.3 | 56.7 m |
| well | Well_02_blue | 2894 | 6322.2 | 58 m |
| shrine | BelfrySmall_01 | 2787.3 | 6386.4 | 69.4 m |
| bench | BenchStreet_01_green | 2771.1 | 6359.4 | 70.4 m |
| well | Well_02_blue | 2768.5 | 6349.9 | 71 m |
| well | Well_02_blue | 2876.8 | 6403.9 | 74.5 m |
| bench | BenchStreet_01_yellow_red | 2914.2 | 6315.6 | 79.3 m |
| bench | BenchStreet_01_yellow_red | 2915.6 | 6316.5 | 80.4 m |
| bus-shelter | SignBusStop_01 | 2849.5 | 6433.9 | 94.7 m |
| bench | BenchStreet_01_green | 2821.2 | 6435 | 96.8 m |
| bus-shelter | BusShed_E_01_blue | 2851.8 | 6438 | 99.1 m |
| bench | BenchStreet_02 | 2933.4 | 6374.5 | 100.9 m |
| well | Well_02_blue | 2762.2 | 6432.1 | 119.8 m |

Counted, not listed: 7 street-lamp.

## Free plots

| Id | x | z | Size (m) | Area (m2) | Ground (m) | Nearest road | Nearest building | From centre |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| p1 | 2764.7 | 6290.8 | 44 x 50 | 2200 | 84 to 88 | N-S road r22 30.5 m | b06 house 40.6 m | 88.8 m |
| p2 | 2914.7 | 6391.8 | 24 x 52 | 1248 | 85.2 to 87.9 | N-S road r05 23.3 m | b16 house 19.5 m | 92.1 m |
| p3 | 2894.7 | 6255.8 | 36 x 24 | 864 | 96.2 to 100.6 | E-W road r11 24.3 m | b22 house 43.5 m | 101 m |
| p4 | 2758.7 | 6401.8 | 32 x 24 | 768 | 78.1 to 82.6 | NE-SW road r04 21 m | b36 shed 17.8 m | 101.2 m |
| p5 | 2733.7 | 6317.8 | 14 x 48 | 672 | 80.7 to 84.2 | NE-SW road r04 26.8 m | b21 house 39.3 m | 107.3 m |
| p6 | 2780.7 | 6253.8 | 32 x 20 | 640 | 86 to 89.5 | N-S road r22 23.1 m | b27 industrial 22.9 m | 103.7 m |
| p7 | 2787.7 | 6369.8 | 26 x 24 | 624 | 81.4 to 83.4 | NE-SW road r04 20.4 m | b14 farm 15.3 m | 59.2 m |
| p8 | 2865.7 | 6234.8 | 38 x 14 | 532 | 96.8 to 97.6 | E-W road r11 40 m | b27 industrial 61.1 m | 108.4 m |

plots are open rectangles at least 10 m on the short side, kept 2.5 m off buildings, 4.5 m off a road's centre line, 2 m off a tree, on ground under 12 degrees; axis aligned, not the best use of the land

## Limits of this dossier

- buildings (types, footprints, floors, interiors) are read from the Everon catalog, docs/everon/catalog-buildings.json; 32 of 41 matched an entity of the engine dump, which adds the door positions, and the other 9 have no entrances listed
- 14 quay, pier and waterworks pieces are counted, not listed
- picture `interior b01` missing: look --interior returned no pictures (exit 3)

## Prefab references

Every distinct building prefab, as the world file refers to it.

| Prefab | Type | Count |
| --- | --- | --- |
| `{0E9DBC9B70C345F3}Prefabs/Structures/Cultural/Chapels/Chapel_01/Chapel_01_base.et` | chapel | 1 |
| `{60333F74EE12B52F}Prefabs/Structures/Houses/Village/House_Village_E_1I05/House_Village_E_1I05s.et` | house | 1 |
| `{F08D8E78433D713A}Prefabs/Structures/Houses/Shed/Shed_01/Shed_01.et` | shed | 3 |
| `{DA33ED8E94FD68DF}Prefabs/Structures/Commercial/Booth/NewspaperBooth_E_01/NewspaperBooth_E_01_redyellow.et` | kiosk | 1 |
| `{24BA2E136E8815C2}Prefabs/Structures/Houses/Shed/Shed_02/Shed_02_line.et` | shed | 2 |
| `{B2172573ED15AA82}Prefabs/Structures/Houses/Village/House_Village_E_1L03/House_Village_E_1L03t.et` | house | 1 |
| `{E005876522A8CE1D}Prefabs/Structures/Agriculture/Henhouse/Henhouse_01/Henhouse_01.et` | farm-small | 3 |
| `{DE43119351D125AC}Prefabs/Structures/Houses/Village/House_Village_E_1L02/House_Village_E_1L02t.et` | house | 1 |
| `{D424A3CD07F7A6F0}Prefabs/Structures/Houses/Village/House_Village_E_1I08/House_Village_E_1I08t.et` | house | 1 |
| `{5F00FD9BDAD8C1A5}Prefabs/Structures/Industrial/Houses/Workshop_01/Workshop_01_Garage.et` | garage | 2 |
| `{CFF7F6F7042AFFEF}Prefabs/Structures/Industrial/Houses/Workshop_01/Workshop_01_Main.et` | garage | 2 |
| `{99F6E8E52B71B137}Prefabs/Structures/Agriculture/Barn/Barn_E_01/Barn_E_01.et` | farm | 1 |
| `{C212C8AC6001F002}Prefabs/Structures/Houses/Wooden/House_Wooden_E_1I01/House_Wooden_E_1I01.et` | house | 1 |
| `{5D91774D9139FF87}Prefabs/Structures/Houses/Village/House_Village_E_1I04/House_Village_E_1I04sr_green.et` | house | 1 |
| `{A548C1C5370D0734}Prefabs/Structures/Houses/Garage/Garage_E_01/Garage_E_01.et` | garage | 1 |
| `{8597237EA3C59701}Prefabs/Structures/Houses/Shed/Shed_03/Shed_03.et` | shed | 1 |
| `{DC1CA32A90006916}Prefabs/Structures/Houses/Village/HouseAddon_Workshop_E_01/HouseAddon_Workshop_E_01.et` | shed | 1 |
| `{678574044F58E1CA}Prefabs/Structures/Houses/Village/House_Mountain_E_1I01/House_Mountain_E_1I01_short.et` | house | 1 |
| `{1F0A3A2A077ED92F}Prefabs/Structures/Houses/Village/House_Village_E_1I02/Furniture/House_Village_E_1I02_Furniture.et` | house | 2 |
| `{4B531C06224FA250}Prefabs/Structures/BuildingParts/Doors/Door_HouseAddon_Shed_E_R_EXT_COV_02.et` | shed | 2 |
| `{270728E69E8B2D7E}Prefabs/Structures/BuildingParts/Doors/Door_HouseAddon_Shed_E_R_EXT_COV_01.et` | shed | 2 |
| `{366759CF520BC4CA}Prefabs/Structures/Houses/Village/House_Village_E_1I03/Furniture/House_Village_E_1I03_Furniture.et` | house | 1 |
| `{325991D9993FA95B}Prefabs/Structures/Houses/Village/HouseAddon_Shed_E_01/HouseAddon_Shed_E_01.et` | shed | 2 |
| `{E30E1250FD927736}Prefabs/Structures/Industrial/Houses/PortableCabin_E_01/PortableCabin_E_01_beige.et` | industrial | 1 |
| `{9D6C69116A1DE3B0}Prefabs/Structures/BuildingParts/Doors/Door_HouseAddon_Shed_E_L_EXT_COV_01.et` | shed | 2 |
| `{EDBC0E94793BA9F1}Prefabs/Structures/Houses/Village/House_Village_E_1I01/House_Village_E_1I01.et` | house | 1 |
| `{D61A7F2891D457C6}Prefabs/Structures/Houses/Shed/Shed_02/Shed_02_square.et` | shed | 1 |
| `{F9F2F6D2BD65B719}Prefabs/Structures/Industrial/Houses/Workshop_01/Workshop_01_Side.et` | garage | 1 |
| `{6FA58B435F69B179}Prefabs/Structures/Houses/Shed/Shed_02/Shed_02_big_V1.et` | shed | 1 |

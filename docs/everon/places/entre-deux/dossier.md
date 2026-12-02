# Entre-Deux: location dossier

Generated 2026-12-01 by `tools\cli scout`. Do not edit by hand; run `tools\cli scout "Entre-Deux" --radius 60` to refresh. The machine-readable twin is `dossier.json`.

- **Place:** Entre-Deux (other), from the map's own label
- **Centre:** x 5766.788, z 7035.573, ground 221.968 m; **radius** 60 m
- **World:** Worlds/CoreOnEveron/CoreOnEveron.ent, Arma Reforger build 26639613 (installed 2026-11-27)
- **Other labels nearby:** POACHER'S HILL (natural, 236 m N); farm (other, 633 m W)

## At a glance

24 buildings (6 homes, 1 civic, 0 ruins), 14 enterable (a door entity below them), 29 entrances from outside among 73 door entities; 8 road(s), 4 junction(s); 15 notable props; 676 trees, bushes and other generated vegetation; 1 free plot(s).

| Type | Count |
| --- | --- |
| shed | 13 |
| house | 6 |
| farm-small | 2 |
| farm | 1 |
| garage | 1 |
| chapel | 1 |

## Overview

![from above, north up](img/overview-top.jpg)

![wide, from the south](img/overview-wide.jpg)

![from the west](img/overview-ob270.jpg)

![from the north](img/overview-ob000.jpg)

![from the east](img/overview-ob090.jpg)

## Terrain

- ground 205.4 to 219.7 m (14.3 m of relief) within 60 m; mean 214.4 m
- 24% of the ground is under 3 degrees, 46% 3 to 8, 3% over 15
- overall the ground falls 5.4 degrees toward the S
- steepest ground 23.8 degrees at 5796.8, 6985.6

## Roads and junctions

**Main street:** N-S road r01, 13 buildings within 25 m of it; its busiest stretch is at x 5760.7, z 7031.6.

![N-S road r01 (N-S), looking along it](img/main-street-wide.jpg)

![from the east](img/main-street-ob090.jpg)

| Id | Road | Length in radius (m) | Points |
| --- | --- | --- | --- |
| r01 | N-S road r01 | 112.3 | 4 |
| r02 | E-W road r02 | 228.3 | 5 |
| r03 | E-W road r03 | 43.7 | 2 |
| r04 | N-S road r04 | 14.4 | 2 |
| r05 | N-S road r05 | 14.2 | 2 |
| r06 | N-S road r06 | 14.1 | 4 |
| r07 | NW-SE road r07 | 54.4 | 6 |
| r08 | N-S road r08 | 22.9 | 3 |

| x | z | Kind | Arms | Roads |
| --- | --- | --- | --- | --- |
| 5768.6 | 7063.9 | t-junction | 3 | r01, r02 |
| 5766.3 | 7000.5 | t-junction | 3 | r03, r01 |
| 5760.4 | 7024.3 | t-junction | 3 | r07, r01 |
| 5733.2 | 7071.4 | t-junction | 3 | r07, r02 |

## Civic candidates

Public-facing buildings a town plan would use (church, chapel, government, police, fire, pub, shop, fuel station, hotel, recreation), nearest first. Each links its pictures.

| Id | Type | Vanilla prefab | Distance | Footprint | Floors | Interior | Entrances |
| --- | --- | --- | --- | --- | --- | --- | --- |
| b16 | chapel | Chapel_01_yellow | 50.7 m NW | 4.7 x 4.7 m (22.1 m2) | 1 | yes | front/E |

### b16 chapel: Chapel_01_yellow

`{FC4C6642B6BF5564}Prefabs/Structures/Cultural/Chapels/Chapel_01/Chapel_01_yellow.et` at x 5747.4, z 7082.4, facing E; footprint 4.7 x 4.7 m; interior yes (catalog: 1 door entity and a walkable floor (1 floor)).

![chapel, from the front](img/civic-b16-wide.jpg)

![chapel, from the east](img/civic-b16-ob090.jpg)

![chapel, inside (looking 000 deg)](img/interior-b16-in000.jpg)

![chapel, inside (looking 090 deg)](img/interior-b16-in090.jpg)

![chapel, inside (looking 270 deg)](img/interior-b16-in270.jpg)

![chapel, inside (wide)](img/interior-b16-wide.jpg)

## All buildings

| Id | Type | Vanilla prefab | x | z | Yaw | Facing | Footprint (m) | Floors | Interior | Entrances | Furniture |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| b01 | shed | Door_HouseAddon_Shed_E_R_EXT_COV_01 | 5786.2 | 7031.7 | -78 | W | 1.7 x 0.1 (0.2 m2) | - | no | ? | - |
| b02 | shed | Door_HouseAddon_Shed_E_L_EXT_COV_01 | 5786.9 | 7035.1 | 102 | E | 1.9 x 0.1 (0.2 m2) | - | no | ? | - |
| b03 | shed | Door_HouseAddon_Shed_E_R_EXT_COV_02 | 5746.4 | 7029.3 | -101 | W | 1.6 x 0.1 (0.2 m2) | - | no | ? | - |
| b04 | shed | Door_HouseAddon_Shed_E_R_EXT_COV_01 | 5746.7 | 7028 | 79 | E | 1.7 x 0.1 (0.2 m2) | - | no | ? | - |
| b05 | shed | Door_HouseAddon_Shed_E_L_EXT_COV_01 | 5747.4 | 7024.6 | -101 | W | 1.9 x 0.1 (0.2 m2) | - | no | ? | - |
| b06 | shed | HouseAddon_Shed_E_01 | 5790.5 | 7032.7 | 102 | E | 4.9 x 8.5 (41.7 m2) | 0 | unknown | 3 | - |
| b07 | farm | Barn_E_02 | 5742.6 | 7027.3 | -101 | W | 9.5 x 8.5 (80.8 m2) | 0 | unknown | 4 | - |
| b08 | house | House_Village_E_1L03t | 5787.1 | 7019.3 | 103 | E | 25.9 x 25.6 (663 m2) | 2 | yes | - | - |
| b09 | shed | Door_HouseAddon_Shed_E_R_EXT_COV_02 | 5794.2 | 7031.2 | -78 | W | 1.6 x 0.1 (0.2 m2) | - | no | ? | - |
| b10 | shed | Door_HouseAddon_Shed_E_R_EXT_COV_02 | 5739.1 | 7025.2 | 79 | E | 1.6 x 0.1 (0.2 m2) | - | no | ? | - |
| b11 | house | House_Wooden_E_1I01 | 5739 | 7046.9 | -121 | SW | 13.5 x 7.1 (95.9 m2) | 2 | yes | 1 | - |
| b12 | house | House_Village_E_1I02_Furniture | 5742.5 | 7004.6 | 69 | E | 11 x 20.5 (225.5 m2) | 2 | yes | ? | - |
| b13 | farm-small | Greenhouse_01 | 5781.4 | 7072.7 | 113 | SE | 3.8 x 4.2 (16 m2) | 1 | yes | 1 | - |
| b14 | garage | Workshop_01_Garage | 5759.4 | 7081.6 | 18 | N | 8.3 x 5.8 (48.1 m2) | 1 | yes | 3 | - |
| b15 | shed | Shed_03_wide | 5728.9 | 7004 | 69 | E | 12.3 x 3.9 (48 m2) | 0 | no | - | - |
| b16 | chapel | Chapel_01_yellow | 5747.4 | 7082.4 | 110 | E | 4.7 x 4.7 (22.1 m2) | 1 | yes | 1 | - |
| b17 | shed | Shed_01 | 5717.3 | 7024.7 | -16 | N | 3.6 x 2.7 (9.7 m2) | 1 | yes | 1 | - |
| b18 | house | House_Village_E_1I04t_red | 5722.3 | 7061.3 | 12 | N | 20.1 x 11.1 (223.1 m2) | 2 | yes | 6 | - |
| b19 | shed | Shed_02_big_V1 | 5817.9 | 7027 | -79 | W | 6.5 x 3.7 (24.1 m2) | 2 | yes | 2 | - |
| b20 | farm-small | Greenhouse_01 | 5809.7 | 7002.9 | 12 | N | 3.8 x 4.2 (16 m2) | 1 | yes | 1 | - |
| b21 | shed | Shed_02_small | 5816.4 | 7058 | 22 | N | 3.5 x 2.6 (9.1 m2) | 1 | yes | 1 | - |
| b22 | shed | Shed_02_line | 5789.7 | 6982.6 | 178 | S | 6.6 x 2.8 (18.5 m2) | 1 | yes | 1 | - |
| b23 | house | House_Village_E_1L03t | 5795.1 | 7087.2 | 23 | NE | 25.9 x 25.6 (663 m2) | 2 | yes | - | - |
| b24 | house | House_Village_E_1I05s | 5771.9 | 7094.6 | -168 | S | 26.7 x 11.2 (299 m2) | 2 | yes | 4 | - |

Footprint: `catalog` and `measure` are the model's own extents turned by the yaw; `world-bounds` is the engine's axis-aligned box. Yaw is Enfusion's (0 faces +z north, 90 faces +x east). Interior `yes` means door entities and a walkable floor (a heuristic, not walked); `unknown` means door entities but no walkable floor. Entrances are the doors on the outline; `?` means the building was not found in the engine dump. Furniture is the count of furnishing props inside the footprint where the place file has it.

## Notable props

| Kind | Vanilla prefab | x | z | Distance |
| --- | --- | --- | --- | --- |
| shrine | CalvarySmall_01 | 5746.3 | 7035.2 | 20.5 m |
| bench | BenchStreet_01_green | 5731.3 | 7055.3 | 40.6 m |
| bench | BenchStreet_01_red | 5808.7 | 7021.9 | 44.1 m |
| mailbox | Mailbox_02 | 5746.3 | 7077 | 46.2 m |
| phone-booth | PhoneBooth_E_01 | 5745.4 | 7076.5 | 46.2 m |
| mailbox | Mailbox_02 | 5746.6 | 7077.3 | 46.4 m |
| bench | BenchStreet_01_red | 5724 | 7055.1 | 47.1 m |
| bench | BenchStreet_01_green | 5727.2 | 7008.6 | 47.9 m |
| bench | BenchStreet_01_red | 5722 | 7055.6 | 49.1 m |
| bench | BenchStreet_01_green | 5725.9 | 7006.6 | 50.1 m |
| bench | BenchStreet_01_green | 5812.8 | 7073.7 | 59.7 m |

Counted, not listed: 4 street-lamp.

## Free plots

| Id | x | z | Size (m) | Area (m2) | Ground (m) | Nearest road | Nearest building | From centre |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| p1 | 5718.8 | 7041.6 | 20 x 24 | 480 | 215.3 to 218.2 | NW-SE road r07 27.9 m | b18 house 14.3 m | 48.4 m |

plots are open rectangles at least 10 m on the short side, kept 2.5 m off buildings, 4.5 m off a road's centre line, 2 m off a tree, on ground under 12 degrees; axis aligned, not the best use of the land

## Interiors

![chapel, inside (looking 000 deg)](img/interior-b16-in000.jpg)

![chapel, inside (looking 090 deg)](img/interior-b16-in090.jpg)

![chapel, inside (looking 270 deg)](img/interior-b16-in270.jpg)

![chapel, inside (wide)](img/interior-b16-wide.jpg)

## Limits of this dossier

- buildings (types, footprints, floors, interiors) are read from the Everon catalog, docs/everon/catalog-buildings.json; 16 of 24 matched an entity of the engine dump, which adds the door positions, and the other 8 have no entrances listed

## Prefab references

Every distinct building prefab, as the world file refers to it.

| Prefab | Type | Count |
| --- | --- | --- |
| `{270728E69E8B2D7E}Prefabs/Structures/BuildingParts/Doors/Door_HouseAddon_Shed_E_R_EXT_COV_01.et` | shed | 2 |
| `{9D6C69116A1DE3B0}Prefabs/Structures/BuildingParts/Doors/Door_HouseAddon_Shed_E_L_EXT_COV_01.et` | shed | 2 |
| `{4B531C06224FA250}Prefabs/Structures/BuildingParts/Doors/Door_HouseAddon_Shed_E_R_EXT_COV_02.et` | shed | 3 |
| `{325991D9993FA95B}Prefabs/Structures/Houses/Village/HouseAddon_Shed_E_01/HouseAddon_Shed_E_01.et` | shed | 1 |
| `{F5A2DC0597B53E19}Prefabs/Structures/Agriculture/Barn/Barn_E_02/Barn_E_02.et` | farm | 1 |
| `{B2172573ED15AA82}Prefabs/Structures/Houses/Village/House_Village_E_1L03/House_Village_E_1L03t.et` | house | 2 |
| `{C212C8AC6001F002}Prefabs/Structures/Houses/Wooden/House_Wooden_E_1I01/House_Wooden_E_1I01.et` | house | 1 |
| `{1F0A3A2A077ED92F}Prefabs/Structures/Houses/Village/House_Village_E_1I02/Furniture/House_Village_E_1I02_Furniture.et` | house | 1 |
| `{3299E6F34CE40185}Prefabs/Structures/Agriculture/Greenhouse/Greenhouse_01/Greenhouse_01.et` | farm-small | 2 |
| `{5F00FD9BDAD8C1A5}Prefabs/Structures/Industrial/Houses/Workshop_01/Workshop_01_Garage.et` | garage | 1 |
| `{EF96889E35217E1E}Prefabs/Structures/Houses/Shed/Shed_03/Shed_03_wide.et` | shed | 1 |
| `{FC4C6642B6BF5564}Prefabs/Structures/Cultural/Chapels/Chapel_01/Chapel_01_yellow.et` | chapel | 1 |
| `{F08D8E78433D713A}Prefabs/Structures/Houses/Shed/Shed_01/Shed_01.et` | shed | 1 |
| `{1E6FF35236AFF31C}Prefabs/Structures/Houses/Village/House_Village_E_1I04/House_Village_E_1I04t_red.et` | house | 1 |
| `{6FA58B435F69B179}Prefabs/Structures/Houses/Shed/Shed_02/Shed_02_big_V1.et` | shed | 1 |
| `{8590602F727399F4}Prefabs/Structures/Houses/Shed/Shed_02/Shed_02_small.et` | shed | 1 |
| `{24BA2E136E8815C2}Prefabs/Structures/Houses/Shed/Shed_02/Shed_02_line.et` | shed | 1 |
| `{60333F74EE12B52F}Prefabs/Structures/Houses/Village/House_Village_E_1I05/House_Village_E_1I05s.et` | house | 1 |

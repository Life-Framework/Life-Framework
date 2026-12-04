# Gravette: location dossier

Generated 2026-12-04 by `tools\cli scout`. Do not edit by hand; run `tools\cli scout "Gravette" --radius 90` to refresh. The machine-readable twin is `dossier.json`.

- **Place:** Gravette (other), from the map's own label
- **Centre:** x 4120.761, z 7796.203, ground 35.406 m; **radius** 90 m
- **World:** Worlds/CoreOnEveron/CoreOnEveron.ent, Arma Reforger build 26639613 (installed 2026-11-27)
- **Other labels nearby:** Military Hospital (other, 681 m N)

## At a glance

33 buildings (6 homes, 1 civic, 5 ruins), 16 enterable (a door entity below them), 41 entrances from outside among 91 door entities; 18 road(s), 9 junction(s); 26 notable props; 1271 trees, bushes and other generated vegetation; 7 free plot(s).

| Type | Count |
| --- | --- |
| shed | 10 |
| house | 6 |
| farm-small | 6 |
| ruin | 5 |
| garage | 3 |
| pub | 1 |
| farm | 1 |
| industrial | 1 |

## Overview

![from above, north up](img/overview-top.jpg)

![wide, from the south](img/overview-wide.jpg)

![from the west](img/overview-ob270.jpg)

![from the north](img/overview-ob000.jpg)

![from the east](img/overview-ob090.jpg)

## Terrain

- ground 28.7 to 44.9 m (16.2 m of relief) within 90 m; mean 37 m
- 23% of the ground is under 3 degrees, 48% 3 to 8, 5% over 15
- overall the ground falls 4.3 degrees toward the W
- steepest ground 22.1 degrees at 4080.8, 7776.2

## Roads and junctions

**Main street:** NE-SW road r02, 9 buildings within 25 m of it; its busiest stretch is at x 4083.2, z 7829.6.

![NE-SW road r02 (NW-SE), looking along it](img/main-street-wide.jpg)

![from the east](img/main-street-ob090.jpg)

| Id | Road | Length in radius (m) | Points |
| --- | --- | --- | --- |
| r01 | E-W road r01 | 226.3 | 6 |
| r02 | NE-SW road r02 | 136.6 | 5 |
| r03 | NE-SW road r03 | 34.5 | 2 |
| r04 | NE-SW road r04 | 33 | 3 |
| r05 | NE-SW road r05 | 32.5 | 3 |
| r06 | NE-SW road r06 | 79.2 | 4 |
| r08 | NW-SE road r08 | 33.7 | 2 |
| r09 | NW-SE road r09 | 33.4 | 2 |
| r10 | NW-SE road r10 | 33 | 2 |
| r11 | NW-SE road r11 | 48.3 | 5 |
| r12 | NW-SE road r12 | 33.4 | 2 |
| r13 | N-S road r13 | 21.3 | 2 |
| r14 | N-S road r14 | 23.8 | 2 |
| r15 | N-S road r15 | 24.4 | 2 |
| r16 | NE-SW road r16 | 81 | 10 |
| r17 | NW-SE road r17 | 84.5 | 6 |
| r18 | NW-SE road r18 | 31.1 | 5 |
| r20 | N-S road r20 | 24.8 | 3 |

| x | z | Kind | Arms | Roads |
| --- | --- | --- | --- | --- |
| 4049.8 | 7763.6 | crossroads | 4 | r16, r17 |
| 4128 | 7791 | t-junction | 3 | r06, r01 |
| 4096.5 | 7804.2 | t-junction | 3 | r01, r16 |
| 4043.4 | 7771.3 | t-junction | 3 | r17, r01 |
| 4085.6 | 7824.1 | t-junction | 3 | r11, r02 |
| 4198.5 | 7831.4 | t-junction | 3 | r13, r14, r15 |
| 4109.7 | 7843.1 | bend-or-join | 2 | r03, r04 |
| 4130.3 | 7870.7 | bend-or-join | 2 | r03, r04 |
| 4192.8 | 7809 | bend-or-join | 2 | r14, r15 |

## Civic candidates

Public-facing buildings a town plan would use (church, chapel, government, police, fire, pub, shop, fuel station, hotel, recreation), nearest first. Each links its pictures.

| Id | Type | Vanilla prefab | Distance | Footprint | Floors | Interior | Entrances |
| --- | --- | --- | --- | --- | --- | --- | --- |
| b02 | pub | PubVillage_E_2L01_V1 | 30.2 m E | 17.9 x 17 m (304.3 m2) | 3 | yes | right/SW, back/W |

### b02 pub: PubVillage_E_2L01_V1

`{1B68F3EE279C97A1}Prefabs/Structures/Commercial/Pubs/PubVillage_E_2L01/PubVillage_E_2L01_V1.et` at x 4150.9, z 7794.3, facing SE; footprint 17.9 x 17 m; interior yes (catalog: 10 door entities and a walkable floor (3 floors)).

![pub, from the front](img/civic-b02-wide.jpg)

![pub, from the east](img/civic-b02-ob090.jpg)

![pub, inside (looking 000 deg)](img/interior-b02-in000.jpg)

![pub, inside (looking 090 deg)](img/interior-b02-in090.jpg)

![pub, inside (looking 270 deg)](img/interior-b02-in270.jpg)

![pub, inside (wide)](img/interior-b02-wide.jpg)

## All buildings

| Id | Type | Vanilla prefab | x | z | Yaw | Facing | Footprint (m) | Floors | Interior | Entrances | Furniture |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| b01 | house | House_Village_E_1I02_Furniture | 4117 | 7818.1 | -56 | NW | 11 x 20.5 (225.5 m2) | 2 | yes | ? | - |
| b02 | pub | PubVillage_E_2L01_V1 | 4150.9 | 7794.3 | 126 | SE | 17.9 x 17 (304.3 m2) | 3 | yes | 2 | - |
| b03 | house | House_Village_E_1I08t | 4118.6 | 7761.3 | 37 | NE | 18.9 x 10.2 (192.8 m2) | 3 | yes | 5 | - |
| b04 | garage | Workshop_01_Side | 4156.2 | 7785.5 | -142 | SW | 5.4 x 5.8 (31.3 m2) | 1 | yes | 1 | - |
| b05 | garage | Workshop_01_Garage | 4099.5 | 7830.3 | 126 | SE | 8.3 x 5.8 (48.1 m2) | 1 | yes | 3 | - |
| b06 | garage | Workshop_01_Main | 4163.6 | 7781 | -142 | SW | 12.2 x 7.6 (92.7 m2) | 1 | yes | 3 | - |
| b07 | house | House_Village_E_1I04t_red | 4164.5 | 7819.6 | -54 | NW | 20.1 x 11.1 (223.1 m2) | 2 | yes | 6 | - |
| b08 | shed | Shed_03 | 4169.4 | 7782.9 | -143 | SW | 5.2 x 3 (15.7 m2) | 0 | no | - | - |
| b09 | house | House_Village_E_1L03t | 4075.8 | 7819.9 | -139 | SW | 25.9 x 25.6 (663 m2) | 2 | yes | - | - |
| b10 | farm-small | Henhouse_01 | 4069.5 | 7807.9 | -51 | NW | 3.3 x 1.2 (4 m2) | - | no | - | - |
| b11 | farm-small | Greenhouse_01 | 4144.1 | 7847.3 | -145 | SW | 3.8 x 4.2 (16 m2) | 1 | yes | 1 | - |
| b12 | shed | Door_HouseAddon_Shed_E_R_EXT_COV_02 | 4112.5 | 7739.5 | -143 | SW | 1.6 x 0.1 (0.2 m2) | - | no | ? | - |
| b13 | farm-small | Henhouse_01 | 4178.5 | 7797.2 | 38 | NE | 3.3 x 1.2 (4 m2) | - | no | - | - |
| b14 | house | House_Village_E_1I05t | 4144.4 | 7741.9 | 38 | NE | 24.7 x 11.2 (276.6 m2) | 2 | yes | 4 | - |
| b15 | shed | HouseAddon_Shed_E_01 | 4109.5 | 7736.7 | 37 | NE | 4.9 x 8.5 (41.7 m2) | 0 | unknown | 3 | - |
| b16 | shed | Door_HouseAddon_Shed_E_L_EXT_COV_01 | 4105.9 | 7734.4 | 37 | NE | 1.9 x 0.1 (0.2 m2) | - | no | ? | - |
| b17 | shed | Door_HouseAddon_Shed_E_R_EXT_COV_02 | 4067.2 | 7832 | -139 | SW | 1.6 x 0.1 (0.2 m2) | - | no | ? | - |
| b18 | shed | Door_HouseAddon_Shed_E_R_EXT_COV_01 | 4062.9 | 7825.2 | -139 | SW | 1.7 x 0.1 (0.2 m2) | - | no | ? | - |
| b19 | shed | Door_HouseAddon_Shed_E_R_EXT_COV_01 | 4108.6 | 7732.4 | -143 | SW | 1.7 x 0.1 (0.2 m2) | - | no | ? | - |
| b20 | farm | Barn_E_01 | 4117 | 7730.9 | 36 | NE | 15.1 x 10.8 (163.1 m2) | 0 | unknown | 4 | - |
| b21 | shed | HouseAddon_Shed_E_01 | 4064.1 | 7829.4 | 41 | NE | 4.9 x 8.5 (41.7 m2) | 0 | unknown | 3 | - |
| b22 | shed | Door_HouseAddon_Shed_E_L_EXT_COV_01 | 4060.3 | 7827.4 | 41 | NE | 1.9 x 0.1 (0.2 m2) | - | no | ? | - |
| b23 | house | House_Mountain_E_1I01_short | 4051.8 | 7793.2 | -140 | SW | 17.5 x 11.6 (203 m2) | 2 | yes | - | - |
| b24 | ruin | HouseRuin_01_BrickPile_Big | 4063.3 | 7838 | 163 | S | 5 x 4.7 (23.5 m2) | 0 | no | - | - |
| b25 | ruin | HouseRuin_01_BrickPile_Big | 4059.7 | 7839.9 | 173 | S | 5.1 x 4.8 (24.4 m2) | 0 | no | - | - |
| b26 | ruin | HouseRuin_01_BrickPile_Big | 4061.1 | 7841.9 | -5 | N | 4.7 x 4.4 (20.8 m2) | 0 | no | - | - |
| b27 | ruin | HouseRuin_01_BrickPile_Big | 4190.8 | 7767.9 | 41 | NE | 5 x 4.7 (23.5 m2) | 0 | no | - | - |
| b28 | farm-small | Greenhouse_01 | 4132.3 | 7720.4 | 42 | NE | 3.8 x 4.2 (16 m2) | 1 | yes | 1 | - |
| b29 | ruin | HouseRuin_01_BrickPile_Big | 4193 | 7769.2 | 110 | E | 4.9 x 4.6 (22.1 m2) | 0 | no | - | - |
| b30 | shed | Shed_02_big_V1 | 4132.4 | 7875.7 | -142 | SW | 6.5 x 3.7 (24.1 m2) | 2 | yes | 2 | - |
| b31 | farm-small | Greenhouse_01 | 4042.9 | 7817.3 | 132 | SE | 3.8 x 4.2 (16 m2) | 1 | yes | 1 | - |
| b32 | farm-small | Greenhouse_01 | 4039.2 | 7813.2 | 132 | SE | 3.8 x 4.2 (16 m2) | 1 | yes | 1 | - |
| b33 | industrial | PortableCabin_E_01_yellow | 4165.4 | 7869 | 122 | SE | 3.8 x 6.4 (24.3 m2) | 2 | yes | 1 | - |

Footprint: `catalog` and `measure` are the model's own extents turned by the yaw; `world-bounds` is the engine's axis-aligned box. Yaw is Enfusion's (0 faces +z north, 90 faces +x east). Interior `yes` means door entities and a walkable floor (a heuristic, not walked); `unknown` means door entities but no walkable floor. Entrances are the doors on the outline; `?` means the building was not found in the engine dump. Furniture is the count of furnishing props inside the footprint where the place file has it.

## Notable props

| Kind | Vanilla prefab | x | z | Distance |
| --- | --- | --- | --- | --- |
| market-stand | MarketStand_01_Umbrella | 4136.1 | 7793.8 | 15.5 m |
| bench | BenchStreet_01_green | 4117.5 | 7811.9 | 16 m |
| market-stand | MarketStand_01_Umbrella | 4137.8 | 7796.5 | 17 m |
| notice-board | MessageBoard_01_filled_V2 | 4146 | 7784.5 | 27.8 m |
| bench | BenchStreet_01_green | 4121.9 | 7765.2 | 31 m |
| pier-or-dock | Pier_01 | 4152.7 | 7792.8 | 32.1 m |
| well | Well_02_blue | 4134.8 | 7765.5 | 33.8 m |
| pier-or-dock | Pier_01 | 4156.2 | 7797.6 | 35.4 m |
| market-stand | MarketStand_01_Umbrella | 4157.1 | 7802.4 | 36.8 m |
| pier-or-dock | Pier_01 | 4157.6 | 7789.3 | 37.4 m |
| market-stand | MarketStand_01_Umbrella | 4158.2 | 7797.2 | 37.4 m |
| market-stand | MarketStand_01_Umbrella | 4158.8 | 7789.6 | 38.6 m |
| phone-booth | PhoneBooth_E_01 | 4140.3 | 7762.5 | 38.9 m |
| pier-or-dock | Pier_01 | 4161.1 | 7794.1 | 40.3 m |
| market-stand | MarketStand_01_Umbrella | 4161.4 | 7799.3 | 40.7 m |
| market-stand | MarketStand_01_Umbrella | 4162.4 | 7793.7 | 41.7 m |
| bus-shelter | SignBusStop_01 | 4171.7 | 7754.9 | 65.6 m |
| bus-shelter | BusShed_E_01_blue | 4169.6 | 7751.6 | 66.1 m |
| bench | BenchStreet_01_yellow_red | 4048.7 | 7789.2 | 72.5 m |

Counted, not listed: 7 street-lamp.

## Free plots

| Id | x | z | Size (m) | Area (m2) | Ground (m) | Nearest road | Nearest building | From centre |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| p1 | 4149.8 | 7865.2 | 22 x 26 | 572 | 38.5 to 40.9 | NE-SW road r05 15.9 m | b33 industrial 12.5 m | 74.8 m |
| p2 | 4097.8 | 7752.2 | 18 x 24 | 432 | 36.9 to 39.4 | NW-SE road r17 23.5 m | b03 house 14.8 m | 49.6 m |
| p3 | 4173.8 | 7742.2 | 26 x 16 | 416 | 40.4 to 44.1 | E-W road r01 18.8 m | b14 house 16.2 m | 75.7 m |
| p4 | 4133.8 | 7834.2 | 26 x 16 | 416 | 35.1 to 38.2 | NE-SW road r05 18.8 m | b11 farm-small 14.5 m | 40.2 m |
| p5 | 4075.8 | 7859.2 | 18 x 18 | 324 | 33.3 to 35.6 | NE-SW road r02 15.6 m | b26 ruin 19.5 m | 77.4 m |
| p6 | 4151.8 | 7722.2 | 26 x 12 | 312 | 39.4 to 41.9 | N-S road r20 36.5 m | b14 house 7.3 m | 80.2 m |
| p7 | 4182.8 | 7846.2 | 16 x 16 | 256 | 40.3 to 42.7 | NE-SW road r06 14.3 m | b07 house 22.8 m | 79.6 m |

plots are open rectangles at least 10 m on the short side, kept 2.5 m off buildings, 4.5 m off a road's centre line, 2 m off a tree, on ground under 12 degrees; axis aligned, not the best use of the land

## Interiors

![pub, inside (looking 000 deg)](img/interior-b02-in000.jpg)

![pub, inside (looking 090 deg)](img/interior-b02-in090.jpg)

![pub, inside (looking 270 deg)](img/interior-b02-in270.jpg)

![pub, inside (wide)](img/interior-b02-wide.jpg)

## Limits of this dossier

- buildings (types, footprints, floors, interiors) are read from the Everon catalog, docs/everon/catalog-buildings.json; 26 of 33 matched an entity of the engine dump, which adds the door positions, and the other 7 have no entrances listed
- 6 quay, pier and waterworks pieces are counted, not listed

## Prefab references

Every distinct building prefab, as the world file refers to it.

| Prefab | Type | Count |
| --- | --- | --- |
| `{1F0A3A2A077ED92F}Prefabs/Structures/Houses/Village/House_Village_E_1I02/Furniture/House_Village_E_1I02_Furniture.et` | house | 1 |
| `{1B68F3EE279C97A1}Prefabs/Structures/Commercial/Pubs/PubVillage_E_2L01/PubVillage_E_2L01_V1.et` | pub | 1 |
| `{D424A3CD07F7A6F0}Prefabs/Structures/Houses/Village/House_Village_E_1I08/House_Village_E_1I08t.et` | house | 1 |
| `{F9F2F6D2BD65B719}Prefabs/Structures/Industrial/Houses/Workshop_01/Workshop_01_Side.et` | garage | 1 |
| `{5F00FD9BDAD8C1A5}Prefabs/Structures/Industrial/Houses/Workshop_01/Workshop_01_Garage.et` | garage | 1 |
| `{CFF7F6F7042AFFEF}Prefabs/Structures/Industrial/Houses/Workshop_01/Workshop_01_Main.et` | garage | 1 |
| `{1E6FF35236AFF31C}Prefabs/Structures/Houses/Village/House_Village_E_1I04/House_Village_E_1I04t_red.et` | house | 1 |
| `{8597237EA3C59701}Prefabs/Structures/Houses/Shed/Shed_03/Shed_03.et` | shed | 1 |
| `{B2172573ED15AA82}Prefabs/Structures/Houses/Village/House_Village_E_1L03/House_Village_E_1L03t.et` | house | 1 |
| `{E005876522A8CE1D}Prefabs/Structures/Agriculture/Henhouse/Henhouse_01/Henhouse_01.et` | farm-small | 2 |
| `{3299E6F34CE40185}Prefabs/Structures/Agriculture/Greenhouse/Greenhouse_01/Greenhouse_01.et` | farm-small | 4 |
| `{4B531C06224FA250}Prefabs/Structures/BuildingParts/Doors/Door_HouseAddon_Shed_E_R_EXT_COV_02.et` | shed | 2 |
| `{6ABF4CB2949CB4DE}Prefabs/Structures/Houses/Village/House_Village_E_1I05/House_Village_E_1I05t.et` | house | 1 |
| `{325991D9993FA95B}Prefabs/Structures/Houses/Village/HouseAddon_Shed_E_01/HouseAddon_Shed_E_01.et` | shed | 2 |
| `{9D6C69116A1DE3B0}Prefabs/Structures/BuildingParts/Doors/Door_HouseAddon_Shed_E_L_EXT_COV_01.et` | shed | 2 |
| `{270728E69E8B2D7E}Prefabs/Structures/BuildingParts/Doors/Door_HouseAddon_Shed_E_R_EXT_COV_01.et` | shed | 2 |
| `{99F6E8E52B71B137}Prefabs/Structures/Agriculture/Barn/Barn_E_01/Barn_E_01.et` | farm | 1 |
| `{678574044F58E1CA}Prefabs/Structures/Houses/Village/House_Mountain_E_1I01/House_Mountain_E_1I01_short.et` | house | 1 |
| `{5A81BD9171FC3B07}Prefabs/Structures/Ruins/HouseRuins/HouseRuin_01/HouseRuin_01_BrickPile_Big.et` | ruin | 5 |
| `{6FA58B435F69B179}Prefabs/Structures/Houses/Shed/Shed_02/Shed_02_big_V1.et` | shed | 1 |
| `{B9F18808252E22C3}Prefabs/Structures/Industrial/Houses/PortableCabin_E_01/PortableCabin_E_01_yellow.et` | industrial | 1 |

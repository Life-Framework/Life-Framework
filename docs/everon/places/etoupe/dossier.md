# Étoupe: location dossier

Generated 2026-12-04 by `tools\cli scout`. Do not edit by hand; run `tools\cli scout "Étoupe" --radius 190` to refresh. The machine-readable twin is `dossier.json`.

- **Place:** Étoupe (urban), from the map's own label
- **Centre:** x 5357.94, z 9971.913, ground 20.14 m; **radius** 190 m
- **World:** Worlds/CoreOnEveron/CoreOnEveron.ent, Arma Reforger build 26639613 (installed 2026-11-27)
- **Other labels nearby:** farm (other, 353 m W); power plant (urban, 491 m SE); GALLOW'S HILL (natural, 619 m NW)

## At a glance

45 buildings (5 homes, 2 civic, 12 ruins), 14 enterable (a door entity below them), 25 entrances from outside among 73 door entities; 10 road(s), 5 junction(s); 24 notable props; 1849 trees, bushes and other generated vegetation; 8 free plot(s).

| Type | Count |
| --- | --- |
| shed | 18 |
| ruin | 12 |
| farm-small | 5 |
| house | 4 |
| farm | 3 |
| fuel | 2 |
| farmhouse | 1 |

## Overview

![from above, north up](img/overview-top.jpg)

![from above, north up, the mapped buildings labelled](img/overview-top-labelled.jpg)

![wide, from the south](img/overview-wide.jpg)

![from the west](img/overview-ob270.jpg)

![from the north](img/overview-ob000.jpg)

![from the east](img/overview-ob090.jpg)

## Terrain

- ground 14.4 to 28.4 m (14 m of relief) within 190 m; mean 21.5 m
- 49% of the ground is under 3 degrees, 44% 3 to 8, 1% over 15
- overall the ground falls 1 degrees toward the NE
- steepest ground 18.9 degrees at 5427.9, 9936.9
- open water (the sea or a lake) is 100.6 m away to the NE (2% of the circle is water)

## Water

| Id | Name | Kind | Centre x | Centre z | Area (m2) | Surface y (m) | From centre |
| --- | --- | --- | --- | --- | --- | --- | --- |
| w1 | Lake_NorthEast | pond | 5426.9 | 10082.8 | 2725 | 15.8 | 130.6 m |

Shore points (dry ground a step from the outline, facing the water):

| Water | x | z | Ground y (m) | Faces | Yaw | From centre |
| --- | --- | --- | --- | --- | --- | --- |
| w1 | 5397.8 | 10082.7 | 15.6 | E | 90 | 117.8 m |
| w1 | 5454.7 | 10077.2 | 16.8 | W | 281 | 143 m |
| w1 | 5411 | 10111.6 | 15.8 | SE | 151 | 149.5 m |
| w1 | 5443.3 | 10111.4 | 15.5 | SW | 210 | 163.5 m |

lakes and ponds are the closed outlines of the dump's water shapes (the sea probe cannot see them); the grid, the terrain share and the free plots count the cells inside them as water. Shore points are dry ground 2.5 m outside an outline, not checked against trees or props

## Roads and junctions

**Main street:** N-S road r01, 14 buildings within 25 m of it; its busiest stretch is at x 5355, z 9973.3.

![N-S road r01 (N-S), looking along it](img/main-street-wide.jpg)

![from the east](img/main-street-ob090.jpg)

| Id | Road | Length in radius (m) | Points |
| --- | --- | --- | --- |
| r01 | N-S road r01 | 467.3 | 5 |
| r02 | E-W road r02 | 367.5 | 3 |
| r03 | N-S road r03 | 77.2 | 7 |
| r04 | NE-SW road r04 | 129.7 | 6 |
| r05 | N-S SplineShapeEntity r05 | 53.8 | 4 |
| r07 | NW-SE road r07 | 211.6 | 4 |
| r08 | NW-SE road r08 | 37.9 | 2 |
| r09 | NE-SW road r09 | 8.8 | 2 |
| r10 | N-S road r10 | 11.1 | 3 |
| r11 | N-S road r11 | 10.4 | 3 |

| x | z | Kind | Arms | Roads |
| --- | --- | --- | --- | --- |
| 5347.6 | 9944.6 | t-junction | 3 | r07, r01 |
| 5356.6 | 9967.6 | t-junction | 3 | r09, r01 |
| 5481.6 | 9940.1 | t-junction | 3 | r04, r02 |
| 5533.5 | 9926.5 | t-junction | 3 | r08, r02 |
| 5364.7 | 9971.1 | bend-or-join | 2 | r09, r02 |

## Civic candidates

Public-facing buildings a town plan would use (church, chapel, government, police, fire, pub, shop, fuel station, hotel, recreation), nearest first. Each links its pictures.

| Id | Type | Vanilla prefab | Distance | Footprint | Floors | Interior | Entrances |
| --- | --- | --- | --- | --- | --- | --- | --- |
| b21 | fuel | FuelStation_E_01_building | 139.2 m SW | 10.9 x 5.5 m (60 m2) | 2 | yes | right/S |
| b32 | fuel | FuelStation_E_01_building_small | 152.9 m SW | 4.8 x 3.7 m (17.8 m2) | 2 | yes | left/NE |

### b21 fuel: FuelStation_E_01_building

`{00FD2B4A0BDEC271}Prefabs/Structures/Commercial/FuelStations/FuelStation_E_01/HouseAddons/FuelStation_E_01_building.et` at x 5304, z 9843.6, facing E; footprint 10.9 x 5.5 m; interior yes (catalog: 2 door entities and a walkable floor (2 floors)).

![fuel, from the front](img/civic-b21-wide.jpg)

![fuel, from the east](img/civic-b21-ob090.jpg)

![fuel, inside (looking 000 deg)](img/interior-b21-in000.jpg)

![fuel, inside (looking 090 deg)](img/interior-b21-in090.jpg)

![fuel, inside (looking 270 deg)](img/interior-b21-in270.jpg)

![fuel, inside (wide)](img/interior-b21-wide.jpg)

### b32 fuel: FuelStation_E_01_building_small

`{627FE49D4DC922AE}Prefabs/Structures/Commercial/FuelStations/FuelStation_E_01/HouseAddons/FuelStation_E_01_building_small.et` at x 5299.2, z 9830.7, facing E; footprint 4.8 x 3.7 m; interior yes (catalog: 1 door entity and a walkable floor (2 floors)).

![fuel, from the front](img/civic-b32-wide.jpg)

![fuel, from the east](img/civic-b32-ob090.jpg)

![fuel, inside (looking 000 deg)](img/interior-b32-in000.jpg)

![fuel, inside (looking 090 deg)](img/interior-b32-in090.jpg)

![fuel, inside (looking 270 deg)](img/interior-b32-in270.jpg)

![fuel, inside (wide)](img/interior-b32-wide.jpg)

## All buildings

| Id | Type | Vanilla prefab | x | z | Yaw | Facing | Footprint (m) | Floors | Interior | Entrances | Furniture |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| b01 | house | House_Mountain_E_1I01 | 5344.5 | 9977.1 | 98 | E | 24.7 x 13.5 (333.5 m2) | 2 | yes | ? | - |
| b02 | shed | Door_HouseAddon_Shed_E_L_EXT_COV_01 | 5373.6 | 9988.2 | 0 | N | 1.9 x 0.1 (0.2 m2) | - | no | ? | - |
| b03 | shed | Door_HouseAddon_Shed_E_R_EXT_COV_01 | 5377 | 9988.2 | 180 | S | 1.7 x 0.1 (0.2 m2) | - | no | ? | - |
| b04 | shed | Door_HouseAddon_Shed_E_R_EXT_COV_02 | 5378.4 | 9988.2 | 0 | N | 1.6 x 0.1 (0.2 m2) | - | no | ? | - |
| b05 | farm | Barn_E_02 | 5377.2 | 9992.3 | 0 | N | 9.5 x 8.5 (80.8 m2) | 0 | unknown | 4 | - |
| b06 | shed | Door_HouseAddon_Shed_E_R_EXT_COV_02 | 5375.8 | 9996.2 | 180 | S | 1.6 x 0.1 (0.2 m2) | - | no | ? | - |
| b07 | farm-small | Greenhouse_01 | 5339.4 | 9999.4 | -174 | S | 3.8 x 4.2 (16 m2) | 1 | yes | 1 | - |
| b08 | shed | Shed_01 | 5333.5 | 10000.7 | -173 | S | 3.6 x 2.7 (9.7 m2) | 1 | yes | 1 | - |
| b09 | farm-small | Henhouse_01 | 5331.3 | 10001 | -84 | W | 3.3 x 1.2 (4 m2) | - | no | - | - |
| b10 | house | House_Village_E_1I03_Furniture | 5377.1 | 10020.3 | 0 | N | 15.3 x 25.5 (390.2 m2) | 2 | yes | ? | - |
| b11 | shed | Shed_03 | 5401.6 | 10019.7 | -87 | W | 6.8 x 3.9 (26.5 m2) | 0 | no | - | - |
| b12 | shed | Shed_01 | 5401.6 | 10023.8 | 3 | N | 3.6 x 2.7 (9.7 m2) | 1 | yes | 1 | - |
| b13 | farm | Barn_E_01 | 5361.3 | 9900 | 107 | E | 15.1 x 10.8 (163.1 m2) | 0 | unknown | 4 | - |
| b14 | shed | Shed_01 | 5400.3 | 10058.2 | 0 | N | 3.6 x 2.7 (9.7 m2) | 1 | yes | 1 | - |
| b15 | farm-small | Greenhouse_01 | 5390 | 10068.6 | -13 | N | 3.8 x 4.2 (16 m2) | 1 | yes | 1 | - |
| b16 | farm-small | Henhouse_01 | 5401.8 | 10083.6 | -110 | W | 3.3 x 1.2 (4 m2) | - | no | - | - |
| b17 | farmhouse | FarmHouse_E_1L01_Green | 5369.6 | 10100.2 | -109 | W | 16.2 x 21.2 (343.4 m2) | 2 | yes | - | - |
| b18 | ruin | HouseRuin_01_BrickPile_Big | 5453.8 | 10069.2 | 120 | SE | 5 x 4.7 (23.5 m2) | 0 | no | - | - |
| b19 | shed | Shed_02_small | 5364.2 | 9833.9 | -88 | W | 3.5 x 2.6 (9.1 m2) | 1 | yes | 1 | - |
| b20 | ruin | HouseRuin_01_Corner | 5454.8 | 10070.4 | 102 | E | 6.3 x 5.1 (32.1 m2) | 0 | no | - | - |
| b21 | fuel | FuelStation_E_01_building | 5304 | 9843.6 | 106 | E | 10.9 x 5.5 (60 m2) | 2 | yes | 1 | - |
| b22 | farm-small | Henhouse_01 | 5274.9 | 9856.3 | -174 | S | 3.3 x 1.2 (4 m2) | - | no | - | - |
| b23 | ruin | HouseRuin_01_BrickPile_Small | 5468.8 | 10065.1 | 111 | E | 2.8 x 2.7 (7.5 m2) | 0 | no | - | - |
| b24 | ruin | HouseRuin_01_BrickPile_Big | 5461.4 | 10074.2 | 76 | E | 5 x 4.7 (23.5 m2) | 0 | no | - | - |
| b25 | ruin | HouseRuin_01_Wall | 5461.6 | 10073.9 | 11 | N | 11.6 x 0.7 (8.1 m2) | 0 | no | - | - |
| b26 | ruin | HouseRuin_01_Chimney | 5461.2 | 10074.8 | -30 | NW | 1.4 x 1.3 (1.8 m2) | 0 | no | - | - |
| b27 | ruin | HouseRuin_01_BrickPile_Big | 5459.7 | 10076.4 | 15 | N | 5.3 x 5 (26.4 m2) | 0 | no | - | - |
| b28 | ruin | HouseRuin_01_Entry | 5462.1 | 10074.7 | -78 | W | 10.9 x 0.7 (7.6 m2) | 0 | no | - | - |
| b29 | ruin | HouseRuin_01_BrickPile_Small | 5463.2 | 10074.7 | 59 | NE | 2.7 x 2.6 (7.2 m2) | 0 | no | - | - |
| b30 | ruin | HouseRuin_01_Corner | 5457.8 | 10080.3 | -168 | S | 6.3 x 5.1 (32.1 m2) | 0 | no | - | - |
| b31 | ruin | HouseRuin_01_Windows | 5470.7 | 10071 | -79 | W | 10.7 x 0.7 (7.5 m2) | 0 | no | - | - |
| b32 | fuel | FuelStation_E_01_building_small | 5299.2 | 9830.7 | 107 | E | 4.8 x 3.7 (17.8 m2) | 2 | yes | 1 | - |
| b33 | ruin | HouseRuin_01_BrickPile_Big | 5471.9 | 10078.8 | 112 | E | 4.6 x 4.3 (19.9 m2) | 0 | no | - | - |
| b34 | shed | Door_HouseAddon_Shed_E_L_EXT_COV_01 | 5342.3 | 9808.4 | 103 | E | 1.9 x 0.1 (0.2 m2) | - | no | ? | - |
| b35 | house | House_Village_E_1I06 | 5272.5 | 9829.2 | -163 | S | 18.3 x 14 (256.2 m2) | 2 | yes | 1 | - |
| b36 | shed | HouseAddon_Shed_E_01 | 5345.9 | 9806 | 103 | E | 4.9 x 8.5 (41.7 m2) | 0 | unknown | 3 | - |
| b37 | shed | Door_HouseAddon_Shed_E_R_EXT_COV_01 | 5341.5 | 9805.1 | -77 | W | 1.7 x 0.1 (0.2 m2) | - | no | ? | - |
| b38 | shed | Door_HouseAddon_Shed_E_R_EXT_COV_02 | 5349.6 | 9804.4 | -77 | W | 1.6 x 0.1 (0.2 m2) | - | no | ? | - |
| b39 | shed | Door_HouseAddon_Shed_E_R_EXT_COV_02 | 5239 | 9852 | -76 | W | 1.6 x 0.1 (0.2 m2) | - | no | ? | - |
| b40 | shed | Door_HouseAddon_Shed_E_R_EXT_COV_01 | 5238.7 | 9850.7 | 104 | E | 1.7 x 0.1 (0.2 m2) | - | no | ? | - |
| b41 | farm | Barn_E_02 | 5234.8 | 9851.9 | -76 | W | 9.5 x 8.5 (80.8 m2) | 0 | unknown | 4 | - |
| b42 | shed | Door_HouseAddon_Shed_E_L_EXT_COV_01 | 5237.9 | 9847.4 | -76 | W | 1.9 x 0.1 (0.2 m2) | - | no | ? | - |
| b43 | shed | Door_HouseAddon_Shed_E_R_EXT_COV_02 | 5230.7 | 9851.5 | 104 | E | 1.6 x 0.1 (0.2 m2) | - | no | ? | - |
| b44 | house | House_Village_E_1I02_Furniture | 5343.6 | 9793.2 | -167 | S | 11 x 20.5 (225.5 m2) | 2 | yes | ? | - |
| b45 | shed | Shed_01 | 5245 | 9824.7 | 16 | N | 3.6 x 2.7 (9.7 m2) | 1 | yes | 1 | - |

Footprint: `catalog` and `measure` are the model's own extents turned by the yaw; `world-bounds` is the engine's axis-aligned box. Yaw is Enfusion's (0 faces +z north, 90 faces +x east). Interior `yes` means door entities and a walkable floor (a heuristic, not walked); `unknown` means door entities but no walkable floor. Entrances are the doors on the outline; `?` means the building was not found in the engine dump. Furniture is the count of furnishing props inside the footprint where the place file has it.

## Notable props

| Kind | Vanilla prefab | x | z | Distance |
| --- | --- | --- | --- | --- |
| bench | BenchStreet_01_yellow_red | 5349.2 | 9974.6 | 9.1 m |
| well | Well_02_blue | 5341.1 | 9995.5 | 29 m |
| bench | BenchStreet_01_green | 5371.1 | 10015.7 | 45.7 m |
| bench | BenchStreet_02 | 5368.8 | 10039.6 | 68.6 m |
| bus-shelter | SignBusStop_01 | 5365.5 | 10043.8 | 72.3 m |
| well | Well_02_blue | 5385.1 | 10039.7 | 73.1 m |
| bench | BenchStreet_01_green | 5399.1 | 10045.4 | 84.2 m |
| well | Well_02_blue | 5386.3 | 10074 | 106 m |
| bench | BenchWooden_02_Worn | 5367.5 | 10096.6 | 125.1 m |
| market-stand | MarketStand_01 | 5371.9 | 10097.3 | 126.2 m |
| phone-booth | PhoneBooth_E_01 | 5305.2 | 9843 | 139.2 m |
| notice-board | MessageBoardSmall_01_pole_filled_V6 | 5303.8 | 9840.3 | 142.3 m |
| pier-or-dock | PierWooden_01_pole_02 | 5421.2 | 10102.8 | 145.4 m |
| pier-or-dock | PierWooden_01_pole_01 | 5428 | 10104 | 149.5 m |
| pier-or-dock | PierWooden_01_10m | 5429.6 | 10106.2 | 152.2 m |
| bench | BenchStreet_01_yellow_red | 5270.5 | 9838.5 | 159.5 m |
| bench | BenchStreet_01_yellow_red | 5255.3 | 9834.1 | 171.8 m |
| bench | BenchStreet_01_red | 5349.3 | 9796 | 176.1 m |
| bench | BenchWooden_02_Worn | 5337.4 | 9792.9 | 180.2 m |

Counted, not listed: 5 street-lamp.

## Free plots

| Id | x | z | Size (m) | Area (m2) | Ground (m) | Nearest road | Nearest building | From centre |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| p1 | 5257.9 | 9904.9 | 120 x 74 | 8880 | 19.1 to 27.2 | NW-SE road r07 61.3 m | b22 farm-small 50 m | 120.4 m |
| p2 | 5281.9 | 10050.9 | 132 x 66 | 8712 | 17 to 26.9 | N-S road r01 73.1 m | b09 farm-small 68.2 m | 109.6 m |
| p3 | 5443.9 | 10006.9 | 72 x 74 | 5328 | 16.8 to 21.2 | NE-SW road r04 46.9 m | b11 shed 41.6 m | 92.8 m |
| p4 | 5433.9 | 9886.9 | 104 x 42 | 4368 | 20.6 to 25.4 | N-S road r03 59.6 m | b13 farm 67.9 m | 114 m |
| p5 | 5521.9 | 9973.9 | 44 x 72 | 3168 | 20.6 to 24.1 | NE-SW road r04 37.8 m | b23 ruin 103.6 m | 164 m |
| p6 | 5383.9 | 10130.9 | 72 x 42 | 3024 | 15.1 to 17.8 | N-S SplineShapeEntity r05 41.8 m | b17 farmhouse 23.2 m | 161.1 m |
| p7 | 5303.9 | 10115.9 | 36 x 60 | 2160 | 18.9 to 22.3 | N-S road r01 32.9 m | b17 farmhouse 54.6 m | 153.8 m |
| p8 | 5448.9 | 9839.9 | 62 x 28 | 1736 | 22.7 to 25.3 | N-S road r03 58.8 m | b19 shed 83.5 m | 160.3 m |

plots are open rectangles at least 10 m on the short side, kept 2.5 m off buildings, 4.5 m off a road's centre line, 2 m off a tree, on ground under 12 degrees; axis aligned, not the best use of the land

## Interiors

![fuel, inside (looking 000 deg)](img/interior-b21-in000.jpg)

![fuel, inside (looking 090 deg)](img/interior-b21-in090.jpg)

![fuel, inside (looking 270 deg)](img/interior-b21-in270.jpg)

![fuel, inside (wide)](img/interior-b21-wide.jpg)

![fuel, inside (looking 000 deg)](img/interior-b32-in000.jpg)

![fuel, inside (looking 090 deg)](img/interior-b32-in090.jpg)

![fuel, inside (looking 270 deg)](img/interior-b32-in270.jpg)

![fuel, inside (wide)](img/interior-b32-wide.jpg)

## Limits of this dossier

- buildings (types, footprints, floors, interiors) are read from the Everon catalog, docs/everon/catalog-buildings.json; 31 of 45 matched an entity of the engine dump, which adds the door positions, and the other 14 have no entrances listed
- 7 quay, pier and waterworks pieces are counted, not listed

## Prefab references

Every distinct building prefab, as the world file refers to it.

| Prefab | Type | Count |
| --- | --- | --- |
| `{BEF9077AF9F93AE7}Prefabs/Structures/Houses/Village/House_Mountain_E_1I01/House_Mountain_E_1I01.et` | house | 1 |
| `{9D6C69116A1DE3B0}Prefabs/Structures/BuildingParts/Doors/Door_HouseAddon_Shed_E_L_EXT_COV_01.et` | shed | 3 |
| `{270728E69E8B2D7E}Prefabs/Structures/BuildingParts/Doors/Door_HouseAddon_Shed_E_R_EXT_COV_01.et` | shed | 3 |
| `{4B531C06224FA250}Prefabs/Structures/BuildingParts/Doors/Door_HouseAddon_Shed_E_R_EXT_COV_02.et` | shed | 5 |
| `{F5A2DC0597B53E19}Prefabs/Structures/Agriculture/Barn/Barn_E_02/Barn_E_02.et` | farm | 2 |
| `{3299E6F34CE40185}Prefabs/Structures/Agriculture/Greenhouse/Greenhouse_01/Greenhouse_01.et` | farm-small | 2 |
| `{F08D8E78433D713A}Prefabs/Structures/Houses/Shed/Shed_01/Shed_01.et` | shed | 4 |
| `{E005876522A8CE1D}Prefabs/Structures/Agriculture/Henhouse/Henhouse_01/Henhouse_01.et` | farm-small | 3 |
| `{366759CF520BC4CA}Prefabs/Structures/Houses/Village/House_Village_E_1I03/Furniture/House_Village_E_1I03_Furniture.et` | house | 1 |
| `{8597237EA3C59701}Prefabs/Structures/Houses/Shed/Shed_03/Shed_03.et` | shed | 1 |
| `{99F6E8E52B71B137}Prefabs/Structures/Agriculture/Barn/Barn_E_01/Barn_E_01.et` | farm | 1 |
| `{87D032F62D9FF82F}Prefabs/Structures/Houses/Farm/FarmHouse_E_1L01/FarmHouse_E_1L01_Green.et` | farmhouse | 1 |
| `{5A81BD9171FC3B07}Prefabs/Structures/Ruins/HouseRuins/HouseRuin_01/HouseRuin_01_BrickPile_Big.et` | ruin | 4 |
| `{8590602F727399F4}Prefabs/Structures/Houses/Shed/Shed_02/Shed_02_small.et` | shed | 1 |
| `{AAB9EC1130878E02}Prefabs/Structures/Ruins/HouseRuins/HouseRuin_01/HouseRuin_01_Corner.et` | ruin | 2 |
| `{00FD2B4A0BDEC271}Prefabs/Structures/Commercial/FuelStations/FuelStation_E_01/HouseAddons/FuelStation_E_01_building.et` | fuel | 1 |
| `{F7919E01B9B17B3E}Prefabs/Structures/Ruins/HouseRuins/HouseRuin_01/HouseRuin_01_BrickPile_Small.et` | ruin | 2 |
| `{9CFA6E8952B4E00D}Prefabs/Structures/Ruins/HouseRuins/HouseRuin_01/HouseRuin_01_Wall.et` | ruin | 1 |
| `{4B2072D6C07CC8C1}Prefabs/Structures/Ruins/HouseRuins/HouseRuin_01/HouseRuin_01_Chimney.et` | ruin | 1 |
| `{8C3EF42812208AB4}Prefabs/Structures/Ruins/HouseRuins/HouseRuin_01/HouseRuin_01_Entry.et` | ruin | 1 |
| `{3E7CF4C5E180F5D1}Prefabs/Structures/Ruins/HouseRuins/HouseRuin_01/HouseRuin_01_Windows.et` | ruin | 1 |
| `{627FE49D4DC922AE}Prefabs/Structures/Commercial/FuelStations/FuelStation_E_01/HouseAddons/FuelStation_E_01_building_small.et` | fuel | 1 |
| `{AD57E850A575A54F}Prefabs/Structures/Houses/Village/House_Village_E_1I06/House_Village_E_1I06.et` | house | 1 |
| `{325991D9993FA95B}Prefabs/Structures/Houses/Village/HouseAddon_Shed_E_01/HouseAddon_Shed_E_01.et` | shed | 1 |
| `{1F0A3A2A077ED92F}Prefabs/Structures/Houses/Village/House_Village_E_1I02/Furniture/House_Village_E_1I02_Furniture.et` | house | 1 |

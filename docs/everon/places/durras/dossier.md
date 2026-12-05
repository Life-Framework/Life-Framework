# Durras: location dossier

Generated 2026-12-05 by `tools\cli scout`. Do not edit by hand; run `tools\cli scout "Durras" --radius 190` to refresh. The machine-readable twin is `dossier.json`.

- **Place:** Durras (other), from the map's own label
- **Centre:** x 8817.036, z 2763.552, ground 94.981 m; **radius** 190 m
- **World:** Worlds/CoreOnEveron/CoreOnEveron.ent, Arma Reforger build 26639613 (installed 2026-11-27)
- **Other labels nearby:** Mill Pond (aquatic, 49 m NE); PROW PEAK (natural, 559 m SW); Pennants Pass (natural, 572 m SW); GREEN VALLEY (natural, 643 m N); Black Lake (aquatic, 724 m NE); SAINTE-MARIE (natural, 731 m W)

## At a glance

52 buildings (11 homes, 1 civic, 5 ruins), 28 enterable (a door entity below them), 59 entrances from outside among 147 door entities; 15 road(s), 8 junction(s); 53 notable props; 2078 trees, bushes and other generated vegetation; 8 free plot(s).

| Type | Count |
| --- | --- |
| shed | 21 |
| farm-small | 9 |
| house | 8 |
| ruin | 5 |
| farm | 3 |
| townhouse | 2 |
| pub | 1 |
| castle | 1 |
| garage | 1 |
| farmhouse | 1 |

## Overview

![from above, north up](img/overview-top.jpg)

![from above, north up, the mapped buildings labelled](img/overview-top-labelled.jpg)

![wide, from the south](img/overview-wide.jpg)

![from the west](img/overview-ob270.jpg)

![from the north](img/overview-ob000.jpg)

![from the east](img/overview-ob090.jpg)

## Terrain

- ground 88.8 to 125.5 m (36.7 m of relief) within 190 m; mean 103.3 m
- 10% of the ground is under 3 degrees, 35% 3 to 8, 8% over 15
- overall the ground falls 3.2 degrees toward the E
- steepest ground 29.1 degrees at 8707, 2628.6
- open water (the sea or a lake) is 22.4 m away to the NE (3% of the circle is water)

## Water

| Id | Name | Kind | Centre x | Centre z | Area (m2) | Surface y (m) | From centre |
| --- | --- | --- | --- | --- | --- | --- | --- |
| w1 | Lake_DurrasVillage | lake | 8858.6 | 2790.3 | 3733 | 92.8 | 49.4 m |

Shore points (dry ground a step from the outline, facing the water):

| Water | x | z | Ground y (m) | Faces | Yaw | From centre |
| --- | --- | --- | --- | --- | --- | --- |
| w1 | 8838 | 2763.6 | 94.8 | NE | 38 | 21 m |
| w1 | 8831.2 | 2789.7 | 95.6 | E | 89 | 29.7 m |
| w1 | 8827.9 | 2813.1 | 96.4 | SE | 127 | 50.7 m |
| w1 | 8871.7 | 2751.8 | 95.2 | N | 341 | 56 m |
| w1 | 8839.1 | 2833.3 | 93.7 | SE | 156 | 73.2 m |
| w1 | 8892.8 | 2773.7 | 93.9 | NW | 296 | 76.4 m |

lakes and ponds are the closed outlines of the dump's water shapes (the sea probe cannot see them); the grid, the terrain share and the free plots count the cells inside them as water. Shore points are dry ground 2.5 m outside an outline, not checked against trees or props

## Roads and junctions

**Main street:** NW-SE road r03, 15 buildings within 25 m of it; its busiest stretch is at x 8825.4, z 2735.9.

![NW-SE road r03 (N-S), looking along it](img/main-street-wide.jpg)

![from the east](img/main-street-ob090.jpg)

| Id | Road | Length in radius (m) | Points |
| --- | --- | --- | --- |
| r02 | NE-SW road r02 | 154.8 | 6 |
| r03 | NW-SE road r03 | 421.8 | 8 |
| r04 | NE-SW road r04 | 222 | 7 |
| r07 | NW-SE SplineShapeEntity r07 | 148.5 | 6 |
| r10 | N-S SplineShapeEntity r10 | 92.8 | 6 |
| r12 | E-W road r12 | 16.7 | 2 |
| r13 | E-W road r13 | 17.5 | 2 |
| r14 | N-S SplineShapeEntity r14 | 66.9 | 3 |
| r15 | N-S road r15 | 16.5 | 2 |
| r16 | NW-SE road r16 | 62.1 | 5 |
| r17 | NW-SE road r17 | 113.6 | 11 |
| r18 | NW-SE road r18 | 107.8 | 6 |
| r19 | NW-SE road r19 | 35.4 | 2 |
| r20 | NW-SE road r20 | 34.1 | 2 |
| r21 | E-W road r21 | 162.4 | 11 |

| x | z | Kind | Arms | Roads |
| --- | --- | --- | --- | --- |
| 8838.2 | 2695.2 | t-junction | 3 | r02, r03 |
| 8806.6 | 2660.2 | t-junction | 3 | r21, r02 |
| 8818.7 | 2756.1 | t-junction | 3 | r03, r18 |
| 8886.8 | 2676.8 | bend-or-join | 2 | r10, r14 |
| 8840.3 | 2737.5 | bend-or-join | 2 | r12, r13 |
| 8856.5 | 2741.4 | bend-or-join | 2 | r12, r13 |
| 8797 | 2689.2 | bend-or-join | 2 | r19, r20 |
| 8776.2 | 2717.8 | bend-or-join | 2 | r19, r20 |

## Civic candidates

Public-facing buildings a town plan would use (church, chapel, government, police, fire, pub, shop, fuel station, hotel, recreation), nearest first. Each links its pictures.

| Id | Type | Vanilla prefab | Distance | Footprint | Floors | Interior | Entrances |
| --- | --- | --- | --- | --- | --- | --- | --- |
| b01 | pub | PubVillage_E_2L01_V4_UGrocha | 18.7 m W | 17.9 x 17 m (304.3 m2) | 3 | yes | right/N, back/NE |

### b01 pub: PubVillage_E_2L01_V4_UGrocha

`{2727C76FA6C96B21}Prefabs/Structures/Commercial/Pubs/PubVillage_E_2L01/PubVillage_E_2L01_V4_UGrocha.et` at x 8798.4, z 2761.6, facing W; footprint 17.9 x 17 m; interior yes (catalog: 10 door entities and a walkable floor (3 floors)).

![pub, from the front](img/civic-b01-wide.jpg)

![pub, from the east](img/civic-b01-ob090.jpg)

![pub, inside (looking 000 deg)](img/interior-b01-in000.jpg)

![pub, inside (looking 090 deg)](img/interior-b01-in090.jpg)

![pub, inside (looking 270 deg)](img/interior-b01-in270.jpg)

![pub, inside (wide)](img/interior-b01-wide.jpg)

## All buildings

| Id | Type | Vanilla prefab | x | z | Yaw | Facing | Footprint (m) | Floors | Interior | Entrances | Furniture |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| b01 | pub | PubVillage_E_2L01_V4_UGrocha | 8798.4 | 2761.6 | -111 | W | 17.9 x 17 (304.3 m2) | 3 | yes | 2 | - |
| b02 | townhouse | House_Town_E_2I01 | 8807 | 2740.5 | 74 | E | 12.4 x 16.8 (208.3 m2) | 3 | yes | 3 | - |
| b03 | farm-small | Henhouse_01 | 8835.8 | 2732.5 | 74 | E | 3.3 x 1.2 (4 m2) | - | no | - | - |
| b04 | townhouse | House_Town_E_2I03 | 8787 | 2785.2 | 158 | S | 20.3 x 12.6 (255.8 m2) | 3 | yes | 2 | - |
| b05 | house | House_Village_E_1I04t_red | 8814.2 | 2725.3 | 74 | E | 20.1 x 11.1 (223.1 m2) | 2 | yes | 6 | - |
| b06 | shed | Shed_02_big_V1 | 8787.3 | 2731.3 | 71 | E | 6.5 x 3.7 (24.1 m2) | 2 | yes | 2 | - |
| b07 | shed | HouseAddon_Workshop_E_01 | 8792.9 | 2725.2 | 162 | S | 8.1 x 7 (56.7 m2) | 1 | yes | 2 | - |
| b08 | shed | Shed_03 | 8818.5 | 2809 | -21 | N | 6.8 x 3.9 (26.5 m2) | 0 | no | - | - |
| b09 | house | House_Village_E_1I08t | 8842.9 | 2720 | -107 | W | 18.9 x 10.2 (192.8 m2) | 3 | yes | 5 | - |
| b10 | shed | Shed_02_big_V1 | 8832.2 | 2814.7 | -96 | W | 6.5 x 3.7 (24.1 m2) | 2 | yes | 2 | - |
| b11 | shed | Shed_02_square | 8817.9 | 2710 | -11 | N | 4.4 x 3.7 (16.3 m2) | 2 | yes | 1 | - |
| b12 | house | House_Village_E_1I03_Furniture | 8812.7 | 2822.1 | -21 | N | 15.3 x 25.5 (390.2 m2) | 2 | yes | ? | - |
| b13 | shed | Shed_01 | 8763 | 2795.8 | 70 | E | 3.6 x 2.7 (9.7 m2) | 1 | yes | 1 | - |
| b14 | farm-small | Henhouse_01 | 8857.9 | 2713.6 | 165 | S | 3.3 x 1.2 (4 m2) | - | no | - | - |
| b15 | shed | Shed_02_small | 8760.5 | 2794.9 | -109 | W | 3.5 x 2.6 (9.1 m2) | 1 | yes | 1 | - |
| b16 | farm-small | Greenhouse_01 | 8766.1 | 2804.3 | -108 | W | 3.8 x 4.2 (16 m2) | 1 | yes | 1 | - |
| b17 | house | House_Village_E_1I04sf_red | 8849.6 | 2701.8 | -112 | W | 21.1 x 11.1 (234.2 m2) | 2 | yes | 7 | - |
| b18 | house | House_Village_E_1I02_Furniture | 8772.6 | 2821.1 | -22 | N | 11 x 20.5 (225.5 m2) | 2 | yes | ? | - |
| b19 | farm-small | Henhouse_01 | 8751.4 | 2800.4 | 69 | E | 3.3 x 1.2 (4 m2) | - | no | - | - |
| b20 | shed | Shed_02_line | 8749.8 | 2806.3 | 67 | NE | 6.6 x 2.8 (18.5 m2) | 1 | yes | 1 | - |
| b21 | ruin | HouseRuin_01_BrickPile_Big | 8891.8 | 2802 | -141 | SW | 5 x 4.7 (23 m2) | 0 | no | - | - |
| b22 | ruin | HouseRuin_01_WoodPile | 8894 | 2798.7 | 171 | S | 5 x 4.6 (23 m2) | 0 | no | - | - |
| b23 | ruin | HouseRuin_01_BrickPile_Small | 8896 | 2795.1 | -158 | S | 3 x 2.9 (8.7 m2) | 0 | no | - | - |
| b24 | shed | Shed_02_square | 8859 | 2689 | 66 | NE | 4.4 x 3.7 (16.3 m2) | 2 | yes | 1 | - |
| b25 | farm-small | Greenhouse_01 | 8748.2 | 2817.3 | 64 | NE | 3.8 x 4.2 (16 m2) | 1 | yes | 1 | - |
| b26 | ruin | HouseRuin_01_BrickPile_Big | 8899.8 | 2793.9 | 41 | NE | 4.6 x 4.3 (19.9 m2) | 0 | no | - | - |
| b27 | ruin | HouseRuin_01_Wall | 8897.7 | 2799.6 | 60 | NE | 11.6 x 0.7 (8.1 m2) | 0 | no | - | - |
| b28 | farm | Barn_E_01 | 8746.4 | 2829.7 | 66 | NE | 15.1 x 10.8 (163.1 m2) | 0 | unknown | 4 | - |
| b29 | shed | Door_HouseAddon_Shed_E_R_EXT_COV_02 | 8903.5 | 2813.1 | 146 | SE | 1.6 x 0.1 (0.2 m2) | - | no | ? | - |
| b30 | house | House_Village_E_1L03t | 8916.5 | 2778.2 | -33 | NW | 25.9 x 25.6 (663 m2) | 2 | yes | - | - |
| b31 | shed | Door_HouseAddon_Shed_E_R_EXT_COV_01 | 8904.6 | 2813.9 | -34 | NW | 1.7 x 0.1 (0.2 m2) | - | no | ? | - |
| b32 | farm | Barn_E_02 | 8906.8 | 2810.4 | 146 | SE | 9.5 x 8.5 (80.8 m2) | 0 | unknown | 4 | - |
| b33 | shed | Door_HouseAddon_Shed_E_R_EXT_COV_02 | 8910.1 | 2807.9 | -34 | NW | 1.6 x 0.1 (0.2 m2) | - | no | ? | - |
| b34 | castle | Castle_01_Bridge | 8812 | 2867.2 | 89 | E | 4.7 x 18.6 (87.4 m2) | - | no | ? | - |
| b35 | shed | Door_HouseAddon_Shed_E_L_EXT_COV_01 | 8907.5 | 2815.8 | 146 | SE | 1.9 x 0.1 (0.2 m2) | - | no | ? | - |
| b36 | house | House_Village_E_1I01 | 8869 | 2665.8 | -31 | NW | 9.9 x 12.5 (123.8 m2) | 2 | yes | 2 | - |
| b37 | farm-small | Henhouse_01 | 8932.6 | 2795.2 | -121 | SW | 3.3 x 1.2 (4 m2) | - | no | - | - |
| b38 | farm-small | Greenhouse_01 | 8877 | 2654.2 | 59 | NE | 3.8 x 4.2 (16 m2) | 1 | yes | 1 | - |
| b39 | shed | Shed_02_square | 8833.5 | 2636.7 | 63 | NE | 4.4 x 3.7 (16.3 m2) | 2 | yes | 1 | - |
| b40 | house | House_Mountain_E_1I01_short | 8767.8 | 2627.6 | 117 | SE | 17.5 x 11.6 (203 m2) | 2 | yes | - | - |
| b41 | garage | Workshop_02_grey | 8787.7 | 2909.3 | -30 | NW | 8.9 x 15.5 (138 m2) | 1 | yes | 1 | - |
| b42 | shed | Shed_02_big_V1 | 8752.5 | 2624.4 | 112 | E | 6.5 x 3.7 (24.1 m2) | 2 | yes | 2 | - |
| b43 | farm-small | Henhouse_01 | 8750.3 | 2624.7 | -69 | W | 3.3 x 1.2 (4 m2) | - | no | - | - |
| b44 | farmhouse | FarmHouse_E_1L01_Wood | 8664 | 2733.6 | -107 | W | 16.2 x 21.2 (343.4 m2) | 2 | yes | - | - |
| b45 | shed | Shed_02_line | 8947 | 2658.4 | -87 | W | 6.6 x 2.8 (18.5 m2) | 1 | yes | 1 | - |
| b46 | shed | Shed_02_line | 8651.9 | 2717.5 | 75 | E | 6.6 x 2.8 (18.5 m2) | 1 | yes | 1 | - |
| b47 | farm-small | Henhouse_01 | 8652.8 | 2711.7 | 73 | E | 3.3 x 1.2 (4 m2) | - | no | - | - |
| b48 | shed | Door_HouseAddon_Shed_E_L_EXT_COV_01 | 8792.7 | 2591.8 | 106 | E | 1.9 x 0.1 (0.2 m2) | - | no | ? | - |
| b49 | shed | Door_HouseAddon_Shed_E_R_EXT_COV_01 | 8791.7 | 2588.6 | -74 | W | 1.7 x 0.1 (0.2 m2) | - | no | ? | - |
| b50 | shed | Door_HouseAddon_Shed_E_R_EXT_COV_02 | 8799.7 | 2587.5 | -74 | W | 1.6 x 0.1 (0.2 m2) | - | no | ? | - |
| b51 | farm | Barn_E_02 | 8795.6 | 2587.3 | 106 | E | 9.5 x 8.5 (80.8 m2) | 0 | unknown | 4 | - |
| b52 | shed | Door_HouseAddon_Shed_E_R_EXT_COV_02 | 8791.3 | 2587.3 | 106 | E | 1.6 x 0.1 (0.2 m2) | - | no | ? | - |

Footprint: `catalog` and `measure` are the model's own extents turned by the yaw; `world-bounds` is the engine's axis-aligned box. Yaw is Enfusion's (0 faces +z north, 90 faces +x east). Interior `yes` means door entities and a walkable floor (a heuristic, not walked); `unknown` means door entities but no walkable floor. Entrances are the doors on the outline; `?` means the building was not found in the engine dump. Furniture is the count of furnishing props inside the footprint where the place file has it.

## Notable props

| Kind | Vanilla prefab | x | z | Distance |
| --- | --- | --- | --- | --- |
| bus-shelter | SignBusStop_01 | 8814.3 | 2784.7 | 21.2 m |
| poster-column | PosterColumn_01 | 8818.7 | 2786.5 | 23 m |
| bench | BenchStreet_02 | 8821.8 | 2786.2 | 23.1 m |
| phone-booth | PhoneBooth_E_01 | 8825.1 | 2786.8 | 24.6 m |
| market-stand | MarketStand_01_Umbrella | 8793.2 | 2753.1 | 26 m |
| bench | BenchStreet_02 | 8838.3 | 2746.4 | 27.4 m |
| market-stand | MarketStand_01_Umbrella | 8788.8 | 2763.7 | 28.2 m |
| market-stand | MarketStand_01_Umbrella | 8786 | 2767.5 | 31.3 m |
| notice-board | MessageBoard_01_filled_V3 | 8847.3 | 2747.6 | 34.3 m |
| bench | BenchStreet_02 | 8851.7 | 2748.1 | 38 m |
| bench | BenchStreet_01_yellow_red | 8792.9 | 2795.1 | 39.7 m |
| bench | BenchStreet_01_red | 8808 | 2724.3 | 40.4 m |
| bench | BenchStreet_01_red | 8808.6 | 2722.2 | 42.3 m |
| bench | BenchWooden_02_Worn | 8818.3 | 2807.8 | 44.2 m |
| market-stand | MarketStand_01 | 8816.1 | 2807.9 | 44.3 m |
| bench | BenchWooden_02_Worn | 8783.1 | 2792.6 | 44.6 m |
| bench | BenchStreet_01_red | 8849.7 | 2732.5 | 45.1 m |
| bench | BenchWooden_02_Worn | 8820.4 | 2808.6 | 45.1 m |
| bench | BenchWooden_02_Worn | 8782.3 | 2794.4 | 46.4 m |
| well | Well_02_red | 8775.5 | 2791.3 | 49.9 m |
| bench | BenchStreet_02 | 8869.1 | 2756.3 | 52.6 m |
| bench | BenchStreet_01_red | 8780.7 | 2817.3 | 64.8 m |
| pier-or-dock | PierWooden_01_10m | 8881.5 | 2771.8 | 65 m |
| bench | BenchStreet_01_green | 8854.6 | 2704.7 | 69.9 m |
| bench | BenchStreet_01_red | 8769.8 | 2815.1 | 69.9 m |
| well | Well_02_blue | 8866 | 2695.1 | 84.2 m |
| well | Well_02_blue | 8804.2 | 2847.6 | 85 m |
| shrine | CalvaryLarge_01 | 8831.3 | 2673.5 | 91.2 m |
| bench | BenchStreet_02 | 8836 | 2668.9 | 96.6 m |
| bus-shelter | SignBusStop_01 | 8844.2 | 2670.7 | 96.8 m |
| bench | BenchStreet_01_green | 8875.9 | 2669.6 | 110.9 m |
| bench | BenchStreet_01_green | 8877 | 2667.8 | 113 m |
| well | Well_02_red | 8924.6 | 2799.8 | 113.6 m |
| well | Well_02_blue | 8836.5 | 2639.9 | 125.2 m |
| bench | BenchStreet_01_yellow_red | 8764.5 | 2632.1 | 141.6 m |
| bench | BenchWooden_02_Worn | 8672.8 | 2722.6 | 149.9 m |
| bench | BenchWooden_02_Worn | 8670.8 | 2722.1 | 152 m |

Counted, not listed: 13 street-lamp, 3 manhole.

## Free plots

| Id | x | z | Size (m) | Area (m2) | Ground (m) | Nearest road | Nearest building | From centre |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| p1 | 8916 | 2851.6 | 94 x 68 | 6392 | 94.1 to 107 | NE-SW road r04 67 m | b32 farm 35.8 m | 132.5 m |
| p2 | 8677 | 2798.6 | 56 x 110 | 6160 | 111.3 to 121.5 | E-W road r21 82.6 m | b44 farmhouse 56.8 m | 144.3 m |
| p3 | 8935 | 2704.6 | 60 x 82 | 4920 | 95.3 to 101.1 | N-S SplineShapeEntity r14 54.7 m | b45 shed 44.2 m | 131.9 m |
| p4 | 8859 | 2911.6 | 80 x 48 | 3840 | 101.5 to 111.3 | NW-SE SplineShapeEntity r07 53 m | b34 castle 56.4 m | 153.8 m |
| p5 | 8735 | 2670.6 | 60 x 58 | 3480 | 102.5 to 112.6 | E-W road r21 37.2 m | b40 house 45.4 m | 124 m |
| p6 | 8712 | 2875.6 | 66 x 40 | 2640 | 105.2 to 115.3 | NW-SE road r17 41.7 m | b28 farm 48.9 m | 153.5 m |
| p7 | 8848 | 2868.6 | 38 x 34 | 1292 | 96.6 to 101.6 | NW-SE SplineShapeEntity r07 31 m | b34 castle 26.7 m | 109.5 m |
| p8 | 8926 | 2646.6 | 34 x 30 | 1020 | 92.8 to 97.3 | N-S SplineShapeEntity r10 29.5 m | b45 shed 21.2 m | 159.9 m |

plots are open rectangles at least 10 m on the short side, kept 2.5 m off buildings, 4.5 m off a road's centre line, 2 m off a tree, on ground under 12 degrees; axis aligned, not the best use of the land

## Interiors

![pub, inside (looking 000 deg)](img/interior-b01-in000.jpg)

![pub, inside (looking 090 deg)](img/interior-b01-in090.jpg)

![pub, inside (looking 270 deg)](img/interior-b01-in270.jpg)

![pub, inside (wide)](img/interior-b01-wide.jpg)

## Limits of this dossier

- buildings (types, footprints, floors, interiors) are read from the Everon catalog, docs/everon/catalog-buildings.json; 41 of 52 matched an entity of the engine dump, which adds the door positions, and the other 11 have no entrances listed
- 11 quay, pier and waterworks pieces are counted, not listed

## Prefab references

Every distinct building prefab, as the world file refers to it.

| Prefab | Type | Count |
| --- | --- | --- |
| `{2727C76FA6C96B21}Prefabs/Structures/Commercial/Pubs/PubVillage_E_2L01/PubVillage_E_2L01_V4_UGrocha.et` | pub | 1 |
| `{38A5F3E4578087AB}Prefabs/Structures/Houses/Town/House_Town_E_2I01/House_Town_E_2I01.et` | townhouse | 1 |
| `{E005876522A8CE1D}Prefabs/Structures/Agriculture/Henhouse/Henhouse_01/Henhouse_01.et` | farm-small | 6 |
| `{E7EC0E80F0645DFE}Prefabs/Structures/Houses/Town/House_Town_E_2I03/House_Town_E_2I03.et` | townhouse | 1 |
| `{1E6FF35236AFF31C}Prefabs/Structures/Houses/Village/House_Village_E_1I04/House_Village_E_1I04t_red.et` | house | 1 |
| `{6FA58B435F69B179}Prefabs/Structures/Houses/Shed/Shed_02/Shed_02_big_V1.et` | shed | 3 |
| `{DC1CA32A90006916}Prefabs/Structures/Houses/Village/HouseAddon_Workshop_E_01/HouseAddon_Workshop_E_01.et` | shed | 1 |
| `{8597237EA3C59701}Prefabs/Structures/Houses/Shed/Shed_03/Shed_03.et` | shed | 1 |
| `{D424A3CD07F7A6F0}Prefabs/Structures/Houses/Village/House_Village_E_1I08/House_Village_E_1I08t.et` | house | 1 |
| `{D61A7F2891D457C6}Prefabs/Structures/Houses/Shed/Shed_02/Shed_02_square.et` | shed | 3 |
| `{366759CF520BC4CA}Prefabs/Structures/Houses/Village/House_Village_E_1I03/Furniture/House_Village_E_1I03_Furniture.et` | house | 1 |
| `{F08D8E78433D713A}Prefabs/Structures/Houses/Shed/Shed_01/Shed_01.et` | shed | 1 |
| `{8590602F727399F4}Prefabs/Structures/Houses/Shed/Shed_02/Shed_02_small.et` | shed | 1 |
| `{3299E6F34CE40185}Prefabs/Structures/Agriculture/Greenhouse/Greenhouse_01/Greenhouse_01.et` | farm-small | 3 |
| `{4942F5A04C472230}Prefabs/Structures/Houses/Village/House_Village_E_1I04/House_Village_E_1I04sf_red.et` | house | 1 |
| `{1F0A3A2A077ED92F}Prefabs/Structures/Houses/Village/House_Village_E_1I02/Furniture/House_Village_E_1I02_Furniture.et` | house | 1 |
| `{24BA2E136E8815C2}Prefabs/Structures/Houses/Shed/Shed_02/Shed_02_line.et` | shed | 3 |
| `{5A81BD9171FC3B07}Prefabs/Structures/Ruins/HouseRuins/HouseRuin_01/HouseRuin_01_BrickPile_Big.et` | ruin | 2 |
| `{5CDDDFB2D698DCC3}Prefabs/Structures/Ruins/HouseRuins/HouseRuin_01/HouseRuin_01_WoodPile.et` | ruin | 1 |
| `{F7919E01B9B17B3E}Prefabs/Structures/Ruins/HouseRuins/HouseRuin_01/HouseRuin_01_BrickPile_Small.et` | ruin | 1 |
| `{9CFA6E8952B4E00D}Prefabs/Structures/Ruins/HouseRuins/HouseRuin_01/HouseRuin_01_Wall.et` | ruin | 1 |
| `{99F6E8E52B71B137}Prefabs/Structures/Agriculture/Barn/Barn_E_01/Barn_E_01.et` | farm | 1 |
| `{4B531C06224FA250}Prefabs/Structures/BuildingParts/Doors/Door_HouseAddon_Shed_E_R_EXT_COV_02.et` | shed | 4 |
| `{B2172573ED15AA82}Prefabs/Structures/Houses/Village/House_Village_E_1L03/House_Village_E_1L03t.et` | house | 1 |
| `{270728E69E8B2D7E}Prefabs/Structures/BuildingParts/Doors/Door_HouseAddon_Shed_E_R_EXT_COV_01.et` | shed | 2 |
| `{F5A2DC0597B53E19}Prefabs/Structures/Agriculture/Barn/Barn_E_02/Barn_E_02.et` | farm | 2 |
| `{ADDA5472F867C249}Prefabs/Structures/Cultural/Castles/Castle_01_Bridge.et` | castle | 1 |
| `{9D6C69116A1DE3B0}Prefabs/Structures/BuildingParts/Doors/Door_HouseAddon_Shed_E_L_EXT_COV_01.et` | shed | 2 |
| `{EDBC0E94793BA9F1}Prefabs/Structures/Houses/Village/House_Village_E_1I01/House_Village_E_1I01.et` | house | 1 |
| `{678574044F58E1CA}Prefabs/Structures/Houses/Village/House_Mountain_E_1I01/House_Mountain_E_1I01_short.et` | house | 1 |
| `{CF7E43120709D9BE}Prefabs/Structures/Industrial/Houses/Workshop_02/Workshop_02_grey.et` | garage | 1 |
| `{18B2439FBF6CADFD}Prefabs/Structures/Houses/Farm/FarmHouse_E_1L01/FarmHouse_E_1L01_Wood.et` | farmhouse | 1 |

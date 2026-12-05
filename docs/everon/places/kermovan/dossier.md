# Kermovan: location dossier

Generated 2026-12-05 by `tools\cli scout`. Do not edit by hand; run `tools\cli scout "Kermovan" --radius 190` to refresh. The machine-readable twin is `dossier.json`.

- **Place:** Kermovan (urban), from the map's own label
- **Centre:** x 6367.384, z 9664.13, ground 9.46 m; **radius** 190 m
- **World:** Worlds/CoreOnEveron/CoreOnEveron.ent, Arma Reforger build 26639613 (installed 2026-11-27)
- **Other labels nearby:** Lighthouse (other, 116 m E); Boulder Cape (natural, 342 m E); Tyrone Bay (aquatic, 390 m SW); power plant (urban, 577 m W)

## At a glance

88 buildings (3 homes, 2 civic, 47 ruins), 27 enterable (a door entity below them), 42 entrances from outside among 74 door entities; 11 road(s), 2 junction(s); 87 notable props; 504 trees, bushes and other generated vegetation; 8 free plot(s).

| Type | Count |
| --- | --- |
| ruin | 47 |
| port | 15 |
| shed | 14 |
| military | 2 |
| house | 2 |
| recreation | 2 |
| farm | 2 |
| farm-small | 1 |
| farmhouse | 1 |
| garage | 1 |
| industrial | 1 |

## Overview

![from above, north up](img/overview-top.jpg)

![from above, north up, the mapped buildings labelled](img/overview-top-labelled.jpg)

![wide, from the south](img/overview-wide.jpg)

![from the west](img/overview-ob270.jpg)

![from the north](img/overview-ob000.jpg)

![from the east](img/overview-ob090.jpg)

## Terrain

- ground 0 to 19.4 m (19.4 m of relief) within 190 m; mean 7.7 m
- 24% of the ground is under 3 degrees, 44% 3 to 8, 10% over 15
- overall the ground falls 1.8 degrees toward the S
- steepest ground 36.3 degrees at 6497.4, 9629.1
- open water (the sea or a lake) is 77.6 m away to the S (27% of the circle is water)

## Roads and junctions

**Main street:** E-W road r06, 13 buildings within 25 m of it; its busiest stretch is at x 6340, z 9591.3.

![E-W road r06 (E-W), looking along it](img/main-street-wide.jpg)

![from the east](img/main-street-ob090.jpg)

| Id | Road | Length in radius (m) | Points |
| --- | --- | --- | --- |
| r01 | NW-SE road r01 | 238.5 | 15 |
| r02 | E-W road r02 | 241.7 | 3 |
| r05 | NW-SE road r05 | 166.8 | 9 |
| r06 | E-W road r06 | 265.1 | 7 |
| r07 | E-W road r07 | 84.8 | 11 |
| r08 | E-W road r08 | 17.7 | 2 |
| r09 | E-W road r09 | 17.7 | 2 |
| r10 | E-W road r10 | 117.6 | 7 |
| r11 | E-W road r11 | 137.9 | 3 |
| r12 | NW-SE road r12 | 112.8 | 9 |
| r13 | E-W road r13 | 14.4 | 2 |

| x | z | Kind | Arms | Roads |
| --- | --- | --- | --- | --- |
| 6351.1 | 9645.4 | bend-or-join | 2 | r02, r13 |
| 6359 | 9643.3 | bend-or-join | 2 | r10, r13 |

## Civic candidates

Public-facing buildings a town plan would use (church, chapel, government, police, fire, pub, shop, fuel station, hotel, recreation), nearest first. Each links its pictures.

| Id | Type | Vanilla prefab | Distance | Footprint | Floors | Interior | Entrances |
| --- | --- | --- | --- | --- | --- | --- | --- |
| b15 | recreation | Cottage_E_01 | 50.8 m S | 6 x 9.4 m (56.4 m2) | 1 | yes | - |
| b45 | recreation | Cottage_E_01 | 90.4 m W | 6 x 9.4 m (56.4 m2) | 1 | yes | - |

### b15 recreation: Cottage_E_01

`{9562159FDE627B33}Prefabs/Structures/Recreation/Houses/Cottage_E_01/Cottage_E_01.et` at x 6361.8, z 9613.6, facing NW; footprint 6 x 9.4 m; interior yes (catalog: 1 door entity and a walkable floor (1 floor)).

![recreation, from the front](img/civic-b15-wide.jpg)

![recreation, from the east](img/civic-b15-ob090.jpg)

### b45 recreation: Cottage_E_01

`{9562159FDE627B33}Prefabs/Structures/Recreation/Houses/Cottage_E_01/Cottage_E_01.et` at x 6277.3, z 9657.1, facing SE; footprint 6 x 9.4 m; interior yes (catalog: 1 door entity and a walkable floor (1 floor)).

![recreation, from the front](img/civic-b45-wide.jpg)

![recreation, from the east](img/civic-b45-ob090.jpg)

## All buildings

| Id | Type | Vanilla prefab | x | z | Yaw | Facing | Footprint (m) | Floors | Interior | Entrances | Furniture |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| b01 | farm-small | Greenhouse_01 | 6361 | 9662.8 | -66 | NW | 3.8 x 4.2 (16 m2) | 1 | yes | 1 | - |
| b02 | ruin | HouseRuin_01_BrickPile_Small | 6383.4 | 9660.4 | 166 | S | 2.8 x 2.7 (7.4 m2) | 0 | no | - | - |
| b03 | ruin | HouseRuin_01_BrickPile_Big | 6381.1 | 9651.6 | -163 | S | 4.9 x 4.6 (22.6 m2) | 0 | no | - | - |
| b04 | ruin | HouseRuin_01_Corner | 6383.2 | 9653.7 | 99 | E | 6.3 x 5.1 (32.1 m2) | 0 | no | - | - |
| b05 | ruin | HouseRuin_01_Wall | 6388 | 9659.7 | -171 | S | 11.6 x 0.7 (8.1 m2) | 0 | no | - | - |
| b06 | ruin | HouseRuin_01_Wall | 6386.5 | 9650.1 | 11 | N | 11.6 x 0.7 (8.1 m2) | 0 | no | - | - |
| b07 | ruin | HouseRuin_01_BrickPile_Big | 6391.3 | 9659.1 | -83 | W | 4.9 x 4.6 (22.6 m2) | 0 | no | - | - |
| b08 | farmhouse | FarmHouse_E_1L01 | 6341.5 | 9672.2 | -73 | W | 16.2 x 21.2 (343.4 m2) | 2 | yes | - | - |
| b09 | ruin | HouseRuin_01_BrickPile_Small | 6391.2 | 9649.1 | 42 | NE | 3.2 x 3.1 (10.1 m2) | 0 | no | - | - |
| b10 | military | FlagPole_01_empty | 6359.4 | 9634 | 0 | N | 0.1 x 0.3 (0 m2) | 0 | no | - | - |
| b11 | house | House_Wooden_E_1I02 | 6377.3 | 9624.4 | -72 | W | 14.8 x 13.1 (193.9 m2) | 2 | yes | 1 | - |
| b12 | garage | Workshop_02 | 6349.5 | 9624.1 | 104 | E | 8.9 x 15.5 (138 m2) | 1 | yes | 1 | - |
| b13 | shed | Shed_02_line | 6330.1 | 9688.6 | 110 | E | 6.6 x 2.8 (18.5 m2) | 1 | yes | 1 | - |
| b14 | house | House_Wooden_E_1I01 | 6334.4 | 9628.3 | -75 | W | 13.5 x 7.1 (95.9 m2) | 2 | yes | 1 | - |
| b15 | recreation | Cottage_E_01 | 6361.8 | 9613.6 | -40 | NW | 6 x 9.4 (56.4 m2) | 1 | yes | - | - |
| b16 | ruin | HouseRuin_01_BrickPile_Big | 6317.8 | 9632.7 | 143 | SE | 5.4 x 5 (26.9 m2) | 0 | no | - | - |
| b17 | shed | Shed_02_big_V1 | 6310 | 9677.9 | 27 | NE | 6.5 x 3.7 (24.1 m2) | 2 | yes | 2 | - |
| b18 | ruin | HouseRuin_01_BrickPile_Big | 6317.6 | 9631 | 141 | SE | 4.5 x 4.2 (19 m2) | 0 | no | - | - |
| b19 | ruin | HouseRuin_01_WoodPile | 6317.5 | 9629.1 | 98 | E | 5.5 x 5 (27.5 m2) | 0 | no | - | - |
| b20 | ruin | HouseRuin_01_BrickPile_Small | 6316 | 9630.3 | -54 | NW | 2.8 x 2.7 (7.7 m2) | 0 | no | - | - |
| b21 | shed | Door_HouseAddon_Shed_E_R_EXT_COV_02 | 6367.4 | 9600.2 | -163 | S | 1.6 x 0.1 (0.2 m2) | - | no | ? | - |
| b22 | shed | Shed_02_big_V1 | 6380 | 9598.9 | -169 | S | 6.5 x 3.7 (24.1 m2) | 2 | yes | 2 | - |
| b23 | ruin | HouseRuin_01_BrickPile_Big | 6307.3 | 9635.3 | 92 | E | 5.3 x 5 (26.4 m2) | 0 | no | - | - |
| b24 | shed | Shed_02_big_V1 | 6325.3 | 9611 | 106 | E | 6.5 x 3.7 (24.1 m2) | 2 | yes | 2 | - |
| b25 | farm | Barn_E_02 | 6367.5 | 9596.1 | 17 | N | 9.5 x 8.5 (80.8 m2) | 0 | unknown | 4 | - |
| b26 | ruin | HouseRuin_01_BrickPile_Big | 6305.8 | 9634.2 | 1 | N | 4.7 x 4.4 (20.8 m2) | 0 | no | - | - |
| b27 | shed | Door_HouseAddon_Shed_E_L_EXT_COV_01 | 6362.9 | 9593.2 | 17 | N | 1.9 x 0.1 (0.2 m2) | - | no | ? | - |
| b28 | shed | Door_HouseAddon_Shed_E_R_EXT_COV_02 | 6307.2 | 9625.8 | -163 | S | 1.6 x 0.1 (0.2 m2) | - | no | ? | - |
| b29 | shed | Door_HouseAddon_Shed_E_R_EXT_COV_01 | 6366.2 | 9592.2 | -163 | S | 1.7 x 0.1 (0.2 m2) | - | no | ? | - |
| b30 | ruin | HouseRuin_01_BrickPile_Big | 6302.1 | 9633.4 | 69 | E | 5.2 x 4.8 (24.9 m2) | 0 | no | - | - |
| b31 | shed | Door_HouseAddon_Shed_E_R_EXT_COV_02 | 6367.5 | 9591.8 | 17 | N | 1.6 x 0.1 (0.2 m2) | - | no | ? | - |
| b32 | ruin | HouseRuin_01_BrickPile_Big | 6299.1 | 9638.2 | 69 | E | 5.2 x 4.8 (24.9 m2) | 0 | no | - | - |
| b33 | farm | Barn_E_02 | 6307.4 | 9621.7 | 17 | N | 9.5 x 8.5 (80.8 m2) | 0 | unknown | 4 | - |
| b34 | ruin | HouseRuin_01_BrickPile_Small | 6298.9 | 9636.7 | 12 | N | 2.7 x 2.6 (7 m2) | 0 | no | - | - |
| b35 | ruin | HouseRuin_01_BrickPile_Big | 6299 | 9633.4 | 155 | SE | 5.2 x 4.8 (24.9 m2) | 0 | no | - | - |
| b36 | industrial | PortableCabin_E_01_beige | 6422.4 | 9612.8 | 0 | N | 3.8 x 6.4 (24.3 m2) | 2 | yes | 1 | - |
| b37 | shed | Door_HouseAddon_Shed_E_R_EXT_COV_02 | 6307.3 | 9617.4 | 17 | N | 1.6 x 0.1 (0.2 m2) | - | no | ? | - |
| b38 | shed | Door_HouseAddon_Shed_E_R_EXT_COV_01 | 6306 | 9617.8 | -163 | S | 1.7 x 0.1 (0.2 m2) | - | no | ? | - |
| b39 | shed | Shed_03_wide | 6403.3 | 9595.5 | -174 | S | 12.3 x 3.9 (48 m2) | 0 | no | - | - |
| b40 | shed | Shed_03 | 6294.1 | 9635.5 | -161 | S | 6.8 x 3.9 (26.5 m2) | 0 | no | - | - |
| b41 | shed | Door_HouseAddon_Shed_E_L_EXT_COV_01 | 6302.8 | 9618.8 | 17 | N | 1.9 x 0.1 (0.2 m2) | - | no | ? | - |
| b42 | ruin | HouseRuin_01_Corner | 6431.5 | 9615.2 | -175 | S | 6.3 x 5.1 (32.1 m2) | 0 | no | - | - |
| b43 | ruin | HouseRuin_01_Windows | 6428.5 | 9609.8 | 92 | E | 10.7 x 0.7 (7.5 m2) | 0 | no | - | - |
| b44 | ruin | HouseRuin_01_Corner | 6430.9 | 9603.8 | -175 | S | 6.3 x 5.1 (32.1 m2) | 0 | no | - | - |
| b45 | recreation | Cottage_E_01 | 6277.3 | 9657.1 | 154 | SE | 6 x 9.4 (56.4 m2) | 1 | yes | - | - |
| b46 | ruin | HouseRuin_01_Entry | 6437.5 | 9605.3 | 6 | N | 10.9 x 0.7 (7.6 m2) | 0 | no | - | - |
| b47 | ruin | HouseRuin_01_Wall | 6440.7 | 9604.9 | -88 | W | 11.6 x 0.7 (8.1 m2) | 0 | no | - | - |
| b48 | military | FlagPole_01_empty | 6314.1 | 9558 | 0 | N | 0.1 x 0.3 (0 m2) | 0 | no | - | - |
| b49 | ruin | HouseRuin_01_Windows | 6406.1 | 9827.5 | 0 | N | 10.7 x 0.7 (7.5 m2) | 0 | no | - | - |
| b50 | ruin | HouseRuin_01_BrickPile_Big | 6408.7 | 9827.2 | 32 | NE | 4.7 x 4.4 (20.8 m2) | 0 | no | - | - |
| b51 | ruin | HouseRuin_01_BrickPile_Big | 6400.3 | 9829.7 | 164 | S | 5.1 x 4.7 (24 m2) | 0 | no | - | - |
| b52 | ruin | HouseRuin_01_BrickPile_Big | 6396.9 | 9830.8 | 79 | E | 4.8 x 4.5 (21.2 m2) | 0 | no | - | - |
| b53 | ruin | HouseRuin_01_Corner | 6400.4 | 9830.2 | 90 | E | 6.3 x 5.1 (32.1 m2) | 0 | no | - | - |
| b54 | ruin | HouseRuin_01_BrickPile_Big | 6415.8 | 9827.1 | 48 | NE | 5 x 4.7 (23.5 m2) | 0 | no | - | - |
| b55 | ruin | HouseRuin_01_BrickPile_Big | 6420.1 | 9828.5 | -48 | NW | 5.2 x 4.8 (24.9 m2) | 0 | no | - | - |
| b56 | ruin | HouseRuin_01_BrickPile_Big | 6412.9 | 9830.9 | -125 | SW | 5 x 4.7 (23.5 m2) | 0 | no | - | - |
| b57 | ruin | HouseRuin_01_Corner | 6419.3 | 9829.2 | 0 | N | 6.3 x 5.1 (32.1 m2) | 0 | no | - | - |
| b58 | ruin | HouseRuin_01_BrickPile_Big | 6396.2 | 9835.7 | 92 | E | 5.2 x 4.8 (24.9 m2) | 0 | no | - | - |
| b59 | ruin | HouseRuin_01_BrickPile_Big | 6400.1 | 9836 | 133 | SE | 5.2 x 4.8 (24.9 m2) | 0 | no | - | - |
| b60 | ruin | HouseRuin_01_Chimney | 6405.1 | 9835.2 | 179 | S | 1.4 x 1.3 (1.8 m2) | 0 | no | - | - |
| b61 | ruin | HouseRuin_01_BrickPile_Big | 6404.3 | 9835.5 | 139 | SE | 4.7 x 4.4 (20.8 m2) | 0 | no | - | - |
| b62 | ruin | HouseRuin_01_Wall | 6402.8 | 9836 | 1 | N | 11.6 x 0.7 (8.1 m2) | 0 | no | - | - |
| b63 | ruin | HouseRuin_01_BrickPile_Big | 6406.8 | 9835.5 | -132 | SW | 5.5 x 5.1 (27.9 m2) | 0 | no | - | - |
| b64 | ruin | HouseRuin_01_Wall | 6398.1 | 9837.4 | 89 | E | 11.6 x 0.7 (8.1 m2) | 0 | no | - | - |
| b65 | ruin | HouseRuin_01_BrickPile_Big | 6411.9 | 9835.1 | -127 | SW | 4.6 x 4.3 (19.5 m2) | 0 | no | - | - |
| b66 | ruin | HouseRuin_01_BrickPile_Big | 6412.9 | 9835.2 | -125 | SW | 5 x 4.7 (23.5 m2) | 0 | no | - | - |
| b67 | ruin | HouseRuin_01_Wall | 6413 | 9836 | -91 | W | 11.6 x 0.7 (8.1 m2) | 0 | no | - | - |
| b68 | ruin | HouseRuin_01_Entry | 6417.8 | 9836 | 0 | N | 10.9 x 0.7 (7.6 m2) | 0 | no | - | - |
| b69 | ruin | HouseRuin_01_BrickPile_Big | 6398.9 | 9841.3 | -77 | W | 4.8 x 4.5 (21.7 m2) | 0 | no | - | - |
| b70 | ruin | HouseRuin_01_BrickPile_Big | 6404.8 | 9840.2 | 5 | N | 5.4 x 5 (26.9 m2) | 0 | no | - | - |
| b71 | ruin | HouseRuin_01_BrickPile_Big | 6418.1 | 9838.1 | 90 | E | 5 x 4.7 (23.5 m2) | 0 | no | - | - |
| b72 | ruin | HouseRuin_01_Wall | 6403.5 | 9842.7 | 0 | N | 11.6 x 0.7 (8.1 m2) | 0 | no | - | - |
| b73 | ruin | HouseRuin_01_BrickPile_Big | 6405.2 | 9843.9 | 169 | S | 4.9 x 4.6 (22.6 m2) | 0 | no | - | - |
| b74 | port | PierShed_01 | 6339.1 | 9607.2 | 19 | N | 13.6 x 14.8 (201.3 m2) | - | yes | ? | - |
| b75 | port | FishermanShed_01_V1 | 6348.6 | 9602.2 | -161 | S | 5 x 6.7 (33.5 m2) | - | yes | 1 | - |
| b76 | port | BoatShed_01 | 6357.2 | 9597.7 | -162 | S | 7 x 8.7 (60.9 m2) | - | yes | 3 | - |
| b77 | port | FishermanShed_01_V2 | 6314.4 | 9622.2 | -162 | S | 5 x 6.7 (33.5 m2) | - | yes | 1 | - |
| b78 | port | BoatShed_01 | 6320.3 | 9611.5 | -162 | S | 7 x 8.7 (60.9 m2) | - | yes | 3 | - |
| b79 | port | FishermanShed_02_V1 | 6373.3 | 9592.5 | -163 | S | 4.3 x 6.1 (26.2 m2) | - | yes | 1 | - |
| b80 | port | FishermanShed_02_V1 | 6301.8 | 9627.7 | -165 | S | 4.3 x 6.1 (26.2 m2) | - | yes | 1 | - |
| b81 | port | FishermanShed_01_V1 | 6296.2 | 9629 | -161 | S | 5 x 6.7 (33.5 m2) | - | yes | 1 | - |
| b82 | port | BoatShed_01 | 6318.6 | 9594.2 | -163 | S | 7 x 8.7 (60.9 m2) | - | yes | 3 | - |
| b83 | port | FishermanShed_02_V2 | 6286.6 | 9628.3 | -162 | S | 4.3 x 6.1 (26.2 m2) | - | yes | 1 | - |
| b84 | port | FishermanShed_02_V2 | 6420.3 | 9592.1 | -177 | S | 4.3 x 6.1 (26.2 m2) | - | yes | 1 | - |
| b85 | port | FishermanShed_01_V2 | 6426.9 | 9592.2 | -179 | S | 5 x 6.7 (33.5 m2) | - | yes | 1 | - |
| b86 | port | BoatShed_01 | 6429.7 | 9572.8 | 180 | S | 7 x 8.7 (60.9 m2) | - | yes | 3 | - |
| b87 | port | FishermanShed_01_V2 | 6250.6 | 9645.4 | -167 | S | 5 x 6.7 (33.5 m2) | - | yes | 1 | - |
| b88 | port | FishermanShed_02_V1 | 6246.1 | 9645.5 | -165 | S | 4.3 x 6.1 (26.2 m2) | - | yes | 1 | - |

Footprint: `catalog` and `measure` are the model's own extents turned by the yaw; `world-bounds` is the engine's axis-aligned box. Yaw is Enfusion's (0 faces +z north, 90 faces +x east). Interior `yes` means door entities and a walkable floor (a heuristic, not walked); `unknown` means door entities but no walkable floor. Entrances are the doors on the outline; `?` means the building was not found in the engine dump. Furniture is the count of furnishing props inside the footprint where the place file has it.

## Notable props

| Kind | Vanilla prefab | x | z | Distance |
| --- | --- | --- | --- | --- |
| well | Well_02_red | 6359.4 | 9668.7 | 9.2 m |
| bench | BenchStreet_01_red | 6350.7 | 9670.6 | 17.9 m |
| notice-board | MessageBoard_01_filled_V3 | 6345.5 | 9659.5 | 22.4 m |
| bench | BenchStreet_02 | 6342.1 | 9660.3 | 25.6 m |
| market-stand | MarketStand_01 | 6356.5 | 9635.3 | 30.8 m |
| phone-booth | PhoneBooth_E_01 | 6339.8 | 9641.4 | 35.7 m |
| notice-board | MessageBoard_01_filled_V5 | 6341.4 | 9621.3 | 50.1 m |
| market-stand | MarketStand_01 | 6309.6 | 9655.7 | 58.4 m |
| pier-or-dock | Pier_02 | 6330.4 | 9618.1 | 59 m |
| bench | BenchStreet_01_green | 6310.4 | 9679.8 | 59.2 m |
| market-stand | MarketStand_01_Umbrella | 6308.5 | 9656.4 | 59.4 m |
| market-stand | MarketStand_01 | 6335.1 | 9611.6 | 61.6 m |
| pier-or-dock | Pier_02 | 6326.9 | 9616.8 | 62.2 m |
| pier-or-dock | PierShed_01 | 6339.1 | 9607.2 | 63.5 m |
| pier-or-dock | Pier_02 | 6328.8 | 9612.4 | 64.5 m |
| pier-or-dock | Pier_02 | 6327.1 | 9606.7 | 70.1 m |
| bench | BenchWooden_02_Worn | 6296.6 | 9646.6 | 72.9 m |
| bench | BenchWooden_02_Worn | 6295.6 | 9649.9 | 73.2 m |
| pier-or-dock | PierWooden_01_pole_02 | 6351 | 9591.1 | 74.8 m |
| pier-or-dock | Pier_02 | 6325.4 | 9601 | 75.8 m |
| pier-or-dock | PierWooden_01_pole_02 | 6361.7 | 9588.4 | 75.9 m |
| pier-or-dock | PierWooden_01_pole_01 | 6334.7 | 9593.3 | 78 m |
| pier-or-dock | PierWooden_01_pole_01 | 6333.1 | 9593.7 | 78.3 m |
| pier-or-dock | PierWooden_01_pole_01 | 6326.6 | 9596.4 | 79 m |
| pier-or-dock | PierWooden_01_pole_01 | 6328.8 | 9593.9 | 80.2 m |
| pier-or-dock | PierWooden_01_pole_02 | 6325.7 | 9594.5 | 81.1 m |
| pier-or-dock | Pier_02 | 6323.7 | 9595.3 | 81.5 m |
| pier-or-dock | PierWooden_01_pole_01 | 6328.5 | 9592 | 81.9 m |
| pier-or-dock | PierCover_04 | 6322.2 | 9595.2 | 82.4 m |
| pier-or-dock | PierWooden_01_pole_01 | 6328 | 9590.4 | 83.6 m |
| pier-or-dock | PierWooden_01_25m | 6338.4 | 9584.2 | 85 m |
| pier-or-dock | PierWooden_01_pole_01 | 6327.6 | 9588.6 | 85.3 m |
| pier-or-dock | PierWooden_01_pole_02 | 6334.2 | 9584.9 | 85.8 m |
| pier-or-dock | PierWooden_01_pole_02 | 6380.7 | 9578.9 | 86.3 m |
| pier-or-dock | PierWooden_01_pole_01 | 6327.2 | 9587.1 | 86.9 m |
| pier-or-dock | Pier_02 | 6322 | 9589.6 | 87.3 m |
| pier-or-dock | PierWooden_01_pole_01 | 6384.5 | 9577.4 | 88.4 m |
| pier-or-dock | PierWooden_01_pole_02 | 6363.9 | 9575.7 | 88.5 m |
| pier-or-dock | PierWooden_01_pole_02 | 6332.9 | 9580.6 | 90.3 m |
| pier-or-dock | PierWooden_01_pole_02 | 6362.6 | 9571.4 | 92.9 m |
| pier-or-dock | Pier_02 | 6320.4 | 9583.8 | 93 m |
| pier-or-dock | PierWooden_01_25m_destroyed | 6297.3 | 9599.6 | 95.3 m |
| pier-or-dock | PierWooden_01_pole_02 | 6331.4 | 9575.5 | 95.7 m |
| pier-or-dock | PierWooden_01_pole_02 | 6361.1 | 9566.3 | 98 m |
| pier-or-dock | PierWooden_01_pole_02 | 6273 | 9636.8 | 98.3 m |
| pier-or-dock | PierWooden_01_25m_abandoned | 6401.3 | 9571.8 | 98.4 m |
| pier-or-dock | PierWooden_01_pole_02 | 6412.5 | 9576.6 | 98.4 m |
| pier-or-dock | PierWooden_01_pole_02 | 6306.5 | 9586.6 | 98.6 m |
| pier-or-dock | Pier_02 | 6318.7 | 9578.1 | 98.9 m |
| pier-or-dock | PierWooden_01_pole_02 | 6330 | 9572.3 | 99.2 m |
| pier-or-dock | PierWooden_01_pole_02 | 6360 | 9562.9 | 101.5 m |
| pier-or-dock | PierWooden_01_pole_02 | 6329.3 | 9569 | 102.5 m |
| pier-or-dock | PierWooden_01_pole_02 | 6270.4 | 9630.6 | 102.6 m |
| pier-or-dock | PierWooden_01_pole_02 | 6359 | 9559.8 | 104.7 m |
| pier-or-dock | Pier_02 | 6317 | 9572.4 | 104.7 m |
| pier-or-dock | PierWooden_01_pole_02 | 6422.5 | 9574.1 | 105.5 m |
| pier-or-dock | PierWooden_01_25m_abandoned | 6281.8 | 9602.5 | 105.5 m |
| pier-or-dock | PierWooden_01_pole_02 | 6328.3 | 9565.5 | 106 m |
| pier-or-dock | PierWooden_01_pole_02 | 6358 | 9556.3 | 108.2 m |
| pier-or-dock | PierWooden_01_25m | 6331 | 9562.1 | 108.3 m |
| pier-or-dock | PierWooden_01_pole_02 | 6430.5 | 9575 | 109.2 m |
| pier-or-dock | PierWooden_01_pole_02 | 6327.2 | 9562.3 | 109.5 m |
| pier-or-dock | PierWooden_01_25m_destroyed | 6416.6 | 9566 | 109.8 m |
| pier-or-dock | PierWooden_01_pole_02 | 6265.9 | 9620.6 | 110.4 m |
| pier-or-dock | PierWooden_01_pole_02 | 6357 | 9553 | 111.6 m |
| pier-or-dock | Pier_01 | 6312.2 | 9561.3 | 116.6 m |
| pier-or-dock | PierWooden_01_pole_02 | 6298.4 | 9566.4 | 119.6 m |
| pier-or-dock | PierWooden_01_25m_destroyed | 6256.8 | 9618 | 119.8 m |
| pier-or-dock | PierWooden_01_10m | 6336.4 | 9547.8 | 120.4 m |
| pier-or-dock | PierWooden_01_pole_02 | 6260.9 | 9606.8 | 120.9 m |
| pier-or-dock | PierWooden_01_25m_destroyed | 6439.2 | 9566.7 | 121.1 m |
| pier-or-dock | PierWooden_01_pole_02 | 6451.5 | 9571.2 | 125.3 m |
| pier-or-dock | PierWooden_01_pole_02 | 6257.6 | 9598 | 128.2 m |
| pier-or-dock | PierWooden_01_25m_abandoned | 6234.9 | 9640 | 134.7 m |
| pier-or-dock | PierWooden_01_25m_abandoned | 6436.3 | 9543.5 | 138.9 m |
| pier-or-dock | PierWooden_01_pole_02 | 6476.1 | 9568 | 145.1 m |
| pier-or-dock | PierWooden_01_pole_02 | 6492.1 | 9578.8 | 151.1 m |
| pier-or-dock | PierWooden_01_pole_02 | 6491.3 | 9573.1 | 153.8 m |
| pier-or-dock | PierWooden_01_pole_01 | 6526.2 | 9594.9 | 173.3 m |
| pier-or-dock | PierWooden_01_pole_01 | 6527.6 | 9586.6 | 178 m |
| pier-or-dock | PierWooden_01_pole_01 | 6528.9 | 9580.3 | 181.9 m |
| pier-or-dock | PierWooden_01_pole_01 | 6529.4 | 9575.4 | 184.7 m |
| pier-or-dock | PierWooden_01_pole_01 | 6530.2 | 9570.5 | 187.7 m |

Counted, not listed: 2 manhole, 2 street-lamp.

## Free plots

| Id | x | z | Size (m) | Area (m2) | Ground (m) | Nearest road | Nearest building | From centre |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| p1 | 6309.4 | 9761.1 | 176 x 50 | 8800 | 10.2 to 18.5 | E-W road r02 93.3 m | b13 shed 71.9 m | 113 m |
| p2 | 6314.4 | 9809.1 | 82 x 42 | 3444 | 7.1 to 13.1 | NW-SE road r01 76.7 m | b58 ruin 82.9 m | 154.4 m |
| p3 | 6243.4 | 9717.1 | 84 x 34 | 2856 | 6.2 to 11.8 | E-W road r02 31.9 m | b45 recreation 64.6 m | 134.9 m |
| p4 | 6424.4 | 9666.1 | 50 x 48 | 2400 | 7.7 to 11.9 | E-W road r10 31.4 m | b07 ruin 30.9 m | 57 m |
| p5 | 6510.4 | 9590.1 | 42 x 44 | 1848 | 0.4 to 3 | E-W road r06 28.4 m | b47 ruin 70.2 m | 161 m |
| p6 | 6472.4 | 9712.1 | 26 x 48 | 1248 | 6.9 to 10.5 | NW-SE road r01 27.2 m | b07 ruin 93.5 m | 115.5 m |
| p7 | 6432.4 | 9624.1 | 94 x 12 | 1128 | 5.8 to 9.3 | E-W road r10 11.3 m | b42 ruin 6.4 m | 76.3 m |
| p8 | 6306.4 | 9698.1 | 38 x 28 | 1064 | 6.1 to 9.3 | E-W road r02 32.2 m | b17 shed 17.1 m | 69.8 m |

plots are open rectangles at least 10 m on the short side, kept 2.5 m off buildings, 4.5 m off a road's centre line, 2 m off a tree, on ground under 12 degrees; axis aligned, not the best use of the land

## Limits of this dossier

- buildings (types, footprints, floors, interiors) are read from the Everon catalog, docs/everon/catalog-buildings.json; 79 of 88 matched an entity of the engine dump, which adds the door positions, and the other 9 have no entrances listed
- 29 quay, pier and waterworks pieces are counted, not listed (the enterable ones, such as a boathouse, are listed as buildings)
- picture `interior b15` missing: look --interior returned no pictures (exit 3)
- picture `interior b45` missing: look --interior returned no pictures (exit 3)

## Prefab references

Every distinct building prefab, as the world file refers to it.

| Prefab | Type | Count |
| --- | --- | --- |
| `{3299E6F34CE40185}Prefabs/Structures/Agriculture/Greenhouse/Greenhouse_01/Greenhouse_01.et` | farm-small | 1 |
| `{F7919E01B9B17B3E}Prefabs/Structures/Ruins/HouseRuins/HouseRuin_01/HouseRuin_01_BrickPile_Small.et` | ruin | 4 |
| `{5A81BD9171FC3B07}Prefabs/Structures/Ruins/HouseRuins/HouseRuin_01/HouseRuin_01_BrickPile_Big.et` | ruin | 25 |
| `{AAB9EC1130878E02}Prefabs/Structures/Ruins/HouseRuins/HouseRuin_01/HouseRuin_01_Corner.et` | ruin | 5 |
| `{9CFA6E8952B4E00D}Prefabs/Structures/Ruins/HouseRuins/HouseRuin_01/HouseRuin_01_Wall.et` | ruin | 7 |
| `{CD370ECB385DE67A}Prefabs/Structures/Houses/Farm/FarmHouse_E_1L01/FarmHouse_E_1L01.et` | farmhouse | 1 |
| `{1A8791C2BC2B8B75}Prefabs/Structures/Military/Flags/FlagPole_01/FlagPole_01_empty.et` | military | 2 |
| `{4459413B98E2C9AD}Prefabs/Structures/Houses/Wooden/House_Wooden_E_1I02/House_Wooden_E_1I02.et` | house | 1 |
| `{4DC0293EF161C898}Prefabs/Structures/Industrial/Houses/Workshop_02/Workshop_02.et` | garage | 1 |
| `{24BA2E136E8815C2}Prefabs/Structures/Houses/Shed/Shed_02/Shed_02_line.et` | shed | 1 |
| `{C212C8AC6001F002}Prefabs/Structures/Houses/Wooden/House_Wooden_E_1I01/House_Wooden_E_1I01.et` | house | 1 |
| `{9562159FDE627B33}Prefabs/Structures/Recreation/Houses/Cottage_E_01/Cottage_E_01.et` | recreation | 2 |
| `{6FA58B435F69B179}Prefabs/Structures/Houses/Shed/Shed_02/Shed_02_big_V1.et` | shed | 3 |
| `{5CDDDFB2D698DCC3}Prefabs/Structures/Ruins/HouseRuins/HouseRuin_01/HouseRuin_01_WoodPile.et` | ruin | 1 |
| `{4B531C06224FA250}Prefabs/Structures/BuildingParts/Doors/Door_HouseAddon_Shed_E_R_EXT_COV_02.et` | shed | 4 |
| `{F5A2DC0597B53E19}Prefabs/Structures/Agriculture/Barn/Barn_E_02/Barn_E_02.et` | farm | 2 |
| `{9D6C69116A1DE3B0}Prefabs/Structures/BuildingParts/Doors/Door_HouseAddon_Shed_E_L_EXT_COV_01.et` | shed | 2 |
| `{270728E69E8B2D7E}Prefabs/Structures/BuildingParts/Doors/Door_HouseAddon_Shed_E_R_EXT_COV_01.et` | shed | 2 |
| `{E30E1250FD927736}Prefabs/Structures/Industrial/Houses/PortableCabin_E_01/PortableCabin_E_01_beige.et` | industrial | 1 |
| `{EF96889E35217E1E}Prefabs/Structures/Houses/Shed/Shed_03/Shed_03_wide.et` | shed | 1 |
| `{8597237EA3C59701}Prefabs/Structures/Houses/Shed/Shed_03/Shed_03.et` | shed | 1 |
| `{3E7CF4C5E180F5D1}Prefabs/Structures/Ruins/HouseRuins/HouseRuin_01/HouseRuin_01_Windows.et` | ruin | 2 |
| `{8C3EF42812208AB4}Prefabs/Structures/Ruins/HouseRuins/HouseRuin_01/HouseRuin_01_Entry.et` | ruin | 2 |
| `{4B2072D6C07CC8C1}Prefabs/Structures/Ruins/HouseRuins/HouseRuin_01/HouseRuin_01_Chimney.et` | ruin | 1 |
| `{3961F81016AAE7CD}Prefabs/Structures/Infrastructure/Naval/Sheds/PierShed_01/PierShed_01.et` | port | 1 |
| `{1FFA94F4319C780D}Prefabs/Structures/Infrastructure/Naval/Sheds/FishermanShed_01/FishermanShed_01_V1.et` | port | 2 |
| `{2B165B5BF9FE270D}Prefabs/Structures/Infrastructure/Naval/Sheds/BoatShed_01/BoatShed_01.et` | port | 4 |
| `{B952B23CBCF785AB}Prefabs/Structures/Infrastructure/Naval/Sheds/FishermanShed_01/FishermanShed_01_V2.et` | port | 3 |
| `{73AEA0148D58F723}Prefabs/Structures/Infrastructure/Naval/Sheds/FishermanShed_02/FishermanShed_02_V1.et` | port | 3 |
| `{B3F7E2710AE7762C}Prefabs/Structures/Infrastructure/Naval/Sheds/FishermanShed_02/FishermanShed_02_V2.et` | port | 2 |

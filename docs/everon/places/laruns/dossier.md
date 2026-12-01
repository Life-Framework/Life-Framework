# xz-7558-5541: location dossier

Generated 2026-12-01 by `tools\cli scout`. Do not edit by hand; run `tools\cli scout 7558,5541 --radius 60` to refresh. The machine-readable twin is `dossier.json`.

- **Place:** xz-7558-5541, from coordinates
- **Centre:** x 7558, z 5541, ground 82.2 m; **radius** 60 m
- **World:** Worlds/CoreOnEveron/CoreOnEveron.ent, Arma Reforger build 26639613 (installed 2026-11-27)
- **Other labels nearby:** SIX BELLS (natural, 270 m NW)

## At a glance

12 buildings (4 homes, 2 civic, 0 ruins), 8 enterable (a door entity below them), 21 entrances from outside among 57 door entities; 8 road(s), 6 junction(s); 25 notable props; 901 trees, bushes and other generated vegetation; 3 free plot(s).

| Type | Count |
| --- | --- |
| shed | 5 |
| house | 4 |
| chapel | 1 |
| pub | 1 |
| garage | 1 |

## Overview

![from above, north up](img/overview-top.jpg)

![wide, from the south](img/overview-wide.jpg)

![from the west](img/overview-ob270.jpg)

![from the north](img/overview-ob000.jpg)

![from the east](img/overview-ob090.jpg)

## Terrain

- ground 77.9 to 87.9 m (10 m of relief) within 60 m; mean 81.8 m
- 60% of the ground is under 3 degrees, 22% 3 to 8, 2% over 15
- overall the ground falls 2.8 degrees toward the NE
- steepest ground 28.8 degrees at 7503, 5526

## Roads and junctions

**Main street:** E-W road r01, 7 buildings within 25 m of it; its busiest stretch is at x 7571.7, z 5569.3.

![E-W road r01 (NW-SE), looking along it](img/main-street-wide.jpg)

![from the east](img/main-street-ob090.jpg)

| Id | Road | Length in radius (m) | Points |
| --- | --- | --- | --- |
| r01 | E-W road r01 | 268.2 | 8 |
| r02 | NW-SE road r02 | 112.5 | 5 |
| r03 | NE-SW road r03 | 38.1 | 2 |
| r04 | NW-SE road r04 | 25.8 | 5 |
| r05 | NE-SW road r05 | 54.1 | 4 |
| r06 | NW-SE road r06 | 14.3 | 3 |
| r07 | NW-SE road r07 | 15.4 | 3 |
| r08 | NW-SE road r08 | 30.3 | 3 |

| x | z | Kind | Arms | Roads |
| --- | --- | --- | --- | --- |
| 7524.6 | 5560.1 | crossroads | 4 | r01, r02, r08 |
| 7568.9 | 5504.5 | crossroads | 4 | r02, r04, r05 |
| 7592.4 | 5542.1 | t-junction | 3 | r03, r01 |
| 7585.6 | 5485.9 | t-junction | 3 | r04, r02 |
| 7528 | 5580.5 | bend-or-join | 2 | r06, r07 |
| 7519.7 | 5592.2 | bend-or-join | 2 | r06, r07 |

## Civic candidates

Public-facing buildings a town plan would use (church, chapel, government, police, fire, pub, shop, fuel station, hotel, recreation), nearest first. Each links its pictures.

| Id | Type | Vanilla prefab | Distance | Footprint | Floors | Interior | Entrances |
| --- | --- | --- | --- | --- | --- | --- | --- |
| b01 | chapel | Chapel_01_base | 16.6 m NE | 4.7 x 4.7 m (22.1 m2) | 1 | yes | front/NE |
| b02 | pub | PubVillage_E_2L01_V2 | 37.4 m SW | 17.9 x 17 m (304.3 m2) | 3 | yes | right/NE, back/SE |

### b01 chapel: Chapel_01_base

`{0E9DBC9B70C345F3}Prefabs/Structures/Cultural/Chapels/Chapel_01/Chapel_01_base.et` at x 7568, z 5554.3, facing NE; footprint 4.7 x 4.7 m; interior yes (catalog: 1 door entity and a walkable floor (1 floor)).

![chapel, from the front](img/civic-b01-wide.jpg)

![chapel, from the east](img/civic-b01-ob090.jpg)

![chapel, inside (looking 000 deg)](img/interior-b01-in000.jpg)

![chapel, inside (looking 090 deg)](img/interior-b01-in090.jpg)

![chapel, inside (looking 270 deg)](img/interior-b01-in270.jpg)

![chapel, inside (wide)](img/interior-b01-wide.jpg)

### b02 pub: PubVillage_E_2L01_V2

`{C7B11EF2ABFDF49F}Prefabs/Structures/Commercial/Pubs/PubVillage_E_2L01/PubVillage_E_2L01_V2.et` at x 7539.6, z 5508.4, facing NW; footprint 17.9 x 17 m; interior yes (catalog: 10 door entities and a walkable floor (3 floors)).

![pub, from the front](img/civic-b02-wide.jpg)

![pub, from the east](img/civic-b02-ob090.jpg)

![pub, inside (looking 000 deg)](img/interior-b02-in000.jpg)

![pub, inside (looking 090 deg)](img/interior-b02-in090.jpg)

![pub, inside (looking 270 deg)](img/interior-b02-in270.jpg)

![pub, inside (wide)](img/interior-b02-wide.jpg)

## All buildings

| Id | Type | Vanilla prefab | x | z | Yaw | Facing | Footprint (m) | Floors | Interior | Entrances | Furniture |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| b01 | chapel | Chapel_01_base | 7568 | 5554.3 | 48 | NE | 4.7 x 4.7 (22.1 m2) | 1 | yes | 1 | - |
| b02 | pub | PubVillage_E_2L01_V2 | 7539.6 | 5508.4 | -33 | NW | 17.9 x 17 (304.3 m2) | 3 | yes | 2 | - |
| b03 | shed | Shed_01 | 7535.4 | 5579.7 | 61 | NE | 3.6 x 2.7 (9.7 m2) | 1 | yes | 1 | - |
| b04 | house | House_Village_E_1L02t | 7597.9 | 5571.8 | 41 | NE | 20.6 x 25.6 (527.4 m2) | 2 | yes | 1 | - |
| b05 | house | House_Village_E_1I04sr | 7607.8 | 5530.8 | -105 | W | 21.1 x 11.1 (234.2 m2) | 2 | yes | 7 | - |
| b06 | house | House_Village_E_1I05t | 7581.6 | 5586.1 | -139 | SW | 24.7 x 11.2 (276.6 m2) | 2 | yes | 4 | - |
| b07 | shed | Door_HouseAddon_Shed_E_R_EXT_COV_01 | 7569.2 | 5591.6 | -139 | SW | 1.7 x 0.1 (0.2 m2) | - | no | ? | - |
| b08 | shed | Door_HouseAddon_Shed_E_L_EXT_COV_01 | 7566.6 | 5593.8 | 41 | NE | 1.9 x 0.1 (0.2 m2) | - | no | ? | - |
| b09 | garage | Garage_E_01 | 7512.3 | 5508.9 | 137 | SE | 4.9 x 9.9 (48.5 m2) | 2 | yes | 2 | - |
| b10 | shed | HouseAddon_Shed_E_01 | 7570.4 | 5595.9 | 41 | NE | 4.9 x 8.5 (41.7 m2) | 0 | unknown | 3 | - |
| b11 | house | House_Village_E_1I03_Furniture | 7540.2 | 5597.8 | -116 | SW | 15.3 x 25.5 (390.2 m2) | 2 | yes | ? | - |
| b12 | shed | Door_HouseAddon_Shed_E_R_EXT_COV_02 | 7573.6 | 5598.4 | -139 | SW | 1.6 x 0.1 (0.2 m2) | - | no | ? | - |

Footprint: `catalog` and `measure` are the model's own extents turned by the yaw; `world-bounds` is the engine's axis-aligned box. Yaw is Enfusion's (0 faces +z north, 90 faces +x east). Interior `yes` means door entities and a walkable floor (a heuristic, not walked); `unknown` means door entities but no walkable floor. Entrances are the doors on the outline; `?` means the building was not found in the engine dump. Furniture is the count of furnishing props inside the footprint where the place file has it.

## Notable props

| Kind | Vanilla prefab | x | z | Distance |
| --- | --- | --- | --- | --- |
| phone-booth | PhoneBooth_E_01 | 7556.1 | 5551.7 | 10.9 m |
| bench | BenchStreet_02 | 7569.8 | 5538.8 | 12 m |
| notice-board | MessageBoard_01_filled_V3 | 7570.4 | 5548.9 | 14.7 m |
| bench | BenchStreet_02 | 7562 | 5526.4 | 15.1 m |
| bench | BenchStreet_02 | 7580 | 5548.5 | 23.2 m |
| mailbox | Mailbox_02 | 7582.1 | 5548.4 | 25.2 m |
| mailbox | Mailbox_02 | 7582.5 | 5548.6 | 25.6 m |
| bus-shelter | SignBusStop_01 | 7584.3 | 5550 | 27.7 m |
| bench | BenchStreet_02 | 7571.2 | 5512.6 | 31.3 m |
| bench | BenchStreet_02 | 7534.5 | 5588.4 | 52.9 m |
| bench | BenchStreet_02 | 7599.8 | 5577.3 | 55.4 m |
| market-stand | MarketStand_01 | 7580.7 | 5594.5 | 58.1 m |
| well | Well_02_blue | 7588.1 | 5593.1 | 60.2 m |

Counted, not listed: 4 manhole, 8 street-lamp.

## Free plots

| Id | x | z | Size (m) | Area (m2) | Ground (m) | Nearest road | Nearest building | From centre |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| p1 | 7580 | 5523 | 16 x 32 | 512 | 80.5 to 82.7 | E-W road r01 15.7 m | b05 house 23.3 m | 28.4 m |
| p2 | 7527 | 5530 | 14 x 30 | 420 | 82.7 to 84.2 | NW-SE road r02 19.6 m | b02 pub 17.6 m | 32.9 m |
| p3 | 7556 | 5583 | 24 x 12 | 288 | 80.1 to 80.9 | E-W road r01 10.8 m | b11 house 12.6 m | 42 m |

plots are open rectangles at least 10 m on the short side, kept 2.5 m off buildings, 4.5 m off a road's centre line, 2 m off a tree, on ground under 12 degrees; axis aligned, not the best use of the land

## Interiors

![pub, inside (looking 000 deg)](img/interior-b02-in000.jpg)

![pub, inside (looking 090 deg)](img/interior-b02-in090.jpg)

![pub, inside (looking 270 deg)](img/interior-b02-in270.jpg)

![pub, inside (wide)](img/interior-b02-wide.jpg)

![chapel, inside (looking 000 deg)](img/interior-b01-in000.jpg)

![chapel, inside (looking 090 deg)](img/interior-b01-in090.jpg)

![chapel, inside (looking 270 deg)](img/interior-b01-in270.jpg)

![chapel, inside (wide)](img/interior-b01-wide.jpg)

## Limits of this dossier

- buildings (types, footprints, floors, interiors) are read from the Everon catalog, docs/everon/catalog-buildings.json; 8 of 12 matched an entity of the engine dump, which adds the door positions, and the other 4 have no entrances listed
- 2 quay, pier and waterworks pieces are counted, not listed

## Prefab references

Every distinct building prefab, as the world file refers to it.

| Prefab | Type | Count |
| --- | --- | --- |
| `{0E9DBC9B70C345F3}Prefabs/Structures/Cultural/Chapels/Chapel_01/Chapel_01_base.et` | chapel | 1 |
| `{C7B11EF2ABFDF49F}Prefabs/Structures/Commercial/Pubs/PubVillage_E_2L01/PubVillage_E_2L01_V2.et` | pub | 1 |
| `{F08D8E78433D713A}Prefabs/Structures/Houses/Shed/Shed_01/Shed_01.et` | shed | 1 |
| `{DE43119351D125AC}Prefabs/Structures/Houses/Village/House_Village_E_1L02/House_Village_E_1L02t.et` | house | 1 |
| `{751E011171780C2E}Prefabs/Structures/Houses/Village/House_Village_E_1I04/House_Village_E_1I04sr.et` | house | 1 |
| `{6ABF4CB2949CB4DE}Prefabs/Structures/Houses/Village/House_Village_E_1I05/House_Village_E_1I05t.et` | house | 1 |
| `{270728E69E8B2D7E}Prefabs/Structures/BuildingParts/Doors/Door_HouseAddon_Shed_E_R_EXT_COV_01.et` | shed | 1 |
| `{9D6C69116A1DE3B0}Prefabs/Structures/BuildingParts/Doors/Door_HouseAddon_Shed_E_L_EXT_COV_01.et` | shed | 1 |
| `{A548C1C5370D0734}Prefabs/Structures/Houses/Garage/Garage_E_01/Garage_E_01.et` | garage | 1 |
| `{325991D9993FA95B}Prefabs/Structures/Houses/Village/HouseAddon_Shed_E_01/HouseAddon_Shed_E_01.et` | shed | 1 |
| `{366759CF520BC4CA}Prefabs/Structures/Houses/Village/House_Village_E_1I03/Furniture/House_Village_E_1I03_Furniture.et` | house | 1 |
| `{4B531C06224FA250}Prefabs/Structures/BuildingParts/Doors/Door_HouseAddon_Shed_E_R_EXT_COV_02.et` | shed | 1 |

# Capacity audit (written by `tools\cli capacity-audit`, do not edit)

Native storage of every sold vehicle, pack and pocket, in ore sacks, beside the D9 ladder target (#5250, epic #4144). Game build 26639613.

One sack = the Sandbag prefab: weight 10, volume 100. Vanilla sacks = min(floor(MaxCumulativeVolume / 100), floor(m_fMaxWeight / 10)) summed over the prefab's storage components; gap = vanilla - target. The cargo bed (units) is a separate LF component, so the bed column is the D9 target only.

| Class | Prefab | Volume | Weight | Vanilla sacks | D9 target | Gap | Bed target |
|---|---|---:|---:|---:|---:|---:|---:|
| pockets | Character_Base (vanilla) | - | 80 | 8 | 10 | -2 | 0 |
| small-pack | Backpack_Kolobok | 8000 | 40 | 4 | 10 | -6 | 0 |
| large-pack | Backpack_ALICE_Medium | - | 20 | 2 | 20 | -18 | 0 |
| large-pack | Backpack_M70_Swiss | 6000 | 40 | 4 | 20 | -16 | 0 |
| car | EL_S105_beige | 50000 | 400 | 40 | 4 | 36 | 0 |
| car | EL_T601_beige | 40000 | 350 | 35 | 4 | 31 | 0 |
| car | EL_V2101_beige | 50000 | 400 | 40 | 4 | 36 | 0 |
| pickup | EL_UAZ469_covered_CIV_blue | 100000 | 700 | 70 | 6 | 64 | 2 |
| van | EL_S1203_transport_beige | 350000 | 750 | 75 | 8 | 67 | 6 |
| van | EL_UAZ452_base | 100000 | 800 | 80 | 8 | 72 | 6 |
| truck | EL_M923A1_transport | 1000000 | 4500 | 450 | 16 | 434 | 12 |
| truck | LF_Ural4320_transport_CIV | 1000000 | 5000 | 500 | 16 | 484 | 12 |
| helicopter | UH1H_civ_base | 200000 | 2000 | 200 | 4 | 196 | 0 |
| other | Backpack_IIFS_FieldPack | 15000 | 40 | 4 | - | - | - |
| other | EL_Z7211_red_CIV | - | - | 0 | - | - | - |
| other | Jacket_M70 | 1600 | 10 | 1 | - | - | - |
| other | LF_CanvasBackpack_Everon1989 | 6000 | 40 | 4 | - | - | - |
| other | Pants_M70 | 1600 | 10 | 1 | - | - | - |
| other | Pants_US_M65 | 1600 | 10 | 1 | - | - | - |

## Order check

Car <= pickup <= van <= truck holds for every sold prefab.

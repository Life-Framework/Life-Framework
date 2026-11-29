# South outpost site: Simon's Wood barn camp

The site card for the south rebel outpost (SO-1, #5247; plan `docs/roadmap/next-release-0.4.0.md` chapter 5, wishlist GA-O8).
The machine data is the `outpost` block of [dossier.json](dossier.json); the scout's own pages are [dossier.md](dossier.md).
The outpost is found by `LF_OutpostComponent` id `south`; no core script holds any number on this page.

![from above, north up](img/overview-top.jpg)

## Why here

- **A barn on the hill road.** The lone `Barn_E_02` (b01, 9.5 x 8.5 m, facing south-east) at 6333, 4780, in the hills between
  Morton and La Valette. The gangs scope asked for "the hills between Morton and Pick Mountain, away from the hilltop mast".
  The barn is the quartermaster's store and the wall the drying rack leans on; the camp's tarp roof goes on its door side.
- **Far from every town.** The nearest hamlet, La Valette, is 960 m away; Levie is 1.1 km, Figari 1.2 km. The survey holds no
  home and no shop, only the barn, four door add-ons and one shed 125 m north-east.
- **Away from both other sites.** 6.2 km from Saint-Philippe (south-south-east), 3.85 km from the north camp (the scope says
  away from it, and a smuggler who goes north and south crosses the island), and 4.4 km from the hilltop mast contested site.
  The first candidate near the mast (Smugglers Hole, 0.9 km from it) was dropped for that reason.
- **A cove in reach.** Goat Bay, 820 m south, is the nearest named water. The survey radius (150 m) holds no water, so the
  landing shore is SO-15's to scout; the slope runs 10 degrees toward the south and the bay.
- **Roads that exist.** The farm track r04 starts at the barn and the hill road r01 passes 25 m north-west of it: a truck needs no
  new road.
- **Not a ruin, yet.** The scope pictured "a farm in ruins taken over". The only farm nearby in ruins stands near Lancre, about 5 km east,
  which the boathouse hideout may use, so this camp is a working barn the crew has taken over.

## Spots (proposed)

Every row is a proposal read against the barn's footprint and the survey picture; SO-2 seats the kit on probed ground and SO-6
reads the real values back from the layer (the north camp's way). The component is what `LF_Places` finds the spot by; a
`none` row is a prefab-less kit marker.

| Spot | x, z | Purpose | Component |
|---|---|---|---|
| Safe zone | centre 6340, 4777, radius 60 m | the `outpost-site` row, the `LF_Outposts.conf` default radius | `LF_OutpostComponent` id `south` |
| Trader's table | 6339.5, 4772.5, facing SE | Marguerite sells smuggled goods and buys cartons under the barn's tarp roof | `LF_OutpostBuyer` rows (SO-4, SO-10) |
| Quartermaster's crate | 6335.5, 4775.5, facing SE | the `south` stock table: radio, M9, AKS-74U, M16A2 | `LF_OutpostStockComponent` |
| Guard post, north | 6341, 4796.5, facing N | watches the hill road and the track mouth | `LF_Outpost_GuardGate1` (SO-4) |
| Guard post, south | 6350, 4762, facing SE | watches the lane and the slope to the bay | `LF_Outpost_GuardGate2` (SO-4) |
| Camp fire | 6346, 4780.5 | the crew waits for the boat here; stools and a crate bench | none (kit marker) |
| Drying rack's corner | 6325.5, 4786, facing SE | behind the north-west wall, out of sight of the road: the SO-8 rack | chain station of `LF_DryingRack` (SO-8) |
| Truck parking | 6354, 4772, facing NW | a haul truck waits on the flat part of plot p2 | none (kit marker) |

Footprint: x 6322 to 6358, z 4760 to 4800. Plot p2 (84 x 34 m, ground 76.5 to 82.7 m) is the flattest open ground; the relief
inside the 150 m survey is 57 m, so the kit must be fitted with `town fit --terrain`, not typed.

## Next cards

SO-2 dresses the kit in a grid cell (tarp roof, sandbag nests, fire, crates, washing line, pickup with a spotlight); SO-4 writes
the two characters; SO-6 fits and writes the place layer in a `town-` pass; SO-15 scouts the landing shore on Goat Bay.

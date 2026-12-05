# Durras: survey, purpose table and slot mapping for island polish

Slice card #7043 under the island-polish chapter #6021. Nothing is placed and no world file changed. The machine survey
is [dossier.md](dossier.md) / [dossier.json](dossier.json) (`tools\cli scout "Durras" --slug durras --radius 190
--template village`, Everon build 26639613, centre (8817.0, 2763.6) from the map's own `Durras` label). The radius is
190 m, wider than [Le Moule](../lemoule/README.md)'s 120 m: Durras is a string of houses along the main road with its
farms and barns tucked behind, and the farmhouse b44 (156 m west), the garage b41 (149 m north) and the south houses
b40 and b36 are all part of the village a driver passes. The first scout at 120 m counted 20 enterable buildings; 190 m
counts 31. The pictures are `look` shots of vanilla `CoreOnEveron`.
[overview-top-labelled.jpg](img/overview-top-labelled.jpg) marks the mapped buildings and slots (b41 and b51 are
outside the frame).

## What is there

A farm village on the NW-SE main road r03, between the hills and Black Lake (the lake `Lake_DurrasVillage` is 49 m
north-east of the centre; the fishing site `blacklake` is 700 m away, the hilltop mast and the quarry further out).
At the middle, the pub b01 (`PubVillage_E_2L01_V4_UGrocha`, 304 m2, 10 doors) stands 19 m west of the t-junction
(8818.7, 2756.1) with market stands and benches on its kerb; the townhouse b02 is 22 m south of it. Village houses line
the road to the south (b05, b09, b17) and the north (b12, b18, b04), a big farm house b30 (663 m2) sits east beyond the
lake with two barns and a ruined group, and the farmhouse b44 stands alone on the west road. 52 buildings in 190 m
(eight houses, a farmhouse, two townhouses, the pub, the workshop garage, three barns, sheds, greenhouses and henhouses,
five ruins and the castle bridge b34), 31 with a door and an interior that is not ruled out. 15 roads, 8 junctions, 8 free plots.

![from above, north up, mapped buildings and slots labelled](img/overview-top-labelled.jpg)

## The mapping (`mapping.json`, status `proposed`)

`tools\cli town map durras --check --template village` passes. Eight entries: the two required slots (hall, board), the
village's own pub, the garage, the turf pole and the two outposts drops, the shape of [Le Moule](../lemoule/mapping.json)
plus the pub of [Gravette](../gravette/mapping.json).

| Slot | Where | Why |
|---|---|---|
| hall | b02, `House_Town_E_2I01` (8807.0, 2740.5) | 208 m2, 13 doors, three floors, 25 m from the centre on the main street beside the pub. The tool picked the family house b12 (0.717, 59 m out on the north road); b12 stays a home for sale. The hall kit is cut for the townhouse shell (the other hall kits are Mountain houses). |
| pub | b01, `PubVillage_E_2L01_V4_UGrocha` (8798.4, 2761.6) | The village's real pub and the tool's first choice (0.943). The one business. |
| board | b01 kerb (shared) | The pub frontage, beside the hall. Matches the tool. |
| garage | b41, `Workshop_02_grey` (8787.7, 2909.3) | The only real garage building in the survey: 4 doors, a walkable floor, 10 m off the road r16. It is 149 m north of the village, so it is a call for the lead (below). |
| turf | free plot p5, hostless (8735, 2670.6) | The tool's pick: 60 x 58 m, 37 m off the road r21, clear of every home. The ground falls 10 m across it, so the fit card seats the pole on the flattest corner. The alternative p3 is flatter but 132 m east beyond the lake and 55 m from a track. |
| street-life | drops on b04, b05, b12 | One bench, bin or flower-box drop per house: the pub end, the south main street and the north road. |
| parked-cars | drops on b05, b09, b12, b17, b30 | One car outside each home for sale, so every approach is occupied. |

Left unmapped on purpose: shop, fuel, house, depot, factory, farm-plot, speedtrap and taxi. The tool put a shop on the
house b05 (a village of homes and farms has no shop building; no business is invented), a depot on the barn b51 (178 m
south, no walkable floor), and farm-plot and speedtrap on plots 110 to 160 m out that sit on tracks, not roads. Durras
has a pub, so it needs no bar kit besides the pub card's.

**Calls for the lead.** (1) The garage b41 is a real garage building but 149 m from the village; drop the slot if a
mechanic that far out reads wrong (its card #7132 says so). (2) The turf plot p5 versus the flatter p3.

## The purpose table (`purpose.json`)

Every enterable building has one row, so no door is left open and empty (`tools\cli town doors durras --planned`: 31
buildings, 0 errors; the carriers are #7137's job, so each row warns `NO CARRIER` until then).

| Purpose | Buildings | Notes |
|---|---|---|
| a, for sale | b05 village house T2 $8000, b09 T2 $8000, b17 T2 $8000, b40 T2 $8000, b12 family house T3 $12000, b30 farmhouse T5 $20000 | Six homes nobody lives in, each with a `houseId`. Sold with them: sheds b07 and b11 (b05), b10 (b12), b24 (b17), b42 (b40) and the barn b32 (b30). |
| b, slot | pub b01, hall b02, garage b41 | All `planned`: the fit cards place them. |
| c, resident | b04 townhouse (Mrs. M. Pichon), b18 (Mr. T. Delmas), b36 (Mr. A. Roussel), b44 farmhouse (Mr. C. Esteve) | Locked to players, a brass name plate on the entrance wall. Locked with them: sheds b13 and b15 (b04), greenhouses b16 and b25, shed b20 and barn b28 (b18), greenhouse b38 (b36), shed b46 (b44). |
| d, civic | none | No church, post office or clinic stands in Durras. |
| e, locked | sheds b06, b39, b45, barn b51 | Propriété privée. |

Tiers and prices come from the Saint-Philippe table in the file. Home names are neutral descriptions (pack strings come
with the homes card).

## Cards filed

All labelled `hold` until the mapping is approved (the lead flips `status` to `approved`). Fit cards under #6012: hall
#7130, pub #7131, garage #7132, board #7133, turf #7134, street-life #7135 (after #7086), parked-cars #7136 (after
#7087). Under #6021: homes and locks #7137 and residents #7138. No shop or depot card: no building suits.

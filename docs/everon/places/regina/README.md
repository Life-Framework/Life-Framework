# Régina: survey, purpose table and slot mapping for island polish

Slice card #7044 under the island-polish chapter #6021. Nothing is placed and no world file changed. The machine survey
is [dossier.md](dossier.md) / [dossier.json](dossier.json) (`tools\cli scout "Régina" --slug regina --radius 200
--template village`, Everon build 26639613, centre (7194.9, 2327.2) from the map's own `Régina` label). The radius is
200 m, wider than [Le Moule](../lemoule/README.md)'s 120 m: Régina is a string of houses along the N-S main road with
its farms and barns behind, and the farmhouses b37 (128 m south-east) and b38 (138 m north), the sheds b42 and b44
(154 m and 156 m out) and the sawmill b52 (198 m north-east) are all part of what a driver passes. The first scout at
190 m counted 30 enterable buildings and missed the sawmill by 8 m; 200 m counts 31. The pictures are `look` shots of
vanilla `CoreOnEveron`. [overview-top-labelled.jpg](img/overview-top-labelled.jpg) marks the mapped buildings and slots
(b52 and b47 are outside the frame). The chapel interior pictures come from the 190 m run (same building).

## What is there

A farm village on the N-S main road, between the hills and the water (the pond `Lake_ReginaVillage` is 50 m to the
south-east of the centre, the lake `Lake_Regina` 154 m north-east). Its one crossroads (7183.5, 2355.2) has the
townhouse b08 (`House_Town_E_2I03`, 256 m2, 11 doors, three floors) on its west corner. Village houses stand along the
road to the north (b24, b23) and east of the crossroads (b03), the Mountain family house b18 to the south-west, the
cottage b34 and the chapel b29 (`Chapel_01_base`, 22 m2) at the south end, and three big farmhouses (b04 beside the
crossroads, b37 south-east, b38 at the north end). Barns, sheds and greenhouses sit behind them. The sawmill b52
(`Sawmill_E_01`, 864 m2, 8 doors) stands 198 m north-east, at the end of its own road. 52 buildings in 200 m (nine
houses, a chapel, the sawmill, five barns, 32 sheds and shed doors, four greenhouses, no ruins), 31 with a door and an
interior that is not ruled out. 32 roads, 24 junctions, 8 free plots.

![from above, north up, mapped buildings and slots labelled](img/overview-top-labelled.jpg)

## The mapping (`mapping.json`, status `proposed`)

`tools\cli town map regina --check --template village` passes. Six entries: the two required slots (hall, board), the
garage, the turf pole and the two outposts drops, the shape of [Le Moule](../lemoule/mapping.json) and
[Durras](../durras/mapping.json) without a pub.

| Slot | Where | Why |
|---|---|---|
| hall | b08, `House_Town_E_2I03` (7164.6, 2353.2) | 256 m2, 11 doors, three floors, 19 m west of the crossroads. The tool picked the Mountain house b18 (0.684, 58 m south-west); b18 stays a home for sale and is the cheap alternative, since `etoupe-hall` already fits its shell. The hall kit is cut for the townhouse shell. |
| board | b08 kerb (shared) | The one public frontage at the crossroads. The tool's pick b01 is a shed door piece with no building. |
| garage | b10, `HouseAddon_Workshop_E_01` (7198.7, 2372.2) | The village's only workshop: 56.7 m2, 2 doors, a walkable floor, 23 m north of the crossroads. The tool's pick, the open shed b51 beside the sawmill, has no door or floor and is 186 m out. |
| turf | free plot p5, hostless (7102.9, 2271.2) | The tool's pick: 68 x 48 m, 33 m off the road, clear of every home. The ground falls 11 m across it, so the fit card seats the pole on the flattest corner. The alternative p4 is flatter but 120 m south beside the chapel. |
| street-life | drops on b03, b18, b24 | One bench, bin or flower-box drop per house: the east side of the crossroads, the south road and the north road. |
| parked-cars | drops on b03, b18, b24, b34, b37 | One car outside each home for sale, so every approach is occupied. |

Left unmapped on purpose: pub, shop, fuel, house, depot, factory, farm-plot, speedtrap and taxi. The tool put a pub on
the house b03 and a shop on b24 (Régina has no pub or shop building; no business is invented), a depot on the barn b47
(166 m out, no walkable floor), and farm-plot and speedtrap on plots 95 to 178 m out that sit off the roads.

**The sawmill.** The tool's factory pick is the sawmill b52 (0.91). The lumber chain already has a mapped sawmill
(`everon-sawmill`, near Le Moule), and the brief for this card is no new features, so b52 is not wired into the chain:
it stays a locked building (Propriété privée). If the lead later wants a second lumber site, the slot to propose is
`factory` on b52 (864 m2, 8 doors, two floors, 198 m north-east of the village on its own road); it needs its own kit
and the chain's second-site design, so it is a feature card, not a polish one.

**Calls for the lead.** (1) hall b08 (new townhouse kit) or the Mountain house b18 (kit exists). (2) The garage b10 is a
56.7 m2 annex: drop the slot if a mechanic in it reads wrong (card #7151 says so). (3) The turf plot p5 (11 m of fall)
versus p4.

## The purpose table (`purpose.json`)

Every enterable building has one row, so no door is left open and empty (`tools\cli town doors regina --planned`: 31
buildings, 0 errors; the carriers are #7156's job, so each row warns `NO CARRIER` until then).

| Purpose | Buildings | Notes |
|---|---|---|
| a, for sale | b03 village house T2 $8000, b24 village house T2 $8000, b18 family house T3 $12000, b34 cottage T1 $4000, b37 farmhouse T5 $20000 | Five homes nobody lives in, each with a `houseId`. Sold with them: barns b02 and b15 and shed b09 (b03), greenhouse b27 and shed b31 (b24), sheds b28 and b35 (b34), barn b43 (b37). |
| b, slot | hall b08, garage b10 | Both `planned`: the fit cards place them. |
| c, resident | b04 farmhouse (Mr. G. Lambert), b23 (Mrs. S. Fournier), b38 farmhouse (Mr. P. Marchand) | Locked to players, a brass name plate on the entrance wall. Locked with them: shed b11 (b04), sheds b14 and b21 and greenhouse b30 (b23), sheds b36 and b42 (b38). |
| d, civic | chapel b29 | Fermé until a card opens it. |
| e, locked | barns b22 and b47, sheds b20, b26 and b44, sawmill b52 | Propriété privée. |

Tiers and prices come from the Saint-Philippe table in the file. Home names are neutral descriptions (pack strings come
with the homes card).

## Cards filed

All labelled `hold` until the mapping is approved (the lead flips `status` to `approved`). Fit cards under #6012: hall
#7150, garage #7151, board #7152, turf #7153, street-life #7154 (after #7135), parked-cars #7155 (after #7136). Under
#6021: homes and locks #7156 and residents #7157. No pub, shop or depot card: no building suits.

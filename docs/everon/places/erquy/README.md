# Erquy: survey, purpose table and slot mapping for island polish

Slice card #7045 under the island-polish chapter #6021. Nothing is placed and no world file changed. The machine survey
is [dossier.md](dossier.md) / [dossier.json](dossier.json) (`tools\cli scout "Erquy" --slug erquy --radius 200
--template village`, Everon build 26639613, centre (10918.7, 11706.2) from the map's own `Erquy` label). The radius is
200 m, wider than [Le Moule](../lemoule/README.md)'s 120 m: Erquy is a string of houses along the main street with its
farm buildings behind and a workshop yard 100 to 150 m to the north, and the farthest workshop b58 stands 176 m out.
The pictures are `look` shots of vanilla `CoreOnEveron`. [overview-top-labelled.jpg](img/overview-top-labelled.jpg)
marks the mapped buildings and slots (b56, b57, b46 and b58 are outside the frame). The chapel interior picture is
missing: the scout's interior look was refused for RAM on the island world (the exterior pictures are there).

## What is there

A coast village of low farm houses on a NW-SE main street (`r01`) that bends round the village's one road junction
(10917.5, 11705), with the sea 196 m to the south-west. The cottage b01 (`House_Village_E_1I01`, 124 m2) stands at the
junction with the villa b06 (`Villa_E_2I01`, 194 m2) and the green farmhouse b03 (`FarmHouse_E_1L01_Green`, 343 m2) on
either side of it. The village's biggest house, b20 (`House_Village_E_1L03t`, 663 m2, 13 doors, two floors), stands at
its north-west end 18 m off the road; family houses b02 and b07 and the cottage b15 line the south and north roads, and
the house b17 and the farmhouse b50 stand at the south-east and west ends. Garages, sheds, barns and greenhouses sit
behind them. A workshop yard (`Workshop_01_Main` b56 and b57, `Workshop_01_Garage` b46, `Workshop_01_Side` b45, the
hayloft b55) lies north of the village beside the chapel b47 (`Chapel_01_base`, 22 m2, 107 m north). 58 buildings in
200 m (six houses, a villa, two farmhouses, a chapel, five barns and a hayloft, seven garages and workshops, 28 sheds and
shed doors, seven henhouses and greenhouses, no ruins), 34 with a door and an interior that is not ruled out. 9 roads, 5
junctions, 8 free plots. The harbour is 270 m west of the centre (a pier, the pier shed `PierShed_01` at 328 m, a
workshop at 252 m); it is outside this survey and has no row here.

![from above, north up, mapped buildings and slots labelled](img/overview-top-labelled.jpg)

## The mapping (`mapping.json`, status `proposed`)

`tools\cli town map erquy --check --template village` passes. Six entries: the two required slots (hall, board), the
garage, the turf pole and the two outposts drops, the shape of [Régina](../regina/mapping.json) and
[Le Moule](../lemoule/mapping.json) without a pub.

| Slot | Where | Why |
|---|---|---|
| hall | b20, `House_Village_E_1L03t` (10863.1, 11742.9) | The tool's own pick: 663 m2, 13 doors, 18 m off the main street. Five hall kits already fit this shell (`villeneuf-hall` and four more), so `erquy-hall` is a copy of the village hall rows. The cottage b01 at the junction is too small for a desk and a counter. |
| board | b20 kerb (shared) | The one public frontage on the main street. The tool's pick b01 is a cottage that stays a home. |
| garage | b56, `Workshop_01_Main` (10977.4, 11834.7) | 92.7 m2, 5 doors, a walkable floor, at the workshop yard 141 m north. The shell `villeneuf-garage` fits. The tool's pick b58 (`Workshop_02`, 176 m out) has one door and no kit; b10 is a house garage. |
| turf | free plot p3, hostless (10979.7, 11754.2) | 74 x 56 m, ground 21.2 to 24.6 m, 50 m off the road, clear of every home. The tool's pick p5 falls 6 m and is 125 m out; p5 is the alternative. |
| street-life | drops on b01, b02, b07 | One bench, bin or flower-box drop per house: the junction, the south road and the north road. |
| parked-cars | drops on b01, b02, b07, b15, b50 | One car outside each home for sale, so every approach is occupied. |

Left unmapped on purpose: pub, shop, fuel, house, depot, factory, farm-plot, speedtrap and taxi. The tool put a pub on
the cottage b01 and a shop on the house b02 (Erquy has no pub or shop building; no business is invented), a house slot
on b07 (the homes are for sale instead), a depot on the barn b51 (no walkable floor), and found nothing for fuel or a
factory. The farm-plot and speedtrap plots (p4, p3) sit 78 to 170 m out and are not used.

**Calls for the lead.** (1) The garage b56 is 141 m from the middle of the village; take b46 (`Workshop_01_Garage`,
103 m, kits `lamentin-garage` and `levie-garage`) if closer matters more. b10 (57 m2, 42 m out) is a house's garage, sold
with b02, and is not a candidate.
(2) The turf plot p3 (3.4 m of fall, 78 m out) versus p5 (6 m of fall, 125 m out). (3) The harbour 270 m west has a pier
shed and a workshop and no purpose here; it is a place of its own if the lead wants it surveyed.

## The purpose table (`purpose.json`)

Every enterable building has one row, so no door is left open and empty (`tools\cli town doors erquy --planned`: 34
buildings, 0 errors; the carriers are #7172's job, so each row warns `NO CARRIER` until then).

| Purpose | Buildings | Notes |
|---|---|---|
| a, for sale | b01 cottage T1 $4000, b15 cottage T1 $4000, b02 family house T3 $12000, b07 family house T3 $12000, b50 farmhouse T5 $20000 | Five homes nobody lives in, each with a `houseId`. Sold with them: shed b05 and garage b10 (b02), garage b11 and shed b12 (b07), shed b29 (b15), shed b27, barn b37 and greenhouse b44 (b50). |
| b, slot | hall b20, garage b56 | Both `planned`: the fit cards place them. |
| c, resident | b03 green farmhouse (Mr. Y. Guillou), b06 villa (Mrs. M. Thibault), b17 house (Mr. E. Lemoine) | Locked to players, a brass name plate on the entrance wall. Locked with them: shed b08, greenhouse b13 and barn b19 (b03), shed b04 (b06), shed b21 and barn b28 (b17). |
| d, civic | chapel b47 | Fermé until a card opens it. |
| e, locked | sheds b35 and b53, barns b42 and b51, workshops b45, b46, b57 and b58, hayloft b55 | Propriété privée. |

Tiers and prices come from the Saint-Philippe table in the file. Home names are neutral descriptions (pack strings come
with the homes card).

## Cards filed

All labelled `hold` until the mapping is approved (the lead flips `status` to `approved`). Fit cards under #6012: hall
#7166, garage #7167, board #7168, turf #7169, street-life #7170 (after #7154), parked-cars #7171 (after #7155). Under
#6021: homes and locks #7172 and residents #7173. No pub, shop or depot card: no building suits.

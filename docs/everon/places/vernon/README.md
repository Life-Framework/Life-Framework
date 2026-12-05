# Vernon: survey, purpose table and slot mapping for island polish

Slice card #7224 under the island-polish chapter #6021. Nothing is placed and no world file changed. The machine survey
is [dossier.md](dossier.md) / [dossier.json](dossier.json) (`tools\cli scout "Vernon" --slug vernon --radius 200
--template village`, Everon build 26639613, centre (9243.4, 2077.2) from the map's own `Vernon` label). The radius is
200 m, as at [Erquy](../erquy/README.md): Vernon is a loose string of farm houses along one road with its barns and
farmhouse 100 to 200 m out on the side lanes. The pictures are `look` shots of vanilla `CoreOnEveron`.
[overview-top-labelled.jpg](img/overview-top-labelled.jpg) marks the mapped buildings and slots (the east, south and
north buildings are outside the frame).

## What is there

A farm village 700 m north-west of Saint-Pierre (9689, 1558). The road `r01` runs NW-SE through the middle of the
village in a long bend; a bus shelter, a well, benches and a phone booth stand at the bend (11 to 34 m from the centre).
The biggest house near the centre, b03 (`House_Village_E_1L02t`, 527 m2, 12 doors, two floors), stands on the north side
of the bend, 15 m off the road; the house b02 (`House_Village_E_1I08t`, 193 m2) stands just east of it and the house
b04 (`House_Village_E_1I02_Furniture`, 225 m2) 28 m west of the centre. The cottage b25 (`House_Village_E_1I01`,
124 m2) and the family house b28 (`House_Village_E_1I03_Furniture`, 390 m2) stand on the south lane, the mountain house
b41 (`House_Mountain_E_1I01_short`, 203 m2) on the west road, the big house b49 (`House_Village_E_1L03t`, 663 m2) on
the east road and the farmhouse b54 (`FarmHouse_E_1L01`, 343 m2) at the south end. Sheds, greenhouses, henhouses and
four barns stand behind them; 18 ruins (wall stubs and wood piles) lie 40 m south of the bend. 60 buildings in 200 m
(seven houses, a farmhouse, four barns, 20 sheds and shed doors, nine henhouses and greenhouses, a castle bridge, 18
ruins), 22 with a door and an interior that is not ruled out. 21 roads, 8 junctions, 8 free plots. There is no
chapel, pub, shop or fuel station in the survey; the map's nearest chapel (358 m south-south-east) belongs to
Saint-Pierre's 400 m table.

![from above, north up, mapped buildings and slots labelled](img/overview-top-labelled.jpg)

## The mapping (`mapping.json`, status `proposed`)

`tools\cli town map vernon --check --template village` passes. Five entries: the two required slots (hall, board), the
turf pole and the two outposts drops, the shape of [Erquy](../erquy/mapping.json) and [Régina](../regina/mapping.json).

| Slot | Where | Why |
|---|---|---|
| hall | b03, `House_Village_E_1L02t` (9233.2, 2098.1) | The tool's own pick: 527 m2, 12 doors, 23 m from the centre beside the bus shelter. The Laruns hall kit already fits this shell, so `vernon-hall` is a copy of `laruns-hall` with this house's offsets. |
| board | b03 kerb (shared) | The one public frontage in the village. The tool's pick b02 is a house that stays a home. |
| turf | free plot p7, hostless (9326.4, 2019.2) | 26 x 40 m, ground 52.1 to 56.9 m, 101 m south-east and 25 m off the road towards Saint-Pierre; the nearest and least sloping plot near the village. The tool's pick p6 falls 6.6 m and is 123 m out; p6 is the alternative. |
| street-life | drops on b02, b04, b25 | One bench, bin or flower-box drop per house: the bend, the western lane and the south lane. |
| parked-cars | drops on b04, b25, b41, b49 | One car outside each home for sale, so every approach is occupied. |

**Saint-Pierre is next door.** Its approved mapping already offers the cafe, bank, police, clinic, general store,
clothing, hardware, fuel and church, a 9 minute walk down the road. Vernon has no building that suits any of them (every
building with a door is a house, a shed, a greenhouse or a barn), so none is invented or repeated here.

Left unmapped on purpose: pub, shop, fuel, house, garage, depot, factory, farm-plot, speedtrap and taxi. The tool put a
pub on b02 and a shop on b04 (houses; Saint-Pierre has the real ones), a house slot on b25 (the homes are for sale
instead), a garage on the barn b58 (195 m out, no walkable floor) and a depot on the barn b51 (no walkable floor), and
found nothing for fuel or a factory. The farm-plot (p8, 184 m out) and speedtrap (p7) plots and the taxi (b02) are not
used; the turf pole takes p7 instead of the speedtrap.

**Calls for the lead.** (1) The hall: the village template requires one, and Saint-Pierre's town hall (its arrival
slot, b54) is 700 m away. Keep b03 as the village's notice counter, or approve the mapping with the hall dropped if
Vernon should not duplicate a clerk. (2) The turf pole on p7 (101 m, 4.8 m of fall, next to the home b49) versus p6
(123 m, 6.6 m of fall). (3) Whether the 18 ruins south of the bend (wall stubs and wood piles, a lot of clutter beside
the lane) get a prop-clearing pass later; this card places nothing.

## The purpose table (`purpose.json`)

Every enterable building has one row, so no door is left open and empty (`tools\cli town doors vernon --planned`: 22
buildings, 0 errors; the carriers are #7231's job, so each row warns `NO CARRIER` until then).

| Purpose | Buildings | Notes |
|---|---|---|
| a, for sale | b25 cottage T1 $4000, b04 village house T2 $8000, b41 mountain house T3 $12000, b49 big house T5 $20000 | Four homes nobody lives in, each with a `houseId`. Sold with them: shed b05 (b04); shed b29 and greenhouse b30 (b25); greenhouses b31 and b32 and shed b43 (b41); sheds b42 and b52 and barn b51 (b49). |
| b, slot | hall b03 | `planned`: the fit card places it. |
| c, resident | b02 house on the bend (Mrs. O. Pelletier), b28 family house (Mr. B. Hamon), b54 farmhouse (Mr. F. Cadiou) | Locked to players, a brass name plate on the entrance wall. Locked with them: shed b14 and barn b45 (b28), shed b53 (b54). |
| e, locked | barns b38 and b58 | Propriété privée. |

There is no civic row besides the hall: Vernon has no chapel in the survey. Tiers and prices come from the
Saint-Philippe table in the file. Home names are neutral descriptions (pack strings come with the homes card).

## Cards filed

All labelled `hold` until the mapping is approved (the lead flips `status` to `approved`), all under #6021: hall #7226,
board #7227, turf #7228, street-life #7229 (after #7170), parked-cars #7230 (after #7171), homes and locks #7231 and
residents #7232. No pub, shop, garage or depot card: no building suits, and Saint-Pierre offers them.

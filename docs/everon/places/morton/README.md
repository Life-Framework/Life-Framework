# Morton: survey, purpose table and slot mapping for island polish

Slice card #6911 under the island-polish epic #6021. Nothing is placed and no world file changed. The machine survey is
[dossier.md](dossier.md) / [dossier.json](dossier.json) (`tools\cli scout Morton --radius 150 --template village`,
Everon build 26639613, centre (5135.2, 4011.8) from the map's own `Morton` label). The radius is 150 m, wider than the
villages': Morton is a harbour town and 120 m would have cut off the quay houses and the west end.
[overview-top-labelled.jpg](img/overview-top-labelled.jpg) marks the mapped buildings and slots (yellow); the blue
boxes are the alternatives the mapping lists. The pictures are `look` shots of vanilla `CoreOnEveron`: the civic and
street shots and the two interior shots (the church b22 and the municipal office b05) failed because the pool had no
Workbench slot left, so Morton has only the five overview views. The hall and the church interiors are looked at by
their fit cards.

## What is there

A harbour town on the south coast, 6.8 km from the Saint-Philippe safe zone's centre (4503, 10772), so there is no
overlap. A square with a fountain, benches, a notice board and a map board at its centre; the pub b04 on its north-west
corner, the clothes store b03 and a townhouse b02 on the north side, the municipal office b05 to the north-east on the
main road r03 and the church group b22 to the south-east; the newspaper kiosk b01 beside the phone booth and the bus
shelter on the south-east corner. The harbour (22 pier and quay pieces, 137 to 151 m south of the square) is a separate
job. 54 buildings in 150 m (12 houses, three townhouses, a villa, 8 garages and 20 sheds, two barns, two shops, a pub,
a municipal office, the kiosk and a church with its addon and crypt), 46 of them with a door and an interior that is not
ruled out. 33 roads, 15 junctions, 8 free plots. The ground falls 4 degrees to the south (31 m of relief).

![from above, north up, mapped buildings and slots labelled](img/overview-top-labelled.jpg)

## The mapping (`mapping.json`, status `proposed`)

`tools\cli town map morton --check --template village` passes. Eight entries: the hall, pub, shop and garage, the turf
pole, the board and the two outposts drops.

| Slot | Where | Why |
|---|---|---|
| hall | b05, `MunicipalOffice_E_01` (5181.1, 4033.6) | The town's own municipal office (429 m2, 14 doors) on the main road, the same prefab as the Montignac and Meaux halls, so the kit is a cut of `montignac-hall`. The tool picked the church b22; a church is not a town hall. |
| pub | b04, `PubVillage_E_2L01_V5_Mortonka` (5107.3, 4039.1) | The town has a pub, 39 m from the fountain: the slot takes it. Matches the tool; the kit is a cut of `montignac-pub`. |
| shop | b45, `ShopModern_E_01` (5042.9, 3955.5) | 483 m2 on the south-west road, the prefab the Meaux shop kit is cut for. The tool picked the clothes store b03 (see below). |
| garage | b12, `Garage_E_01` (5135.4, 4071.2) | Next to a well and benches on the north lane, with its twin b14 beside it; the lock-up the Montignac, Meaux and Figari garage kits are cut for. The tool picked b41, 99 m out with nothing around it. |
| board | b01 kiosk kerb (shared) | Matches the tool: the kiosk stands on the main road by the phone booth and the bus shelter. |
| turf | free plot p8, hostless (5058.2, 3994.8) | 22 x 26 m, nearly flat, 79 m west-south-west of the fountain and 20 m off the road r03. p4 (840 m2) is flat and bigger but is the square's own lawn, 29 m from the fountain, where a gang pole would crowd the benches and the paths. |
| street-life | drops on b02, b09, b10, b19 | One bench, bin or flower-box drop per town house nearest the fountain. |
| parked-cars | drops on b04, b21, b25, b36 | The pub kerb on the square, the cottage b21 and the east roads. |

Left unmapped on purpose:

- **taxi**: the board already owns the kiosk kerb (Villeneuf left its taxi unmapped too); a taxi stand for the harbour
  can come with the harbour job.
- **speedtrap**: the tool put it on p4, the square's own lawn; a speed trap there would crowd the benches and no police
  card asks for one.
- **house** (the resident doorstep slot): the four resident homes go through the residents card (#6924), as in
  Villeneuf.
- **depot**: the two barns b37 and b50 have door entities but no walkable floor (interior `unknown`), so they stay locked
  barns. Nothing here has a fuel yard or a factory (the tool found none).
- **fuel, factory, farm-plot**: no fitting building; the village template lists no farm-plot prefab.

One call for the lead: the clothes store b03 (`ShopHouse_E_2I01t_clothesstore`, 208 m2, three floors, 38 m from the
fountain on the square) is the most central shop in Morton and `clothing-store.json` is already cut for that very house.
It stays fermé here because the village template has one shop slot and b45 is the general store; a second shop slot
would open it. The harbour (piers, cement works #3251) is also a later, separate job.

## The purpose table (`purpose.json`)

Every enterable building has one row, so no door is left open and empty (`tools\cli town doors morton --planned`:
46 buildings, 0 errors; the carriers are #6923's job, so each row warns `NO CARRIER` until then). Eight door-less
buildings (the church addon b20 and crypt b23, the open sheds b15 and b35, four shed door entities) are left out.

| Purpose | Buildings | Notes |
|---|---|---|
| a, for sale | b10 town house T4, b19 and b29 family houses T3, b17, b36, b46, b47, b51 and b53 village houses T2, b21 and b34 cottages T1, b52 villa T6 | Twelve homes nobody lives in, each with a `houseId`. The workshop b08 and garage b18 are sold with b10, the shed b26 with b17, the garage b13 and shed b32 with b21, the shed b42 with b34, b44 with b36, b48 with b46 and b54 with b53. |
| b, slot | pub b04, shop b45, garage b12 (and its twin b14) | `planned`: the fit cards fill them. |
| c, resident | b02 (Mme. H. Girard), b09 (Mr. P. Dubois), b25 (Mr. L. Fontaine), b28 (Mme. S. Bernard) | Locked to players, a brass name plate on the entrance wall. Two on the square roads, two on the outer ones. |
| d, civic | b05 municipal office (the hall slot), b22 church | The hall slot; the church is fermé until a church slot opens it. |
| e, locked | kiosk b01 (fermé, the board stands on its kerb), clothes store b03 (fermé), barns b37 and b50, the garages b07, b11, b24 and b41, the sheds b06, b16, b27, b30, b31, b43 and b49 | Propriété privée. |

Tiers come from the Saint-Philippe table in the file (a town house T4, a villa T6); the homes card (#6923) reads the
prices it needs. Home names are neutral descriptions.

## Cards filed

All labelled `hold` until the mapping is approved (the lead flips `status` to `approved`). Fit cards under #6012: hall
#6913, pub #6914, shop #6915, garage #6916, board #6917, turf #6918, street-life #6920 (after #6878), parked-cars #6921
(after #6879); the two "after" cards only queue behind Villeneuf's on the shared `street-life.mjs` and `parked-cars.mjs`.
Under #6021: homes and locks #6923 and residents #6924.

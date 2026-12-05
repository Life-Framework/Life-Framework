# Saint-Pierre: survey, purpose table and slot mapping for island polish

Slice card #7040 under the island-polish epic #6021. Nothing is placed and no world file changed. The machine survey is
[dossier.md](dossier.md) / [dossier.json](dossier.json) (`tools\cli scout "Saint-Pierre" --slug saint-pierre --radius
200`, Everon build 26639613, centre (9689.0, 1558.5) from the map's own `Saint-Pierre` label, on the square). The
pictures are `look` shots of vanilla `CoreOnEveron`; the police villa's interior shot is missing (the look was turned
away for RAM). [overview-top-labelled.jpg](img/overview-top-labelled.jpg) marks the mapped buildings near the square;
b54, b16, b102, b101, b112 and b83 lie outside that frame.

## What is there

The island's second harbour town, on the south-east coast. A long square of three town houses and a drugstore shop house
(b01 to b04) on the main street; the police villa b09 and the pub b46 on the west side; the small church b07 north
across the creek; the modern shop b25 on the road east to the harbour; the town hall b54, the clothes and household
shop houses b16 and b102 and a row of lock-up garages on the south roads; the fuel station b101 on the north road; the
fire station b90 and a chapel b83 on the east road. 120 buildings in 200 m (28 homes, 12 civic, 18 ruins and castle
spans), 78 enterable plus one shed add-on of unknown interior. The harbour site 250 to 330 m east (16 garages, 5
industrial) is outside this survey: it gets its own dossier and mapping, card #7082, like
[saint-philippe-dock](../saint-philippe-dock/).

![from above, north up, mapped buildings labelled](img/overview-top-labelled.jpg)

## The mapping (`mapping.json`, template `town`, status `proposed`)

`tools\cli town map saint-pierre --template town --check` passes. Every slot sits on a building that already reads as
that use; the world bible's gendarmerie post, clinic, ATM and chandler are the police villa, the drugstore, the ATM
drops and the general store's shelf; the fish counter goes on the quay with the harbour card.

| Slot | Building | Why |
|---|---|---|
| arrival | b54 MunicipalOffice_E_01 | The town hall on the south road, as at Saint-Philippe (b45). |
| hostel | b03 House_Town_E_2I02 | Three-floor town house on the square. |
| cafe | b46 PubVillage_E_2L01_V6 | The pub. The tool picked the drugstore. |
| bank | b02 House_Town_E_2I02_v2 | Town house on the square, the tool's first choice; a branch with the ATM. |
| police | b09 Villa_E_2I01_Police | The gendarmerie post; the jail slot is its kerb. |
| clinic | b01 ShopHouse_E_2I01t_drugstore | Surgery and dispensary behind the pharmacy front. The tool picked the cottage b18. |
| general-store | b25 ShopModern_E_01 | Groceries and the chandler's shelf, on the harbour road. |
| clothing | b16 ShopHouse clothes store | Vanilla clothes shop. |
| hardware | b102 ShopHouse household wares | Vanilla household-wares shop. |
| gun-counter | b04 House_Town_E_2I01 | No gun-shop building; a ground-floor room, as at Saint-Philippe. Required by the template. |
| fuel | b101 FuelStation_E_01 | The fuel station on the north road. |
| fence | b112 Garage_E_01 | A lone lock-up on the north-east edge, away from the gendarmerie. |
| newsagent | b19 newspaper booth | Vanilla booth. |
| church, chapel | b07, b83 | The church and the wayside chapel. |
| board, labour | b54 kerb (shared) | Notice and day-labour boards at the town hall. |
| square-life, bank-beat, taxi | b02, b02, b03 kerbs | The square. |
| fuel-run | b101 kerb | The fuel station. |
| street-life, parked-cars | drops on homes | b12, b18, b24, b45 / b12, b22, b45, b57. |
| atms, bus-stops, police-cars | drops | ATMs on the pub and the general store; stops at the town hall and the church; the gendarmerie car. |

The `harbour` slot is the harbour master's office in the gate house of the harbour survey (b02, card #7105). Set to
`none` with a reason: market, range, supermarket, seed-feed, farm, tow-yard, carlot, org,
parcel, residents, pond, and the farm, timber, chess, memorial, safe-zone, bar, helipad and second-chapel slots. The
tool's picks for those were sheds, lock-ups and cabins; no slot invents a business.

## The purpose table (`purpose.json`)

79 rows, every enterable building once (`tools\cli town doors saint-pierre --planned`: 79 buildings, 0 errors; each row
warns `NO CARRIER` until the homes and locks card writes the markers).

| Purpose | Count | Notes |
|---|---|---|
| a, for sale | 12 homes + 5 sheds and greenhouses sold with them | Two town houses T4 $15000 (b12, b88), three cottages T1 $4000 (b18, b22, b111), one village house T2 $8000 (b100), six family houses T3 $12000. |
| b, slot | 15 | The building slots above. |
| c, resident | 13 | Locked to players, a name plate on the entrance wall (residents card). |
| d, civic | 1 | The fire station b90, fermé. |
| e, locked | 33 | Lock-up garages, sheds, greenhouses, the barn b49, the works cabin b21, the guard house b118: Propriété privée. |

## Cards filed

All labelled `hold` until the lead approves the mapping (`status` to `approved`), each a sub-issue of #6021 with
`depends: #7040`. Building slots: arrival #7053, hostel #7054, cafe #7055, bank #7056, police #7057, clinic #7058,
general-store #7059, clothing #7060, hardware #7061, gun-counter #7062, fuel #7063, fence #7064, newsagent #7065, church
#7066, chapel #7067. Street and drops: board #7068, labour #7069, jail #7070, square-life #7071, bank-beat #7072, taxi
#7073, fuel-run #7074, street-life #7075, parked-cars #7076, atms #7077, bus-stops #7078, police-cars #7079. Homes and
locks #7080, residents #7081. Split: the harbour survey and mapping #7082, done: [saint-pierre-harbour](../saint-pierre-harbour/); its `harbour` slot (the harbour master in the gate house, harbour b02) is card #7105.

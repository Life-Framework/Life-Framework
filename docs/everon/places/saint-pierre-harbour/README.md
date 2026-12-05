# Saint-Pierre harbour: survey, purpose table and slot mapping for island polish

Slice card #7082 under the island-polish epic #6021, split from the Saint-Pierre town card #7040. Nothing is placed and
no world file changed. The machine survey is [dossier.md](dossier.md) / [dossier.json](dossier.json) (`tools\cli scout
10023,1540 --slug saint-pierre-harbour --radius 120`, Everon build 26639613; (10023, 1540) is the map's own `harbor`
label, 334 m east of the town square). The pictures are `look` shots of vanilla `CoreOnEveron`;
[overview-top-labelled.jpg](img/overview-top-labelled.jpg) marks the mapped buildings.

## What is there

A working quay on the south-east coast, as the Saint-Philippe dock is on the north-east. A concrete pier row runs along
the water 43 to 130 m south of the survey centre (a corner piece at 9984, 1506, the pier pieces counted, not listed),
with cranes on the apron. Behind it, on the quay road: the three-floor office b01 (Office_E_01_ENP) and the gate house
b02 at the western entrance; the garage hall b03 (Garage_E_02, 531 m2, 14 bays) and the small workshop b04 beside it; four
big sheds (b06, b08, b31 Warehouse_01_Office, b09 Warehouse_01_V3, 735 to 793 m2); two open metal sheds (b05, b30)
and the vehicle ramp b07; two workshops (b16, b28); five fuel tanks (b18, b19, b22, b23, b29); a light tower b27; and a
row of 12 lock-up garages (Garage_E_01) at the south-west corner. 31 buildings in 120 m, none a home, none civic, 22
enterable. Three free plots (p1 680 m2 on a slope, p2 392 m2, p3 384 m2, flat). 15 street lamps.

![from above, north up, mapped buildings labelled](img/overview-top-labelled.jpg)

## The mapping (`mapping.json`, template `harbour`, status `proposed`)

`tools\cli town map saint-pierre-harbour --template harbour --check` passes. Everything is built from what the survey
has: no shop is invented where no building suits, and the features it hosts all exist at the Saint-Philippe dock
already (the fish counter, the smokehouse, the warehouse, the locker bank, a fishing spot, the quay's gulls and lamps).

| Slot | Host | Why |
|---|---|---|
| dock, taxi, lockers, fishing-quay, harbor-life | b01 frontage (street, shared) | The building nearest the quay road, 24.6 m from the centre; the kits set each against the kerb or the quay edge. |
| fish-counter | b04 HouseAddon_Workshop_E_01 | A 57 m2 shed on the quay road: the counter that buys the catch (world bible, fishing.md). |
| smokehouse | b05 open shed | A roofed slab with no door and no other purpose. |
| warehouse | b06 Warehouse_01_Office | The warehouse nearest the water: the M7 shipment shed. |
| harbour (the town's slot) | b02 GuardHouse_01_beige | The gate house is the harbour master's office. `docs/everon/places/saint-pierre/mapping.json` now points its `harbour` slot at this dossier (same pattern as Saint-Philippe's b14). |

Set to `none` with a reason: wholesale (the island's one buyer), quay-fishing (the cove-table spot), shipment (one scene
at the Saint-Philippe dock), raid, containers (the one container yard) and chandler (the shelf is in the town's general
store b25, #7059).

## The purpose table (`purpose.json`)

22 rows, every enterable building once (`tools\cli town doors saint-pierre-harbour --planned`: 22 buildings, 0 errors;
each row warns `NO CARRIER` until the locks card writes the markers; `node tools/town/locks.mjs saint-pierre-harbour
--check` already reads the file).

| Purpose | Count | Notes |
|---|---|---|
| a, for sale | 0 | No homes at the harbour. |
| b, slot | 3 | b02 harbour master, b04 fish counter, b06 warehouse. |
| c, resident | 0 | The harbour master and the dockers are the residents card's people (#7081). |
| d, civic | 0 | No civic building. |
| e, locked | 19 | b01 offices (fermé), b03 garage hall, b08, b09, b31 warehouses (staff only), b16 and b28 workshops, 12 lock-up garages (Propriété privée). |

## Cards filed

All labelled `hold` until the lead approves the mapping (`status` to `approved`), each a sub-issue of #6021 with
`depends: #7082`. Slots: dock #7097, taxi #7098, fish-counter #7099, lockers #7100, smokehouse #7101, warehouse #7102,
fishing-quay #7103, harbor-life #7104; the town's harbour slot (harbour master) #7105. Locks for the 19 locked buildings
#7106. Vernon is the card after this one.

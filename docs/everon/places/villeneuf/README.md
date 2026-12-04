# Villeneuf: survey, purpose table and slot mapping for island polish

Slice card #6855 under the island-polish epic #6021. Nothing is placed and no world file changed. The machine survey is
[dossier.md](dossier.md) / [dossier.json](dossier.json) (`tools\cli scout Villeneuve --slug villeneuf --radius 120
--template village`, Everon build 26639613, centre (2838.7, 6339.8) from the map's own `Villeneuve` label; the folder
keeps the project's spelling `villeneuf`). The radius is 120 m, as at [Figari](../figari/README.md): the village is a
loose spread of farms along two roads and 90 m would have cut off the east workshop yard and the south-west cottages.
The pictures are `look` shots of vanilla `CoreOnEveron`; the chapel interior shot failed (the pool had no Workbench slot
left), which costs nothing because the chapel stays fermé. [overview-top-labelled.jpg](img/overview-top-labelled.jpg)
marks the mapped buildings and slots; the blue boxes are the alternatives the mapping lists.

## What is there

A road village down the coast road from [Gravette](../gravette/README.md), 4.7 km from the Saint-Philippe safe
zone (4503, 10772), so there is no overlap. A small plaza with a wayside chapel b01 (22 m2) on its west edge; a phone booth, mailboxes,
a notice board and a fountain on its south side; the newspaper kiosk b04 30 m south of it on the main road r04; and the
big 663 m2 house b06 on the lane south-west of the plaza. 41 buildings in 120 m (11 houses, six garages and workshops,
the kiosk, the chapel, a barn, a portable cabin, three henhouses and 17 sheds, no ruins), 31 with a door and an interior
that is not ruled out. 18 roads, 11 junctions, 8 free plots. The ground falls 4.2 degrees to the north-west (23 m of
relief). A pond, Lake_Villeneuve, lies 164 m to the north-east.

![from above, north up, mapped buildings and slots labelled](img/overview-top-labelled.jpg)

## The mapping (`mapping.json`, status `proposed`)

`tools\cli town map villeneuf --check --template village` passes. Six entries: the two required slots (hall, board), a
garage, the turf pole and the two outposts drops, the shape of [Figari](../figari/mapping.json).

| Slot | Where | Why |
|---|---|---|
| hall | b06, `House_Village_E_1L03t` (2815.0, 6311.7) | The village's one big house (663 m2, 13 doors), 24 m from the chapel. The same prefab as the Gravette, Tyrone, Figari and Entre-Deux halls, so the kit is a cut of `gravette-hall`. Matches the tool. |
| garage | b13, `Workshop_01_Main` (2823.3, 6289.4) | 93 m2, five doors, on the lane west of the square, the shell the Gravette garage kit is cut for. The tool picked b39, a 31 m2 side bay 110 m out. |
| board | b04 kiosk kerb (shared) | The kiosk is where people stand, on the main road south of the phone booth, mailboxes and notice board. The tool picked the chapel b01, a 22 m2 wayside chapel off the square. |
| turf | free plot p7, hostless (2787.7, 6369.8) | 26 x 24 m, the largest free plot inside the slot's 80 m reach, 20 m off the road r04. Matches the tool. |
| street-life | drops on b02, b08, b10, b15 | One bench, bin or flower-box drop per home within 60 m of the centre. |
| parked-cars | drops on b02, b16, b25, b34 | The south-east lane, the east road and the bus stop at the north-east end of the main road. |

Left unmapped on purpose: pub, shop, fuel, house, depot, factory, farm-plot, speedtrap and taxi. The tool put a pub on b02
and a shop on b10, but Villeneuf has neither: the one commercial building is a newspaper booth, so no slot invents a
business and the houses are homes. If the lead wants a shop, b10 (193 m2, three floors, 45 m out) is the best host and
it would come out of the homes for sale. The barn b14 stays a locked barn (no depot) and the taxi stand has no building to
stand at.

## The purpose table (`purpose.json`)

Every enterable building has one row, so no door is left open and empty (`tools\cli town doors villeneuf --planned`:
31 buildings, 0 errors; the carriers are #6880's job, so each row warns `NO CARRIER` until then). Ten door-less
buildings (the henhouses, one open shed, six shed door entities) are left out.

| Purpose | Buildings | Notes |
|---|---|---|
| a, for sale | b02 family house T3 $12000, b25 family house T3 $12000, b08 farmhouse T5 $20000, b10 T2 $8000, b16 T2 $8000, b22 T2 $8000, b34 cottage T1 $4000 | Seven homes nobody lives in. The garage b11, workshop b20, garage b17 and sheds b12 and b41 are sold with b02, b25, b08, b10 and b34. |
| b, slot | garage b13 | `planned`: the garage card fits it. |
| c, resident | b15 wooden cottage (Mr. A. Lefort), b21 mountain cottage (Mme. C. Rousseau), b28 village house (Mr. J. Marchand) | Locked to players, a brass name plate on the entrance wall. |
| d, civic | b06 village hall, b01 wayside chapel | The hall slot; the chapel is fermé until a chapel slot opens it. |
| e, locked | kiosk b04 (fermé, the board stands on its kerb), barn b14, the east workshop yard b37, b39 and b40, garage b35, cabin b27, sheds b03, b05, b19, b26, b31, b36 | Propriété privée. |

Tiers and prices come from the Saint-Philippe table in the file. Home names are neutral descriptions (pack strings come
with the homes card).

## Cards filed

All labelled `hold` until the mapping is approved (the lead flips `status` to `approved`). Fit cards under #6012: hall
#6874, garage #6875, board #6876, turf #6877, street-life #6878 (after #6865), parked-cars #6879 (after #6866). Under
#6021: homes and locks #6880, residents #6881.

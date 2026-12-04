# Tyrone: survey, purpose table and slot mapping for island polish

Slice card #6762 under the island-polish epic #6021. Nothing is placed and no world file changed. The machine survey is
[dossier.md](dossier.md) / [dossier.json](dossier.json) (`tools\cli scout Tyrone --radius 90 --template village`,
Everon build 26639613, centre (4928, 9093) from the map's own `Tyrone` label). The radius is 90 m, not the 60 m of
Laruns and Entre-Deux: Tyrone's houses spread out along two roads (the nearest is 25 m from the centre, the farthest
home 83 m), so 60 m would have missed four of the nine homes. The pictures are `look` shots of vanilla `CoreOnEveron`;
[overview-top-labelled.jpg](img/overview-top-labelled.jpg) marks the mapped buildings and slots.

## What is there

A road village 554 m south-east of Meaux with no civic or commercial building at all: a three-floor townhouse b01 at the
N-S main street's crossroads (4928.7, 9094.3), a phone booth, a notice board, a shrine, benches, street lamps and a
well around it, eight village houses and farmhouses on the east and west roads, two garages, a barn, three greenhouses,
and sheds. 40 buildings in 90 m (9 homes, 5 ruins, 18 sheds), 21 enterable. 19 roads, 4 junctions, 6 free
plots. The ground is flat (7 m of relief, 70% under 3 degrees).

![from above, north up, mapped buildings and slots labelled](img/overview-top-labelled.jpg)

## The mapping (`mapping.json`, status `proposed`)

`tools\cli town map tyrone --check --template village` passes: the two required slots plus the turf pole and the two
outposts drops, the same shape as [Laruns](../laruns/README.md) and [Entre-Deux](../entre-deux/README.md).

| Slot | Where | Why |
|---|---|---|
| hall | b23, `House_Village_E_1L03t` (4909.8, 9150.8) | The biggest house of the survey (663 m2, 13 doors), 61 m south of the centre on the main street. Every other house is under 530 m2. |
| board | b01 frontage (shared) | The crossroads kerb, beside the phone booth and the notice board that already stand there. |
| turf | free plot p1, hostless (4963, 9149) | A flat open lawn 42 x 32 m, east of the main street and 53 m from the hall, in plain view from the road. The tool proposed p5, a 10 m strip along a road: too narrow for a pole. |
| street-life | drops on b02, b03, b08, b10 | One bench, bin or flower-box drop per home within 60 m of the centre. |
| parked-cars | drops on b02, b03, b08, garage b11 | The kerb of b02 and the driveways of b03 and b08 and the garage. |

Left unmapped on purpose: pub, shop, fuel, garage, house, depot, factory, farm-plot, speedtrap and taxi. The village has
no building that is a pub, shop or station, so no slot invents one; the houses are homes.

## The purpose table (`purpose.json`)

Every enterable building has one row, so no door is left open and empty (`tools\cli town doors tyrone --planned`:
21 buildings, 0 errors; the carriers are #6763's job, so each row warns `NO CARRIER` until then).

| Purpose | Buildings | Notes |
|---|---|---|
| a, for sale | b02 village house T2 $8000, b03 family house T3 $12000, b08 cottage T1 $4000, b10 farmhouse T5 $20000, b25 family house T3 $12000 | Sheds, garage and greenhouse sold with them: b06 (b02), b11 (b03), b15 (b25). |
| c, resident | b01 townhouse (Mme. C. Roux), b28 family house (Mr. J. Moreau) | Locked to players, a brass name plate on the entrance wall. |
| d, civic | b23 village hall | The hall slot; a hall card fits it. |
| e, locked | b35 occupied farmhouse, b14 garage, b16 and b22 greenhouses, b18, b26, b30, b31, b38 sheds, b20 barn | Propriété privée. |

Tiers and prices come from the Saint-Philippe table in the file. Home names are neutral descriptions (pack strings
come with the homes card).

## Hand-off

- #6763 (homes and locks) reads `purpose.json`: `town homes tyrone` for the five homes, `locks.mjs tyrone` for the rest.
- The lead approves `mapping.json` (flip `status` to `approved`); a hall card and a turf kit follow, one slot per branch.
- Tyrone is 554 m from Meaux and 1.7 km from the Saint-Philippe safe zone (4503, 10772), so there is no safe-zone overlap.

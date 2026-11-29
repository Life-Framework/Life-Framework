# Airfield (Everon airport, 4901, 11787): survey for the flight school and the helicopter

Slice #5280 (WW-10, epic #4142). Survey only: no layer, prefab or script changed. The generated twin of this page is
[dossier.md](dossier.md) (`tools\cli scout 4901,11787 --radius 300 --slug airfield --template town`), with every
building, road and free plot within 300 m. Coordinates live here and in pack layers only, never in core script.
WW-16 places the props with `tools\cli place`, from the spots below.

## What the airfield is

The vanilla Everon airport, 1.2 km north-east of Saint-Philippe, on level ground (64% under 3 degrees). A long runway
runs N-S along the west edge. East of it is a paved apron with marked aircraft stands and yellow taxi lines; the tower
and the hangar stand on the apron's east edge, backed by forest. Only one hangar prefab sits on the site (`b02`,
`Hangar_01`); the second "hangar" the scope mentions does not exist in the base map, so this survey uses the one.

![from above, north up](img/overview-top.jpg)

![wide, from the south](img/overview-wide.jpg)

## The spots

| Role | Building or spot | Where (x, z) | Facing | Purpose / basis |
|---|---|---|---|---|
| Flight school | `b01` `ControlTower_01` | 4920.8, 11792.5 | E (doors at 4931.4, 11791.2 and 11793.8) | Enterable (13 door entities, 9 floors). Ground floor is the school desk: written test, check-flight booking, instructor. |
| Hangar | `b02` `Hangar_01` | 4931.1, 11761.8 (44 x 38 m, 15 m tall) | Open side faces W onto the apron | Holds the helicopter. Interior is walkable (2 door entities). |
| Hangar pad | apron in front of the hangar mouth | 4893, 11762 | helicopter nose W | Painted stand area 19 m west of the open front; the helicopter parks here like a car in the street (0.4.0 plan: hangar storage slips to 0.4.1). |
| Dealer's office | inside `b02`, at its north end | 4938, 11775 (inside the hangar, to be confirmed in the interior look) | | Helicopter dealer sells the helicopter, "pilot licence first". Fallback if the hangar interior is unusable: `b04` `Office_E_01` at 4938.4, 11832.9 (a standalone office, 40 m north of the tower). |
| Windsock | grass island on the apron, west of the tower | 4906, 11803 | | A vanilla windsock prop if asset search finds one; else a pole and flag. Place with `place on`. |
| Check-flight gate 1 | air point, 60 m above ground | 4850, 11900 | | NW corner of the box circuit; start over the runway's north end. |
| Check-flight gate 2 | air point | 4850, 11700 | | SW corner, over the runway's south end. |
| Check-flight gate 3 | air point | 5000, 11700 | | SE corner, east of the guard house `b22`. |
| Check-flight gate 4 | air point | 5000, 11900 | | NE corner, over the fuel station `b20`; the pad is next, so the descent is back toward 4893, 11762. |

The gate spots are proposals on a 150 x 200 m box that keeps clear of the forest to the east and the sea to the west.
Their altitude and radius are for WW-16 to tune in a flight; nothing in this survey was flown.

## Pictures of each spot

Each picture is the `look` contact sheet (wide, three sides and top, north up) on the real Everon map.

| Spot | Picture |
|---|---|
| Flight school (tower), 4923, 11792 | ![](img/spot-school.jpg) |
| Hangar, 4931, 11762 | ![](img/spot-hangar.jpg) |
| Hangar pad (apron), 4895, 11760 | ![](img/spot-pad.jpg) |
| Windsock and the stands to the north-west, 4872, 11800 | ![](img/spot-windsock-apron.jpg) |
| Dealer fallback office `b04`, 4938, 11833 | ![](img/spot-office.jpg) |

## Every building has a purpose

| Building | Id | Purpose |
|---|---|---|
| Control tower | b01 | Flight school (civic). |
| Hangar | b02 | Helicopter storage and the dealer's office. |
| Office | b04 | Fallback dealer office, otherwise the airfield administration, locked. |
| Garages `Garage_E_01` | b05, b18 | Locked (the airfield keeps them; no random open houses). |
| Workshop `Warehouse_01_Workshop` | b11 | Locked, a later mechanic slot. |
| Light towers | b03, b06, b16, b23, b38 | Scenery. |
| Portable cabins | b07-b10, b17 | Locked site cabins. |
| Fuel station kiosk | b20 | Existing fuel point for the helicopter (interior looked at in the dossier). |
| Guard house | b22 | Locked airfield gate house, the south entry. |
| Warehouses and sheds | b19, b21, b24, b29, b32 | Locked; stock for the airfield. |
| Fuel tanks | b31, b33, b34, b37, b39-b42 | Scenery. |
| Ruins | b12-b15, b25-b28, b35, b36 | Scenery. |
| Newspaper booth | b30 | Outside the site (169 m south); not used. |

## Landing pads in Saint-Philippe (for WW-16)

Open, near-flat ground from the free-plot lists of the Saint-Philippe dossiers (`places/saint-philippe*/dossier.json`).
A helicopter needs roughly 20 m clear; none of these has trees or wires checked yet, so WW-16 confirms each with
`tools\cli audit placement` before placing a pad marker.

| Pad | Where (x, z) | Size | Ground (m) | Why |
|---|---|---|---|---|
| A: south field | 4566, 10602 | 52 x 32 | 16.2 to 16.8 (flat) | Flattest plot, 27 m from the nearest building. Looked at: ![](img/spot-sp-pad-a.jpg) |
| B: dock quay | 4407, 11197 | 30 x 62 | 1.6 to 2.0 (flat) | At the harbour, for the export and dock work. |
| C: east edge | 4787, 10706 | 38 x 68 | 24.7 to 26.9 | Largest open plot on the east side, 34 m from buildings. |

## Limits and follow-ups

- Pads B and C have no `look` picture: the look run hit its 505 s Workbench limit with 27 of 40 shots written. A
  follow-up should run `tools\cli look 4407,11197,40 4787,10706,45 --world island`.
- The windsock and dealer office spots are chosen from the pictures, not measured; WW-16 settles them with `place`.
- The four gates were not flown.

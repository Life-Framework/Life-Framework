# Placement audit

`tools\cli audit placement` measures every entity the DebugWorld layers place in the playtest town and
prints a ranked list of what is badly placed. It needs no game client and no session: it runs one
test on the dedicated test server (about 10 s on the pool), which loads the same DebugWorld the
playtest mission does. Run it from a worktree, before filming and after moving anything in a layer.
To place or move a prop, use `tools\cli place` (`docs/placement-tool.md`): it computes the transform
from real bounds and probe rays and runs this audit on what it wrote.

```
tools\cli audit placement                       ranked list, top 40; full report in tmp/place-audit/report.txt
tools\cli audit placement --area hospital       one area of agent-box/areas.json
tools\cli audit placement --layer Street_Hospital.layer,Signs.layer
tools\cli audit placement --clutter             also sweep the town circle for road clutter (`road-clutter`: a prop on a road in the open, whoever owns it; 574 props swept, 0 left on 2026-11-22)
tools\cli audit placement --annex               also the debug annex (the old test stations south-west of town)
tools\cli audit placement --from tmp/place-audit/out.txt   re-rank the last measurements (records.json beside it), no server
tools\cli audit placement --strict              exit 1 when anything in the town is flagged (a pre-filming gate); the debug grid never fails it (docs/architecture/world-zones.md)
tools\cli audit placement --grid --strict       GridWorld at the grid bar (on the ground, reachable); clean since 2026-11-17 (#1814), so any finding fails it. `wt gate`/`ci` run it when a GridWorld layer or a prefab changes, the main guard after every merge
tools\cli audit placement --world MainWorld --layer Place_<place>_<slot>.layer --strict   one island layer (what `town fit` writes) on MainWorld; only that layer is measured, and a layer that selects nothing fails with its name. A run that leaves no out.txt prints the test run log, the server console.log and the pool lines to read
tools\cli audit selftest                        the Node checks on fixtures (also in tools\cli validate)
```

Each line is `rank. score  name [layer, area] @x,y,z: problem; problem`. The score adds a weight per
problem (floating 10, door 7, sunk 7, walk-up 4, overhang 6, clips 6, scale 6, size 6, unreachable 6, overlap 5, road 5,
tilt 2), grows with how bad it is, and counts 1.5x for an interactable and 1.3x inside a named area.
`report.json` beside the text has the same rows and the thresholds used.

## How it works

1. `agent-box/place-audit.mjs` reads every layer with `agent-box/layers.mjs` (name, prefab, position,
   layer, parent), drops the world, game mode and road layers and the debug annex, and writes one line
   per entity plus the town circle for doors to `tmp/place-audit/in.txt`.
2. It runs `tools\cli test --no-build --only LF_Test_PlacementAuditTown --local` with
   `LF_PLACE_AUDIT_IN` pointing at that file. `tools/test/test-e2e.ps1` copies it into the fresh test
   profile; the test finds each entity (`LF_PlacementAudit.FindPlaced`: by name, else the nearest of the
   same prefab within 1 m) and writes one measurement line each, plus every door leaf, to
   `$profile:place-audit/out.txt`. Without `LF_PLACE_AUDIT_IN` (a normal suite run) the test only checks
   the walk on the police evidence locker, which the audit found half inside the station wall.
3. The Node side adds the checks that pair entities, applies exemptions and the allowlist, and ranks.

Stock a physical store puts on its shelves at load (`LF_StoreComponent`) is spawned by script, not placed in a
layer. `LF_PlacementAudit.StockRows` writes one `shelf` row per display copy, and the Node side measures and pairs
them like a placed prop (layer `(store stock)`, name `Stock_<store>_<prefab>_<slot>`). Until #919 the audit never saw
them, which is how apple juice bottles stood inside the general store till.

## Checks

| Problem | Measured | Threshold |
|---|---|---|
| floating | (buildings, props from 1.5 m up and the exempt kinds below; a small prop is judged by `contact`) bounds bottom above the surface under it: the higher of a trace down from 0.5 m above the bottom (every physics layer) and the top of a prop whose bounds stand under the centre | 0.15 m |
| sunk | bounds bottom and pivot both below that surface (a vehicle's wheels below its pivot, or a pivot left on the floor under a raised mesh, are not sunk) | 0.15 m (0.5 m for buildings) |
| overhang | a bottom corner (20% in from each side) with no surface within 0.2 m under it while the centre rests on a prop | any corner |
| clips | another entity's surface inside the shrunk bounds on two or more of 54 rays across them | 0.15 m in |
| overlaps | oriented boxes (local bounds through the transform, scale applied) interpenetrating | 0.08 m; 0.02 m for two props standing on the same table or counter (the contents exemption does not apply to them) |
| blocks a door | an oriented box inside a door leaf's clearance (the leaf pushed out 1 m both ways, 2.2 m high) | 0.1 m |
| in a door's walk-up | the same box pushed out 3 m, for ground-floor doors, outside the door's own building (furniture inside it is not on the street path) | 0.1 m |
| in the road | the box centre on a carriageway of `Village_Roads.layer` (roads under 15 m wide, not the market, square or fuel apron) | half width - 0.3 m |
| scale | entity scale outside 0.5 to 2 (odd: outside 0.75 to 1.6, signs excepted) | |
| tilted | up axis off vertical | 5 deg |
| contact (#2953) | a prop under 1.5 m: `cgap` is its mesh-bounds bottom minus the highest support under a 3x3 footprint (`LF_PlaceSnap.Measure`; a trace that starts inside a proxy box is dropped), written on every row with `cspread` and `chits`. It replaces floating and sunk for that prop: flagged `contact` past 1 cm either way (the `floating` trace read 3 to 23 cm for juice standing exactly on a wide universal shelf, where cgap reads 0.5 mm). Exempt: vehicles (bounds include the wheels), vegetation, hung kinds, sacks and logs laid down, tilted props, buildings, ground surfaces, rock chains, road furniture, characters; no support found (`cgap=none`) falls back to the 15 cm trace | 1 cm |
| size | the largest side of the measured box (world space, scale applied) outside the range `tools/place/expected-sizes.json` gives for that kind of prop | per entry; see "Expected sizes" |
| unreachable | interactables: no standing spot within 1.5 m of the edge (3 m for signs) | |

Exempt by kind (`RX` in `place-audit.mjs`): hung things (a sign, board or poster with a wall or another
entity within 0.3 m behind it, or any thin thing more than 0.5 m up against one) do not float, while a
sign on a pole or a board with nothing behind it must stand on something; sacks, logs, planks, tyres lie tilted; vegetation has no
collision; buildings clip roads and neighbours by design and are reported from the prop side; wall,
fence and rock runs overlap at their joints; something much smaller sitting inside a shelf, stand,
crate or table group is its contents; a layer parent and its child do not overlap each other; road
furniture, vehicles and markings may stand in a road.

Known blind spots: the audit sees layer entities only. A prop that pokes through a building wall or stands in a furniture
piece baked into a building prefab (the kiosk's own counter and register) is not an overlap: buildings are exempt from the
overlap and clip checks by design. Look at the `look` close-up for those. A prop whose name contains a kind word is
exempt for that kind: `Roadmap_Fuel_Counter` matched "Map" (a hung map) and was never checked for floating or sinking until
#936's follow-up anchored `Map` to a word start; keep kind regexes anchored.

### Shop lanes, action reach and prefab children (card #3883, `agent-box/place-lanes.mjs`)

A room is a building with a ground-floor door leaf: a layer building, or a base-map one whose world bounds the game writes as a
`root` line (LF_PlacementAudit.DoorLines, also one `child` line per mesh child of the building prefab, boxed like a door leaf).
Its floor is where its own furniture stands; its obstacles are the floor-standing boxes inside it (a till on a counter is not one).
A grid of 10 cm cells with the obstacles grown by the lane's half width answers every lane question from the door:

| Kind | Rule |
|---|---|
| `lane` | a 1.2 m lane from an entrance to the till and to each shelf, rack or display (a free cell within 1.1 m of it) |
| `reach` | every till or other interactable is reachable from an entrance through a 0.9 m lane to a standing cell within 1.5 m |
| `crowded` | prop footprints over the room's footprint over 30%. The room is the building's bounds (all floors), so only a clearly stuffed shop trips it |
| `action-off-mesh` | an action on a mesh-less entity more than 0.5 m from any mesh: the F key never offers it |
| `action-crowds-till` | another action within 0.5 m of a till: the key picks it over the till |
| `blocks-door` (prefab children) | furniture baked into a building prefab inside a door leaf's swing |

`aimVerdict(reply, action, entity)` reads the harness `aim` reply after `stand` (what the F key acts on) for a proof.
The fixture `agent-box/fixtures/place-lanes/` (`build.mjs` writes it) holds a crammed shop, a clear one and a base-map shop;
`node agent-box/place-lanes.selftest.mjs` checks them. Rows are named `Room_<building>` in layer `(shop lanes)`.

## World checks

Two checks read the layer entries alone (`agent-box/place-budget.mjs`, no measurement) and print under the
`world:` line of the report; `--strict` fails on them too.

| Finding | Rule |
|---|---|
| duplicate | the same prefab (or mesh) within 5 cm on every axis and 5 deg of yaw of another entry: the second costs frames and z-fights. The report names both entities and their layers |
| budget | entities per 50 m world cell over 150 (`BUDGET` in the file). The busiest shipped cell is the market with 85. The finding names the cell and its three most common prefabs; the report always prints the busiest cell |

A layer's property blocks (`m_PrefabsToSpawn`) are not entities and are not counted. Allowlist a duplicate with
`kind: "duplicate"` (matches either entity) and a cell with `kind: "budget"`, `match: "cell:<i>,<j>"`.
Floating and buried props are the measured `floating` and `sunk` rows above (the Floaters Finder idea: a trace down from the
bounds base). `audit selftest` runs the fixture layer `agent-box/fixtures/place-budget/Fixture.layer`: a twin crate, a barrel in
the air and five cups in a cell limited to five; each must be named.

## Prefab bounds list

`tools/place/prefab-bounds.json` holds the mesh bounds, scale and rigid-body flag of every vanilla prefab the layers use.
`tools\cli place measure` writes it (offline, from the .xob headers) and `prefabInfo` reads it before measuring, so
`place` does not re-open the pak. Re-run it after a layer starts using a new vanilla prefab; `audit selftest` fails when one is
missing. It merges (#4506): only the rows of the prefabs it measured change, so a row another branch added for a prefab no
layer places (a payphone, medicine, a backpack a script spawns) survives a full re-measure; `place measure <prefab>...`
measures just the named ones and refuses a path that does not exist. Addon prefabs are never listed and are measured live.

## Expected sizes

`scale` only catches a number on the entity; "absurdly sized" also means a 1.4 m money bag or a sack pile
taller than a barrel, whatever the scale says. `tools/place/expected-sizes.json` holds a sane range for the
largest side, in metres, per kind of prop:

```json
{ "id": "money-bag", "match": "MoneyBag", "min": 0.3, "max": 0.8, "why": "A cloth cash bag is a duffel: 0.4-0.7 m" }
```

- `match` is a case-insensitive regex on the prefab file name (a bare mesh entity: its mesh file name). The
  first matching entry wins, so list a specific kind (`keg`) before a general one (`barrel`). Anchor the regex:
  `Bag` also matches "Cabbage" and "Garbage", `Table` matches "CuttableTree".
- An entity no entry matches is not checked. The summary line says how many were: `sizes: 570 covered by expected-sizes.json`.
- A flag reads `size 1.4 m outside 0.3-0.8 m for money-bag (why)`. Either the entity is wrong (fix the
  layer or its scale) or the range is: widen it only with a reason in `why` a reviewer can check.
- Entries are first-match, so a real outlier gets its own entry ahead of the general one: `fence-8m` (7-9 m, the 8 m wooden and net fence modules; the 3-6 m `fence` entry is the 4 m modules) and `grain-sack` (0.6-1.5 m: `SackUniversal_01` is a tall burlap sack, 0.79 x 1.36 x 0.54 m, not a cement bag). Both came from the wheat field baseline pass, 2026-11-21 (12 `size` rows).
- Seed or check a range with `tools\cli place bounds <prefab>`, which prints the mesh size at the prefab's scale.
- The mesh box can include parts you do not see (a booth's roof, a pot's flowers), so check a surprising
  flag in a shot before widening.
- Fixtures: `audit selftest` flags a 1.4 m money bag, passes a 0.55 m one and ignores a prefab outside the table.
- When the check landed it found four payphones (3.37 m), twelve geranium window boxes (1.37 m) and four
  cabbage items (0.91 m). All are fixed at the source: `LF_Payphone.et` carries `scale 0.8` (2.7 m box, about
  2.3 m above ground), the layers use `FlowerpotFlowers_01_begonia_*` pots in place of the 1.37 m
  `FlowerpotPelargonia` window box, and `Cabbage.et` carries `scale 0.5`. Vanilla has no cabbage-head mesh, so
  the cabbage's `odd-scale` is allowlisted.

## Allowlist

`agent-box/place-audit-allow.json` lists placements that are meant to look that way:
`{ "match": "<regex on name or prefab>", "kind": "<problem>", "layer": "<optional>", "why": "..." }`.
Add an entry only with a reason a reviewer can check in a shot.

**Never put a village's name in a shared rule.** A rule that lists places (`Fit_(?:chotain_|durras_|...)`) is a line
every new village PR edits, and those PRs conflict on it (AGENTS.md rule 10). The hung ceiling chandeliers of a village
hall, pub or garage need no entry at all: three rows (`floating`, `contact`, `overhang`) match any
`Fit_<place>_<slot>_<slot>_lamp_<n>` kit row whose prefab is `LF_LightCeiling_Interior.et`, whatever the place. A row
that fits the pattern but uses another prefab (an interior fill, a street lamp) or another problem kind is still
flagged and gets its own, specific entry. `place-audit.mjs selftest` pins this: a made-up village is allowed for the
three kinds, and a wrong prefab, kind or slot name is not (`ceilingLampRuleSelftest`).

## The island gate

A finding on the island (the pack's MainWorld) blocks the branch that caused it (#3888,
`docs/architecture/placement-system.md` "The gate"). The findings that existed when the gate went on are in
`tools/place/island-baseline.json`, one key per `layer|name|problem kind` (no coordinates); a baseline row prints as
`WARN`, any other finding as `FAIL`.

- **Trigger** (`islandScope` in `tools/lib/placement-gate.mjs`): a `MainWorld_Layers/*.layer` audits that layer
  (`audit placement --world MainWorld --baseline --layer <changed>`); a town kit (`tools/town/kits/`), a town generator
  (`tools/town/*.mjs`), a `*Marker*.et` prefab or spawn code (`Spawn*.c`, `LF_Utils.c`) audits the whole island with
  the runtime sweep, so floating cars, lights attached to nothing and characters count.
- **Where it runs:** the `wt ship` preflight after `validate` (a few minutes on a test lane, only for those diffs), the
  placement step of `ci` / `wt gate`, and the main guard's `island placement audit` step on every checked head, which
  goes red and opens a fix card on a new finding (fixed forward, never reverted). GitHub's `validate` cannot boot the game.
- **The baseline only shrinks.** After a cleanup, `tools\cli audit placement --world MainWorld --baseline-shrink` (whole
  island) drops the rows it no longer finds; it never adds one. `placement-gate-selftest` fails a branch whose baseline
  holds a row `origin/main` lacks. Fix a new finding, or allowlist it with a reason above; never add it to the baseline.

## Limits

- Bounds are mesh bounds. A prop with an odd mesh (an open frame counter, a T-posed NPC) has a box
  bigger than what you see, so its overlap can be a false alarm; check the shot.
- A child of a rotated parent is placed where `layers.mjs` sums the coordinates, which ignores the
  parent's rotation; no layer nests that way today. An entity the test cannot find is listed under
  "not found".
- **Terrain-frame rows** take their layer y as a height over the terrain: the prefab's flags carry `RELATIVE_Y` (the row's own `Flags`, else the prefab chain; `tools/lib/height-frame.mjs`, docs/architecture/placement-system.md "Height frame"). Lamps, net and wooden fences, buildings (the weighbridge, the payphone booth) and the fuel pumps do; benches, bins, flowerpots and sign boards do not, whatever the layer's class token says. A world height in such a row stands in the air (the range fence at y 19.1 spawned at 39.3, #3566; the forecourt pumps at 37.5, #3938). The audit looks for such a row at terrain + y (the input row ends with `rel`, `LF_PlacementAudit.RunBatch`) and flags a layer y above 3 m as `relative-y`. Weight 6. `validate-layer-height-frame` fails both wrong-frame shapes offline.
- **A row the audit cannot find at its layer position** (`missing` before 2026-11-21, 61 rows on the island): three different things.
  A `*_furniture_01` group prefab (root `BuildingFurniture_base`, no mesh) is flattened by the engine when the world loads: its
  children stand at the top level with no prefab or name and the parent is no entity, so it is counted as `groups` in the
  summary, not as a finding (the cabinets are there; look at them with `look`). An entity that carries the row's name but stands
  elsewhere is `displaced` and the text says where: a lamp, net fence, fuel pump, depot hut or weighbridge whose height counts
  from the terrain stands at terrain + the layer's y (the two Saint-Philippe fuel pumps at y 37.5 over a terrain of 18.7). A row
  of a `rel` class that stands at its layer y as written (bench, bin, flowerpot, sign) is measured there. `missing` now means
  nothing of that name exists, which is a prefab that failed to load.
- **A goods copy on a gondola board is not an `overhang` when its contact reads level and complete** (`restsOnLevelSupport` in
  `agent-box/place-audit.mjs`): contact gap within 1 cm, spread under 2 cm and every point of the 3x3 footprint hit (`chits n/n`).
  A shelf unit's solid volume swallows the four-corner trace that starts inside it, so a copy over a same-sized copy on the
  board below read "hang off the edge of LF_DriedMeat (drop 0.44 m)" for all twelve supermarket dried-meat copies, which rest
  on their boards. A copy with a partial contact (a crate half on a table) is still reported.
- It measures where the layer puts each entity. A dynamic rigid body (a pickup with `RigidBody Active Active`,
  such as `WoodLog_01_Small`) is simulated on clients and can tip off a table that the audit passed: on
  2026-11-11 the logging stand's logs, laid along a 1.2 m table, fell upright in the after shot. Lay such
  items on the ground, or check them in a shot. `place ... --settle physics` simulates such a body to rest and
  writes the pose (#3065, `docs/placement-tool.md`): `WoodLog_01_Small` comes to rest standing on its end.
- It measures; it does not judge looks. The visual pass (`tools\cli look <area>` with no session, or
  `tools\cli shots area <name> --eye-only`; `docs/visual-testing.md`, `docs/agent-area-polish.md`) still catches the wrong asset, junk strewn about and odd scale that is
  inside the thresholds.
- Fixtures and the red-proof: `LF_Test_PlacementAudit` (WORLD) spawns a grounded, a stacked, a
  floating, a scaled and a half-off-the-table crate; `place-audit.mjs selftest` covers the pair checks.

# Island interactions: every placed action row (#6278, chapter #6025)

`island-actions` walks the placed interactables of Everon on a dedicated-server island session, stands beside each
as a player, reads what `aim` offers and prints a PASS/FAIL/SKIP row per entity and a count per area.

```
tools\cli session up --mission island --profile lowspec --hold 15 --wait
node agent-box/session.mjs island-actions --area <name>[,<name>|all] [--limit N] [--verbose]
node agent-box/session.mjs island-actions --entity <LayerEntity>[,<LayerEntity>]
node agent-box/session.mjs island-actions --area shops --list     # the rows, no game needed
tools\cli session down
```

## What a row is

A layer entity in `addons/LF_Everon1989/Worlds/MainWorld/MainWorld_Layers/Place_*.layer` whose prefab chain carries a
`UserActionContext` (`tools/actions/place-action-contexts.mjs` `resolveChain`; hand-held items are left out). For each:

1. `stand` 1 m off on the east, west, north and south side in turn (a side taken or blocked is stepped around).
2. At pitch 0, -45, -25 and +20 read `aim`: the engine's own pick under the crosshair (context sphere plus aim ray), the
   list the interact key offers.
3. **PASS** when some side and pitch lists an action hosted by that entity (`selected=` or `offered=` names `@<entity>`).
   **FAIL** when none does; the line carries what `aim` said instead (`aim none` or another entity's row).
   **SKIP** for a row offered only in a state (a cuffed suspect, a job, a sentence, a running event): `aim none` there
   means "no state", not a hidden row. The skip patterns are `STATE` in `agent-box/proofs/island-actions.mjs`.

It builds on `interaction-points-proof` (the look-down at desks), `prop-reach-proof` (the pitch scan) and
`npc-talk-reach-proof` (residents); a prop those cover gets the same answer here.

## Areas

The first area whose test matches the layer's place name (`Place_<place>.layer`) wins; every other layer is `outlying`.
The table is `AREAS` in the proof.

| Area | Places |
|---|---|
| `hostel` | `saint-philippe_hostel`, `saint-philippe_residents` |
| `square` | `saint-philippe_` arrival, board, anniversary, square-*, street-life, safe-zone, church, chapel*, chess, pond, czech-signs, road-signs, hours-plates, fence |
| `shops` | `saint-philippe_` bakery, butcher, cafe, clothing, furniture, general-store, hardware, market, newsagent, pharmacy, supermarket, seed-feed, farm-supply, merchant-timber, gun-counter, fuel, bar, barber |
| `bank` | `saint-philippe_` bank, bank-beat, atms, cashvan |
| `clinic` | `saint-philippe_clinic` |
| `police-jail` | `saint-philippe_` police, police-cars, jail, range; every `prison*` place |
| `jobs` | `saint-philippe_` labour, taxi, parcel, parcel-drops, postal-drops, buyer-spots, farm, orchard, wheatfield, woodlot, fuel-drops, org |
| `dock` | every `saint-philippe-dock_*` place, `saint-philippe_harbour` |
| `transport` | `saint-philippe-districts_garage`, `saint-philippe_` carlot, bus-stops, helipads, parked-cars, payphones; `airfield_*` |
| `outlying` | everything else (mines, outposts, supply drops, turf, depots, lighthouse, ...) |

## Proof of the proof (2026-12-02, island session, lowspec)

- Red: `Fit_saint_philippe_board_sign_town_map` (its context sits 2.7 m off any mesh, `action-off-mesh` in
  `tools/place/island-baseline.json`): `aim none` on all four sides at every pitch, `FAIL`.
- Green: `Fit_saint_philippe_atms_drop_b79`: offered from the west side at pitch -45, `PASS`.
- The hostel's first-night beds (`LF_FirstSpawnBed`) are spawn points with no action row, so they are not rows here; the
  card's "hostel bed" green case is the ATM (and the chess table, clinic till, cabinet and dispatch board).

Broken rows found by a run are cards in chapter #6025.

## First sweep (2026-12-02, areas `square`, `bank`, `clinic`; 15 suspect rows re-run after the NPC fix)

Rows still `FAIL` and filed: town map board (#6317), bank vault, money bag, staff door and fascia (#6318), church letter
altar (#6319), clinic bed, shortage notice and medic fleet board (#6320; all three are state-gated and now `SKIP`:
the bed and the fleet board need an on-duty medic, the notice hangs only while the clinic is short; the clinic area
re-ran 5 PASS, 0 FAIL, 4 SKIP). A character's row is matched by Talk, Quest or Roles, or by any action its entity or
prefab hosts (`aim` names a resident by prefab, not layer name; a mannequin wears a Basebody mesh and counts as a person).

## Second sweep (2026-12-02, the remaining seven areas, one session each, 15 min hold)

Counts as the proof printed them (before the proof fixes below), PASS / FAIL / SKIP:

| Area | Rows | PASS | FAIL | SKIP | Cards (chapter #6025) |
|---|---|---|---|---|---|
| `hostel` | 3 | 2 | 1 | 0 | fascia: sign-only skip |
| `shops` | 64 | 52 | 12 | 0 | #6339 fuel till, #6340 pharmacy counter, #6341 supermarket shopkeeper |
| `police-jail` | 63 | 12 | 8 | 43 | #6342 station armory, boards and plaque, #6343 cars board, #6344 range sign |
| `jobs` | 50 | 40 | 8 | 2 | #6348 hives, #6349 flag wall, #6350 post office sign, #6351 wheat unload, #6352 woodlot |
| `dock` | 20 | 17 | 2 | 1 | #6354 smokehouse |
| `transport` | 31 | 27 | 3 | 1 | #6355 airfield desk, #6356 car lot UAZ |
| `outlying` | 182 (3 runs of about 60, the 15 min cap) | 140 | 33 | 9 | #6372-#6380 |

Proof fixes from the sweep, so these rows read PASS or SKIP now: the five clothing-store mannequins and Pascal (a person
also passes on any action its entity or prefab hosts), and the five overhead fascia plates that failed (hostel, cafe, hardware,
supermarket, bank: sign-only, read by sight, #6318). Re-run in session: `cafe_till`, `bar_pascal`, `mannequin_denim`,
`mannequin_knit` all PASS. The town map board (#6317) is `SKIP` by prefab: `LF_TownBoard` has no mesh and its 12 card
contexts are 0.12 m spheres 0.2 to 0.6 m off the centre line, so the centre-screen pick never hits one and the harness has
no yaw verb to aim at each card.

Shops sweep (2026-12-02, #6339): the attended fuel till `Fit_saint_philippe_fuel_till` is `SKIP`. Its only row,
`LF_RobAction`, is `m_bDialogueOnly` and its `CanBeShownScript` is false: the till is robbed through the clerk's Talk row
with a weapon drawn, so `aim none` at the till is the design, not a hidden row.

## Adding a row to the skip list

A row that only works in a state goes in `STATE` with the reason. A row that works but looks broken to the proof (an
action hosted by a child entity, a context under a pitch the scan does not reach) is a proof bug: fix the proof, do not skip.

Decor is a skip too, with its reason: the north outpost's generator (#6379) is the vanilla `GeneratorPortable_USSR_01`
placed as dressing. Its `powerswitch` context carries no action, so the new `ctxs` verb lists nothing for it; the
outpost's real rows (board, quartermaster, buyer, guards) are separate entities and stay checked.

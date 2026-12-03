# Crime and outlaw rows (#6290, chapter #6025)

Proof run 2026-12-03 on a dedicated island server (`session up --mission island --profile lowspec`). Every row was offered
to a player standing beside it (`ctxs` + `reach` + `lookat` + `aim`); a few were then pressed with `use` as a player
presses them, and the robbery rows were driven by the existing `reserve-run` proof on a two-client session.

```
node agent-box/session.mjs island-actions --area outlaw    # 68 rows: 60 PASS, 0 FAIL, 8 SKIP (state)
node agent-box/session.mjs reserve-run                     # 2 clients: 15 of 17 beats, the run itself 9 of 9
```

`--area outlaw` is a place filter (`OUTLAW_PLACES`, `OUTLAW_ENTITY`, minus lamps and benches): the fence yard and chop
shop, both outposts, the hideouts (still barn, bunker, farm compound barn, hilltop mast), the six turf poles, the reserve
depot, the organisation registry and every robbery row (the fuel and crew tills, the shop crew safes, the bank vault,
the cash van).

**Result: no row failed, so no Crime, Outposts, Hideouts or Organizations code changed and no placement note went on a
slot card.**

| Group | Rows (layer entity, `Fit_` prefix dropped) | Offered | Pressed |
|---|---|---|---|
| Fence | `saint_philippe_fence_fence_yard_stall`, `..._fence_yard_fence`, `..._chop_bench`, `chopyard_yard_chop_shop` | 4 PASS (stall default, Vince Witness, `LF_ChopBench` x2) | `LF_ShopAction` on the stall: `ok` (opens the price list on the client; `fence-shop-proof` buys and sells). `LF_ChopFitAction` at the bench: answered, `LF_ChopFit_NotOwner` toast (no car on the bench, the check works) |
| Outposts | North camp: board, quartermaster, buyer, two guards, fire. South camp: radio, fire, truck, Marcel, two guards | 14 PASS | `LF_OutpostBoardReadAction`: `[LFDebug:Outposts] outpost board read by player 1: rows=3` |
| Outpost decor and event | `outpost_north_camp_outpost_generator`; north supply drop pallet and board | 3 SKIP: decor (#6379); a running supply drop | not pressed |
| Hideouts | Bunker (door, stash, board), farm compound barn (door, stash, lease board, strongbox, plate), hilltop mast (door, strongbox, stash), still barn (hideout door, press, stash, board) and its seven chain stations | 25 PASS | `LF_HideoutLeaseBoardReadAction`: `lease paper of farm_compound read by player 1`. `LF_HideoutStashOpenAction`: refused with `#LF-HideoutStash_NoOwner` (nobody holds the lease), as designed |
| Turf | The six `turf_pole` rows (Chotain, Entre-Deux, Laruns, Levie, Meaux, Montignac) | 6 PASS (`LF_TurfPole` context) | `LF_TurfPoleStatusAction` at Levie: `ok` (client-side status line); `turf-pole` covers the claim and take-down with two players |
| Organizations | Registry desk, registrar, war board, registry sign | 4 PASS | `LF_OrganizationDeskAction`: `ok` (opens the registry on the client). `LF_OrgWarBoardReadAction`: `board read: 2 notice(s)` |
| Org flag wall | `saint_philippe_org_flag_wall` | SKIP: needs an organisation leader (`LF_OrgFlagWall.Offers`) | not pressed |
| Robbery | `roadfuel_fuel_crew_till`, `saint_philippe_fuel_crew_till`, the general store and supermarket crew safes, reserve depot (substation, vault, depot sign) | 8 PASS | `LF_CrewRobStartAction` on the road fuel crew till with no crew: refused, toast `#LF-CrewRob_Refused_Crew`. The reserve run is `reserve-run` (below) |
| Robbery, state-gated | `saint_philippe_fuel_till` (clerk's Talk row with a weapon drawn, `fuel-robbery-proof`), `saint_philippe_bank_lf_bank_vault` (a robbery or breach, `island-bank-heist-proof`), the cash van `Van` and `Box` (a running event) | 4 SKIP | not pressed here |

## Reserve depot run (`reserve-run`, two clients, dedicated server)

All nine run beats passed on the real rows: rota bought, the substation cut in PREP, the crew at the outer door, the door
blown, the alarm, the vault drilled open, four cash boxes in the truck, the escape and the Courier story. The two money
beats at the still barn failed, **in the proof's stand-in chain, not in a player row**:

- `run/box-opened`: `addactors unbox` (the harness stand-in for dragging a box out of the truck's inventory) answered
  `out_of_reach`, so no box was set down and `use LF_ReserveCashBoxOpenAction` found no action.
- `run/box-laundered`: with no opened box, `use LF_LaunderStationAction` at `still_barn_launder` answered
  `cannot_perform` (nothing marked to wash). The station row itself is offered (PASS above).

Follow-up (not a player-facing bug): `addactors truckhere` leaves the stand-in truck out of `unbox`'s reach at the barn.
The proof beat needs its stand-in positions re-checked; I did not trace which side moved (the truck or the player) within the card's timebox.

## Proof change

`island-actions` gained `--area outlaw` (`OUTLAW_PLACES`, `OUTLAW_ENTITY`, `OUTLAW_NOT`, `isOutlaw`). `--list` prints the 68
rows with no game. Client-side rows (the shop list, the registry, the turf status line) answer `ok` to `use` and log
nothing on the server; their content is covered by the proofs named in the table.

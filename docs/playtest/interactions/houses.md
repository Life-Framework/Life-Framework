# Houses: sale signs, keys and doors on a dedicated server (#6282, chapter #6025)

Every house row placed in the `Homes_*.layer` files of Everon (`island-actions --area houses`: 57 sale signs and 5
resident plates, 62 layer entities in 3 layers), offered to a player who stands beside it, on a dedicated-server
island session (`session up --mission island --profile lowspec`, one joined client; the server is a separate
process, not a host). 2026-12-03, main at `2434a6ff`.

**Result: 61 PASS, 1 FAIL, 0 SKIP.** Two runs (rows 0-30 and 31-61). The FAIL is a placement fault that belongs to the
Saint-Philippe homes card (#6098), not to the owned code: no code in `Feature/Houses` or `Feature/Property` changed.

The proof only knew `Place_*.layer` files, so the houses were never walked. It now reads `Homes_<town>.layer` as the
`houses` area (place name `homes-<town>`; `agent-box/proofs/island-actions.mjs` `AREAS` and `discover`). The door rows
themselves are vanilla door entities with `LF_DoorUserAction` / `LF_HouseDoorClose`, not layer entities: they are not
rows here and are covered by `house-keys` (below). The invisible `Home_*` lock markers carry no user action.

## Offered and performed

`island-actions` reads what the interact key offers (`aim`); it does not press the row. The sign's three rows were
also **performed** through the harness `use` verb (same `CanBeShownScript` / `CanBePerformedScript` checks as the
key) by one client on the dedicated server, on `HomeSign_saint_philippe_sp_b01`, with the server log read afterwards:

| Row | Class | Performed | Evidence |
|---|---|---|---|
| Buy the house | `LF_HouseSaleBuyAction` | cash 20000 -> 7000, the sign reads `sold=1` | server `[LFDebug:Property] house saint-philippe.home.sp-b01 bought by ... for 13000`, `[LFDebug:Houses] house ... owner -> ...`, `house lock -> locked` (a new owner's house starts locked) |
| Lock / unlock house | `LF_HouseSignLockAction` | flips the lock | server `[LFDebug:Houses] house lock -> unlocked` |
| Cut a spare key | `LF_HouseSignSpareKeyAction` | bank 2000 -> 1950 (fee 50) | server `[LFDebug:Property] spare key 1 of 3 cut for house saint-philippe.home.sp-b01 (lock 0): fee 50` |

The server console of the run holds 0 `SCRIPT (E)` and 0 `VME` lines. The full loop for two clients (give the key,
a stranger refused, a late joiner refused, the lock and the key surviving a real restart: #5369, #5819) is the
`house-keys` proof (`node agent-box/session.mjs house-keys`, `agent-box/README.md`); it was not repeated here.

## Rows

PASS = the interact key offers an action hosted by that entity from a normal standing spot (every row was reached at
the proof's first candidate spot, `spot 0`). Each Montignac and Saint-Philippe sign hosts the context `LF_Sign`
(buy, lock, spare key). The resident plates carry `LF_Sign` too.

| Layer | Entities | Verdict |
|---|---|---|
| `Homes_montignac` | `HomeSign_montignac_sp_` b03 b04 b14 b25 b26 b36 b39 b43 b46 b48 b49 b52 b53 b57 b58 b59 b62 b65 b68 b70 b71 b77 b102 b111 b125 (25) | PASS |
| `Homes_saint-philippe` | `HomeSign_saint_philippe_sp_` b01 b10 b16 b18 b40 b44 b47 b60 b63 b68 b72 b74 b75 b81 b83 b87 b92 b101 b106 b110 b111 b112 b114 b119 (24) | PASS |
| `Homes_saint-philippe` | `HomeSign_saint_philippe_di_` b05 b10 b34 b46 b48 b53 and `..._dk_b45` (7) | PASS |
| `Homes_saint-philippe` | `HomeSign_saint_philippe_sp_b108` | **FAIL**, owned by #6098 (below) |
| `Homes_saint-philippe_resident` | `ResidentPlate_saint_philippe_sp_` b09 b15 b17 b50 b117 (5) | PASS |

### FAIL: `HomeSign_saint_philippe_sp_b108`

`Homes_saint-philippe.layer`, coords `4534.884 15.73 10842.585`. A player standing at the sign has ground at
y 13.1 (harness `state` after `stand`), so the sign floats about 2.6 m above the ground: its `LF_Sign` context sits at
17.73 and `reach` finds no spot (`no_spot tried=48 ground=0 height=29`), `aim none` on every side and pitch. Every
sibling sign sits about 0.4 m above its ground. The same result came on a second, separate run. It is placement, not
code, so the note went to the slot's card (#6098, "Saint-Philippe: every home row for sale"): rest the sign on the
ground with `tools\cli place settle HomeSign_saint_philippe_sp_b108 --layer Homes_saint-philippe.layer`, then
`node agent-box/session.mjs island-actions --entity HomeSign_saint_philippe_sp_b108`.

## Re-run

```
tools\cli session up --mission island --profile lowspec --hold 15 --wait
node agent-box/session.mjs island-actions --area houses --limit 31
node agent-box/session.mjs island-actions --area houses --offset 31
tools\cli session down
```

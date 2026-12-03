# Boards, payphones and the labour counter (#6288, chapter #6025)

Proof run 2026-12-03 on a dedicated island server (`session up --mission island`, lowspec), one client. Every row was
offered to a player standing beside it (`ctxs` + `reach` + `lookat` + `aim`); rows marked "performed" were then pressed
with `use` as a player presses them.

```
node agent-box/session.mjs island-actions --area boards      # 43 rows: 37 PASS, 0 FAIL, 6 SKIP
node agent-box/session.mjs level-set-proof                   # the labour counter, in the state that shows its rows
```

`--area boards` is a selection like `civic` (`BOARDS_PLACES`, `BOARDS_ENTITY`, `BOARDS_NOT` in
`agent-box/proofs/island-actions.mjs`): the eight town map boards, the job, mine, outpost, depot, price, wheat, lease and
supply boards, every payphone, and the labour office counter and sign. The police boards and the jail and prison phones stay
in `police.md`. The sweep also found why the town map boards were missing from every earlier `--list`: the board root has no
mesh and its 12 card contexts sit on the cork child (#6227), so `resolveChain` finds none and `discover` dropped it. It is now
kept as a row by its prefab (`LF_TownBoard.et`).

## Offered: 37 PASS, 0 FAIL, 6 SKIP

| Row | Offered | Performed |
|---|---|---|
| Town map boards (8): Saint-Philippe, Chotain, Entre-Deux, Laruns, Levie, Meaux, Montignac, Provins | PASS (`LF_TownCard9` from 2 m, pitch +6 where the cork stands high) | Saint-Philippe: PASS. `use LF_TownBoardCardAction` opened the card sheet (`[LFDebug:TownBoard] card sheet open: work`). Local effect, no RPC |
| Payphones (5 in town: `drop_b06`, `b97`, `b39`, dock `b14`, districts `b26`) and the roadside two (`roadfarm_a`, `roadfuel_fuel`) | PASS (`LF_Payphone` context) | `b06`: PASS. `LF_PhoneDialAction` placed the call on the server (`[LFDebug:Phone] call 1 MISSED (NOBODY_ON_DUTY)`, toast `#LF-Phone_NobodyOffer`, nobody on duty); `LF_PayphoneAction` (dial police) answered `#LF-Payphone_Cooldown` after the missed call. No coin taken |
| Labour office counter (`Fit_saint_philippe_labour_labour_counter`) | The perk rows (`LF_PerkPickAction`) show only to a player holding a pick (level 10 in a trade), so a fresh character sees none: that is the row's `CanBeShownScript`, not a hidden counter. Kept as `SKIP` in `island-actions` | PASS by `level-set-proof`: `levelset MINER 10`, stand at the counter from the customer side, `look` lists `LF_PerkPickAction`, `use` takes the perk (server `performed LF_PerkPickAction`). The counter was reachable in this run (#4684) |
| Labour office plate | SKIP (state, same STATE pattern as the counter) | read by sight |
| Price boards: market goods, market fish, dock fish counter, wholesale price and iron, export board | PASS (`LF_Sign`) | market goods: PASS. `LF_PriceBoardReadAction` opened the card (`[LFDebug:Boards] board 'prices' card open`, `[LFDebug:Market] price card open: goods=8`) |
| Job and notice boards: farm supply, timber, wheat field, barn lease, org war board, still barn hideout board, bunker, coalmans mine, north outpost | PASS | read by sight (`LF_SignReadAction`); the wheat field board was also read in the first sweep |
| Depot boards: Levie, Montignac, lighthouse depot and the four lighthouse drop boards | PASS | read by sight |
| Supply-drop boards (Fishermans Bay, Highstone, North outpost) | SKIP (hang only with a running supply event) | not pressed |
| Medic fleet board | SKIP (needs medic duty; `clinic.md`, #6320) | not pressed here |

## Verdict per row

All 37 checked rows PASS, offered and (where marked) performed on a dedicated server; the 6 skips carry their reason in
`STATE`. No row failed, so no code in `TownBoard`, `Comms` or `Jobs` changed and no placement note was filed. The only
change is the proof: the `boards` selection and the town board root in `discover`.

Observations, not failures:

- A fresh proof character gets "nobody on duty" at a payphone and a cooldown on the second dial: the call path runs, the
  line just has no one to answer. A staffed police or medic line needs an on-duty second client (`qa-m2.mjs comms`).
- The town board draws 9 cards on its face while the prefab has 12 card contexts; the unused slots hide their rows.

# Shops, tills and counters on a dedicated server (#6280, chapter #6025)

Every shop row of Saint-Philippe (`island-actions --area shops`, 69 layer entities in 18 places), offered to a player
who stands beside it, on a dedicated-server island session (`session up --mission island --profile lowspec`, one
joined client; the server is a separate process, not a host). 2026-12-03, main at `cee75913`.

**Result: 64 PASS, 0 FAIL, 5 SKIP.** Two runs (rows 0-39 and 40-68; the proof's session cap is about 15 min). The
three rows the third sweep (2026-12-02) left failing now pass: the pharmacy counter (#6340), the supermarket
shopkeeper (#6341, `Talk` from 4376.43, 12.67, 10672.6) and the market stall (its own `default` context is
picked from 4486.35, 14.75, 10718.5 at pitch -6). No row needed a fix, so no code in the owned folders changed.

## Offered and performed

`island-actions` reads what the interact key offers (`aim`); it does not press the row. The rows below were also
**performed** through the harness `use` verb (same `CanBeShownScript` / `CanBePerformedScript` checks as the key),
one client on the dedicated server, server log read afterwards:

| Row | Performed | Evidence |
|---|---|---|
| Clothing store till (`LF_StoreTillAction`) | takes a cap off the shelf, pays at the register | `clothing-till-proof`: PASS, cash 300 -> 280; server `[LFDebug:Store] ... paid 20 for 1 item(s); tags cleared` |
| Market trader (`LF_TraderSellAction`) | handed apples (`apples`), sells one | server `[LFDebug:Trader] sold ...Apple.et x1 of 1 for 5`; with nothing to carry the row answers `cannot_perform` (`#LF-Trader_NothingToSell`), by design |
| Pharmacy counter (`LF_ShopAction`) | opens the price list | `use` ok (client-local row, the way the F key runs it) |
| Supermarket till (`LF_ShopAction`) | opens the price list; the till also lists `LF_StoreTillAction` and `LF_RobAction` | `use` ok |
| Supermarket shopkeeper (`LF_DialogueTalkAction`) | talks | `use` ok |

The server console of the run holds 0 `SCRIPT (E)` and 0 `VME` lines. The other rows are offered, not pressed here;
their actions are covered by the area's own proofs (`store-proof`, `fence-shop-proof`, `gun-store-permit-proof`,
`mine-till-proof`, `crime-playtest-proof` for the fuel clerk).

## Rows

PASS = the interact key offers an action hosted by that entity from a normal standing spot (the proof's spot number
in brackets is which candidate spot worked; `pitch` is the look-down angle when the context is low). SKIP = offered
only in a state, with the reason. No row is owned by another card: nothing FAILs.

| Place | Entity | Verdict |
|---|---|---|
| bakery | `bakery_till` | PASS |
| bakery | `bakery_fascia` | PASS |
| bar | `bar_pascal` | PASS |
| barber | `barber_chair_1`, `barber_chair_2`, `barber_sign_fascia` | PASS |
| butcher | `butcher_till`, `butcher_fascia` | PASS |
| cafe | `cafe_till`, `street_bench` | PASS |
| cafe | `cafe_fascia` | SKIP: sign only, the plate is about 4 m up and read by sight (#6318) |
| clothing | `counter_shop_01` (pitch -45), `cashier_shop_01`, `clothing_fascia`, clerk | PASS |
| clothing | mannequins denim, raincoat, knit (pitch -45), suit, backpack | PASS |
| farm-supply | `farm_supply_board`, `farm_supply_clerk`, `farm_supply_till`, `implement_rack` | PASS |
| fuel | `fuel_crew_till`, `fuel_clerk`, `fuel_kiosk_shop`, `pump_a`, `pump_b` | PASS |
| fuel | `fuel_till` | SKIP: robbed through the clerk's Talk row with a weapon drawn; its own row is never shown (#6339) |
| furniture | `furniture_clerk`, `furniture_counter`, `furniture_fascia` | PASS |
| general-store | `lf_sign_fascia`, `general_store_till`, `miners_till`, `radio`, `box_safe`, `crew_safe` | PASS |
| gun-counter | `lf_sign_fascia`, `lf_gun_counter`, `gun_counter_clerk` | PASS |
| hardware | `hardware_shop_till`, `hardware_miners_till`, `hardware_clerk`, `hardware_tool_station` | PASS |
| hardware | `hardware_lf_sign_fascia` | SKIP: sign only (#6318) |
| market | `market_stall`, `market_trader`, `market_price_board`, `market_vendor`, `fish_price_board`, `market_lamp`, `fish_lamp` | PASS |
| merchant-timber | `timber_buyer`, `timber_clerk`, `timber_lamp`, `timber_board` | PASS |
| newsagent | `newsagent_till` | PASS |
| pharmacy | `pharmacy_fascia`, `pharmacy_counter`, `pharmacy_till` | PASS |
| seed-feed | `seed_feed_sign`, `seed_feed_till` | PASS |
| supermarket | `supermarket_till`, `box_safe`, `crew_safe`, `village_supermarket_shopkeeper` | PASS |
| supermarket | `lf_sign_fascia` | SKIP: sign only (#6318) |

(All entity names carry the `Fit_saint_philippe_<place>_` prefix; the two safe rows per shop are the robbery
prop's rows, which the same proof counts under the shop.)

## Re-run

```
tools\cli session up --mission island --profile lowspec --hold 20 --wait
node agent-box/session.mjs island-actions --area shops --limit 40
node agent-box/session.mjs island-actions --area shops --offset 40
node agent-box/session.mjs clothing-till-proof
tools\cli session down
```

# Trader — Design Requirements

> Context file for the sell-side of the economy. Written against
> `docs/design.md` (in-world first).

## Intent

The player sells goods **to a merchant who exists in the world** — the
black-market dealer in a back room, the universal trader at the market stall.
The player hands the goods over and is paid. Same physical-store philosophy as
`Shop`: the merchant is a place, not a menu.

## Interaction pattern (in-world)

Today: a trader-owned inventory storage — dropping an item into the storage
deletes it and pays the seller **cash** (`LF_TraderManagerComponent` +
`LF_InventoryStorageManagerComponent`; verified 2026-08-30 — the payout is
`LF_MoneyUtils.AddCash`, never the bank). That is a physical-ish rung 1 action
(the storage is a real object).

Target: a **trader NPC / merchant station** the player walks to and interacts
with. Offer the goods, see the quote, confirm — the transaction happens at the
counter. Payment is physical cash (the only payout), never minted and never
banked.

- Universal trader — legal goods, market price.
- Black market — restricted goods (weapons, contraband), civilians rejected,
  higher risk/reward.

## V1 (shippable)

1. Fix the sell path's correctness: the null `GetOwner()` deref, the null
   `m_aTradableItems` foreach crash, delete-then-pay not atomic, quantity stacks
   selling as one item. **The sell path must credit the seller exactly the
   quoted value in cash and only after the goods are actually gone.** (The
   payout-already-pays-cash contract is covered by `LF_Test_MoneyCash`.)
2. A merchant station (sign + storage + payout) as the reference sell point.

## Iteration path

- **V2** — merchant NPC with a quote interaction (offer → confirm → paid).
- **V3** — per-item quoted prices that respond to stock/supply; black-market
  risk (police patrols near the dealer).
- **V4** — bartering, haggling, bulk discounts.

## Current state

- `LF_TraderManagerComponent` + `LF_InventoryStorageManagerComponent`
  (`Components/InventorySystem/`) — sell-into-storage pays cash.
- ❌ Broken: null `GetOwner()` crash, null `m_aTradableItems` foreach crash,
  delete-then-pay not atomic, stacks sell as one item, wrong "not tradable"
  return code, black-market check likely fails open.
- Sale resolves on the server (#2407): the client drag sends an RPC, `LF_TraderSale.Sell` validates (reach, carried, price list, black market), pays, then deletes.
- A trader crate refuses any insert on the server (#2506, `LF_TraderCrateGuard`): a vicinity move or direct storage insert that skips the sale fails and the item stays with its owner.
- `LF_TraderSellAction` rows (`LF_TraderSellRows.c`): `Sell 1 <good>: $X` per carried good and `Sell all goods`, priced by a server quote. On a carried sack or crate the row reads `Sell the whole crate: $X` and sells the whole load (`LF_TraderSale.RowUnits` / `SellRow`; the price is the pieces', #5397). They replaced `LF_OpenTraderAction` (the inventory window) on `UniversalTrader.et`; the DebugWorld layer traders still carry the old action.
- Prefabs: `Prefabs/Trader/UniversalTrader.et`. The black market is no longer a trader prefab: it is the `black_market` catalogue outlet (#1762).

## Dependencies

- `Money` (cash payout), `Banking`/`ATM` (only if a merchant offers a banked
  float later).
- `Shop` (same physical-commerce philosophy; vehicle *purchases* are Shop's).
- `Quantity` (stack-aware sell amounts).
- `Crime` / `Police` (black-market risk and the wanted consequences).
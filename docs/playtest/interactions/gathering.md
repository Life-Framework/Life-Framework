# Gathering jobs on a dedicated server (#6283, chapter #6025)

Every pick, chop, mine, cast and plant row of Everon (`island-actions --area gathering`, 61 layer entities in 12
places), offered to a player who stands beside it, on a dedicated-server island session
(`session up --mission island --profile lowspec`, one joined client; the server is a separate process, not a host).
2026-12-03, main at `feef242a`.

**Result: 54 PASS, 0 FAIL, 4 SKIP** in one run (the 3 hives and the wheat unload are state-gated). No row failed, so
no code in the owned folders changed and no card was filed. Lamps, floodlights, lanterns, benches and bus stops in
these places are left to the area sweeps (`GATHERING_NOT`).

The selection is new: `--area gathering` is a cross-cutting place filter in `agent-box/proofs/island-actions.mjs`
(`GATHERING_PLACES`), like `--area vehicles`: `saint-philippe_` farm, orchard, wheatfield, woodlot, merchant-timber;
`coalmans-brow_mine`, `eastrise_mine`, `highstone_mine`; `everon-sawmill_yard`; the two fishing quays; the Fisherman's
Bay cove. Fishing itself has no placed rod row: a player casts anywhere at water with a rod (see Performed).

```
node agent-box/session.mjs island-actions --area gathering --list     # the rows, no game needed
node agent-box/session.mjs island-actions --area gathering --verbose  # about 5 min on a session
```

## Offered and performed

`island-actions` reads what the interact key offers (`aim`). The rows below were also **performed** on the same
dedicated session (harness `use`: the same `CanBeShownScript` / `CanBePerformedScript` checks as the key), the server
console read afterwards: 0 `SCRIPT (E)`, 0 `VME`.

| Row | Performed | Evidence |
|---|---|---|
| Orchard apples and plums (`LF_GatherAction`, apple 1-4, plum 1) | five picks, one fruit each | `flow island-gathering-performed` g1 PASS (`expect item Apple`); server `[LFDebug:Gathering] ... stock 8/10`, `gathered ...Apple.et x1`, `...Plum.et x1` |
| Orchard juicer (`LF_ProcessAction`) | presses a bottle | g2 PASS (`expect item AppleJuice`); `[LFDebug:Processing] processed ...AppleJuice.et x1` |
| Farm seed crate, plots 1-3 (`LF_GatherAction`, `LF_FarmPlotAction`) | seeds, plant, early harvest refused, ripe on the server clock, harvest, sell | `island-farm-proof` PASS 7 of 7 (9 cabbages, +$34 at the market stall trader) |
| Mine rock, East Rise (`LF_SackFillAction`) | 10 coal lumps fill one coal sack | server `[LFDebug:HaulSack] filled ...LF_CoalSack.et with ...CoalLump.et x10 (10 held, 0 from the ground; fills 1)` (the client first refuses `SHORT` with no lumps: by design). Highstone and Coalman's Brow carry the same prefab and row |
| Woodlot saw (`LF_ProcessAction`) | log to boards, picked up inside the 3 m reach | `saw-sides-proof --sides e` PASS 1 of 1; `[LFDebug:Processing] processed ...HardwoodBoard.et x2` |
| Fishing (rod, bait, cast, strike, sell) | pond cast, one fish, sold at the dock buyer | `island-fishing-proof --spot pond` PASS 7 of 7 (`cast 1 onto POND water`, `bites`, +$11) |

Not pressed in this run: the Fisherman's Bay cast (`--spot cove`), plum 2-3, the Highstone and Coalman's Brow rocks and the timber
yard buyer (offered only). A listen host was not run: the card is the
dedicated server with a joined client.

## Rows

PASS = the interact key offers an action hosted by that entity from a normal standing spot (spot 0 of the proof's
candidates in every case). SKIP = offered only in a state. No row is owned by another card: nothing FAILs.

| Place | Entity | Verdict |
|---|---|---|
| farm | `farm_plot_1`, `farm_plot_2`, `farm_plot_3` (`LF_FarmPlot`) | PASS |
| farm | `farm_seed_crate` (`LF_SeedCrate`), `farm_sign`, `farm_honey_kitchen` | PASS |
| farm | `farm_hive_1`, `farm_hive_2`, `farm_hive_3` | SKIP: needs honeycomb in the hive (`LF_HiveTakeAction.CanBeShownScript`, #6348) |
| orchard | `orchard_apple_1` to `apple_4`, `orchard_plum_1` to `plum_3` (`Gather`) | PASS |
| orchard | `orchard_juicer`, `orchard_ferment_barrel` (`LF_ChainStation`), `orchard_sign` | PASS |
| wheatfield | `wheat_field_board`, `wheat_field_sign` | PASS |
| wheatfield | `wheat_field_unload` | SKIP: needs a driver with a loaded reaper in the unload box (`LF_GranaryUnloadAction`, #6351) |
| woodlot | `woodlot_saw`, `woodlot_buyer`, `woodlot_wholesale`, `woodlot_seasoning_stack`, `woodlot_sign` | PASS |
| woodlot | `woodlot_truck` (`hood_repair`) | PASS |
| merchant-timber | `timber_buyer`, `timber_clerk` (Witness), `timber_board` | PASS |
| coalmans-brow mine | `mine_ore_1` to `ore_6` (`LF_SackFill`), `mine_furnace`, `mine_supply_till`, `mine_sign`, `mine_board` | PASS |
| eastrise mine | `mine_ore_2`, `ore_3`, `ore_5`, `ore_6` (`LF_SackFill`), `mine_sign` | PASS |
| highstone mine | `mine_ore_1` to `ore_6` (`LF_SackFill`), `mine_supply_till`, `mine_sign` | PASS |
| everon-sawmill | `source_sawmill_saw_1`, `saw_2`, `sawmill_sign`, `Mapper_..._M1` | PASS |
| fishing quays | `dock_fishing_quay_sign`, `dock_quay_fishing_sign` | PASS |
| Fisherman's Bay cove | `fishermansbay_cove_sign` | PASS |

East Rise has four ore rocks on the island layer (2, 3, 5, 6); the layer holds no `ore_1` or `ore_4` there, so the
coal face has four fill points, not six. Not a defect found by this run; recorded so the count is not mistaken for a
missing row.

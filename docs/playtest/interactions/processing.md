# Processing and chains: juicer, smelter, still barn, smokehouse, racks (#6284, chapter #6025)

Proof run 2026-12-03 on a dedicated island server (`session up --mission island`, lowspec), one client. Every row was
offered to a player standing beside it (`ctxs` + `reach` + `lookat` + `aim`); the rows marked "performed" were then run
with `use` after `itemgive`, as a player presses them.

```
node agent-box/session.mjs island-actions --area processing          # 43 rows, offered
node agent-box/session.mjs iron-chain-proof                          # smelter, mine furnace inputs (existing)
node agent-box/session.mjs saw-sides-proof                           # woodlot saw from four sides (existing)
node agent-box/session.mjs island-part3 wash                         # still-barn launder station (existing)
```

`--area processing` is a selection like `vehicles` (`PROCESSING_PLACES` and `PROCESSING_ENTITY` in
`agent-box/proofs/island-actions.mjs`): the still barn, east smelter, Everon sawmill yard, dock smokehouse, scrapyard
recycler and leaf clearings by place, plus the juicer, mine furnace, woodlot saw and honey kitchen by entity.

## Offered: 43 PASS, 0 FAIL, 0 SKIP

| Station | Rows | Offered | Performed |
|---|---|---|---|
| Orchard apple juicer (`Fit_saint_philippe_orchard_orchard_juicer`) | 1 (+ lamp) | PASS | PASS: 8 apples, row pressed, 1 juice, 5 apples left, `[LFDebug:Processing] processed AppleJuice x1` |
| Farm honey kitchen | 1 | PASS | PASS: 2 honeycombs, row pressed, `processed LF_HoneyJar x1` |
| Woodlot saw, sawmill yard saws 1 and 2 | 3 | PASS | woodlot saw: PASS by `saw-sides-proof` (#5075) |
| East smelter furnace, Coalman's Brow mine furnace | 2 | PASS | smelter: PASS by `iron-chain-proof` (#3244); mine furnace is the same prefab family, not pressed here |
| Still barn: mash 1-3, still, aging, pack, launder, press, door, stash, board | 11 | PASS | launder: PASS by `island-part3 wash`; the rest are `LF_ChainStation` rows with the same action as the barrel proof (`chain-proof`) |
| Leaf clearing drying racks 1 and 2, watchers | 4 | PASS | not pressed here (`smoke-run` covers rack 1) |
| Dock smokehouse smoker and fire | 2 | PASS | **FAIL**, see below |
| Scrapyard recycler bench, dump piles, dealer | 9 | PASS | not pressed here |
| Signs, lamps, floods, mapper, truck (sign-only or switch rows) | 11 | PASS | n/a |

Sign, lamp and flood rows are read or switched by sight and have nothing to perform.

## Open: the smokehouse smoker is offered but refuses every press

Standing beside `Fit_saint_philippe_dock_smokehouse_smoker` with one mackerel and one firewood bundle in the pack
(`itemgive`), `use LF_ProcessAction <smoker>` (and the 2nd and 3rd of its six fish rows) answers `cannot_perform` with
reason `#LF-Process_NoItems` (the default text set in `LF_ProcessAction.Init`) and logs no `rejected process` line, so
`CanBePerformedScript` returned false at a branch that sets no reason (`ApplyMachineFromCatalog` or
`IsRecipeConfigured`; the `smokehouse-*` machines in `LF_Smokehouse_Everon1989.conf` have valid prefab GUIDs). The juicer
and honey kitchen, which go through the same action class, perform. Not fixed in this card (timebox); filed as the
follow-up card below. Per `#5529`, the drying racks and still press carry no station key.

## Verdict per row

All rows PASS (offered). Performed: juicer PASS, honey kitchen PASS, saw PASS (#5075), smelter PASS (#3244), launder PASS
(#5474). Smokehouse smoker: owned by the follow-up card "Smokehouse rows refuse a loaded player (`#LF-Process_NoItems`)".

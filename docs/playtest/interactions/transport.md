# Transport and deliveries: market, parcel, postal, taxi, bus, payphones, garage, airfield (#6291, chapter #6025)

Proof run 2026-12-03 on a dedicated island server (`session up --mission island`, lowspec, one client). Every row below
was offered to a player who stands beside it and aims by `ctxs` + `reach` + `lookat` + `aim`, and the core rows were then
pressed with the harness `use` verb (the same `CanBeShownScript` / `CanBePerformedScript` checks as the F key).

```
node agent-box/session.mjs island-actions --area transport      # 33 rows: airfield, garage, car lot, bus stops, payphones
node agent-box/session.mjs island-actions --area deliveries     # 31 rows: market, courier depot and drops, postal, five taxi ranks
```

`--area deliveries` is a place filter, not an area: `DELIVERY_PLACES` in `agent-box/proofs/island-actions.mjs` (market,
parcel, parcel-drops, postal-drops, the Saint-Philippe taxi and the Chotain, Levie, Meaux and Montignac taxi ranks). The
car lot, garage and airfield hangar rows are also in `vehicles.md`.

## Result: 64 rows, 64 PASS, 0 FAIL, 0 SKIP

| Group | Rows | Offered |
|---|---|---|
| Market square (stall, trader, vendor, two price boards, two lamps) | 7 | PASS |
| Courier depot and sign, five parcel drops, two postal points | 9 | PASS |
| Taxi ranks: pad, stand sign and cab at Saint-Philippe, Chotain, Levie, Meaux, Montignac | 15 | PASS (4 pads by the sweep, see below) |
| Bus stops (nine, one at the dock) | 9 | PASS, `LF_BusStop` offered from spot 0 |
| Payphones (five) | 5 | PASS, `LF_Payphone` |
| Garage (till, mechanic, livery bay, two signs), car lot (seven rows), airfield (apron, flight desk, instructor, hangar dealer) | 19 | PASS |

## Performed

| Row | What it did | Evidence |
|---|---|---|
| Market trader (`LF_TraderSellAction`) | handed 8 apples (`apples`), sold one | cash 440 -> 445, toast `#EL-Item_Sold`; server `[LFDebug:Trader] sold ...Apple.et x1 of 1 for 5` and `[LFDebug:Market] ... price 5 -> 5 (hundredths 500 -> 490)` |
| Taxi sign-up (`LF_JobSignUpAction`, depot row 2) | refused at DELIVERY level 1 (the gate is level 6, by design: `cannot_perform`); `levelset DELIVERY 6`, then ok | server `signed up ... -> TAXI (level 6)` |
| Taxi "Start a run" at the Montignac village rank (`LF_JobStartRunAction`) | ok | server `run started ... job TAXI` |
| Parcel sign-up and "Pick up parcel" at the depot | ok; the deposit of 25 came off cash (400 -> 375) | `[LFDebug:Jobs]` sign-up and run lines |
| Parcel hand-in (`LF_JobDropoffAction`, drop b34) | refused while too fast (7 s of 20 s: the anti-teleport floor); ok after the wait | server `run paid 40`, `deposit 25 returned`, cash 375 -> 440, toast `#EL-Job_Paid` |
| Run abandon (`LF_JobAbandonAction`, depot) | ends the taxi run so a parcel run can start | ok |
| Bus stop (`LF_BusStopAction`) at b45 | bought the ticket to the dock stop | server `[LFDebug:Travel] bus ticket: ... paid 17 from bus.saint-philippe.b45 to bus.saint-philippe-dock.b03 (393 m), leaves in 21 s`; walking off cancelled it (`#LF-BusStop_CancelMoved`) |

At stop b12 `look` lists two `LF_BusStopAction` rows (the timetable's destinations). The server console of the run holds
0 `SCRIPT (E)` lines.

## Known notes and owners

- **Taxi pads (Saint-Philippe, Levie, Meaux, Montignac) are offered only by the proof's last-resort sweep** (1 m off,
  looking down 45 degrees). The normal reach aims at the pad's point and lists the stand sign's "Read" row, because the
  sign's context (radius 0.8) sits about 0.9 m from the pad's (radius 4) at Montignac. The row works when pressed;
  it is placement. Filed on the slot cards: Montignac #6151 (with the numbers), Meaux #6169, Levie #6187,
  Saint-Philippe #6048. Chotain's pad is offered from its first reach spot.
- The taxi row asks for DELIVERY level 6; a fresh player's sign-up at the depot answers `cannot_perform` with the job-level words, as designed.
- A drop-off inside the server's minimum travel time is refused with `#LF-Job_TooFast`, also by design.
- Not run: the host (listen) case, a second client, and the taxi's passenger drop-off (a fare needs a seated passenger).

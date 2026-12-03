# Vehicles: lot, garage, lock, store, impound (#6281, chapter #6025)

Proof run 2026-12-03 on a dedicated island server (`session up --mission island`, lowspec), one client for the offer
sweep and the impound round trip, two clients for the lock and get-in proofs. Every row below was offered to a player who
stands beside it and aims by `ctxs` + `reach` + `lookat` + `aim`, and the core actions were then performed.

```
node agent-box/session.mjs island-actions --area vehicles          # 25 rows, offered
node agent-box/session.mjs lot-sheet-proof                          # the lot and yard sheets open, list and close
node agent-box/session.mjs island-impound-proof --phase buy         # buy at the lot, then `restart`,
node agent-box/session.mjs island-impound-proof --phase collect     # then the desk releases it and it drives
node agent-box/session.mjs vehicle-rows-press-proof                 # unlock at the door, push back over (2 clients)
node agent-box/session.mjs island-no-free-cars-proof --phase before # a second player is refused every locked car
```

`--area vehicles` is a place filter, not an area: `VEHICLE_PLACES` in `agent-box/proofs/island-actions.mjs` (car lot,
town garage, truck yard, airfield apron and hangar, chop yard).

## Result: 25 offered rows, 25 PASS, 0 FAIL, 0 SKIP

| Row (layer entity) | What it does | Offered | Performed by |
|---|---|---|---|
| `Fit_saint_philippe_carlot_vehicle_lot` | Car lot counter: price sheet, Buy | PASS | `lot-sheet-proof` (6 car rows, none say truck licence); `island-no-free-cars-proof` A buys; `island-impound-proof` buys |
| `Fit_saint_philippe_carlot_garage` | Garage: Store and Take out | PASS | `vehicle-rows-press-proof` step 0 (A takes an S105 out of the garage, it comes out locked) |
| `Fit_saint_philippe_carlot_impound_desk` | Impound desk: collect an impounded car | PASS | `island-impound-proof` collect: cash 450 to 200, car released on the pad, `#LF-Impound_Collected` toast, the owner drives it 103 m |
| `Fit_saint_philippe_carlot_car_lot_mechanic` | Lot mechanic (talk) | PASS | offered only |
| `Fit_saint_philippe_carlot_lot_display_uaz469`, `..._uaz452` | Display cars: lock, get-in, vanilla hood and hazard rows | PASS | `island-no-free-cars-proof`: B is refused the get-in and a forced seat is undone by the server |
| `Fit_saint_philippe_carlot_vehicle_lot_sign` | Lot sign (read) | PASS | offered only |
| `Fit_saint_philippe_districts_garage_shop_till` | Garage shop till | PASS | offered only |
| `Fit_saint_philippe_districts_garage_mechanic` | Garage mechanic (talk) | PASS | offered only |
| `Fit_saint_philippe_districts_garage_livery_bay` | Livery bay | PASS | offered only |
| `Fit_saint_philippe_districts_garage_lf_sign_fascia`, `..._respray_sign` | Garage signs (read) | PASS | offered only |
| `Fit_ne_compound_truckyard_lot` | Truck yard counter: price sheet, Buy | PASS | `lot-sheet-proof` (2 truck rows, both say "needs truck license" without one) |
| `Fit_ne_compound_truckyard_display_*` (4) | Display trucks | PASS | offered only (vanilla `hood_repair`) |
| `Fit_ne_compound_truckyard_examiner` | Truck licence examiner | PASS | offered only |
| `Fit_ne_compound_truckyard_sign_hut`, `..._sign_gate` | Yard signs (read) | PASS | offered only |
| `Fit_airfield_apron_airfield_apron_hangar_pad` | Hangar pad | PASS | offered only |
| `Fit_airfield_hangar_airfield_hangar_dealer` | Hangar dealer (talk) | PASS | offered only |
| `Fit_chopyard_yard_chop_shop` | Chop bench | PASS | offered only |
| `Fit_chopyard_yard_chop_lamp_bench`, `..._lamp_barrel` | Lamp switches | PASS | offered only |

Vehicle rows that live on a car, not a placed entity, were pressed by `vehicle-rows-press-proof` (A owns an S105 from the
garage, PASS; A presses Unlock at the driver door `door_l01`, PASS; A presses "Push it back over" on the overturned car,
PASS; B's Hotwire at the wheel is SKIP, the harness reads no context from a seat) and by `island-no-free-cars-proof`
(B is refused the get-in at a display car, a police car and a parked car; a forced seat is undone by the server guard;
A unlocks their own car with the key and drives it; repeated for both clients, all PASS). Its `failures=11` summary count
is the expected `cannot_perform` / `not_in_vehicle` lines of those refusals.

## Known failures and owners

No row failed, so no code in the owned files changed. Two open bugs touch these rows and keep their own cards:

- **#5384** the hangar helicopter is still accepted by the town garage Store row and the car impound. Open; not a
  placement or reach fault, so it stays with that issue.
- **#5471** the collected car stops 12 m out at a phone booth door. The proof reads the release as PASS (the car is on its
  pad at 4405.8, 10642.4 and drives); the pad is a slot-card placement matter for the car lot.

## Not covered

The host (listen) case was not run: the card's proof is a dedicated server with joined clients. The truck yard's Buy was
not pressed (the sheet opens and lists; the car lot's Buy is performed three times above), and the garage Store row
was not pressed with a car parked on the pad (the proofs above take out of the garage; Store is the #5384 row).

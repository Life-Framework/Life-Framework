# Island interactions: police and law (#6286, chapter #6025)

`node agent-box/session.mjs island-actions --area police` on a dedicated-server island session (`up --mission island
--profile lowspec`, one client, 2026-12-03): **PASS (48 rows): 28 PASS, 0 FAIL, 20 SKIP.** The selection is
`POLICE_PLACES` in the proof: the station (`saint-philippe_police`), the motor pool (`police-cars`), the town jail
(`jail`) and the Correctional Center (`prison_gate`, `cells`, `visit`, `work`, `bay`). The range is `police-jail` only
and the prison-break pull-offs hold getaway markers and cars (state skips), so neither is in it.

No row failed, so no Police, Law or Jail code changed and no placement note was filed on a slot card.

A SKIP is a row its own `CanBeShownScript` gates on a state the one-client proof does not set up (`aim none` there
means "no state", not a hidden row). Each is either pressed for real by a two-player proof run in the same session
family (column "Pressed"), or listed as not pressed.

## Station (`saint-philippe_police`)

| Row (layer entity) | Verdict | Pressed |
|---|---|---|
| `police_kit_wanted_board` | PASS | read by `crime-playtest-proof`/`police-proof` |
| `police_kit_dispatch_board` | PASS | |
| `police_kit_duty_clock_hall`, `_room` | PASS | |
| `police_kit_desk_officer` (Witness) | PASS | |
| `police_kit_decor_6` (dispatch phone) | PASS | |
| `police_kit_armory_store` | PASS | |
| `police_kit_evidence_locker` | PASS | |
| `police_kit_handcuffs` | PASS | |
| `police_kit_sign_front` | PASS | |
| `police_kit_law_book_lectern` | PASS | |
| `police_kit_rank_board` | PASS | moved off the villa light switch in #6342 |
| `police_kit_commendation_plaque` | PASS | |
| `police_kit_armory` | SKIP: needs on-duty police | duty reached in `island-cop-proof` 1a-1c (the kit is issued) |
| `police_kit_case_board` | SKIP: needs on-duty police | not pressed |
| `police_kit_booking_desk` | SKIP: needs a cuffed suspect | `booking-desk-proof`: "Book suspect" offered to the on-duty officer (1c, 2c), sheet opens, fine paid (1f), jail-only sheet offers the cell (2d), suspect is in the cell with the sentence counting down (2e) |
| the duty desk's own rows (Clock in and out, Apply; the desk is not a separate layer row, the two clocks above host it) | PASS | `island-cop-proof` 1a sign-up, 1b clock in, 6 clock out and paid |

## Motor pool (`saint-philippe_police-cars`)

| Row | Verdict | Pressed |
|---|---|---|
| `police_cars_board` | SKIP: needs on-duty police | the on-duty officer unlocks a police car (`island-cop-proof` 2a); a civilian is refused (2b) |

## Town jail (`saint-philippe_jail`)

| Row | Verdict | Pressed |
|---|---|---|
| `jail_cell_door`, `jail_outer_door`, `jail_outer_wing`, `jail_outer_wing_2` | SKIP: needs a prisoner state | `island-jail-breach-proof` PASS (14 steps): the cell names its door and outer door, the outer door refuses a charge while no break runs, blows in the escape phase, the cells are refused while it stands, then blow and the sentence is kept |
| `jail_bail_phone` | SKIP: needs a cuffed suspect | not pressed |
| `jail_cell_phone` | SKIP: needs a prisoner state | not pressed |
| `jail_laundry_tub`, `jail_kitchen_sink`, `jail_yard_broom` | SKIP: needs a prisoner state | not pressed on the island (`jail-work-proof` drives the DebugWorld copies) |

## Correctional Center (`prison_gate`, `prison_cells`)

All fifteen rows are public fronts and PASS: the property clerk, the warden and his handcuffs, the compound door and
its two wings (`SCR_DoorUserAction`), the getaway markers and cars west and south, and the five cell inmates.

## Correctional Center (`prison_visit`, `prison_work`)

| Row | Verdict | Pressed |
|---|---|---|
| `visit_phone`, `visit_door_sign` | SKIP: needs a prisoner state | not pressed |
| `prison_work_laundry_station`, `_kitchen_station`, `_workshop_station`, `_hatch`, `_hatch_sign` | SKIP: needs a prisoner state | not pressed |

## Pressed as a player (island session, two clients, lowspec)

- `island-cop-proof`: PASS (13 steps). A signs up at the Saint-Philippe duty desk and clocks in (`faction=POLICE duty=1`),
  unlocks a police UAZ, B robs the fuel till and is wanted, hands up, cuff, search, detain for escort, A clocks out and
  is paid (cash 0 to 115).
- `booking-desk-proof`: PASS (24 steps, 0 failures). The on-duty officer is offered "Book suspect"; the charge sheet
  opens; the fine path (pay, cuffs off, wanted cleared, permit seized, treasury sink) and the jail-only path (the cell,
  the sentence counts down) both work for a joined client.
- `island-jail-breach-proof`: PASS (14 steps) as above.

## Not pressed: next card

The prisoner-only rows (the jail's laundry, sink, broom, cell and bail phones, the Correctional Center's visit phone and
five work stations) need `island-actions` to run as a jailed player: a `--as-prisoner` mode (book client 1 with
`bookcharge`, then walk the rows with the state skip lifted) is a proof change, no game code. The case board and the
armory cabinet need the same with an on-duty officer (clock in first, then the rows). Both are open for the next card in
chapter #6025.

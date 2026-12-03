# Island interactions: police and law (#6286, chapter #6025)

`node agent-box/session.mjs island-actions --area police` on a dedicated-server island session (`up --mission island
--profile lowspec --clients 2`, 2026-12-03): **PASS (49 rows): 32 PASS, 0 FAIL, 17 SKIP** with no state, and the 17 SKIPs
pressed in their state by the `--as` modes below (**20 of 21 PASS, 1 FAIL**). The selection is
`POLICE_PLACES` in the proof: the station (`saint-philippe_police`), the motor pool (`police-cars`), the town jail
(`jail`) and the Correctional Center (`prison_gate`, `cells`, `visit`, `work`, `bay`). The range is `police-jail` only
and the prison-break pull-offs hold getaway markers and cars (state skips), so neither is in it.

No row failed, so no Police, Law or Jail code changed and no placement note was filed on a slot card.

## State modes (`--as`)

`island-actions --area police --as <state>` aims at the rows a state gates, in that state, and runs only those rows. Each
row must offer its own gated action (`MUST_OFFER` in the proof), so a case board whose read-sign row every civilian sees
does not pass for an officer who cannot pin to it.

| Mode | The proof character | Rows | Result |
|---|---|---|---|
| `--as police` | client 1 signs up at the duty desk (the flagship owner config approves on submit) and clocks in | 4 | **4 PASS**: `police_cars_board` (`LF_PoliceCarPoolDrawAction`), `police_kit_armory` (`LF_ArmoryDrawAction`), `police_kit_case_board` (`LF_CaseBoardPinAction`), `police_kit_booking_desk` (`LF_BookingDeskBookAction`) |
| `--as prisoner` | client 1 serves a 540 s sentence in the town jail cell (`prisonbreak jail`, no arrest) | 4 | **3 PASS, 1 FAIL**: `jail_laundry_tub`, `jail_kitchen_sink` (`LF_JailWorkAction`), `jail_cell_phone` (`LF_JailCallCrewAction`) PASS; `jail_yard_broom` FAIL, see below |
| `--as inmate` | client 1 serves 1200 s: the sentence books the transfer, client 2 (the officer, on duty) signs the transfer log and `prisonbreak transfer` takes the run to the gate (a jailed body walked there by `stand` is pulled back to the cell) | 8 | **8 PASS**: `visit_phone` (`LF_PrisonPhoneAction`, client 2 is the friend it calls), `visit_door_sign`, the laundry, kitchen and workshop stations (`LF_PrisonWorkAction`), `hatch` (`LF_CommissaryHatchAction`), `hatch_sign`, `prison_bay_sign` |

**FAIL: `jail_yard_broom`** (#6657). From the cell spawn the broom is in the `look` list, but every ray at it (its context,
its mesh, 0.5 m either side, pitch -45 to +40) picks the cell door (`SCR_DoorUserAction` or `LF_BreachRepairAction`); one
earlier run passed it by a lucky facing, four later runs failed. A harness `stand` does not move a jailed body, so another spot
could not be tried. Filed as an issue: the fix is a placement or context offset on a town-jail slot card.

The town jail's two cell doors, its outer door, outer wing 2 and the bail phone are public rows (a vanilla door action, and
`LF_JailBailAction` shown to anyone): they are aimed at as a free player now and PASS (the door, the doors' break charges and
the sentence are pressed by `island-jail-breach-proof`). `jail_outer_wing` is the second leaf of the outer pair, 0.28 m from
`outer_wing_2`; the pick on either goes to the same leaf, so it stays `SKIP` with that reason and `outer_wing_2` passes.
The booking desk's two answer rows exist on the suspect's client after a signed sheet; `booking-desk-proof` aims at them.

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
| `police_kit_armory` | PASS `--as police` (SKIP with no state) | `LF_ArmoryDrawAction` offered to the on-duty officer; duty reached in `island-cop-proof` 1a-1c (the kit is issued) |
| `police_kit_case_board` | PASS `--as police` | `LF_CaseBoardPinAction` offered to the on-duty officer (the read-sign row every civilian sees is not enough for the proof) |
| `police_kit_booking_desk` | PASS `--as police` ("Book suspect" shows to the on-duty officer alone; the answer rows need a signed sheet) | `booking-desk-proof`: "Book suspect" offered to the on-duty officer (1c, 2c), sheet opens, fine paid (1f), jail-only sheet offers the cell (2d), suspect is in the cell with the sentence counting down (2e) |
| the duty desk's own rows (Clock in and out, Apply; the desk is not a separate layer row, the two clocks above host it) | PASS | `island-cop-proof` 1a sign-up, 1b clock in, 6 clock out and paid |

## Motor pool (`saint-philippe_police-cars`)

| Row | Verdict | Pressed |
|---|---|---|
| `police_cars_board` | PASS `--as police` (`LF_PoliceCarPoolDrawAction`) | the on-duty officer unlocks a police car (`island-cop-proof` 2a); a civilian is refused (2b) |

## Town jail (`saint-philippe_jail`)

| Row | Verdict | Pressed |
|---|---|---|
| `jail_cell_door`, `jail_outer_door`, `jail_outer_wing_2` | PASS as a free player; `jail_outer_wing` SKIP (second leaf of the pair, 0.28 m from `_2`) | `island-jail-breach-proof` PASS (14 steps): the cell names its door and outer door, the outer door refuses a charge while no break runs, blows in the escape phase, the cells are refused while it stands, then blow and the sentence is kept |
| `jail_bail_phone` | PASS as a free player (`LF_JailBailAction`, Police switch only) | |
| `jail_cell_phone` | PASS `--as prisoner` (`LF_JailCallCrewAction`) | |
| `jail_laundry_tub`, `jail_kitchen_sink` | PASS `--as prisoner` (`LF_JailWorkAction`) | `jail-work-proof` drives the DebugWorld copies |
| `jail_yard_broom` | **FAIL** `--as prisoner` | #6657: the cell door's contexts win every pick from the cell |

## Correctional Center (`prison_gate`, `prison_cells`)

All fifteen rows are public fronts and PASS: the property clerk, the warden and his handcuffs, the compound door and
its two wings (`SCR_DoorUserAction`), the getaway markers and cars west and south, and the five cell inmates.

## Correctional Center (`prison_visit`, `prison_work`)

| Row | Verdict | Pressed |
|---|---|---|
| `visit_phone`, `visit_door_sign` | PASS `--as inmate` (the phone's row needs a second player online) | |
| `prison_work_laundry_station`, `_kitchen_station`, `_workshop_station`, `_hatch`, `_hatch_sign` | PASS `--as inmate` | the hatch offers `LF_CommissaryHatchAction`; `prison_bay_sign` PASS too |

## Pressed as a player (island session, two clients, lowspec)

- `island-cop-proof`: PASS (13 steps). A signs up at the Saint-Philippe duty desk and clocks in (`faction=POLICE duty=1`),
  unlocks a police UAZ, B robs the fuel till and is wanted, hands up, cuff, search, detain for escort, A clocks out and
  is paid (cash 0 to 115).
- `booking-desk-proof`: PASS (24 steps, 0 failures). The on-duty officer is offered "Book suspect"; the charge sheet
  opens; the fine path (pay, cuffs off, wanted cleared, permit seized, treasury sink) and the jail-only path (the cell,
  the sentence counts down) both work for a joined client.
- `island-jail-breach-proof`: PASS (14 steps) as above.

## Not pressed

- `jail_yard_broom` (#6657, FAIL above).
- The booking desk's two answer rows and the town jail's break charges are pressed by `booking-desk-proof` and
  `island-jail-breach-proof`, not by `island-actions`.

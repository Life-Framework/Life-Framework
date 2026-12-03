# Civic desks: clerk, licence, ID, bank teller (#6285, chapter #6025)

Proof run 2026-12-03 on a dedicated island server (`session up --mission island`, lowspec), one client. Every row was
offered to a player standing beside it (`ctxs` + `reach` + `lookat` + `aim`); the rows marked "performed" were then
pressed with `use` as a player presses them.

```
node agent-box/session.mjs island-actions --area civic     # 24 rows, offered
node agent-box/session.mjs atm-quick                       # the ATM's quick rows (existing, #4098)
```

`--area civic` is a selection like `vehicles` (`CIVIC_PLACES`, minus lamps, glows, fills, benches and chairs, in
`agent-box/proofs/island-actions.mjs`): the Saint-Philippe town hall (`saint-philippe_arrival`), the five village halls
(Chotain, Entre-Deux, Levie, Meaux, Montignac), the bank and its ATMs, and the airfield school's flight desk.

## Offered: 20 PASS, 0 FAIL, 4 SKIP

| Row | Offered | Performed |
|---|---|---|
| Saint-Philippe town hall clerk (`Fit_saint_philippe_arrival_town_hall_clerk`) | PASS (Quest context, from 2 m on the customer side) | PASS: Talk row runs the welcome; `idcard=` goes from `none` to the character's card when the clerk hands it over |
| Driving licence row at the town hall desk (`LF_LicenceDeskDrivingAction`, hosted by the desk, shown beside the clerk) | not a layer entity of its own; listed by `look` beside the clerk once the card is held | PASS: with the card held the row shows (it does not before), pressed: $100 leaves the bank, toast `#LF-LicenceDesk_DrivingIssued` |
| Village hall clerks, Chotain, Entre-Deux, Levie, Meaux, Montignac (5) | PASS | Meaux: PASS, the Roles row opens the role office dialogue (`#LF-Dialogue_RoleOfficeEveron_Greet`). The village clerks hold no ID or licence row by design: those are the Saint-Philippe clerk's |
| Village hall fascia plates (5) and the town hall rules sign | PASS | read by sight, nothing to perform |
| Bank teller (`Fit_saint_philippe_bank_bank_teller`) | PASS | PASS: `LF_ATMAction` opens the keypad terminal; 1, 0, 0, Withdraw moved $100 from the bank (2300 to 2200) to cash (0 to 100) |
| Bank locker (`lf_locker_bank`) | PASS | not pressed here |
| ATMs: `drop_b79`, `drop_b97`, dock `drop_b08` | PASS | b79: PASS by `atm-quick`: withdraw $20 moved bank 2000 to 1980 and cash 300 to 320; deposit all moved cash 320 to 0 and bank 1980 to 2300 |
| ATM sign in the bank lobby | PASS | read by sight |
| Airfield school flight desk (`airfield_school_flight_desk`) and instructor | PASS | PASS: `LF_FlightCheckDeskAction` booked the check (toast `#LF-FlightDesk_Booked`) and opened the written sheet (`FlightSheetChoice0..2`) |
| Bank vault, money bag, staff door, fascia (4) | SKIP | state or sign rows already skipped by `STATE` (robbery, loot marker, breach charge, 4 m plate) |

## Verdict per row

All 20 checked rows PASS, offered and (where marked) performed; the 4 skips carry their reason in `STATE`. No row failed,
so no code in `Identity`, `License` or `Banking` changed and no placement note was filed.

Observations, not failures:

- The Saint-Philippe clerk's own Talk row is `LF_QuestAction`; `use LF_QuestAction <clerk>` runs it, but the licence desk's
  driving row names no entity, so `use LF_LicenceDeskDrivingAction <clerk>` answers `action_not_found`. Use the class with
  no entity after `stand <clerk> n2` (as `licence-late-proof` does).
- A player with no ID card sees only the Talk row at the clerk; the driving licence row appears after the card is handed
  over, matching the card's note that the row was never photographed before the card existed.
- The teller and the ATMs are the same machine (`LF_ATMAction`, `LF_ATMQuickAction`): the teller opens the keypad terminal,
  the ATM lists quick rows in the action menu.

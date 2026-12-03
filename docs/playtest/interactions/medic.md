# Clinic and medic rows (#6287, chapter #6025)

Proof run 2026-12-03 on a dedicated island server (`session up --mission island --profile lowspec`), one client. Every
row was offered to a player standing beside it (`ctxs` + `reach` + `lookat` + `aim`); the rows marked "pressed" were then
pressed with `use` as a player presses them.

```
node agent-box/session.mjs island-actions --area medic                # 10 rows: 5 PASS, 4 SKIP (state), 1 PASS after the proof fix
node agent-box/session.mjs island-actions --area medic --as medic     # the 3 duty-gated rows, aimed at on duty: 3 PASS
```

`--area medic` is the clinic (`MEDIC_PLACES` = `saint-philippe_clinic`, the same place as the `clinic` area) plus the duty
desk, which the layer scan used to drop (below). `--as medic` signs the proof character on at the duty desk (`LF_DutyAction`,
open to every registered player, no ID card or roster; `faction=MEDIC duty=1`) and aims at the rows `STATE` gates on duty. Each
must offer its own gated action (`MUST_OFFER`): `LF_BedDeliveryAction` on the beds, `LF_MedicCarPoolDrawAction` on the fleet board.

**Result: every row PASS or SKIP with a reason. No row failed, so no Medic code changed and no placement note was filed on a slot card.**

| Row (layer entity, `Fit_saint_philippe_clinic_` prefix) | Offered | Pressed |
|---|---|---|
| `lf_medic_duty_desk` (Clock in / out, pay treatment bill, pay fine ticket) | PASS from the east side, pitch 0 | PASS: Clock in gave `faction=MEDIC duty=1`; the same row clocked out (`faction=CIVILIAN duty=0`, toast `#LF-Duty_LockerCashReturned`) |
| `lf_hospital_till` | PASS (default context, spot 0) | not pressed: its row is `LF_RobAction`, a robbery |
| `lf_hospital_cabinet` | PASS (default context) | PASS: `LF_HospitalCabinetAction` answered (`ok`) |
| `lf_dispatch_board_medic` | PASS (`LF_Sign` context) | `look` beside the duty desk lists its read, wanted and take rows |
| `lf_sign_fascia` | PASS (`LF_Sign`) | read by sight |
| `clinic_doctor` | PASS (Witness context) | the resident's Talk row, covered by `npc-talk-reach-proof` |
| `lf_hospital_bed`, `lf_hospital_bed_2` (Put patient in bed) | SKIP with no state; `--as medic` PASS (`LF_HospitalBed` context) | the row answered `ok` with no patient on the floor (`LF_BedDelivery.Perform` has nothing to deliver); delivering a patient is `clinic-bed-proof` (#5473) |
| `medic_fleet_board` (Take the <rank> ambulance) | SKIP with no state; `--as medic` PASS | PASS: standing at the board, `LF_MedicCarPoolDrawAction` toast `#LF-CarPool_Drawn`. (Pressed from the bed, 8 m away, it answers `#LF-CarPool_TooFar`: the range check works.) |
| `lf_clinic_shortage_notice` | SKIP: the paper hangs only while the clinic is short (`LF_ShortageNotice.Hangs`) | not pressed: no harness verb starts a shortage; `LF_Test_ShortageNotice` covers both states |

## Proof fix: the duty desk was never a row

`Prefabs/Medic/LF_MedicDutyDesk.et` hosts its `UserActionContext` on a child entity (`DutyClock`), so `resolveChain` saw no
context on the layer entity and `discover` dropped it: no area sweep ever aimed at the clinic's duty desk (the police desk
is the same shape and still is not a row). `CHILD_CONTEXT` in `island-actions.mjs` now keeps the desk, and its `hosted`
test also accepts the child's name, because `aim` reports `LF_DutyAction@DutyClock`, not the desk's layer name.

Not covered here: casualty rows at the mine, woodlot, farm, dock and roadside (#4829) are runtime-spawned patients, not
layer entities; `medic-island-proof` and the casualty-call proofs (`docs/features/` medic rows) own them.

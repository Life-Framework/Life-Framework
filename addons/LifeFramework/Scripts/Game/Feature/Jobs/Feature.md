# Jobs — Design Requirements

> Context file for employment. Written against
> `docs/design.md` (in-world first).

## Intent

Jobs are a **place you go to**. You apply at the workplace, you punch in when
you arrive, you do the work in the world (gather, process, deliver), and the
paycheck lands. The job is anchored to a location and an activity, not a
dropdown.

## Interaction pattern

Rung 4 today: `LF_PlayerJobComponent` holds per-player job state, paycheck
clock, per-job XP, license gates; `RpcAsk_SetJob` re-validates licenses
server-side.

Target: rung 3 → 1. A job office / workplace where you apply (rung 3), then the
work itself is physical — the job is *done* by doing the physical activity, and
that activity is what pays (gathering/processing already feed this funnel).

## V1 (shippable)

1. **Security holes — DONE (verified 2026-08-30).** `RpcAsk_DebugGrantLicense` is removed. The
   fruit-catcher RPCs were removed with the dead minigame (#2408).
2. **Paychecks pay cash** (verified 2026-08-30): `ProcessPaycheck` now uses
   `LF_MoneyUtils.GiveCash` — the old `LF_BankAccountComponent` deposit branch
   is gone, and that entity bank is deleted. The only cash↔account boundary is
   the ATM (`Feature/ATM`). Same for `LF_JobManager.GiveReward`.
3. Make `AddExperience` actually add — DONE: job XP is `LF_JobLevels` (#749),
   one track per job; a delivery run awards the `delivery_run` XP to DELIVERY.
4. Fix the dead whitelist branch in `SetJob` (only POLICE is restricted and it
   is special-cased) — route job gating through `Whitelist` like every other
   restricted job — pending.
5. Localize the hard-coded Spanish strings — pending.
6. Persist per-job level/XP properly — DONE (#749): the `joblevels` payload,
   save version 28, one row per character and job.

## Iteration path

- **V2** — job office / workplace sign-up (rung 3); punch-in at work.
- **V3** — job-specific work actions that pay on completion (delivery, taxi,
  medic callouts).
- **V4** — job hierarchy / promotions, business ownership.

## Current state

- `LF_PlayerJobComponent` — job state, paycheck clock (cash), license gates.
  ✅ mint closed, backdoor removed, paycheck pays cash; ⚠️ dead whitelist
  branch + Spanish strings. Job XP and levels: `Feature/Level/LF_JobLevels.c`.
- `LF_JobManager` — singleton reward funnel; `GetGatherReward`/
  `GetProcessReward` return 0 today (dead-but-safe); `GiveReward` pays cash.
- `LF_JobConfig` — job definitions.
- `LF_JobDialogue.c` — `LF_DialogueHook_JobSignUp` (#2740): a dialogue reply signs the player up for the
  delivery job its param names (career level and standing gates, then `SetJob`), as the counter does.

- `LF_PostalRun` + `LF_PostalRunActions.c` — the postal van run (beginner DELIVERY work): a post stand lends a keyed van, sacks load at home and unload at the nearest office 800 m away (`m_fMinDistance`; a pack overlay can set it, as it can the delivery drop distance `m_fRunMinDistance`: the playtest town uses 150 m and 80 m, #4326), the hand-in pays the `POSTAL` run pay row once. Lost, wrecked or abandoned van: no pay, van taken back (`docs/features/jobs-level-licenses-whitelist.md`).
- `LF_WorkplaceComponent` + `Prefabs/Jobs/LF_Workplace.et` (#1111) — the generic
  workplace: job id, `LF_Places` registration (kind `Workplace`), punch-clock clock-in action and
  an optional NPC slot. The police and medic duty desks inherit it.

## Dependencies

- `Level` (XP/level perks), `License` (job access), `Money` (cash paychecks, the cargo deposit), `Shop` (the cargo's sell price),
  `Gathering`/`Processing` (job activities), `Whitelist` (restricted jobs).
## Testing bypass for gated jobs

`LF_JobGates.Unlocked()` is true when `jobs.testUnlockAll` (owner config) or the mission header's
`m_bLF_TestUnlockAllJobs` asks for it, and the process is not a dedicated server unless the header also sets
`m_bLF_TestUnlockOnDedicated`. `LF_WhitelistManager.IsFactionRestricted` / `IsJobRestricted` then return false,
which opens the police roster, the job whitelist and the licence whitelist in one place. It logs
`LF_Debug.Warn` "job gates bypassed (testing)" once. Never on for the flagship: `validate-flagship-job-gates`.

## Export order board (#4411)

`LF_ExportBoard.c`: the board kind `exportboard` and the sign row source `exportorders` over `LF_ExportOrderBook`. `LF_ExportBoardActions.c`: `LF_ExportBoardTakeAction` (one per printed line, slot 0 up) and the take RPC `RpcAsk_LF_ExportTake(orderId)`. Prefab `Prefabs/Props/LF_ExportOrderBoard.et`. The take names the order by id, never the slot. A modded class cannot call a method another folder's modded `SCR_PlayerController` adds, so the post-take refresh is a static on a plain class. Test `jobs/export-board`.

## Export crane hand-in (#4580)

`LF_ExportCraneHandInAction.c`: the "Hand in the export order" row on the crane spot and `LF_ExportCraneHandIn.Serve`, the server side (a 6 m reach check, then `LF_ExportOrderCraneComponent.HandIn`, then the pay or refusal toast). Prefab `Prefabs/Props/LF_ExportCraneSpot.et`: a vanilla wooden pallet box (destruction off) carrying the crane component (place id `dock`) and the row. `LF_ExportOrderHarness.c`: the dev-gated harness verb `exportorder take|give short|rest` behind `agent-box/proofs/export-crane-proof.mjs`. Test `jobs/export-crane-hand-in` (WORLD).

## Lighthouse supply run (#5299)

`LF_SupplyRun.c`: the rules. `Take` (Hauling 15, the DELIVERY track: a crate spawns and is hoisted onto the shoulder like any chain good) and `Deliver` (the crate from the shoulder, or a trunk at the spot; the first crate at a lighthouse on a real day pays its site row through `LF_MoneyUtils.AddCash`, a second is refused with `#LF-SupplyRun_RefuseServed` and stays with the hauler). The day book is in memory, not saved. `LF_SupplyRunActions.c`: `LF_SupplyDepotComponent` (place kind `supply_depot`), `LF_SupplyDropComponent` (kind `lighthouse_drop`, the lighthouse's place id) and the two action rows. `LF_SupplyRunConfig.c`: pack overlay (sites, gate level, XP); the pack file is `Configs/Jobs/LF_SupplyRun_Everon1989.conf`. The prefabs and their placement are WW-20. `tools\cli economy` prints each lighthouse as $/h and flags a run outside the $600 to $800 high civilian band. Test `jobs/supply-run` (WORLD).

The props (#5301): `Prefabs/Jobs/LF_SupplyDepot.et` and `LF_SupplyDrop.et` carry the two components and the action rows; the town kits `supply-depot` and `lighthouse-drop` place them with a `LF_Sign_Posts` board (`supply_depot`, `supply_drop` in the pack's `LF_Signs_SupplyRun.conf`). The board is not `LF_TownBoard`: that prefab always draws the town map's cards and ignores a sign id (#5301 follow-up).

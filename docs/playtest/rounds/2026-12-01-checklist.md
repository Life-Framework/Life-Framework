# Checklist replay, 2026-12-01: the `## Manual testing` steps of merged PRs, played by the harness

**Card:** #5218 (0.4.0 parent). Checklist: `tools\cli playtest checklist --budget 90` (24 issues on 21 lines, 6 smoke checks), `origin/main` at `04f2dfbb`, worktree `ws/checklist-replay-1201`.
**Setup:** two island sessions (`up --mission island --clients 2 --profile full`, about 61 to 76 s boot each, nobody queued), one `session restart` inside the `house-keys` proof, `session down` after each. No `--sound`, so nothing was heard. One batch of 18 `LF_Test_*` with `test --only` (core and pack legs, 20 of 20 green) backs the lines where play could not reach the step.
**Not done by me:** no `playtest verdicts` command, no `promote`, nothing set `verified`. The maintainer signs off; the PASS column below is what is safe to sign quickly.

## Result

| Result | Lines | Meaning |
|---|---|---|
| **PASS (played)** | 9 | The step ran on the island and the log or picture shows it |
| **PASS (test only)** | 3 | The part a harness could not play is covered by a green `LF_Test_*`; what ran is named in the row |
| **FAIL** | 2 | A step of the PR's manual list does not hold; an issue is filed |
| **NOT PLAYABLE BY AGENT** | 7 | By ear, by eye, or more players than a session holds |

Issues filed: **#5639** (the Courier says "a till"), **#5640** (a fuel-station robbery is dispatched as "Saint-Philippe bus line"). Both have steps, log lines and are labelled `bug`.

## Per line

"Played" means a proof or verb ran against the real island server; the evidence column is the line to grep. Server lines are `[LFDebug:...]` from the session's `console.log`.

| # | PR | Step (short) | Result | Evidence |
|---|---|---|---|---|
| #5228 | #5355 | Arrival marker and objective line hide while cuffed or arrested | **PASS (test only)** | `LF_Test_WaypointHideCuffed` green (free body shows, downed, cuffed and escorted bodies hide, release shows again). Not played: the harness has no read of the waypoint HUD and both session characters were past the clerk. A maintainer who wants the picture cuffs a fresh arrival character and looks. |
| #4849 #4863 | #4872 | Casualty call closes on treat or bed delivery; casualties in work clothes | **PASS (played)** | `casualty-call` PASS (clock in, call, take, treat, bed, clock out, 144 s). Server: `casualty dressed in 4 piece(s) of ...LF_Outfit_QuarryWorker.conf` and `...DockDocker1.conf` (not underwear); `CasualtyTreat casualty:1 treated ...; call closed, revive bonus and MEDIC xp booked`; `casualty:2 put in a bed; call closed`; `DutyBonus +$15 (PATIENT_DELIVERED)`; the proof's last check `call closed on the board log: true` after the treat and after the bed. Not checked: the hard hat or flat cap by eye, "not on a bale", the dispatch map mark leaving (no picture survived, see Pictures). |
| #5336 | #5508 | Bank vault pays one bag below a fuel crew job share | **NOT PLAYABLE BY AGENT** | The heist needs a crew of 3 and 2 officers on duty: five players, a session holds two (`island-bank-heist-proof` wants four). `island-vault-proof` is stale: it ran and the server refused it, `rob of bank_vault refused ...: crew of 1 from one organization, bank needs 3`, so its three checks failed (vault open, $15,000 bag, alarm). That is the old proof against the new rule, not a game fault. Tests: `LF_Test_EveronCrewRob`, `LF_Test_EveronSafeTypes`, `LF_Test_DirtyPayout` green. |
| #5245 | #5542 | The Courier prints a break, a crew robbery, a lease and contraband | **FAIL** | After `crew-rob-island` the Courier (`Newspaper` read, `ui text`) says `A crew of 2 held up a till.`; the step says "held up a fuel station" ([picture](../../../website/public/docs-images/round-2026-12-01-checklist/courier_crew_line.jpg)). `LF_Test_NewspaperColumns` publishes the kind `fuel` by hand, the real crew till publishes another kind, so the test stays green: **#5639**. Lease: `Buildings with new tenants this week: 1.`, no site or organisation, PASS. Break: `island-jail-breach-proof` gave `Breaking prisoners out: 1 reported` and `Escaped custody: 1`, but no "walked out of the Saint-Philippe cells" line, because the harness-forced break settles `0 got away` (`break settled: 0 got away, 0 back inside, 0 still out`); a real settled break was not played. Contraband (stop-search) not played. |
| #4417 | #4515 | Truck catalogue and prices; trucks off the car lot | **PASS (played)** | `lot-sheet-proof` PASS: car lot `rows=6` (Sputnik T601, S105, Dana 2101, UAZ, UAZ 452, Van), no M923A1, no row carries "(needs truck license)"; truck yard `Cargo truck (needs truck license) | needs $9,600`, `Ural 4320 cargo truck (needs truck license) | needs $7,600`. With the truck licence (`checkpoint 20`, bank $21,000) the same sheet shows `Buy` on both rows and the hint stays. Not run: buying a car at the lot (the Buy button is offered; the buy itself is `drive-proof`'s job). |
| #627 | #687 | Fuel till: "Rob the till" floats above the till | **NOT PLAYABLE BY AGENT** | The PR lists no steps; the check is a prop position by eye (run `tools\cli look` on the fuel station if wanted). The till robbery itself ran in the booking proof (`2a B robs the fuel till and is wanted`, `wanted=1`). |
| #4791 | #4802 | Second booking's "Take the time" can be answered; cuffs come off after paying | **PASS (played)** | `booking-desk-proof` 24 of 24 on a fresh run (twice). Pay path: `1e B's action list at the desk shows both answers`, `1f B pays: cash and bank drop by exactly the fine`, `1g paid: the cuffs come off and the wanted level clears`. Cell path after it: `2e B takes the time: in the cell and the sentence counts down`. The proof runs pay then cell; the card's order is cell then pay (`--order cell-first` exists, not run). Pictures: [offer](../../../website/public/docs-images/round-2026-12-01-checklist/desk_offer_pay_or_time.jpg), [take the time](../../../website/public/docs-images/round-2026-12-01-checklist/desk_offer_take_the_time_after_till.jpg). |
| #4803 | #4871 | After a till robbery the cuffed suspect is offered the action at once | **PASS (played)** | Same proof: `2g after the till robbery B is offered the answer at once (under 15 s)` and `1f0 B's game keeps running while paying: no frame gap of 1 s or more`. |
| #5149 | #5156 | First-arrest toast says to book at the desk; carry row; dispatch place | **FAIL** | Step 2 PASS: the officer's toast after the first cuff is `#LF-JailBook_FirstArrest`, whose pack text reads "Bring the suspect to the station booking desk ... use Book suspect, tick the codes on the charge sheet and sign it." (read from `lf_everon1989_localization.st`; the session shows the key, not the string). Step 1: see #5147 (the $400 row is shown on the harness fixture, not on a search-born report). **Step 3 FAILS:** the officer's `lastdispatch` after a till robbery is `#LF-Offence_Robbery@#LF-BusStop_BoardTitle^#AR-MapLocation_StPhillipe` (pack text: "Saint-Philippe bus line"), and the crew job's call reads `at '#LF-BusStop_BoardTitle^#AR-MapLocation_StPhillipe'`. Not "Factory", but not the station either: **#5640**. |
| #5147 | #5156 | Charge sheet: "Carrying without a license" row whole, $400 | **PASS (test only)** | `chargesheet fixture` on the officer's client: `ChargeSheetRow0 Carrying without a license / $400 / Uncheck`, the label whole beside the fine ([picture](../../../website/public/docs-images/round-2026-12-01-checklist/charge_sheet_carrying_row.jpg)). The fixture hard-codes $400, so the pack's own amount rests on `LF_Test_EveronLawBookAmounts` (216 assertions, green), the fit on `LF_Test_UIRowFit` (green). Not played: a stop-search that finds the M9 and raises the row from the pack; the evidence bag and locker "..., Fuel Station, Saint Phi..." step (likely hit by #5640). |
| #5277 | #5334 | Pilot licence: written sheet and check flight | **PASS (played, sheet; check flight by test)** | `flightsheet open 4` then `ui text`: `Pilot license: written sheet`, `Question 4 of 5`, "You fail the check. What happens to the $750 fee?" with three choices and Close ([picture](../../../website/public/docs-images/round-2026-12-01-checklist/flight_written_sheet_q4.jpg)). The four-gate check flight is `LF_Test_FlightCheck` and `LF_Test_LicenceBitOrder` (green); not flown. |
| #4852 #4853 | #4862 | Medic call lives 600 s; casualty proof stands at the casualty and treats | **PASS (played)** | `casualty-call`: `casualty:1 ... expires in 600 s (board 900 s, bleed-out matches)`; roll verb ran (`casualty roll Dock`); treated at the casualty, clock-out `DutyPay duty bonus +25 cash` (+$10 treat, +$15 bed). Not waited: "leave a casualty alone, it goes at 10 minutes". |
| #4828 | #4848 | "Treat the patient" pays the medic outcome bonus | **PASS (played)** | `LF_ReviveAction` on the casualty, `DutyBonus +$10 (REVIVE)`, `treated resident walked off` 20 s later (06:42:57 to 06:43:17), `DutyPay duty bonus +25` at clock-out. Not read: the toast text, "one dressing gone", and an off-duty look at a casualty (the action not offered). |
| #5313 | #5430 | Prep notices: tip-off to officers, "Hold tight" to prisoners | **NOT PLAYABLE BY AGENT** | The real path needs a contact NPC with an organisation, a sergeant (or two constables) and a crew member serving 5+ minutes: three players plus pack data, more than the session. `LF_Test_PrisonBreakNotice` green. The forced escape (`prisonbreak escape`, `island-jail-breach-proof` 14 of 14) sounded both layers' jail siren (`kind 'jail'`) but logged `prep notice skipped: no prisoner counted for the break` and two `SCRIPT (E)` lines (`dispatch dropped: no crime report for  (#LF-Offence_JailBreak)`, `escape dispatch call for  was not logged`) because a forced break has no starter; whether the real path posts exactly one jailbreak call is unproven here. |
| #4222 | #4363 | Map marks grey when downed or jailed | **NOT PLAYABLE BY AGENT** | The PR says nothing is wired in and nothing is visible; nothing to check. |
| #5237 | #5364 | Checkpoints 15 and 20 carry a gang, fund, standing, licence, vehicle | **PASS (played)** | `checkpoint 15` on client 1: `checkpoint hideout: Everon Crew leases still_barn, rent paid for today, fund 2400`, `checkpoint vehicle: UAZ452 ... parked in the garage`, `Reputation UNDERWORLD 0 -> 450`, `tier 0 -> 2`, `applied: cash 600, bank 12000, 0 part(s) failed`. `checkpoint 20` on client 2: `S1203 ... parked in the garage`, `applied: cash 900, bank 21000, 0 part(s) failed`, and the truck yard sheet then offers `Buy` on both truck rows (the truck licence is held). Not read back: the $4,800 fund at hour 20 (no harness read; `LF_Test_HarnessCheckpoint` green) and the F2 gang desk by eye. |
| #5222 | (CN-4) | Crew tills at the Saint-Philippe and road fuel stations | **NOT PLAYABLE BY AGENT** | Tagged [LOOK]: the road kiosk till's reach and wall clipping is a look. The Saint-Philippe half PASSED in play: `crew-rob-island` 8 of 8 at `Fit_saint_philippe_fuel_crew_till`, one job with 2 in the crew, `take 1800 paid 1800 2/2`, 2 shares of 900 marked notes, one dispatch call naming 2 suspects, a second start refused on the cooldown. The kiosk entity is `Fit_roadfuel_fuel_crew_till`; not stood at. |
| #5221 | #5457 | Clerk and crew lines voiced | **NOT PLAYABLE BY AGENT** | By ear, and the session client has no sound manager (`got no voice for 5 s: this machine has no sound manager`). The attendant's dialogue did open (`open node=greet ... lines=1 mouthframes=4`). `LF_Test_EveronCrewRobVoice` green (41 assertions). |
| #5196 #5197 | #5209 | First ambulance draw has no "vehicle in the bay"; dock gate; load and bed | **PASS (played)** | `ambulance-carry` PASS (328 s): first draw `drew ...LF_UAZ452_AmbulanceFleet.et into the bay`, driven by road to the dock (patient down at 56 s, ambulance 2.6 m from the patient at 195 s), `loaded 00bb...0002 into a vehicle`, driven back, `put in a hospital bed by medic`, `DutyBonus +$15 (PATIENT_DELIVERED)`. Note for the maintainer: the proof logged the bar gate as `gate_ahead_shut_door_BarGate_01_bar_at_5.1m_ahead -> opened none`, i.e. it did not open the bar with the Open action and still reached the patient; "drive into it: it breaks" is the card's other path. The ambulance stopped 9.4 m from the bed (`close near_goal_way_shut_clear_pitch_-4`) and the patient was put in the bed anyway. |
| #5505 | #5566 | Vault haul fills the placed bag wherever it is | **NOT PLAYABLE BY AGENT** | [DEDICATED], crew of 3 and 2 police, then a refilled vault 3 h later (see #5336). `LF_Test_VaultBagCarried`, `LF_Test_PlacesBankBag` green. The `[LFDebug:Bank] money bag of bank_vault is ... m from the vault` line was not produced. |
| #5335 | #5374 | House key names its house | **PASS (test only; key loop played)** | `house-keys` PASS (loop and real restart, 18 PASS lines, 0 failures): buy at the sign, lock, cut a spare, give to B, B opens the door with it, a third late-joining client is refused, and after `session restart` the house is still A's and locked and B's key still opens it. The key's display name "House Key [<street>]" was not read (no harness read of an inventory item's name); `LF_Test_KeyItemName` and `LF_Test_EveronHomePrices` green. |

## Smoke list

| # | Result | Evidence |
|---|---|---|
| S1 Boot | **PASS, with known lines** | Both sessions reached the world. The server log carries only lines the triage doc names: vanilla `RESOURCES (E): Wrong GUID/name ... Rally*` (`docs/debug-log-triage.md`, "VANILLA"), `npc loiter ... has no character controller` x3 and `saint-philippe-dock ... no destructible building` (both listed in `release-smoke-2026-11-28.md`), plus a second `FittedBuildings bunker.1: no destructible building within 25 m`. A strict "`SCRIPT \(E\)` is empty" is not met. |
| S2 Join | **PASS** | Fresh clients signed the registration form (`arrive`), spawned with a character and cash; a third client joined late in `house-keys`. |
| S3 Save, S4 Restart, S5 Reload | **Partly covered, not signed** | `house-keys` did a real `session restart` (shutdown save, fresh server): house ownership, lock and the key in B's pocket all came back. It is not a dedicated server with `-loadSessionSave`, and cash and bank balances were not compared across it. Sign these on the real dedicated restart. |
| S6 Late joiner | **PASS for house state** | Client 3 joined late in `house-keys` and was refused the locked door (`a third character (no key) is refused: door state 0 -> 0`). Not played: a half-grown plot or a downed player seen by a late joiner. |

## Pictures

Two sessions' captures survive only after the last `session restart` (`el-captures` restarts its numbering and the first session's pictures were gone by the time I pulled them), so the pictures are the ones taken afterwards. All are in `website/public/docs-images/round-2026-12-01-checklist/`: `courier_crew_line.jpg`, `charge_sheet_carrying_row.jpg`, `flight_written_sheet_q4.jpg`, `desk_offer_pay_or_time.jpg`, `desk_offer_take_the_time_after_till.jpg`. I looked at the Courier and the charge sheet pictures myself; the rest are judged from their step results and logs.

## Not done, and why

- A fresh arrival character cuffed on screen (#5228 by eye).
- The five-player bank heist (#5336, #5505) and the three-player prison break prep (#5313).
- By-ear checks (#5221) and the road kiosk till by eye (#5222).
- Contraband and a real settled break for the Courier (#5245).
- `island-vault-proof` needs updating to the crew-of-3 rule (it refuses itself now); a proof, not a player bug, so no issue.

## Reproduce

```
tools\cli session up --mission island --clients 2 --profile full --hold 20 --wait --priority low
node agent-box\session.mjs casualty-call
node agent-box\session.mjs ambulance-carry
node agent-box\session.mjs booking-desk-proof --name cr1201book
node agent-box\session.mjs lot-sheet-proof ; node agent-box\session.mjs truck-yard-proof
node agent-box\harness.mjs --client 1 send checkpoint 15 ; node agent-box\harness.mjs --client 2 send checkpoint 20
node agent-box\harness.mjs --client 2 stand Fit_ne_compound_truckyard_lot ; node agent-box\harness.mjs --client 2 send lotsheet open
node agent-box\session.mjs crew-rob-island --name cr1201crew
(itemgive {4D7E2B91A6C35F08}Prefabs/Items/Paper/LF_Newspaper.et ; invstore act Newspaper LF_NewspaperReadAction ; harness.mjs ui text)
node agent-box\session.mjs island-jail-breach-proof
node agent-box\session.mjs house-keys
node agent-box\harness.mjs --client 1 send flightsheet open 4
node agent-box\harness.mjs --client 1 send chargesheet fixture
node agent-box\session.mjs pull tmp\pull-cr ; node agent-box\session.mjs down
tools\cli test --no-build --only LF_Test_WaypointHideCuffed,LF_Test_DirtyPayout,LF_Test_PlacesBankBag,LF_Test_VaultBagCarried,LF_Test_NewspaperColumns,LF_Test_EveronCrewRob,LF_Test_EveronSafeTypes,LF_Test_EveronCrewRobVoice,LF_Test_PrisonBreakNotice,LF_Test_EveronHomePrices,LF_Test_KeyItemName,LF_Test_HarnessCheckpoint,LF_Test_FlightCheck,LF_Test_LicenceBitOrder,LF_Test_EveronTruckYard,LF_Test_EveronLawBookAmounts,LF_Test_DispatchNamesPlace,LF_Test_UIRowFit
```

Issues filed: #5639, #5640.

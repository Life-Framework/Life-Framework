# Checklist replay, batch 2, 2026-12-01: the next `## Manual testing` steps of merged PRs, played by the harness

**Card:** #5218 (0.4.0 parent). Continues batch 1 (`2026-12-01-checklist.md`, PR #5641). Checklist: `tools\cli playtest checklist --all` (513 issues, `origin/main` at `41570d99`); every issue that batch 1 or the 2026-11-30 and 2026-12-01 round reports already name was skipped, then the ones with a harness verb or proof were taken.
**Setup:** one island session (`up --mission island --roster 2 --clients 2 --profile full --hold 20`, boot 64 s, nobody queued), one `session restart` inside `smoke-run`, `session down` at the end. No `--sound`, so nothing was heard. Worktree `ws/checklist-replay-1201b`.
**Not done by me:** no `playtest verdicts` command, no `promote`, nothing set `verified`. The maintainer signs off.

## Result

| Result | Lines | Issues | Meaning |
|---|---|---|---|
| **PASS (played)** | 13 | 20 | The step ran on the island and the log or picture shows it |
| **FAIL** | 1 | 1 | A step of the PR's manual list does not hold; issue **#5773** filed |
| **NOT PLAYABLE BY AGENT** | 7 | 12 | By ear, by hand in the inventory screen, or the proof is stale for the island |

Issues filed: **#5773** (harness `walk <player>` answers ok, the player never moves; label `bug`, dev tooling only).

## Per line

Server lines are `[LFDebug:...]` from the session's `console.log`; proof lines are in `tmp/logs/<proof>-<time>.log` (not committed).

| Issue(s) | PR | Step (short) | Result | Evidence |
|---|---|---|---|---|
| #5232 | #5333 | `hurt <id> fall` downs a player with no instigator; `cash <id> <n>` grants cash | **PASS** | `cash 3 250` -> `ok cash 250`, `state` cash 100 -> 350; server `[LFDebug:AgentHarness] cash 250 given to ... (wallet now 350)`. `hurt 3 fall` -> `ok hurt fall`, `[LFDebug:Medic] player ... is downed (by ), health 0.1` (empty downer), `hurt ... fall: downed=1, no instigator`, `state` `downed=1 life=INCAPACITATED bleed=180`. `send revive 3` stood them up (`downed=0 life=ALIVE`). |
| #4825 #4867 | #4837 #4845 #4874 | `checkpoint 7` applies with no `--seed` and no restart | **PASS** | `send checkpoint 7` -> `asked for the hour 7 checkpoint`; server `checkpoint applied to 00bbbddd-...-0002: cash 300, bank 6200, 0 part(s) failed`; `state` bank=6200. Not read: F2 "My file" by eye. |
| #5155 #5154 | #5162 #5186 | Revive is the medic's first row on a body; the downed HUD line counts down, then says "Hold X to give up"; give-up leaves no VME | **PASS** | `downed-flow-proof` PASS (152 s): `aim selected=LF_ReviveAction ... offered=LF_ReviveAction:1`; client 2 HUD `Bleeding out: 3:00. You can give up in 0:27.` -> `Bleeding out: 2:30. Hold X to give up, or wait for help.`; `giveup` -> `life=DEAD`. `GetCharacterControlType` count in all three `console.log`: 0, 0, 0. Not played: a civilian standing at the body sees only Introduce, Show ID, Give cash. |
| #5152 | #5159 | A downed player pages the on-duty medic; the call is on the clinic board with a map mark | **PASS** | `downed-call` PASS: `[LFDebug:Pager] medic call '#LF-DownedCall_Summary' paged to 1 pager(s)`, `[LFDebug:ServiceCalls] medic call '#LF-Wanted_PlaceGrid 044-107' is map mark dispatch:3`, pager messages 0 -> 1, the revive closed it. Board: ![medic board](../../../website/public/docs-images/round-2026-12-01-checklist-b/downed_call_board.jpg) "Person down, bleeding out at grid 044-107". The proof's two `click Close` verb errors are the picture step, not the game. |
| #5349 #5235 | #5458 | A prisoner's HUD jail clock is right at once after a rejoin | **PASS** | `jail-clock-rejoin` PASS (269 s): `HUD jailclock= after the rejoin: shown@14:29 (869 s), 216 ms after the first jail= answer`; server `jail clock written on take ... seconds=870`, `logout body ... despawned (rejoined to jail)`. ![jail clock](../../../website/public/docs-images/round-2026-12-01-checklist-b/jail_clock_after_rejoin.jpg) "Jail: 14:29 left". |
| #4420 | #4498 | Booking desk: Book suspect, then the offer to pay now or take the time | **PASS** | The same run played `booking-desk-proof` first, 24 steps PASS (pay path `paid and walks free`, then the cell path). Batch 1 ran it for #4791 and #4803. |
| #5295 | #5538 #5541 | First flight: desk, written sheet, four-gate check, licence, $14,000 buy | **PASS** | `first-flight --phase fly` 24 of 24: `flight check gate 3 ... PASSED; pilot license granted`, `buy done charged=14000 ... #LF-Hangar_Bought`, `[LFDebug:Hangar] sold`, seat `pilot`, `putaway done`. The check flight is a harness `heli fly` teleport, not a flown route. |
| #5341 #5373 | #5372 #5495 #5609 | Pilot desk and the written sheet screen | **PASS** | Same run, steps 1 to 2: the sheet opened through `FlightSheetChoice<n>`; ![written sheet](../../../website/public/docs-images/round-2026-12-01-checklist-b/first_flight_sheet.jpg) "Pilot license: written sheet, Question 1 of 5", $750 booked ("Flight school" toast). |
| #5286 | #5389 #5609 | Helicopter in the hangar, take out, put away, kept across a restart | **PASS** | Same run (buy, `heli list stored=... inworld=0`, `takeout`, `putaway`), then the real `session restart` (inside `smoke-run`) and `first-flight --phase back` 4 of 4: `stored=01a2315f-... inworld=0 lot=hangar` after the restart, a second `takeout done charged=0`, `inworld=1`, owner in the pilot seat. Not played: pressing Buy twice quickly. |
| #5290 #5411 | #5539 #5489 | Landing rule: no landing in a town zone except on a pad; the held pilot cannot get out | **PASS (pilot side only)** | `heli allow 4453 10677` -> `town=1 nearpad=0 allowed=0`; `exitrow` off pad `exitrows=36 refused=36 mayexit=0`; on the pad (`allow 4393 10677 -> allowed=1`) `refused=34 mayexit=1`. ![town pad](../../../website/public/docs-images/round-2026-12-01-checklist-b/first_flight_town_pad.jpg) the helicopter set down on the Saint-Philippe pad. Not played: a passenger, a late boarder and the 1 to 2 m hover over grass (needs a second player in the helicopter). |
| #5519 | #5559 | Tobacco dries 30 min at the rack unattended; the row is greyed, collect when ready | **PASS** | `smoke-run` PASS (248 s): `the drying rack loaded`, after the restart `the rack's load is back (12/900)`, `chainclock skip` -> `skipped=900 ready=1`, `the cure made the rack ready with no work and the dried leaf was collected`. Not read: the greyed row text "Ready in about 30 min" by eye. |
| #5281 #5263 #5269 | #5530 #5375 #5518 | Tobacco chain: seeds, plant, ripen, harvest, rack, hideout press, a carton out; with a restart | **PASS** | Same `smoke-run`: tobacco seed packet sold ($15, cash 3000 -> 2985), three plants grown and two harvested (eight leaves), `checkpoint 15` stash apple, restart keeps the third plant, the rack and the stash, `the press refuses a non-member: ... the user is not in the holding organization`, the member's carton rolled, the leader's carton rolled. |
| #5272 | #5523 | Carton buyers: the south outpost buys at tier-2 standing | **PASS (south outpost)** | `smoke-run` step 8: `the south outpost bought the carton (1 x for $190)`. Not played: the bars and the north outpost, the demand cap. |
| #5233 | #5455 | `walk <player> <x> <z>`, `parkat <player>`, a hold that follows a running proof | **FAIL** | `send walk Jasper 4578 10747` -> `ok walkplayer Jasper left=26`, server `walkplayer Jasper: from <4552.2,18.26,10748> to <4578,0,10747> at 1.7 m/s`, but `state` `pos=4552.2,18.3,10748` for 30 s, no `arrived` line: **#5773**. A number as first word is the client-side `walk <seconds>`, so a player id cannot name the target. `parkat <EntityName> 8` worked (`ok parkat plate=JY CT 6743`); `parkat <player>` and the hold-past-cap step were not run. |
| #4477 #4704 | #4563 #4769 | Church bell on the hour, Sunday peal, mine siren and quay horn on the calendar | **NOT PLAYABLE BY AGENT** | By ear, and the session has no sound manager. The scheduling half ran in `calendar-sound-proof` (with the `weekday` verb: `weekday 3 -> ok date=1989-8-16 weekday=3`): silent at 05:30, 06:30 and 22:00; `calendar_siren rings` at 06:00, 14:00, 22:00; `calendar_horn rings` at 07:00 and 19:00; `calendar_bell rings` at 07:00 and 21:00; Sunday 08:00 hour bell, 09:00 `calendar_service rings` and `calendar_bell yields to the Sunday peal`, 10:00 bell back. Every beat then failed on `carrier ... did not start at ... m (out of earshot here, or ... failed to load)`, which is the no-sound-manager line. Needs a `--sound` session. |
| #5652 (#3464) | #5762 | Memorial bells: the rite finds a bell and tolls | **NOT PLAYABLE BY AGENT** | `memorial-sound-proof` 5 of 10 PASS: `rite opens at the memorial`, `voice asked`, `bell found`, `bell plays` and `fallback found` hold; the `memorialbell 4434.5 26.5 10735.2 3 12` verb answered `ok asked memorial bells`. The other five are the playback checks (`did not start: this machine has no sound manager`). |
| #4585 | n/a | Police call board: close a call in the world | **NOT PLAYABLE BY AGENT** | `police-call-close-proof` is a playtest-town proof: `stand Roadmap_Police_Desk -> entity_not_found`, so nobody clocks in. Needs an island driver. |
| #4306 #4156 #4192 | n/a | Vault drill on the quick slot, pick up, drill | **NOT PLAYABLE BY AGENT** | `drill-quickslot-proof` is a playtest-town proof (`vault_not_found`, `not_carried`). The island drill played in `2026-11-30-part1.md` (`island-vault-proof`). |
| #5401 #5265 | #5412 #5419 #5400 | Worn packs take 20 (Kolobok), 10 (Veshmeshok) and 4 (starter) ore sacks | **NOT PLAYABLE BY AGENT** | `wear` and `itemgive` ran, but the step is dragging sacks in the inventory screen. `itemgive` of `LF_OreSack` answered `ok given` 30 times to a character in the 4-sack starter pack, so the verb bypasses the carry rule; it proves nothing. `wear Kolobok` -> `no_clothing_carried` (the `itemgive` of the Kolobok pack answered `no_room`). |
| #5315 | #5393 #5398 | The two jail charges open the doors only in the escape phase | **NOT PLAYABLE BY AGENT (this session)** | `island-jail-breach-proof` did not reach phase 2 twice. Run 1: the fuel clerk's talk was `cannot_show` (the `calendar-sound-proof` before it left the clock on a Sunday morning), so nobody was wanted. Run 2 (clock reset, `weekday 3`): the till robbery worked but `B is serving in the cell: jail=0 ... the sentence ended before phase 2`, with `ChargeSheetRow0_Action widget_not_found`. Batch 1 ran it 14 of 14 on a fresh session; run it first in a session. |
| #4425 #4212 | #4591 #4354 | Run plate on the car in front shows STOLEN; the report reaches the pager with the plate | **NOT PLAYABLE BY AGENT (fixture)** | `run-plate-island-proof` 7 of 10: the report, the `markstolen` and "Run plate is offered at the wheel and performed" hold; 5b/6b/6c fail because `parkat Fit_saint_philippe_police_cars_car_b32_3 8` put the stolen car (`JY CT 6743`) ahead of another police car than the one B sat in (`LD_WJ_4064`), so B ran `TP VT 4041` -> `CLEAR`. The stolen car was not in B's `seen 20`. Looks like the proof's anchor, not a game fault; not confirmed. |

## Server log

After the whole session (two server boots) the server `console.log` carried 21 and 6 `SCRIPT (E)` lines. Nothing new the triage doc does not know except two worth a glance, both after harness checkpoints and not played further:

- `[LFDebug:Events] LF_OnHideoutLeaseChanged: subscriber HideoutStashRelease reported an error; the rest still run` (12:30:18, right after a lease change from the checkpoint on client 2's gang).
- `[LFDebug:IdCard] card not granted: no room in the inventory of character ...` after `checkpoint 15` on a character whose pockets were full from earlier proofs (harness artefact).

The rest: `npc loiter ... has no character controller` x5, `saint-philippe-dock.dock` and `bunker.1` `no destructible building`, `SCR_BaseResupplySupportStationComponent needs a entity catalog manager` x2, the staff webhook URL, and `[LFDebug:Quantity] add failed: inventory rejected ...LF_Pack_Kolobok_Everon1989.et` from my own `itemgive`.

## Not done, and why

- Issues with a harness verb that I did not reach in the time: #5384 (hangar helicopter left out across a restart, garage Store row), #5337 (held car key), #4821 and #4300 (tool wear), #4407 (apprentice bonus), #4204, #4428, #4355, #5309 and #5512 (call my crew), #5319, #5325 (break HUD timer). The two-player proofs for them exist; they need a fresh session each.
- Anything already covered: pirate radio, boat contact, hideout ambience, gang marks, heist mask, prison clothes, clinic bed (all `2026-11-30-*.md`), the first-two-hours flow and the crew job (`2026-12-01.md`), and the batch 1 lines.

## Reproduce

```
tools\cli session up --mission island --roster 2 --clients 2 --profile full --hold 20 --wait --priority low
node agent-box\session.mjs downed-flow-proof ; node agent-box\session.mjs downed-call
node agent-box\session.mjs jail-clock-rejoin
node agent-box\harness.mjs --client 2 send cash 3 250 ; ... hurt 3 fall ; ... send revive 3 ; ... send checkpoint 7
node agent-box\harness.mjs --client 1 send walk Jasper 4578 10747          # answers ok, nobody moves (#5773)
node agent-box\session.mjs calendar-sound-proof ; node agent-box\session.mjs memorial-sound-proof
node agent-box\session.mjs first-flight --phase fly
node agent-box\session.mjs smoke-run                                       # includes the session restart
node agent-box\session.mjs first-flight --phase back
node agent-box\session.mjs pull tmp\pull-cr2 ; node agent-box\session.mjs down
```

Issues filed: #5773.

# Replay sweep, part 1: 0.4.0 Day 1 fixes (#5212) and chapter 1, Crew nights (#5213)

**Card:** IS-7, #5743 (parent #5649, decision D3 in `docs/roadmap/next-release-0.5.0.md`). The gate: a 0.5.0 chapter does not enter the release candidate until the 0.4.0 cards it builds on are replayed in a round or listed for the maintainer's checklist.
**Scope:** the 25 cards under #5212 (17 sub-issues) and #5213 (8 sub-issues), plus #5473 and #5474, the two cards the replay rounds themselves filed under #5212 (27 rows).
**Commit played:** `origin/main` at `c0777679` (compiled-ok), worktree `ws/slice-5743`. One session, `session up --mission island --profile full --clients 2 --roster 2 --hold 20 --wait`, 92 s boot, nobody queued; `session pull` before `session down`.
**Method:** every card gets one row. A card the 2026-11-30 and 2026-12-01 rounds already played on the real island is **replayed (earlier round)** and names that round, the line it read and its picture. A card nobody had played got a short step in this round (**replayed (this round)**), or is **listed for the human** with the reason. Agents never close or relabel `needs-playtest` issues; nothing here sets `verified`, and every card stays open.

## Result

| Result | Rows | Meaning |
|---|---|---|
| **Replayed, PASS** (or PASS in part, the rest named in the row) | 19 | Played on the island (this round or an earlier one); the log line or picture is in the row |
| **Replayed, PASS (test only)** | 1 | The step could not be reached in play; a green `LF_Test_*` backs it |
| **Replayed, FAIL** | 2 | A step does not hold; the issue named in the row carries it |
| **Listed for the human** | 5 | By ear, by eye, a police-roster F2, or no driver reaches the step yet |

**Failures become slice cards that morning.** Both failures already have an issue (#5473 and #5773), and so does the one finding from a played step (#5481), so this sweep files no new card. #5773 was fixed on 2026-12-01 (#5800, `walkplayer-owner`) after the round that found it, and its re-play is the first line of "Left for a person".

## Day 1 fixes, chapter #5212

| Card | What it does | Result | Evidence | Picture |
|---|---|---|---|---|
| #5227 | The police car pool's bay check counts a car by its origin | **Listed for the human** | The PR's step is "clock in as police on a fresh island world and press the car pool board". No harness proof draws a police car on the island: the medic pool is played (`ambulance-carry`, `casualty-call`), the police pool is not, and client 2 here was not past the clerk. The log line to read after the press: `[LFDebug:...] draw refused` must name the car. | none |
| #5228 | The arrival marker and objective line hide while cuffed or arrested | **PASS (test only)** | [2026-12-01-checklist](../rounds/2026-12-01-checklist.md): `LF_Test_WaypointHideCuffed` green; the harness cannot read the waypoint HUD. A maintainer who wants the picture cuffs a fresh arrival character and looks. | none |
| #5229 | The map's "Zoom out" label clears the scale bar; far-zoom clusters show a count | **PASS (this round)**, the clusters were not played | `map open`, `map pan 4335 10623 8`, `map status` -> `open=1 ppu=20 view_m=64`. The scale bar reads "0" and "50 m" with nothing over them, and the "Zoom in" and "Zoom out" buttons sit above the bar's left end, clear of both labels ([picture](../../../website/public/docs-images/replay-040-part-1/replay1_map_zoom_6.jpg)). The PR says the buttons sit *right of* the bar; they stand above it, so this is a note, not a failure. The count on a folded grey mark needs a far zoom and a place cluster, and was not played. | [map at 8 m](../../../website/public/docs-images/replay-040-part-1/replay1_map_zoom_6.jpg) |
| #5230 | The *Courier* prints a first edition in a fresh world | **PASS** | [2026-11-30-dryrun-h0](../rounds/2026-11-30-dryrun-h0.md) beat 11, a new world before any public event: "The Everon Courier, Week 48 edition", three stories, "Now hiring", "Shops open to newcomers". The first public event (an arrest) then replaces it, as the PR says. Related, open: #5639 (the crew-till story reads "a till"). | in that round |
| #5231 | Supermarket shelves stand stocked on the first visit to a fresh world | **PASS** | [2026-11-30-shelves](../rounds/2026-11-30-shelves.md): `store everon_sp_supermarket stocked: WaterBottle.et 66/66 shelf 66 ...` 5.6 s after registration; 402 copies on the shelves, 401 after a buy and a real `session restart`; no `nothing under`, no `was deleted`. | none |
| #5362 | Read the supermarket's first fill on the real Everon world (split from #5231) | **PASS** | Same round and lines as #5231 (the card is that read). | none |
| #5232 | Harness verbs: `hurt <id> fall` with no instigator, and `cash <id> <n>` | **PASS** | [2026-12-01-checklist-b](../rounds/2026-12-01-checklist-b.md): `cash 3 250` -> `[LFDebug:AgentHarness] cash 250 given ... (wallet now 350)`; `hurt 3 fall` -> `player ... is downed (by )`, `downed=1 life=INCAPACITATED`. | none |
| #5233 | Harness: `walk <player> <x> <z>`, `parkat <player>`, a hold that follows a proof | **FAIL (known, #5773)** | Same round: `send walk Jasper 4578 10747` answers `ok walkplayer ... left=26` and the player never moves for 30 s. The fix `walkplayer-owner` (#5800) merged on 2026-12-01 after that round, so this row is **not replayed since the fix**. `parkat <EntityName> 8` worked; `parkat <player>` and the hold were not run. | none |
| #5234 | The north camp at 22:00: the lamps read | **PASS** | [2026-11-30-part2](../rounds/2026-11-30-part2.md) item 8: `outpost-north-proof` on the full profile, clock at 22:00 to 23:00; the lit lamps are in the picture. | [22:00](../../../website/public/docs-images/round-2026-11-30-part2/camp-night-22.png) |
| #5235 | A prisoner's HUD jail clock is right at once after a rejoin | **PASS** | [2026-12-01-checklist-b](../rounds/2026-12-01-checklist-b.md): `jail-clock-rejoin` (269 s): `HUD jailclock= after the rejoin: shown@14:29 (869 s), 216 ms after the first jail= answer`; `jail clock written on take ... seconds=870`. | [Jail: 14:29 left](../../../website/public/docs-images/round-2026-12-01-checklist-b/jail_clock_after_rejoin.jpg) |
| #5349 | Session proof of the jail clock after a rejoin (the proof for #5235) | **PASS** | Same run as #5235 (the card is that proof). | same picture |
| #5236 | First-hour pay: apples and fishing about $380 an hour (D12) | **PASS (this round)**; tackle prices not read | `checkpoint 10`, `playermenu open next`, `ui text` on client 1: `Apple harvest $380/h · 456 m`, `Fishing $399/h · 340 m` (also Lumber $400/h, Mining run $450/h, Postal van run $480/h), the same as [2026-11-30-dryrun-h0](../rounds/2026-11-30-dryrun-h0.md) beat 5. The rod $30, bait $5 and the buy-back $12 and $2 are shop sheets that were not opened this round. | [F2 Next tab](../../../website/public/docs-images/replay-040-part-1/replay1_f2_next_7.jpg) |
| #5238 | A first booking's bail is capped at $1,500 (D13) | **PASS** | [2026-11-30-dryrun-h0](../rounds/2026-11-30-dryrun-h0.md) beat 8: at the cell phone `[LFDebug:JailBail] ... paid bail 1500 from the bank (left 1450)`, bank 2950 to 1450, `jail=0`, own clothes back. The second booking's $2,250 and a restart were not played. | in that round |
| #5240 | Replay round, part 1: restart cars, vault drill, duty NPC buttons, farming, fishing, premium buyer, bench repair | **PASS** (7 of 7) | [2026-11-30-part1](../rounds/2026-11-30-part1.md): every item has its log line and picture. Open from it: #5471. | in that round |
| #5242 | Replay round, part 2: gang marks, gang radio, jail chores and bed, furniture storage, laundering, saw drops, camp at night | **PASS in part** | [2026-11-30-part2](../rounds/2026-11-30-part2.md) and [part3](../rounds/2026-11-30-part3.md): five of eight PASS in part 2, the chores and the bars PASS in part 3. Not closed: the bed (#5473), furniture storage and the wash (#5474, #5481). | in those rounds |
| #5350 | F2 duty rows read the pay ladder ($400 police, $500 medic) | **Listed for the human** | The duty rows show to a player on the police or medic roster. Client 2 (police roster) had no F2 rows this round (`activities state` -> `rows=0`, no ID card). What ran: `tools\cli economy` prints `police ranks: patrol $350/h ... lieutenant $450/h`, `medic ranks: orderly $480/h ... doctor $560/h`, all under the top civilian row ($700/h). The F2 line itself was not read. | none |
| #5471 | Impound pad: the collected car stops 12 m out at a phone booth door | **Listed for the human** | Found in [2026-11-30-part1](../rounds/2026-11-30-part1.md): the harness driver stops with `gate_ahead_shut_door_Door_PhoneBooth_E_01_at_8.6m_ahead`. It needs one hand drive out of the lot to tell a real blocker from a too-strict driver check. | none |
| #5473 | Hospital bed: `clinic-bed-proof` reads the patient 0.00 m over the floor after the wake | **FAIL (known, #5473)** | [2026-11-30-part2](../rounds/2026-11-30-part2.md) item 4: `FAIL lay: the patient is 0.00 m over the floor after the wake, expected on the mattress (at least 0.3 m)`. Open; a human look at the bed settles bed miss against a proof that reads too early. Not re-run. | none |
| #5474 | Part 2 leftovers: jail chores, furniture storage, map bars, gang mark grey and leave, marked-note wash | **PASS in part** | [2026-11-30-part3](../rounds/2026-11-30-part3.md): chores PASS, bars PASS, the leaver PASS; [new-a2](../rounds/2026-11-30-new-a2.md) played the grey downed and cuffed marks PASS. Furniture storage stopped before the put and take; the wash stopped at #5481. | in those rounds |

## Chapter 1, Crew nights, #5213

| Card | What it does | Result | Evidence | Picture |
|---|---|---|---|---|
| #5219 | CN-1 Pack crew-job values, words and the rung 1b police minimum | **PASS** | [2026-12-01-checklist](../rounds/2026-12-01-checklist.md) line #5222: `crew-rob-island` 8 of 8, `take 1800 paid 1800 2/2`, two shares of 900 marked notes, a second start refused on the cooldown. The PR's "no police on duty" start was not played (the proof has an officer on). | none |
| #5220 | CN-2 Lookout and alarm feel: crew size in the alarm, the lookout's radio warning | **Listed for the human**, the alarm half **PASS** | The dispatch line names the crew: `one dispatch call naming 2 suspects` (same proof). The lookout half needs an on-duty officer walking into the till's radius with a lookout holding a tuned gang radio: three players, and the squelch is by ear. | none |
| #5221 | CN-3 Clerk and crew lines voiced | **Listed for the human** | By ear. The PR ships clips only; the till wiring is #5485. [2026-11-30-sound](../rounds/2026-11-30-sound.md) proved a voiced line starts with `--sound`, but not these clips at the till. | none |
| #5222 | CN-4 Town: crew tills at the Saint-Philippe and road fuel stations | **PASS (Saint-Philippe); the road kiosk listed for the human** | [2026-12-01-checklist](../rounds/2026-12-01-checklist.md): the job ran at `Fit_saint_philippe_fuel_crew_till`. The kiosk `Fit_roadfuel_fuel_crew_till` (reach and wall clipping) is a `look`. Open: #5640 (a fuel-station robbery is dispatched as "Saint-Philippe bus line"). | none |
| #5223 | CN-5 Proof `crew-rob-island` | **PASS** | The proof is the card: 8 of 8 in [2026-12-01-checklist](../rounds/2026-12-01-checklist.md) (two clients rob, split, the alarm reaches dispatch). | none |
| #5224 | CN-6 `economy` crime line for the crew till | **PASS (this round)** | `tools\cli economy`: `CRIME Fuel crew till (rung 1b):  $942/h, band $800 to $1100, in band, above high rung`, and the crew evening line `$1063/h (assumed), band $1000 to $1500, in band`. | none |
| #5225 | CN-7 The heist mask, sold at the south outpost | **PASS** | [2026-11-30-new-a2](../rounds/2026-11-30-new-a2.md) beat b: bought, `wear LF_HeistMask`, picture worn, the wanted report shows the face hidden. The sale at Marcel's crate was played in [new-a](../rounds/2026-11-30-new-a.md). | in those rounds |
| #5226 | CN-8 The store safe as a crew job | **PASS** | [2026-11-30-new-a](../rounds/2026-11-30-new-a.md) beats 3a and 3b (the rows and a start with one officer, crew of two), and [new-a2](../rounds/2026-11-30-new-a2.md) beat d (no officer refused). | the safe rows, in new-a |

## Left for a person

1. **Re-play #5233** (`walk <player> <x> <z>`) now that #5800 is in; ten seconds in a session.
2. **A police-roster F2 and a police car draw** (#5350, #5227): arrive as a constable through the clerk, open F2 Next (expect Police duty $400/h, Medic $500/h, both under $700/h), then press the car pool board; the log must not say `draw refused`.
3. **The bed and the impound lot** by eye (#5473, #5471): lay a patient and look at the mattress; drive the collected car out of the lot.
4. **By ear** (#5221, and the lookout's squelch of #5220): the clerk's and crew's lines at the till, the lookout's radio warning.
5. **The road fuel kiosk till** (#5222): `tools\cli look` or stand at `Fit_roadfuel_fuel_crew_till`.
6. **Three loose steps of replayed cards**: the folded-place count on the map at a far zoom (#5229), the second booking's $2,250 and a restart after bail (#5238), the Seed & Feed rod and bait prices and the buy-back (#5236).

## Reproduce this round

```
tools\cli session up --mission island --profile full --clients 2 --roster 2 --hold 20 --wait
node agent-box\harness.mjs --client 1 send checkpoint 10
node agent-box\harness.mjs --client 1 send playermenu open next
node agent-box\harness.mjs --client 1 send activities state
node agent-box\harness.mjs --client 1 ui text
node agent-box\harness.mjs --client 1 send map open
node agent-box\harness.mjs --client 1 send map pan 4335 10623 8
node agent-box\harness.mjs --client 1 ui-shot replay1_map_zoom
node agent-box\session.mjs pull tmp\pull5743   # before down
node agent-box\session.mjs down
tools\cli economy
```

`activities state` reads `rows=0` until the F2 Next tab has been opened and the character holds an ID card (`checkpoint 10` gives it); `next-activities-proof` fails in an unarrived session for that reason, which is the proof's setup, not the game (#5612).

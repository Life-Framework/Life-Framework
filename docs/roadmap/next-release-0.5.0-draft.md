# Next release: 0.5.0 (scope draft)

**Draft for the maintainer. Not a sliced plan.** Nothing in this file is an issue, a slice card or a dispatch. The
house rule holds: the maintainer reads this, answers or accepts the decisions in section 7, and only then does one
planner cut slice cards in the format of the [0.4.0 week plan](next-release-0.4.0.md). Card counts below are
estimates for sizing, not cards.

Sources: the [Correctional Center survey](../everon/places/prison/README.md) (#5330, PR #5626, its 10 open
questions); the [0.4.0 plan](next-release-0.4.0.md) section "What waits for 0.5" and decisions N37 to N49 of the
[0.3.0 plan](next-release-0.3.0.md); the [0.4.0 notes](../releases/0.4.0-notes.md) "Known issues / not yet played
live"; items flagged during the 0.4.0 week (listed in section 3); the scopes for
[police](scopes/police/experience-scope.md) (P1 to P11, tow and impound), [gangs](scopes/gangs/experience-scope.md)
(T1 to T6), [crime](scopes/crime/experience-scope.md) (the reserve, K6 and G1 to G9) and
[ownership](scopes/ownership/hideouts.md); and the open M7 and M8 epics (`gh issue list --milestone`, read only).

**In numbers (estimate).** Six chapters, about 70 must-have cards and a verification chapter that is half rounds and
half fix cards. The same week shape as 0.4.0: about eight agents, a release candidate on the Saturday, a third of the
lanes kept for fix cards. Target week: Mon 2026-12-07 to Sun 2026-12-13, or the week after if 0.4.0 fixes run long
(D1).

## 1. The pitch

0.4.0 ends at hour 25 with a crew that has a hideout, a press, a helicopter on the legal side and one rare break at
the station cell. Past that, nothing on the island changes hands and nothing is at stake for long. **0.5.0 adds hours
25 to 40 and makes the island contested.** Sentences over ten minutes are served at the Everon Correctional Center
on the east coast: an officer drives the prisoner there, the prisoner works the laundry for commissary tokens and
calls one friend from the visitor phone. Gangs raise poles in village squares and take a cut of illicit sales there,
on top of the wars and contested sites that already ship. At the top of the crime ladder a crew of four buys the reserve depot's rota at
an outpost and hits the armored cash boxes, against every officer on duty. Police get the tow truck, the impound lot
and the transport run, so a duty shift has jobs that are not only arrests. Workers on the legal side get supply runs
that vary by day and long chain steps that run while they do something else.

### Hours 25 to 40

| Hour | What the player does | Chapter | Hook into the next hour |
|---|---|---|---|
| 25 to 27 | **Crew:** a member caught with three cartons draws 20 minutes. An officer cuffs, logs a transfer and drives the van 5 km to the Correctional Center gate. **Officer:** the transport run pays inside the duty cap; a tow call clears a car left on the Saint-Philippe road | 1, 5 | The prisoner hears the yard: "The laundry pays in tokens" |
| 27 to 29 | Inside: prison coverall, property bag at the gate, laundry and kitchen shifts take a minute each off the term (up to 40%), tokens buy coffee and cigarettes at the hatch, one call to a friend's pager | 1 | The warden: "Behave and you're out by supper" |
| 29 to 32 | The crew raises its pole on Meaux square. A rival raises at it; the holder hears it on the gang radio and has 30 minutes to answer. Street tax lands in the fund from every carton sold in the village | 2 | A rival declares a war at the registry desk |
| 32 to 35 | A lapsed war declaration now costs the loser a pole; the crew holds three villages and the tax pays the barn's rent. **Worker:** the supply board offers a different run each day (lighthouses, the quarry office, a fishing camp); spirits age in the barrel overnight | 2, 4 | Marcel: "The depot's rota changes Sundays. I can get you a copy" |
| 35 to 38 | The reserve rota from the outpost, a week of prep: the getaway truck, the substation, four members, a lookout. The night of the run: the outer door, the inner vault, four armored cash boxes carried two-handed to the Ural | 3 | The *Courier*: "Reserve depot hit; police seek four" |
| 38 to 40 | Washing the reserve money takes days at the laundering station. Police chase with the helicopter (lieutenant and pilot license) and tow the abandoned truck. Recaptured robbers serve their time at the Correctional Center | 3, 5, 1 | Past 40: named drug chains (policy), detective work, houses built by hauling (0.6) |

**Solo and quiet-server fallbacks.** Prison life needs only the prisoner. The supply board, timed chain steps, tow
calls and the turf tax need nobody else. A pole can be raised with no rival online. The reserve needs a crew of four
and police on duty by design; it is the server's event, not the evening's routine.

## 2. Goals

1. **Ten or more hours of new play** between hour 25 and hour 40, each hour with a solo path.
2. **Stakes that last.** Prison time with something to do, turf and a hideout that can be lost, a heist that takes
   a week. Every one is saved and survives a restart (proven with `wt e2e` or a real restart).
3. **Police play that is not only arrests:** transport, tow and impound, the helicopter, recapture.
4. **Pay down the verification debt.** 948 open issues carry `needs-playtest` on 2026-12-01 (779 of them slice
   cards). 0.5.0 ships no chapter until its chapter's merged cards from 0.4.0 are replayed or reverted (chapter 6, D3).
5. **Everything heard, not only logged.** Every voiced line and sound added in 0.3.0 and 0.4.0 is checked by ear once
   (chapter 6, D4).

Standing rules that do not change: the pay ladder (section 5), in-world over pop-ups (the only new full screens are
paperwork: the transfer log, the war declaration and the rota papers), US English on every readable surface, vanilla
assets first, every new place has a purpose, the core and pack red line, map independence through `LF_Places`, and
no other server's name anywhere.

## 3. What 0.4.0 left open (inputs)

| Item | Source | Where it goes |
|---|---|---|
| The Correctional Center site, 10 open questions | survey #5330, PR #5626 | Chapter 1; questions are D5 to D12 |
| Prison clothes shipped at the station cell (BB-16, PR #5560; orange coverall PR #5601) | 0.4.0 notes | Chapter 1 reuses the property bag at the compound gate |
| Per-prisoner numbers: the coverall prints one fixed "NO. 4471" for everyone (PR #5601) | flagged during 0.4.0 | Chapter 1: each prisoner's coverall shows their own booking number |
| The 24-hour recapture bar across a restart, not replayed | 0.4.0 notes | Chapter 6 round |
| Booking: no "Take the time" row for over a minute after gang marks (2 of 3 sessions) | 0.4.0 notes | Chapter 6 fix card, Day 1 |
| A fifth and further hideout sites | HO-18 (#5322) shipped the hilltop mast as the fourth; N42 asked for five. Wars, the war desk and contested-site capture already ship (PRs #2731 to #3551, #4539) | Chapter 2: one or two new contested sites on the existing capture rules (D17) |
| Reserve vault building | #2283, #4153, `reserve_vault` safe type; the bank bag is $15,000 for a crew of 3 (PRs #5508, #5511, #5566) | Chapter 3 |
| Timed chain steps for other chains | #5519 shipped them for tobacco | Chapter 4: spirits aging, juice, timber seasoning |
| Boat crate north row: the north outpost has no boat row, so a boat crate there sells at the $230 crate row (PR #5606) | 0.4.0 economy decisions | Chapter 4 |
| Sell part of a crate and keep the rest (a carried sack or crate already sells whole from the first row, PR #5576) | flagged during SO-15 | Chapter 4, low priority |
| Drops and supply variety: one crate type, one route per lighthouse (the per-hauler day ships, PR #5606) | WW-19 (#5299), SO-15 | Chapter 4 supply board |
| Pascal, the getaway driver and the fuel attendant checked by log, not by ear | 0.4.0 notes, rounds 2026-11-24 to 12-01 | Chapter 6 by-ear pass |
| Flying, furniture storage, laundering to the end, the Saturday boat: not played by a human | 0.4.0 notes | Chapter 6 rounds and the maintainer's checklist |
| The open `needs-playtest` list (948, 779 slices) | `gh issue list --label needs-playtest` | Chapter 6 (D3) |
| Regression still labelled: #3464 (#5065 is fixed by PR #5070; the label needs a replay, not a card) | `gh issue list --label regression` | Day 1 replay |

## 4. The chapters

Six chapters plus a Day 1 fix block. Each chapter lists what a player does, the existing code it builds on, the
scope cards it draws from, and an estimate. The planner turns each into cards after D-answers.

### Day 1 fixes (may start before approval, like 0.4.0)

The 0.4.0 Sunday fixes with `--base release-0.4.0`, then on main: the booking row delay after gang marks, the
24-hour bar restart replay, a replay of #3464 and #5065, and whatever the 0.4.0 RC session finds. About 8 cards.

### Chapter 1. Doing time (the Correctional Center; N38, N39, N40; police P1 to P11)

**What a player does.** A prisoner with more than ten minutes left is driven to the compound by an officer, changes
into the coverall at the gate, works the laundry, kitchen or workshop for time off and commissary tokens, buys coffee
or cigarettes at the hatch, makes one visitor-phone call to a friend's pager, and walks out of the gate to collect
their clothes from the property clerk. The officer earns the transport inside the duty cap. A break at the compound
is the stretch goal (D12); the station-cell break from 0.4.0 stays.

**Builds on.** `LF_PrisonProperty`, `LF_JailWork`, the jail clock and HUD, `LF_PrisonBreak*`, the pager, the
transfer log as paperwork.

**Parts.** Custody tier and the 10-minute split (P1); the transfer run, saved mid-drive (P2); property at the gate
(P3, reusing PR #5560); prison work at three stations (P4); commissary tokens (P5); the visitor phone (P6); warden,
cook, property clerk and inmates with voiced lines (P7); a wall survey card first, then the site kit (P8, D6);
ambience (P9); the town pass (P11); the `Restricted` zone and the `Prison` place kind; each prisoner's coverall
shows their own booking number instead of the fixed "NO. 4471" (PR #5601). F2 "My file" (P10) already ships (PRs
#4759, #4801); it only gains a "time served at the Correctional Center" line. **About 17 cards.**

### Chapter 2. Turf (gangs T1 to T6; N42, N43)

**Already shipped, not proposed again.** Declared wars with the war desk, the war sheet, the war board and a restart
payload (PRs #2731, #2774, #2776, #2778, #2786, #3057); contested sites with capture scoring, the capture bar, alerts,
rent and the holder's flag (PRs #2803, #2814, #2829, #2938, #3550, #3551, #4539). Chapter 2 adds the village layer on
top.

**What a player does.** A gang raises its pole on a village square and holds it; a rival raises at it and the holder
hears it on the radio; a held village pays 10% of illicit sales there into the fund, capped. A lapsed war declaration
forfeits a pole (today it only starts a cooldown). Police take a flag down for $100. Inactive gangs lose poles and
leases after 7 days.

**Builds on.** Gang flags (#4147), gang radio, `LF_OrgWars`, `LF_ContestedSites`, `LF_Hideout*`.

**Parts.** Turf pole rules, saved holder (T1); forfeit on a lapsed declaration (T2); street tax (T3); notices (T4);
police take-down (T5); six poles placed (T6); one or two new contested sites on the existing capture rules, if D17
says so; settle how a leased 0.4.0 hideout and a contested site on the same ground interact (D17); proof `turf-pole`
with two gangs on two clients. **About 11 cards.**

### Chapter 3. The reserve (crime K6, G1 to G9; #2283, #4153, #1024)

**What a player does.** A crew buys the rota papers at an outpost (underworld tier 3), learns the guard shift, and
prepares a week: a truck, a lookout, the substation down the road. On the night, the outer door, the inner vault
(the existing `LF_BankVault.et` with `m_sSafeType "reserve_vault"`), four armored cash boxes carried two-handed to a
Ural. The alarm calls every officer on duty. The take is marked money that must be washed over days.

**Builds on.** `LF_VaultDrill`, the safe-type table, the robbery ladder, the big-job lock, laundering, the heavy
carry, the event timer line.

**Parts.** Site scout and building fit-out (D13); the rota papers; the armored cash box (a Blender build, the only
new model); the substation cut; the depot guard NPCs; payout and laundering numbers (D14); the *Courier* story;
proof `reserve-run` (4 robbers vs police, two clients plus harness actors). **About 14 cards.**

### Chapter 4. Supply and craft (wishlist: drops variety; 0.4.0 flags)

**What a player does.** The worker's supply board offers a different run each day (lighthouses, the quarry office,
a fishing camp, the north outpost), so the helicopter and the truck have more than one route. Spirits age in the
still-barn barrel overnight, juice ferments, timber seasons at the yard: steps that run while the player does
something else and are worth more for the wait. On the crime side the weekly boat crate sells at the north outpost
too (its own boat row, below the south's $1,500). Weekly boat contents vary by week.

**Builds on.** Timed steps (PR #5559), `LF_SupplyRun*` with the per-hauler day (PR #5606), `LF_BoatContact*`,
`LF_OutpostBuyer` (`BoatRowFor`).

**Parts.** Timed rows for moonshine, juice and timber (one card each, with an `economy` line); the supply board with
a rotating table; two or three new drop sites; boat crate north row; rotating boat contents; proof `supply-week`.
Low priority, nice-to-have only: sell part of a crate and keep the rest (a crate already sells whole from the first
row, PR #5576). **About 11 cards.**

### Chapter 5. Rank and file (police tow, impound, transport, helicopter; N47; police R6, R7)

**What a player does.** An officer takes a tow call, hooks a car to the tow truck and brings it to the impound lot;
the owner pays the existing impound fee (the lot, its exit and the fee already ship: PRs #5143, #5496; the fee is a
money sink, never paid to the officer). What is new is the tow itself. The transport
run from chapter 1 is a duty job. A lieutenant with a pilot license draws the police helicopter for a chase. Pay
stays the lowest rung: these are capped outcome bonuses, not a raise.

**Builds on.** `LF_PoliceCarPool`, the hangar pad, the pilot license, the liveries pipeline, the front counter.

**Parts.** Tow truck livery and the tow action (the scope's "carry/attach, or impound after a tow action", D15); a
tow call on dispatch; police helicopter livery and rank gate; `economy` lines that prove the cap; proof
`tow-and-impound`. **About 8 cards.**

### Chapter 6. One island, heard and played (verification, cohesion, release)

**What a player does.** Finds the new hours through F2 rows, rumors and the *Courier*, as in 0.4.0. Behind that,
this chapter is the quality budget: the needs-playtest debt, the by-ear pass and a human-length run.

**Parts.** Checkpoint saves for hours 25, 30 and 35; F2 rows, rumors, *Courier* columns, F3 pages for prison, turf,
the reserve and towing; daily two-client rounds; a **replay sweep** that walks the 0.4.0 chapter epics' merged cards
and either replays each in a round or files it for the maintainer's checklist (D3); a **by-ear pass** on a machine
with a sound device: Old Pascal, the getaway driver, the fuel attendant and clerk, the flight instructor and dealer,
Marcel, the pirate radio, hideout beds, the siren (D4); the Saturday full run, release notes, the version bump.
**About 16 cards plus rounds.**

### Nice-to-have pull order (sketch)

The compound break (D12), boat extraction at the quay (D9), a new contested site (D17), sell part of a crate (D19), the detective desk (#1035), the
hospital robbery (#4154), mastery outfits (N48), playtest-town parity for the pole and the tow.

### What waits for 0.6 (and why)

| What | Why not now |
|---|---|
| Named drug chains, landings, informants (#4152, N37, N44) | The Workshop policy check (N37) has no recorded answer; D16 |
| Houses built by hauling, plots, persistent placements (#807, #1032, M8) | A new ownership system; 0.5.0 is about stakes on what exists |
| Residents on timetables (#991, #992) | Large; the island needs the stakes first |
| Garage slots and personal lockers (#774, #776) | Useful, but no 25-to-40 hour beat needs them |
| The convoy and evidence-locker jobs (#773, #771, #1023) | They sit beside the reserve on the ladder; one top-tier heist per release |

## 5. Pay ladder (unchanged rules, new rows)

- **Police** duty stays $350 to $450 an hour, the lowest paid. Transport, tow and recapture are bonuses inside the
  duty cap. Fines, impound and bail go to the town treasury.
- **Medics** stay $480 to $600 an hour.
- **Civilian trades** stay above police at the same stage; the supply board and aged goods sit on the master rung,
  above medics at the top.
- **Crime** sits above the civilian rung at the same stage with more swing: street tax is capped per day, the reserve
  pays the most on the island but takes a week, four people and days of laundering, and a failed run pays nothing and
  costs prison time.
- **Prison** work pays tokens, not money, and they expire at release.

`economy` gets a line for every new row; any row that leaves its rung fails the chapter.

## 6. Dependencies and risks

### Dependencies

| Chain | Needs first | Note |
|---|---|---|
| Chapter 1 site work | A wall survey and `look --interior` on b32/b35 (D6, D7) | The kit cannot be planned before both |
| Prison transport | The road from Saint-Philippe driven end to end | The survey inferred it from splines only |
| Chapter 2 poles | The existing war and contested-site code (`LF_OrgWars`, `LF_ContestedSites`) | Poles reuse the site scoring; read it before planning |
| Chapter 3 payout | The bank bag at $15,000 for 3 (PRs #5508, #5511, #5566) | The reserve sits one rung above it |
| Chapter 3 site | A scout for a walled site outside a town (D13) | #2283 has no site |
| Chapter 5 tow | The vehicle carry and attach path, or an action-based impound (D15) | An engine question first |
| Chapter 6 replay sweep | The 0.4.0 RC and its fixes | Starts the Monday after the release |

### Risks

| Risk | Effect | Mitigation |
|---|---|---|
| The compound's wall has gaps or does not enclose the useful buildings | Prisoners walk out; the kit grows | D6, D8: use inside buildings first; fill gaps with the kit, not a new wall |
| Barracks interiors are unusable | No cells | D7: an interior kit inside the shell, or the fallback site (D11) |
| A 5 km drive per sentence is a chore for police | Nobody transports | D10: transfer only above 10 minutes left; no officer in 5 minutes means the cell cap applies |
| Small server: four robbers and enough police rarely meet | The reserve never runs | D14: police weight, not a head count; the rota is valid for a week |
| Turf punishes the inactive and new gangs | A new gang loses its first hideout overnight | D17: a leased hideout is not capturable while its lease is paid |
| The verification debt grows faster than rounds clear it | Another release with a long "not replayed" list | D3: a chapter does not ship until its cards are replayed or listed for the human |
| No machine has a working sound device for agents | The by-ear pass cannot run | D4: the maintainer's ear on 0grind is the fallback, with a checklist |
| Persistence load: custody, poles, wars, captured hideouts, the reserve prep | Restart bugs | Each is a section payload with an e2e; interrogate every one |

## 7. Open decisions for the maintainer

"Accept all" takes every recommendation. With no answer within a day of review the recommendation holds, and the
lead says so.

1. **D1 The window.** 0.5.0 runs Mon 2026-12-07 to Sun 2026-12-13, RC on Saturday. *Why:* the same shape that
   produced 0.4.0; if the 0.4.0 fixes are still open on the Monday, slip one week instead of shrinking the replay.
2. **D2 The cut.** Ship the six chapters above; named drugs, built houses, residents, lockers and the other heists
   wait for 0.6. *Why:* one theme (stakes on the island) and about the card count of 0.4.0.
3. **D3 The verification gate.** A 0.5.0 chapter does not enter the RC until the 0.4.0 cards it builds on are
   replayed in a round or listed for the maintainer's checklist. Agents never close `needs-playtest` issues; they
   record the replay. *Why:* 948 open `needs-playtest` issues is the biggest quality risk, and 0.5 builds on 0.4.
4. **D4 By-ear pass.** One card on a machine with a sound device; if none can play sound, a by-ear checklist for the
   maintainer on 0grind (Pascal, the driver, the fuel attendant, the clerk, the flight instructor and dealer, Marcel,
   the pirate radio, the hideout beds, the siren). *Why:* every voice from two releases is still only proven in logs.
5. **D5 Name and kind (survey Q1).** Call it "Everon Correctional Center" in the pack table and mark it
   `Restricted` on the map; the core sees only the `Prison` place kind. *Why:* players need a name to be told where
   they are going, and the map label `Military Base` is not one.
6. **D6 The wall (survey Q2, Q4).** One wall-survey card first (island dump by `Wall_*` and fence prefabs plus a gate
   camera walk). Do not grow the wall: use the buildings inside it (b40 laundry and kitchen, b13/b14 infirmary and
   phone room), leave b39 and b75 outside as the staff garage and the van bay. *Why:* a new wall is the biggest
   placement risk on the site, and the inside buildings are enough.
7. **D7 Interiors (survey Q3).** Run `look --interior auto` on b32 and b35 before any cell card; if the barracks
   have no usable rooms, cells are an interior kit inside the shell with `DoorSet_PrisonCell_L_EXT_B`. *Why:* the
   dossier has only door counts.
8. **D8 Dragon's teeth and rubble (survey Q7).** Keep the teeth as dressing outside the fence; clear only rubble
   inside the fence line or on a used plot, in the town pass, with an allow-list row for the rest. *Why:* they read
   as the site's military past and cost nothing.
9. **D9 The sea (survey Q5, Q9).** The van is the transport route. The quay is scenery and guarded; a prisoner who
   leaves the restricted zone outside a break counts as an escapee (tracked and recaptured like a break). A boat
   extraction at the quay is a nice-to-have for the compound break. *Why:* swimming out must not be a free release,
   and a boat transport adds a second route to build and prove.
10. **D10 The sentence cut-off (survey Q6, N39).** The station cell takes sentences up to 10 minutes; above that the
    prisoner is transferred, but only while more than 10 minutes remain at transfer. If no officer starts the
    transfer within 5 minutes, the prisoner serves in the cell with the 0.4.0 cell cap of 15 minutes. The prison cap
    is 30 online minutes, with up to 40% worked off. *Why:* no 5 km drive for a short term, and a quiet server never
    leaves a prisoner waiting for a van.
11. **D11 Fallback site (survey Q8).** Survey 5355, 10543 only if the compound fails the wall survey or the
    placement audit. *Why:* the compound fits on what is known; a second survey now is wasted work.
12. **D12 The compound break.** Nice-to-have, first in the pull order, on the 0.4.0 break rules; the station-cell
    break stays as is. *Why:* the transport and prison life must work before anyone breaks
    out of it.
13. **D13 The reserve site.** Scout a walled site outside a town with a substation within 500 m; the depot is a
    fit-out of an existing vanilla compound, in-world text "reserve depot". *Why:* no new building model, and #2283
    has no site yet.
14. **D14 Reserve numbers.** Crew of 4 from one gang, police weight 3 on duty (a sergeant or above counts double),
    rota papers $1,500 at the north outpost at underworld tier 3, valid 7 days; 4 armored boxes of $10,000 marked
    money each; one run per real day server-wide; laundering at the existing rate. *Why:* the bank heist pays
    $15,000 to three; the reserve doubles it per head for one more person and a week of prep, and police weight
    instead of head count lets it run on a small server.
15. **D15 Towing.** "Tow" is an action at a hooked car that sends it to the impound lot once the tow truck reaches
    the lot, not a physics carry. The existing impound fee and release path stay; the officer gets a capped $50
    bonus. *Why:* attach physics is the riskiest engine work in the chapter, and the player sees
    the same result.
16. **D16 Named drugs (N37).** Still out of 0.5.0. The lead asks the Workshop policy question in writing during
    the week; without an answer, 0.6.0 adds one more untaxed or period chain instead. *Why:* no recorded answer
    exists, and the tobacco and moonshine chains already fill the press and the barrel.
17. **D17 Turf numbers (T1 to T5, N43).** Six poles in village squares; 30-minute raise; 10% street tax capped at
    $1,500 per pole per real day; police take-down $100 inside the cap; poles and leases lost after 7 days of no
    member online. The farm compound and the hilltop mast are both leased hideouts (0.4.0) and contested sites
    (earlier): while a lease is paid the site cannot be captured; an unleased one follows the existing capture
    rules. One new contested site, not two, and only if the round shows gangs fighting over the existing ones.
    *Why:* stakes without punishing a gang that has a quiet week, a cap that keeps the tax under the reserve and the
    chains, and no new sites before the shipped capture loop has been played.
18. **D18 Timed steps.** Moonshine ages 8 hours (real time, offline counts), juice 2 hours, timber 4 hours; an aged
    good sells about 25% above the unaged one. *Why:* long steps reward coming back, and the bonus keeps the chains
    above the police rung.
19. **D19 Supply and crates.** The supply board rotates three runs a day from five sites; the boat crate gets its
    own north row at 85% of the south's $1,500. Selling part of a crate is low priority and only pulled if a round
    shows players wanting it. *Why:* variety for the helicopter and truck, and a second outlet for the boat.

---

Chapters proposed: 6 (Doing time, Turf, The reserve, Supply and craft, Rank and file, One island heard and played)
plus a Day 1 fix block. Decisions listed: D1 to D19.

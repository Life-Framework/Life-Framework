# Next release: 0.5.0 (the week plan)

**Approved.** The maintainer approved the scope draft (PRs #5627, #5628) on 2026-12-01 and every recommendation in
section 7 stands as decided. The plan is cut into cards: epic **#5642**, the Day 1 block **#5643** and chapters
**#5644** to **#5649**, 107 slice cards. **Every card carries `hold`** (D1): the build week is Mon 2026-12-07 to Sun
2026-12-13, after the 0.4.0 release, and the lead lifts the holds day by day (section 5). Nothing is dispatched before.

Sources: the [Correctional Center survey](../everon/places/prison/README.md) (#5330, PR #5626); the
[0.4.0 plan](next-release-0.4.0.md) "What waits for 0.5" and decisions N37 to N49 of the
[0.3.0 plan](next-release-0.3.0.md); the [0.4.0 notes](../releases/0.4.0-notes.md) "Known issues / not yet played
live"; the scopes for [police](scopes/police/experience-scope.md), [gangs](scopes/gangs/experience-scope.md),
[crime](scopes/crime/experience-scope.md) and [ownership](scopes/ownership/hideouts.md).

**In numbers.** Six chapters plus a Day 1 block: 102 must-have cards and 5 nice-to-have cards. About eight agents, a
third of the lanes kept for fix cards from the daily rounds, the RC on Saturday 12-12, the release on Sunday 12-13.

| Chapter | Issue | Cards | Longest chain |
|---|---|---|---|
| Day 1 fixes | #5643 | 3 | 45 min |
| 1 Doing time | #5644 | 24 (1 nice) | 315 min (270 must-have) |
| 2 Turf | #5645 | 19 (1 nice) | 210 min (165 must-have) |
| 3 The reserve | #5646 | 18 | 270 min |
| 4 Supply and craft | #5647 | 14 (1 nice) | 240 min (195 must-have) |
| 5 Rank and file | #5648 | 8 | 195 min |
| 6 One island, heard and played | #5649 | 21 (1 nice) | 225 min |

## 1. The pitch

0.4.0 ends at hour 25 with a crew that has a hideout, a press, a helicopter on the legal side and one rare break at
the station cell. Past that, nothing on the island changes hands and nothing is at stake for long. **0.5.0 adds hours
25 to 40 and makes the island contested.** Sentences over ten minutes are served at the Everon Correctional Center
on the east coast: an officer drives the prisoner there, the prisoner works the laundry for commissary tokens and
calls one friend from the visitor phone. Gangs raise poles in village squares and take a cut of illicit sales there,
on top of the wars and contested sites that already ship. At the top of the crime ladder a crew of four buys the
reserve depot's rota at an outpost and hits the armored cash boxes, against every officer on duty. Police get the tow
truck, the impound run and the transport run, so a duty shift has jobs that are not only arrests. Workers on the legal
side get supply runs that vary by day and long chain steps that run while they do something else.

### Hours 25 to 40

| Hour | What the player does | Chapter | Hook into the next hour |
|---|---|---|---|
| 25 to 27 | **Crew:** a member caught with three cartons draws 20 minutes. An officer cuffs, signs the transfer log and drives the van 5 km to the Correctional Center gate. **Officer:** the transport run pays inside the duty cap; a tow call clears a car left on the Saint-Philippe road | 1, 5 | The prisoner hears the yard: "The laundry pays in tokens" |
| 27 to 29 | Inside: the coverall with their own number, property bag at the gate, laundry and kitchen shifts take a minute each off the term (up to 40%), tokens buy coffee and cigarettes at the hatch, one call to a friend's pager | 1 | The warden: "Behave and you're out by supper" |
| 29 to 32 | The crew raises its pole on Meaux square. A rival raises at it; the holder hears it on the gang radio and has 30 minutes to answer. Street tax lands in the fund from every carton sold in the village | 2 | A rival declares a war at the registry desk |
| 32 to 35 | A lapsed war declaration now costs the loser a pole; the crew holds three villages and the tax pays the barn's rent. **Worker:** the supply board offers a different run each day; spirits age in the barrel overnight | 2, 4 | Marcel: "The depot's rota changes Sundays. I can get you a copy" |
| 35 to 38 | The reserve rota from the north outpost, a week of prep: the getaway truck, the substation, four members, a lookout. The night of the run: the outer door, the inner vault, four armored cash boxes carried two-handed to the Ural | 3 | The *Courier*: "Reserve depot hit; police seek four" |
| 38 to 40 | Washing the reserve money takes days at the laundering station. Police chase with the helicopter (lieutenant and pilot license) and tow the abandoned truck. Recaptured robbers serve their time at the Correctional Center | 3, 5, 1 | Past 40: named drug chains (policy), detective work, houses built by hauling (0.6) |

**Solo and quiet-server fallbacks.** Prison life needs only the prisoner. The supply board, aging steps, tow calls and
the street tax need nobody else. A pole can be raised with no rival online. The reserve needs a crew of four and police
weight 3 on duty by design; it is the server's event, not the evening's routine.

## 2. Goals and standing rules

1. **Ten or more hours of new play** between hour 25 and hour 40, each hour with a solo path.
2. **Stakes that last.** Prison time, turf and leases that can be lost, a heist that takes a week. Every one is a
   section payload and survives a restart (`wt e2e` or a real restart): DT-4, DT-6, DT-8, DT-11, TU-1, TU-6, RV-12, SC-1.
3. **Police play that is not only arrests:** transport, tow and impound, the helicopter, recapture.
4. **Pay down the verification debt** (D3): chapter 6 replays the 0.4.0 chapters' merged cards or lists them for the
   maintainer before a 0.5.0 chapter enters the RC.
5. **Everything heard, not only logged** (D4): IS-12.

Standing rules: the pay ladder (section 6), in-world over pop-ups (the only new full screens are paperwork: the transfer
log and the rota papers), US English on every readable surface, vanilla assets first (the armored cash box is the one
new model), every new place has a purpose, the core and pack red line, map independence through `LF_Places`, and no
other server's name anywhere.

**Town and island cards.** Every card that writes an island layer owns one slot and names its worktree
`town-draft-<place>-<slot>` (branch `ws/town-draft-<place>-<slot>`, `validate-island-zones`). Dossier radii stay
tight: the prison 100 m, the reserve depot 80 m, the two new villages 60 m, and Montignac's existing 300 m is not
widened for a pole. Each new place gets a mapping-only card the lead merges before any fit.

**Persistence cards** follow the section rule (`docs/persistence.md` "Sections"): a `LF_<Area>SavePayload :
LF_SavePayload` in its feature folder, its own `Version()`, `OnAbsent()`, the shape locked with
`validate-record-shapes --update`, an e2e restart and an interrogate review.

**Pay rows.** Every new pay row names its `economy` line: duty bonuses in RF-7, street tax in TU-17, the reserve in
RV-11, aged goods, the supply board and the north boat row in SC-12. `tools/lib/economy-crime.mjs` is owned by TU-17,
RV-11 and SC-12: the lead runs those three one after another (the only cross-chapter shared file).

## 3. Day 1 fixes (#5643)

The 0.4.0 Sunday fixes go first with `--base release-0.4.0`. These cards follow on main; whatever the 0.4.0 RC
session finds becomes more cards under #5643 on Sunday 12-06.

| Key | Issue | Card | Owns (main) | Min | Model | Risk | Depends |
|---|---|---|---|---|---|---|---|
| FX-1 | #5650 | The booking desk shows "Take the time" at once after gang marks **(blocker)** | `Police/LF_JailBooking.c` | 45 | opus | replication | - |
| FX-2 | #5651 | The 24-hour recapture bar survives a restart **(blocker)** | `Police/LF_PrisonBreakOutcome.c` +1 | 45 | opus | persistence | - |
| FX-3 | #5652 | Replay the open regression #3464 and the fixed #5065 | `docs/playtest/rounds/2026-12-07-regressions.md` | 45 | sonnet | - | - |

## 4. The chapters

Card keys: `DT-` doing time, `TU-` turf, `RV-` the reserve, `SC-` supply and craft, `RF-` rank and file, `IS-` one
island. Owns paths start under `addons/LifeFramework/Scripts/Game/Feature/` unless they start with `pack/`
(= `addons/LF_Everon1989/`), `tools/`, `agent-box/` or `docs/`; `+N` means N more owned files (the issue lists them).
Each card is at most 45 min / 60 calls ([slice card](../process/slice-card.md)).

### Chapter 1. Doing time (#5644)

A prisoner with more than ten minutes left is driven to the compound by an officer, changes into a coverall with
their own number at the gate, works the laundry, kitchen or workshop for time off and commissary tokens, buys coffee
or cigarettes at the hatch, makes one visitor-phone call, and walks out of the gate to collect their clothes. The site
work runs survey (DT-1, D6, D7), then the mapping (DT-2), then a kit per slot in the grid, then one `town-draft` fit
per slot (gate, cells, work, visit). The compound break (DT-24, D12) is the first nice-to-have.

| Key | Issue | Card | Owns (main) | Min | Model | Risk | Depends |
|---|---|---|---|---|---|---|---|
| DT-1 | #5653 | Wall survey and barracks interiors of the Correctional Center **(blocker)** | `docs/everon/places/prison/survey/**` | 45 | sonnet | - | - |
| DT-2 | #5654 | Correctional Center mapping (gate, cells, work, visit) **(blocker)** | `docs/everon/places/prison/mapping.json` | 30 | sonnet | - | DT-1 |
| DT-3 | #5655 | The Prison place kind and the Restricted zone; leaving it outside a break makes an escapee **(blocker)** | `Police/LF_PrisonZone*.c` | 45 | sonnet | - | - |
| DT-4 | #5656 | Custody tier: cell up to 10 minutes, the Correctional Center above, saved as a section **(blocker)** | `Police/LF_Custody*.c` | 45 | opus | persistence | - |
| DT-5 | #5657 | The transfer log and the van run to the compound gate **(blocker)** | `Police/LF_PrisonTransfer.c` +2 | 45 | opus | replication | DT-4 |
| DT-6 | #5658 | A transfer interrupted by a restart resumes safely **(blocker)** | `Police/LF_PrisonTransferSavePayload.c` | 45 | opus | persistence | DT-5 |
| DT-7 | #5659 | The transport run pays the officer inside the duty cap | `Police/LF_PrisonTransferPay.c` | 30 | opus | money | DT-5 |
| DT-8 | #5660 | Property at the compound gate: coverall on arrival, clothes back at the gate on release **(blocker)** | `Police/LF_PrisonProperty*.c` +1 | 45 | opus | inventory, persistence | DT-4 |
| DT-9 | #5662 | Each prisoner's coverall shows their own booking number | `Police/LF_PrisonNumber*.c` +1 | 45 | opus | replication | DT-8 |
| DT-10 | #5663 | Prison work at three stations takes time off the term **(blocker)** | `Police/LF_PrisonWork*.c` +1 | 45 | sonnet | - | DT-4 |
| DT-11 | #5664 | Commissary tokens and the hatch | `Police/LF_Commissary*.c` +1 | 45 | opus | persistence | DT-10 |
| DT-12 | #5665 | One call from the visitor phone to a friend's pager | `Police/LF_PrisonPhone*.c` | 30 | sonnet | - | DT-4 |
| DT-13 | #5666 | Warden, cook, property clerk and two inmates, dressed and voiced | `pack/Prefabs/Characters/Prison/**` +2 | 45 | sonnet | - | - |
| DT-14 | #5667 | Prison ambience bed | `pack/Sounds/Ambience/Prison/**` | 30 | haiku | - | - |
| DT-15 | #5668 | Kit: the compound gate with the property counter and the warden's desk **(blocker)** | `tools/town/kits/prison-gate.json` +2 | 45 | sonnet | - | DT-2, DT-8 |
| DT-16 | #5669 | Kit: cells inside the barracks shell **(blocker)** | `tools/town/kits/prison-cells.json` +2 | 45 | sonnet | - | DT-1, DT-2 |
| DT-17 | #5670 | Kit: laundry, kitchen, workshop bench and the commissary hatch **(blocker)** | `tools/town/kits/prison-work.json` +2 | 45 | sonnet | - | DT-2, DT-10, DT-11 |
| DT-18 | #5671 | Kit: the visitor phone room | `tools/town/kits/prison-visit.json` +2 | 30 | sonnet | - | DT-2, DT-12 |
| DT-19 | #5672 | Town fit: the compound gate **(blocker)** | `pack/Place_prison_gate.layer` +2 | 45 | sonnet | - | DT-3, DT-4, DT-5, DT-6, DT-7, DT-8, DT-9, DT-13, DT-14, DT-15 |
| DT-20 | #5673 | Town fit: the cells **(blocker)** | `pack/Place_prison_cells.layer` +1 | 45 | sonnet | - | DT-3, DT-4, DT-5, DT-6, DT-7, DT-8, DT-9, DT-13, DT-14, DT-16 |
| DT-21 | #5674 | Town fit: the work building **(blocker)** | `pack/Place_prison_work.layer` +1 | 45 | sonnet | - | DT-3, DT-4, DT-10, DT-11, DT-13, DT-14, DT-17 |
| DT-22 | #5675 | Town fit: the visitor phone room | `pack/Place_prison_visit.layer` +1 | 30 | sonnet | - | DT-3, DT-12, DT-18 |
| DT-23 | #5676 | Proof prison-term: transfer, work, commissary, phone, release, restart mid-term **(blocker)** | `agent-box/proofs/prison-term.mjs` | 45 | sonnet | - | DT-19, DT-20, DT-21, DT-22 |
| DT-24 | #5677 | Nice-to-have: the compound break on the 0.4.0 break rules | `Police/LF_PrisonBreakCompound*.c` +1 | 45 | opus | replication | DT-23 |

### Chapter 2. Turf (#5645)

Wars, the war desk and contested sites already ship. Chapter 2 adds the village layer: six poles (four mapped villages
plus two scouted squares), a 30-minute raise, 10% street tax capped at $1,500 per pole per day, the forfeit on a lapsed
declaration, the police take-down, the 7-day inactivity lapse, and a leased hideout that cannot be captured (D17).

| Key | Issue | Card | Owns (main) | Min | Model | Risk | Depends |
|---|---|---|---|---|---|---|---|
| TU-1 | #5678 | Turf poles: raise, contest and hold a village, the holder saved as a section **(blocker)** | `Sites/LF_TurfPole*.c` +1 | 45 | opus | persistence | - |
| TU-2 | #5679 | A lapsed war declaration forfeits a pole | `Organizations/LF_OrgWarForfeit*.c` | 30 | sonnet | - | TU-1 |
| TU-3 | #5680 | Street tax: a held village pays 10% of illicit sales into the fund, capped **(blocker)** | `Sites/LF_StreetTax*.c` | 45 | opus | money | TU-1 |
| TU-4 | #5681 | Turf notices on the gang radio | `Comms/LF_GangRadioTurf*.c` | 30 | sonnet | - | TU-1 |
| TU-5 | #5682 | Police take a flag down for $100 inside the duty cap | `Police/LF_TurfTakeDown*.c` | 30 | opus | money | TU-1 |
| TU-6 | #5683 | Poles and hideout leases lapse after 7 days with no member online | `Organizations/LF_OrgInactivity*.c` | 45 | opus | persistence | TU-1 |
| TU-7 | #5684 | A leased hideout cannot be captured while its lease is paid **(blocker)** | `Hideouts/LF_HideoutCaptureGuard.c` | 30 | sonnet | - | - |
| TU-8 | #5685 | The turf pole prop and the pack's pole table **(blocker)** | `pack/Prefabs/Props/Turf/**` +3 | 45 | sonnet | - | TU-1 |
| TU-9 | #5686 | Scout two more village squares for poles | `docs/everon/places/provins/**` +1 | 45 | sonnet | - | - |
| TU-10 | #5687 | Turf slots in six village mappings | `docs/everon/places/meaux/mapping.json` +5 | 30 | sonnet | - | TU-9 |
| TU-11 | #5688 | Town fit: the Meaux turf pole **(blocker)** | `pack/Place_meaux_turf.layer` +1 | 30 | sonnet | - | TU-2, TU-3, TU-4, TU-5, TU-6, TU-7, TU-8, TU-10 |
| TU-12 | #5689 | Town fit: the Levie turf pole | `pack/Place_levie_turf.layer` +1 | 30 | sonnet | - | TU-2, TU-3, TU-4, TU-5, TU-6, TU-7, TU-8, TU-10 |
| TU-13 | #5690 | Town fit: the Chotain turf pole | `pack/Place_chotain_turf.layer` +1 | 30 | sonnet | - | TU-2, TU-3, TU-4, TU-5, TU-6, TU-7, TU-8, TU-10 |
| TU-14 | #5691 | Town fit: the Montignac turf pole | `pack/Place_montignac_turf.layer` +1 | 30 | sonnet | - | TU-2, TU-3, TU-4, TU-5, TU-6, TU-7, TU-8, TU-10 |
| TU-15 | #5692 | Town fit: the Provins turf pole | `pack/Place_provins_turf.layer` +1 | 30 | sonnet | - | TU-2, TU-3, TU-4, TU-5, TU-6, TU-7, TU-8, TU-10 |
| TU-16 | #5693 | Town fit: the Entre-Deux turf pole | `pack/Place_entre-deux_turf.layer` +1 | 30 | sonnet | - | TU-2, TU-3, TU-4, TU-5, TU-6, TU-7, TU-8, TU-10 |
| TU-17 | #5694 | economy crime line for the street tax | `tools/lib/economy-crime-turf.mjs` +1 | 30 | sonnet | - | TU-3 |
| TU-18 | #5695 | Proof turf-pole: two gangs on two clients **(blocker)** | `agent-box/proofs/turf-pole.mjs` | 45 | sonnet | - | TU-11, TU-12, TU-13, TU-14, TU-15, TU-16, TU-17 |
| TU-19 | #5696 | Nice-to-have: one new contested site, only if gangs fight over the existing ones | `pack/Configs/Sites/LF_ContestedSites_Everon1989_050.conf` | 45 | sonnet | - | TU-18 |

### Chapter 3. The reserve (#5646)

A crew of four buys the rota at the north outpost (tier 3, $1,500, 7 days), cuts the substation, breaches the outer
door and the vault, and carries four armored boxes of $10,000 marked money to a truck; police weight 3, one run per
real day (D13, D14).

| Key | Issue | Card | Owns (main) | Min | Model | Risk | Depends |
|---|---|---|---|---|---|---|---|
| RV-1 | #5697 | Scout the reserve depot: a walled compound outside a town with a substation near **(blocker)** | `docs/everon/places/reserve-depot/**` | 45 | sonnet | - | - |
| RV-2 | #5698 | Reserve depot mapping (vault, substation) **(blocker)** | `docs/everon/places/reserve-depot/mapping.json` | 30 | sonnet | - | RV-1 |
| RV-3 | #5699 | The reserve job shell: crew of four, police weight 3, one run a day, under the big-job lock **(blocker)** | `Crime/LF_ReserveJob*.c` | 45 | opus | replication | - |
| RV-4 | #5700 | The rota papers at the north outpost **(blocker)** | `Crime/LF_ReserveRota*.c` +2 | 45 | opus | money | RV-3 |
| RV-5 | #5701 | Outer door and inner vault (the reserve_vault safe type) **(blocker)** | `Crime/LF_ReserveVault*.c` +1 | 45 | sonnet | - | RV-3 |
| RV-6 | #5702 | The armored cash box (Blender build) **(blocker)** | `pack/Assets/Props/Crime/ArmoredCashBox/**` +1 | 45 | sonnet | - | - |
| RV-7 | #5703 | Carry the cash boxes two-handed to a vehicle; each holds $10,000 marked **(blocker)** | `Crime/LF_ReserveCashBox*.c` | 45 | opus | inventory, money | RV-5, RV-6 |
| RV-8 | #5704 | The substation cut darkens the depot and delays the alarm | `Crime/LF_ReserveSubstation*.c` | 30 | sonnet | - | RV-3 |
| RV-9 | #5705 | Depot guards on the rota's shift | `Crime/LF_ReserveGuards*.c` +1 | 45 | sonnet | - | RV-3 |
| RV-10 | #5706 | The alarm calls every officer on duty, with the event timer **(blocker)** | `Crime/LF_ReserveAlarm*.c` | 30 | sonnet | - | RV-3 |
| RV-11 | #5707 | Reserve numbers in the pack and the economy line **(blocker)** | `pack/Configs/Crime/LF_ReserveJob_Everon1989.conf` +2 | 45 | opus | money | RV-3, RV-7 |
| RV-12 | #5708 | Rota and prep survive a restart; a crash mid-run resolves cleanly **(blocker)** | `Crime/LF_ReserveSavePayload.c` | 45 | opus | persistence | RV-3, RV-4 |
| RV-13 | #5709 | The Courier prints the reserve story | `Signs/LF_NewspaperEditionReserve.c` | 30 | sonnet | - | RV-3 |
| RV-14 | #5710 | Kit: the depot's outer door, vault room and guard post **(blocker)** | `tools/town/kits/reserve-vault.json` +2 | 45 | sonnet | - | RV-2, RV-5, RV-6, RV-9 |
| RV-15 | #5711 | Kit: the substation switch | `tools/town/kits/reserve-substation.json` +2 | 30 | sonnet | - | RV-2, RV-8 |
| RV-16 | #5712 | Town fit: the reserve depot vault **(blocker)** | `pack/Place_reserve-depot_vault.layer` +1 | 45 | sonnet | - | RV-4, RV-7, RV-10, RV-11, RV-12, RV-13, RV-14 |
| RV-17 | #5713 | Town fit: the substation | `pack/Place_reserve-depot_substation.layer` +1 | 30 | sonnet | - | RV-8, RV-15 |
| RV-18 | #5714 | Proof reserve-run: four robbers against police, two clients plus harness actors **(blocker)** | `agent-box/proofs/reserve-run.mjs` | 45 | sonnet | - | RV-16, RV-17 |

### Chapter 4. Supply and craft (#5647)

Aging steps that count real time (moonshine 8 h, juice 2 h, timber 4 h, about 25% more), the supply board's three
runs a day from five sites, three new drop slots, the boat crate's north row at $1,275 and weekly boat contents
(D18, D19).

| Key | Issue | Card | Owns (main) | Min | Model | Risk | Depends |
|---|---|---|---|---|---|---|---|
| SC-1 | #5715 | Aging steps count real time, offline included, and survive a restart **(blocker)** | `Chains/LF_StationProgress.c` +1 | 45 | opus | persistence | - |
| SC-2 | #5716 | Moonshine ages 8 hours in the still-barn barrel and sells about 25% higher | `pack/Configs/Chains/LF_Chain_Moonshine_Everon1989.conf` +1 | 45 | sonnet | - | SC-1 |
| SC-3 | #5717 | Juice ferments 2 hours and sells about 25% higher | `pack/Configs/Chains/LF_Chain_Juice_Everon1989.conf` +1 | 30 | sonnet | - | SC-1 |
| SC-4 | #5718 | Timber seasons 4 hours at the yard and sells about 25% higher | `pack/Configs/Chains/LF_Chain_Timber_Everon1989.conf` +1 | 30 | sonnet | - | SC-3 |
| SC-5 | #5719 | The supply board rotates three runs a day from five sites **(blocker)** | `Jobs/LF_SupplyBoard*.c` +1 | 45 | sonnet | - | - |
| SC-6 | #5720 | Supply drop slots at the quarry office, the fishing camp and the north outpost | `docs/everon/places/highstone/mapping.json` +2 | 30 | sonnet | - | - |
| SC-7 | #5721 | Town fit: the quarry office drop | `pack/Place_highstone_supply-drop.layer` +1 | 30 | sonnet | - | SC-5, SC-6 |
| SC-8 | #5722 | Town fit: the fishing camp drop | `pack/Place_fishermansbay_supply-drop.layer` +1 | 30 | sonnet | - | SC-5, SC-6 |
| SC-9 | #5723 | Town fit: the north outpost drop | `pack/Place_outpost-north_supply-drop.layer` +1 | 30 | sonnet | - | SC-5, SC-6 |
| SC-10 | #5724 | The boat crate sells at the north outpost on its own row | `Outposts/LF_OutpostBuyer.c` +1 | 30 | opus | money | - |
| SC-11 | #5725 | The boat's contents change each week | `Crime/LF_BoatContact.c` +1 | 45 | sonnet | - | - |
| SC-12 | #5726 | economy lines for aged goods, the supply board and the north boat row **(blocker)** | `tools/lib/economy-aged.mjs` +3 | 45 | sonnet | - | SC-2, SC-3, SC-4, SC-5, SC-10 |
| SC-13 | #5727 | Proof supply-week: three days of boards, an aged barrel across a restart **(blocker)** | `agent-box/proofs/supply-week.mjs` | 45 | sonnet | - | SC-7, SC-8, SC-9, SC-11, SC-12 |
| SC-14 | #5728 | Nice-to-have: sell part of a crate and keep the rest | `Market/LF_SellPartial*.c` | 45 | opus | inventory, money | SC-13 |

### Chapter 5. Rank and file (#5648)

The tow truck and a "Hook" action that sends a car to the existing impound lot when the truck arrives (D15, no
physics carry), tow calls on dispatch, a capped $50 bonus, and the police helicopter for a lieutenant with a pilot
license. Police stay the lowest rung (RF-7).

| Key | Issue | Card | Owns (main) | Min | Model | Risk | Depends |
|---|---|---|---|---|---|---|---|
| RF-1 | #5729 | The police tow truck in the motor pool **(blocker)** | `pack/Prefabs/Vehicles/Police/LF_PoliceTowTruck*` +1 | 45 | sonnet | - | - |
| RF-2 | #5730 | Hook a car and tow it to the impound lot **(blocker)** | `Police/LF_PoliceTow.c` +1 | 45 | opus | replication | RF-1 |
| RF-3 | #5731 | A tow call on dispatch | `Police/LF_TowCall*.c` | 30 | sonnet | - | RF-2 |
| RF-4 | #5732 | The tow bonus: $50, capped inside the duty cap | `Police/LF_PoliceTowPay.c` | 30 | opus | money | RF-2 |
| RF-5 | #5733 | The police helicopter livery | `pack/Prefabs/Vehicles/Air/LF_UH1H_Police*` +1 | 45 | sonnet | - | - |
| RF-6 | #5734 | A lieutenant with a pilot license draws the police helicopter | `Police/LF_PoliceHeli*.c` | 45 | sonnet | - | RF-5 |
| RF-7 | #5735 | economy duty lines: transport, take-down and tow inside the cap **(blocker)** | `tools/lib/economy-duty.mjs` | 30 | sonnet | - | RF-4 |
| RF-8 | #5736 | Proof tow-and-impound **(blocker)** | `agent-box/proofs/tow-and-impound.mjs` | 45 | sonnet | - | RF-3, RF-6, RF-7 |

### Chapter 6. One island, heard and played (#5649)

Checkpoints, F2 rows, the file line, rumors, *Courier* columns, F3 pages; the replay sweep over the 0.4.0 chapters
(D3), the by-ear pass (D4), the daily rounds, the Saturday full run and the release.

| Key | Issue | Card | Owns (main) | Min | Model | Risk | Depends |
|---|---|---|---|---|---|---|---|
| IS-1 | #5737 | Checkpoint saves for hours 25, 30 and 35 **(blocker)** | `agent-box/checkpoints/hour-25.json` +2 | 45 | sonnet | - | - |
| IS-2 | #5738 | F2 "What to do next" rows past hour 25 | `pack/Configs/Quests/LF_QuestGiverTable_Everon1989.conf` | 30 | sonnet | - | - |
| IS-3 | #5739 | F2 "My file" shows time served at the Correctional Center | `PlayerMenu/LF_PlayerMenuFileTab.c` | 30 | sonnet | - | - |
| IS-4 | #5740 | Voiced rumors that lead to the prison, the poles, the reserve rota and the supply board | `pack/Configs/Dialogue/LF_Dialogue_RumorsBar.conf` +1 | 45 | sonnet | - | - |
| IS-5 | #5741 | Courier columns for prison transfers and turf | `Signs/LF_NewspaperEditionTurf.c` +1 | 30 | sonnet | - | - |
| IS-6 | #5742 | F3 pages and the manual: prison, turf, the reserve, towing | `docs/player-manual/11-prison.md` +3 | 45 | haiku | - | - |
| IS-7 | #5743 | Replay sweep, part 1: 0.4.0 Day 1 fixes and chapter 1 **(blocker)** | `docs/playtest/replay-040/part-1.md` | 45 | sonnet | - | - |
| IS-8 | #5744 | Replay sweep, part 2: 0.4.0 chapter 2 (hideouts and keys) **(blocker)** | `docs/playtest/replay-040/part-2.md` | 45 | sonnet | - | - |
| IS-9 | #5745 | Replay sweep, part 3: 0.4.0 chapter 3 (the break) **(blocker)** | `docs/playtest/replay-040/part-3.md` | 45 | sonnet | - | - |
| IS-10 | #5746 | Replay sweep, part 4: 0.4.0 chapters 4 and 5 (wings, wheels, smoke) **(blocker)** | `docs/playtest/replay-040/part-4.md` | 45 | sonnet | - | - |
| IS-11 | #5747 | Replay sweep, part 5: 0.4.0 chapter 6 and the not-played list **(blocker)** | `docs/playtest/replay-040/part-5.md` | 45 | sonnet | - | - |
| IS-12 | #5748 | By-ear pass on every voice and sound from 0.3.0 and 0.4.0 | `docs/playtest/by-ear-050.md` | 45 | sonnet | - | - |
| IS-13 | #5749 | Round, Tue 12-08: hours 25 to 30 as built | `docs/playtest/rounds/2026-12-08.md` | 45 | sonnet | - | IS-1 |
| IS-14 | #5750 | Round, Wed 12-09: hours 25 to 35 | `docs/playtest/rounds/2026-12-09.md` | 45 | sonnet | - | IS-1 |
| IS-15 | #5751 | Mid-week run, Thu 12-10: hours 0 to 4 regression and 30 to 38 | `docs/playtest/rounds/2026-12-10.md` | 45 | sonnet | - | IS-1 |
| IS-16 | #5752 | Round, Fri 12-11 18:00: hours 25 to 40 as built **(blocker)** | `docs/playtest/rounds/2026-12-11.md` | 45 | sonnet | - | IS-1 |
| IS-17 | #5753 | Saturday full run, part 1: hours 25 to 30 with a restart **(blocker)** | `docs/playtest/rounds/2026-12-12-a.md` | 45 | sonnet | - | IS-1, IS-2, IS-3, IS-4, IS-5, IS-6 |
| IS-18 | #5754 | Saturday full run, part 2: hours 30 to 35 **(blocker)** | `docs/playtest/rounds/2026-12-12-b.md` | 45 | sonnet | - | IS-17 |
| IS-19 | #5755 | Saturday full run, part 3: hours 35 to 40 **(blocker)** | `docs/playtest/rounds/2026-12-12-c.md` | 45 | sonnet | - | IS-18 |
| IS-20 | #5756 | Release notes, version bump and the release checklist **(blocker)** | `docs/releases/0.5.0-notes.md` +2 | 45 | sonnet | - | IS-19, IS-7, IS-8, IS-9, IS-10, IS-11, IS-12 |
| IS-21 | #5757 | Nice-to-have: playtest-town parity for the turf pole and the tow | `addons/LifeFramework/Worlds/DebugWorld/DebugWorld_Layers/Grid_slice_is-21.layer` +1 | 45 | sonnet | - | IS-16 |

### Nice-to-have pull order

Pulled only while fix cards are clear and `slice list --ready` holds less than twice the running count: DT-24 (the
compound break), TU-19 (a new contested site, only if a round shows the need), SC-14 (sell part of a crate),
IS-21 (playtest-town parity). The boat extraction at the quay (D9), the detective desk (#1035), the hospital robbery
(#4154) and mastery outfits (N48) get cards only if all four are merged.

### What waits for 0.6 (and why)

| What | Why not now |
|---|---|
| Named drug chains, landings, informants (#4152, N37, N44) | The Workshop policy question has no recorded answer (D16) |
| Houses built by hauling, plots, persistent placements (#807, #1032, M8) | A new ownership system; 0.5.0 is about stakes on what exists |
| Residents on timetables (#991, #992) | Large; the island needs the stakes first |
| Garage slots and personal lockers (#774, #776) | No 25-to-40 hour beat needs them |
| The convoy and evidence-locker jobs (#773, #771, #1023) | One top-tier heist per release |

## 5. Critical path and the week

### Critical paths

| Chain | Cards | Minutes | Fallback if it slips |
|---|---|---|---|
| Prison life | DT-4 → DT-10 → DT-11 → DT-17 → DT-21 → DT-23 | 270 | Commissary slips: shifts pay time only, tokens in 0.5.1 |
| Prison site | DT-1 → DT-2 → DT-15/16 → DT-19/20 → DT-23 | 210 | Barracks unusable: cells as the interior kit (D7); fallback site only if the survey fails (D11) |
| The reserve | RV-3 → RV-5 → RV-7 → RV-11 → RV-16 → RV-18 | 270 | Cash box model slips: a vanilla strongbox stands in, same carry and pay |
| Aging | SC-1 → SC-3 → SC-4 → SC-12 → SC-13 | 195 | Offline aging slips: aging counts server time only, said in the notes |
| Turf | TU-1 → TU-3 → TU-11 to TU-16 → TU-18 | 165 | Two scouted villages slip: four poles ship |
| Towing | RF-1 → RF-2 → RF-4 → RF-7 → RF-8 | 195 | |

All the first cards of these chains (DT-1, DT-4, RV-3, SC-1, TU-1, RF-1) have their holds lifted first on Monday.

### Day by day

| Day | Date | Lift holds on | Gates and proofs |
|---|---|---|---|
| 0 | Sun 12-06 | none (0.4.0 release day) | 0.4.0 RC findings become FX cards under #5643 |
| 1 | Mon 12-07 | FX-1 to FX-3; DT-1, DT-3, DT-4, DT-13, DT-14; TU-1, TU-7, TU-9; RV-1, RV-3, RV-6; SC-1, SC-5, SC-6, SC-10, SC-11; RF-1, RF-5; IS-1 to IS-12 (replay sweep first) | Interrogate DT-4, TU-1, RV-3, SC-1. Replay sweep parts 1 to 5 run in the 2p lanes |
| 2 | Tue 12-08 | Everything whose dependencies merged Monday; mapping cards DT-2, TU-10, RV-2 go to the lead for merge | `wt e2e` DT-4, TU-1, SC-1. IS-13 round |
| 3 | Wed 12-09 | Kits, economy cards (TU-17, then RV-11, then SC-12), RF-7 once DT-7 and TU-5 are merged | `wt e2e` DT-6, DT-8, RV-12. IS-14 round |
| 4 | Thu 12-10 | Town fits (at most three island looks at once), proofs | IS-15 mid-week run |
| 5 | Fri 12-11 | Remaining proofs, nice-to-haves in pull order, fix cards first | IS-16 at 18:00; `economy` shows every new row on its rung; `audit placement --strict` clean; **must-have cutoff 22:00** |
| 6 | Sat 12-12 | IS-17 to IS-19 at 08:00, fix cards only | Cut `release-0.5.0` from the newest `green` head at 15:00; RC on the 0grind alpha for the 19:00 UK session |
| 7 | Sun 12-13 | IS-20 | Release checklist, Workshop publish of core and pack, 0grind updated at 0 players |

D3 gate: a chapter's cards enter the RC only when the replay sweep part covering what it builds on is merged
(chapter 1 on IS-9, chapter 2 on IS-8, chapters 3 to 5 on IS-7, IS-10 and IS-11).

## 6. Pay ladder (unchanged rules, new rows)

- **Police** duty stays $350 to $450 an hour, the lowest paid. Transport (DT-7), take-down (TU-5) and tow (RF-4) are
  bonuses inside the duty cap; fines, impound and bail go to the town treasury. `economy`: RF-7.
- **Medics** stay $480 to $600 an hour.
- **Civilian trades** stay above police at the same stage; the supply board and aged goods sit on the master rung,
  above medics at the top. `economy`: SC-12.
- **Crime** sits above the civilian rung with more swing: street tax capped per day (TU-17), the reserve pays the most
  on the island but takes a week, four people and days of laundering (RV-11), the north boat row (SC-12).
- **Prison** work pays tokens, not money, and they expire at release (DT-11).

Any row that leaves its rung fails the chapter.

## 7. Risks

| Risk | Effect | Mitigation |
|---|---|---|
| The compound's wall has gaps or does not enclose the useful buildings | Prisoners walk out; the kit grows | DT-1 first; use inside buildings; fill gaps with the kit, not a new wall (D6, D8) |
| Barracks interiors are unusable | No cells | DT-16 builds an interior kit inside the shell (D7); the fallback site only if the survey fails (D11) |
| A 5 km drive per sentence is a chore for police | Nobody transports | Transfer only above 10 minutes left; 5 minutes without an officer means the cell cap (D10) |
| Small server: four robbers and enough police rarely meet | The reserve never runs | Police weight, not head count; the rota is valid a week (D14) |
| Turf punishes inactive and new gangs | A new gang loses its first hideout | A paid lease cannot be captured; 7 days of no member online, not 7 quiet days (D17) |
| The verification debt grows faster than rounds clear it | Another long "not replayed" list | The D3 gate on the replay sweep |
| No machine has a working sound device | The by-ear pass cannot run | The maintainer's checklist on 0grind (D4) |
| Persistence load: custody, transfer, property, tokens, poles, inactivity, the reserve, aging | Restart bugs | Each is a section payload with an e2e and an interrogate review |

## 8. Decisions (decided 2026-12-01)

1. **D1 The window.** Decided: 0.5.0 runs Mon 2026-12-07 to Sun 2026-12-13, RC on Saturday; if the 0.4.0 fixes are
   still open on the Monday, slip one week instead of shrinking the replay. Every card is created with `hold`.
2. **D2 The cut.** Decided: ship the six chapters; named drugs, built houses, residents, lockers and the other heists
   wait for 0.6.
3. **D3 The verification gate.** Decided: a 0.5.0 chapter does not enter the RC until the 0.4.0 cards it builds on are
   replayed in a round or listed for the maintainer's checklist. Agents never close `needs-playtest` issues; they
   record the replay (IS-7 to IS-11).
4. **D4 By-ear pass.** Decided: one card on a machine with a sound device; if none can play sound, a by-ear checklist
   for the maintainer on 0grind (IS-12).
5. **D5 Name and kind.** Decided: "Everon Correctional Center" in the pack table, `Restricted` on the map; the core
   sees only the `Prison` place kind (DT-3).
6. **D6 The wall.** Decided: one wall-survey card first; do not grow the wall; use b40 (laundry and kitchen) and
   b13/b14 (phone room) inside it; b39 and b75 outside as the staff garage and the van bay (DT-1, DT-2).
7. **D7 Interiors.** Decided: `look --interior auto` on b32 and b35 before any cell card; if unusable, cells are an
   interior kit inside the shell with `DoorSet_PrisonCell_L_EXT_B` (DT-1, DT-16).
8. **D8 Dragon's teeth and rubble.** Decided: keep the teeth outside the fence; clear only rubble inside the fence line
   or on a used plot, in the town pass, with an allow-list row for the rest (DT-19).
9. **D9 The sea.** Decided: the van is the transport route; the quay is scenery and guarded; leaving the restricted
   zone outside a break makes an escapee (DT-3). A boat extraction is a nice-to-have for the compound break.
10. **D10 The sentence cut-off.** Decided: the cell takes up to 10 minutes; above that a transfer while more than 10
    minutes remain; no officer within 5 minutes means the cell with the 15-minute cap; the prison cap is 30 online
    minutes with up to 40% worked off (DT-4).
11. **D11 Fallback site.** Decided: survey 5355, 10543 only if the compound fails the wall survey or the audit.
12. **D12 The compound break.** Decided: nice-to-have, first in the pull order, on the 0.4.0 break rules (DT-24).
13. **D13 The reserve site.** Decided: a walled vanilla compound outside a town with a substation within 500 m; in-world
    text "reserve depot" (RV-1).
14. **D14 Reserve numbers.** Decided: crew of 4 from one gang, police weight 3 (sergeant or above counts double), rota
    $1,500 at the north outpost at underworld tier 3 valid 7 days, 4 armored boxes of $10,000 marked money, one run
    per real day server-wide, laundering at the existing rate (RV-3, RV-4, RV-11).
15. **D15 Towing.** Decided: "Hook" is an action that sends the car to the impound lot when the tow truck reaches the
    lot, not a physics carry; the impound fee and release stay; a capped $50 bonus (RF-2, RF-4).
16. **D16 Named drugs.** Decided: out of 0.5.0; the lead asks the Workshop policy question in writing during the week;
    without an answer 0.6.0 adds one more untaxed or period chain instead.
17. **D17 Turf numbers.** Decided: six poles in village squares; 30-minute raise; 10% street tax capped at $1,500 per
    pole per real day; police take-down $100 inside the cap; poles and leases lost after 7 days of no member online; a
    paid lease cannot be captured; one new contested site, only if a round shows the need (TU-1 to TU-19).
18. **D18 Timed steps.** Decided: moonshine 8 hours (real time, offline counts), juice 2 hours, timber 4 hours; aged
    goods about 25% above unaged (SC-1 to SC-4).
19. **D19 Supply and crates.** Decided: three runs a day from five sites; the boat crate's north row at 85% of the
    south's $1,500; selling part of a crate only if a round shows the want (SC-5, SC-10, SC-14).

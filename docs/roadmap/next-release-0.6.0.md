# Next release: 0.6.0 (dropped)

> **Dropped 2026-12-02.** The maintainer ended this plan before dispatch: no new features; the focus is the whole
> island playable and polished with what exists (`docs/roadmap/island-polish.md`). The epic #5988 and its
> chapters and cards are closed. The text below is kept as a record and as a source for later releases.

**Draft.** Written 2026-12-02 for the maintainer's review, after the 0.5.0 release candidate passed
([RC round](../playtest/rounds/2026-12-02-rc-050.md)). No issue is created and nothing is dispatched until the
maintainer answers section 8. On approval the lead cuts the epic and the chapters with `tools\cli slice new`, the
same way as [the 0.5.0 plan](next-release-0.5.0.md).

Sources: the 0.5.0 plan "What waits for 0.6" and D16; the [0.5.0 notes](../releases/0.5.0-notes.md) "Known issues /
not yet played live"; the 0.5.0 RC round and its notes; open `bug` and `enhancement` issues; the
[M7](m7-outline.md) chapters "The convoy job", "Making detective" and "The hospital robbery"; the M8 row in the
[roadmap](README.md) ("A place of your own", "Garages and lockers", "Neighbours"); the [work scope](scopes/work/experience-scope.md)
chapters D and E; the scopes for [housing](scopes/later/housing.md), [illicit chains](scopes/crime/drug-chains.md)
and [hospital robbery](scopes/crime/hospital-robbery.md).

**What is already built, so this plan does not rebuild it.** The truck yard and truck license (0.3.0), the civil
helicopter dealer and pilot license (0.4.0), both rebel outposts with standing-gated stock (0.3.0, 0.4.0), the
carry and cargo ladder (0.4.0), the gang set (20-flag wall with the flag lock, scroll to invite, gang radio, live
member marks on the map, hideouts with perks), the law book with its charge sheet, license seizure and five police
ranks. The core also already has framework code that never reached the island: plots and build-stage rules
(`Feature/Property/LF_Plot*`, `LF_BuildSite*`, `LF_BuildStageRules`), garage slots (`Vehicles/LF_GarageSlots.c`),
lockers and lost-and-found (`Feature/Lockers/`), market stalls (`Market/LF_Stall*`, shipped off), the evidence
locker and its AI convoy (`Investigation/LF_EvidenceLocker*`, `LF_EvidenceConvoy`), the clinic shortage
(`Crime/LF_ClinicShortage.c`), resident timetables (`Residents/`) and the race runner (`Racing/`). 0.6.0 mostly
turns these into play on Everon.

**In numbers.** Seven chapters plus a Day 1 block, 117 cards: 112 must-have and 5 nice-to-have. About eight
agents, a third of the lanes kept for fix cards from the daily rounds, the RC on the Saturday of the build week.

| Chapter | Cards | Longest chain |
|---|---|---|
| Day 1 fixes | 9 | 45 min |
| 1 A place of your own | 21 (1 nice) | 255 min (225 must-have) |
| 2 Making detective | 14 (1 nice) | 270 min (240 must-have) |
| 3 The convoy and the clinic | 17 | 180 min |
| 4 The forger | 8 | 195 min |
| 5 Masters of the trade | 14 (1 nice) | 225 min (180 must-have) |
| 6 Neighbours | 13 (1 nice) | 210 min (165 must-have) |
| 7 One island, heard and played | 21 (1 nice) | 180 min |

## 1. The pitch

0.5.0 ends at hour 40 with an island that is contested: a prison, village poles, the reserve depot, a supply board.
A player who has done all of that has money and a name but **nothing of their own on the map, and the police side
still ends at arrests and tows.** 0.6.0 adds hours 40 to 52 and gives long-term players roots. A player buys a plot
on the edge of Saint-Philippe or Meaux and builds a cabin, cottage or farmhouse by hauling the planks, stone and
bricks themselves, then furnishes it, parks a car in its yard and keeps a locker at the docks. A Sergeant takes the
detective course and works the cases nobody was arrested for, up to a warrant that opens a suspect's door. Crews get
two new jobs between the till and the reserve: stopping the evidence convoy on the coast road, and robbing the
clinic's pharmacy cabinet, which leaves the town short of medicine for an hour. A new period chain, forged fuel
coupons and work papers, takes the place of the named drugs. Workers past level 20 earn titles, a mastery outfit, one
active ability per trade and the gold vein at Ore Ridge. The villages fill in: residents keep hours, every building
in four more towns has a purpose, and the market square opens stalls.

### Hours 40 to 52

| Hour | What the player does | Chapter | Hook into the next hour |
|---|---|---|---|
| 40 to 42 | **Worker:** buys a plot at the land desk in the town hall ($2,500 for a cottage plot) and reads the build sheet: four stages, each a pile of materials. The first stage takes a truckload of seasoned planks from the 0.5 seasoning stack | 1 | The builders' yard: "Bricks come Tuesdays, cement any day" |
| 42 to 45 | Hauling: stone from the quarry, bricks and cement from the builders' yard, planks from the yard, each stage set from the trunk of a backed-up truck. The walls stand, then the roof | 1, 5 | A neighbor at the fence: "Nice place. You'll want a lock on that shed" |
| 45 to 46 | The house is done: keys, a front door that locks, a chest and a wardrobe placed where they aim, the car parked in the yard and kept across a restart, a locker rented at the docks for the overflow | 1 | Market day: a stall on the square for $50 a day |
| 44 to 47 | **Officer:** a Sergeant takes the detective course at the training desk. The detective desk lists open cases (a till robbed with no arrest, a car stolen). Evidence and a witness name a suspect; the warrant puts them wanted when next seen, or opens their house door for ten minutes | 2 | The *Courier*: "Detective closes the Meaux till case" |
| 46 to 49 | **Crew:** the evidence locker is full and the convoy leaves for the central store. Three members block the coast road, the escort (an officer, or AI if none) defends, and the truck holds the seized cartons and up to $4,000 marked. Another night two robbers hit the clinic's cabinet; the clinic runs short for an hour and the town remembers their faces | 3 | Marcel: "Stolen morphine moves. Forged coupons move faster" |
| 48 to 50 | **Crew or loner:** the forger's press in a cellar. Paper from the mill, ink from the stationer, press, cut and bundle; coupons sell at the south outpost and the fuel stations' back doors. A road check can find them, and the law book now has "Forgery" | 4 | The town board: "Gold at Ore Ridge for anyone who can work it" |
| 49 to 52 | **Master worker:** level 20 opens the gold vein at Ore Ridge and the trade's active ability (the miner's "Hard Seam": double yield for two minutes); level 25 a title on F2 and the shift board, level 30 the mastery outfit and the trade livery at the respray bay | 5 | Past 52: a second island town to build in, farm plots, named drugs if the policy allows (0.7) |

**Solo and quiet-server fallbacks.** The house, the furniture, lockers, the market stall, the forger's chain, the
mastery track and the gold vein need nobody else. The detective's cases come from crimes already logged, so a quiet
server still has a few. The convoy runs with an AI escort when no officer is on duty and still needs police weight to
start; the clinic robbery needs one medic or two police on duty by design.

## 2. Goals and standing rules

1. **Ten or more hours of new play** between hour 40 and hour 52, each hour with a solo path.
2. **Something of your own that lasts.** A plot, a build stage, a finished house, furniture, a yard car, a locker,
   a case file, a market stall. Every one is a section payload and survives a restart (`wt e2e` or a real restart):
   PL-4, PL-11, PL-13, DE-3, CV-6, NB-10.
3. **Police play that is not only arrests:** detective cases, warrants, the convoy escort, road checks that find
   compartments and forged coupons. Police stay the lowest paid job (section 6).
4. **Bring the built-but-off systems to the island before writing new ones** (stalls, lockers, garage slots, plots,
   timetables, the convoy, the clinic shortage). A card that finds a core system missing a piece says so and splits.
5. **Pay down the 0.5 verification debt** (D3): chapter 7 replays the 0.5.0 chapters' merged cards or lists them for
   the maintainer before a 0.6.0 chapter enters the RC.
6. **Every new voice heard** (D4): IS-12 covers the 0.5 voices that the last by-ear pass missed.

Standing rules: the pay ladder (section 6), in-world over pop-ups (the only new full screens are paperwork: the
plot deed and build sheet, the case file and the warrant), US English on every readable surface including coupons,
stage signs and liveries, vanilla assets first (no Meshy work in this release), every building has a purpose, the
core and pack red line, map independence through `LF_Places`, and no other server's name anywhere.

**Town and island cards.** Every card that writes an island layer owns one slot and names its worktree
`town-draft-<place>-<slot>` (branch `ws/town-draft-<place>-<slot>`, `validate-island-zones`). Plots stand on free
ground the dossier already lists; no town radius grows for a plot. Each new place gets a mapping-only card the lead
merges before any fit. Maintainer town edits are never blocked by tests, and no test asserts a town distance.

**Persistence cards** follow the section rule (`docs/persistence.md` "Sections"): a `LF_<Area>SavePayload :
LF_SavePayload` in its feature folder, its own `Version()`, `OnAbsent()`, the shape locked with
`validate-record-shapes --update`, an e2e restart and an interrogate review.

**Pay rows.** Every new pay row names its `economy` line: duty bonuses in DE-11, the convoy and the clinic in CV-14,
the forger in FG-7, mastery and gold in MT-12, housing costs in PL-19. Each owns its own `tools/lib/economy-*.mjs`
file, so none of them shares a file (the 0.5 lesson with `economy-crime.mjs`).

## 3. Day 1 fixes

The 0.5.0 known issues and the open bugs a 0.6 hour stands on. Fixes the release needs go with
`--base release-0.5.0`; the rest follow on main.

| Key | Card | Owns (main) | Min | Model | Risk | Depends |
|---|---|---|---|---|---|---|
| FX-1 | Client 2 is kicked "REPLICATION FLOODED" about 20 s after rejoining from a real restart (#5972) **(blocker)** | found by the card; report the files before the fix | 45 | opus | replication | - |
| FX-2 | A restart keeps a raise in progress and the day's street-tax tally (0.5 known issue) **(blocker)** | `Sites/LF_TurfPoleSavePayload.c` | 45 | opus | persistence | - |
| FX-3 | The turf pole flies the holder's gang flag, seen over the fence | `pack/Prefabs/Props/Turf/**` +1 | 45 | sonnet | - | - |
| FX-4 | The tow call's place text reads raw keys on the dispatch board (RC note 4) | `Police/LF_TowCall*.c` | 30 | sonnet | - | - |
| FX-5 | Replay `supply-week --only barrel` on the release branch once #5923 is in (RC "Not re-filed") **(blocker)** | `docs/playtest/rounds/2026-12-0x-barrel.md` | 30 | sonnet | - | - |
| FX-6 | `prison-term --shots` pulls the pictures before the restart (RC note 1) | `agent-box/proofs/prison-term.mjs` | 30 | sonnet | - | - |
| FX-7 | Marcel speaks his own greeting; Old Pascal gets a "Talk" row outside the break | `pack/Configs/Dialogue/LF_Dialogue_OutpostSouth*.conf` +1 | 30 | sonnet | - | - |
| FX-8 | Helicopter first flight: the pad landing leg and the pilot's get-out row (#5954, #5974) | `Vehicles/LF_LandingRule*.c` | 45 | sonnet | - | - |
| FX-9 | The tow truck's lettering and light bar; the impound desk is a dressed counter | `pack/Prefabs/Vehicles/Police/LF_PoliceTowTruck*` +1 | 45 | sonnet | - | - |

## 4. The chapters

Card keys: `PL-` a place of your own, `DE-` making detective, `CV-` the convoy and the clinic, `FG-` the forger,
`MT-` masters of the trade, `NB-` neighbours, `IS-` one island. Owns paths start under
`addons/LifeFramework/Scripts/Game/Feature/` unless they start with `pack/` (= `addons/LF_Everon1989/`), `tools/`,
`agent-box/` or `docs/`; `+N` means N more owned files (the issue lists them). Each card is at most 45 min / 60 calls
([slice card](../process/slice-card.md)). Owns paths are the planner's best reading of the tree on 2026-12-02;
`slice new --dry-run` re-checks them against the live sub-issues when the cards are cut.

### Chapter 1. A place of your own

Plots on free ground at the edge of Saint-Philippe (four), Meaux (two) and the west farm road (two). A plot is bought
at the land desk, built in four stages (foundation, frame, walls, roof) from hauled materials, and becomes a normal
house with keys, a lock, storage, a spawn point, a yard garage slot and placed furniture. The property record and the
build-stage rules already exist and nothing calls them yet (`docs/features/property.md`); this chapter wires them.
Lockers on the island and the furniture cap ride along because a house owner wants both on the same evening (D5 to
D9).

| Key | Card | Owns (main) | Min | Model | Risk | Depends |
|---|---|---|---|---|---|---|
| PL-1 | Scout eight free plots: four at Saint-Philippe's edge, two in Meaux, two on the west farm road **(blocker)** | `docs/everon/places/plots/**` | 45 | sonnet | - | - |
| PL-2 | Plot mapping: one slot per plot, the land desk slot in the town hall **(blocker)** | `docs/everon/places/plots/mapping.json` | 30 | sonnet | - | PL-1 |
| PL-3 | The pack's house tiers and stage tables: cabin, cottage, farmhouse; materials per stage **(blocker)** | `pack/Configs/Property/LF_HouseTiers_Everon1989.conf` +1 | 45 | sonnet | - | - |
| PL-4 | Build stages advance from hauled materials; stage and work done saved as a section **(blocker)** | `Property/LF_BuildSite*.c`, `Property/LF_BuildStageSavePayload.c` | 45 | opus | persistence, inventory | PL-3 |
| PL-5 | A stage takes its materials from the trunk of a backed-up vehicle (the 0.4 feed-from-trunk rule) | `Property/LF_BuildFeedFromVehicle.c` | 45 | opus | inventory | PL-4 |
| PL-6 | The land desk sells a plot: the deed paper, one plot per character, the price from the tier **(blocker)** | `Property/LF_PlotDesk*.c` +1 | 45 | opus | money | PL-3 |
| PL-7 | An unbuilt plot lapses after 14 days without work and the deed is refunded at half | `Property/LF_PlotLapse.c` | 30 | opus | money, persistence | PL-6 |
| PL-8 | The roof stage turns the plot into a house: keys, lock, storage, "Set as home" **(blocker)** | `Property/LF_BuildComplete*.c` | 45 | opus | persistence | PL-4 |
| PL-9 | Stage props from vanilla prefabs: foundation, frame, walls, roof for each tier | `pack/Prefabs/Props/Build/**` +1 | 45 | sonnet | - | PL-3 |
| PL-10 | The builders' yard sells bricks, cement and roof sheets; stone comes from the quarry | `pack/Configs/Shop/LF_Catalogue_Builders_Everon1989.conf` | 30 | sonnet | - | PL-3 |
| PL-11 | Furniture in a built or bought house: place, pick up, a cap of 30 pieces, storage kept across a restart **(blocker)** | `Placement/LF_PlacementCap*.c` +1 | 45 | opus | persistence, inventory | - |
| PL-12 | A house's yard stores one car: "Park at home" and "Take the car" | `Vehicles/LF_HomeGarage*.c` | 45 | opus | persistence | PL-8 |
| PL-13 | Lockers on the island: the dock, the station and the hideout banks, weekly rent, lost-and-found on lapse | `pack/Configs/Lockers/LF_Lockers_Everon1989.conf` +1 | 45 | opus | persistence, money | - |
| PL-14 | Kit: the land desk with the deed tray and the plot board | `tools/town/kits/land-desk.json` +2 | 45 | sonnet | - | PL-2, PL-6 |
| PL-15 | Kit: a plot with its sign, stake line and material drop | `tools/town/kits/build-plot.json` +2 | 45 | sonnet | - | PL-2, PL-9 |
| PL-16 | Town fit: the land desk in the town hall **(blocker)** | `pack/Place_saint-philippe_land-desk.layer` +1 | 30 | sonnet | - | PL-6, PL-14 |
| PL-17 | Town fit: the four Saint-Philippe plots **(blocker)** | `pack/Place_saint-philippe_plots.layer` +1 | 45 | sonnet | - | PL-4, PL-5, PL-7, PL-8, PL-15 |
| PL-18 | Town fit: the Meaux and west farm road plots | `pack/Place_meaux_plots.layer` +2 | 45 | sonnet | - | PL-4, PL-5, PL-7, PL-8, PL-15 |
| PL-19 | economy lines: build cost against buying, the builders' yard, locker rent | `tools/lib/economy-housing.mjs` | 30 | sonnet | - | PL-6, PL-10, PL-13 |
| PL-20 | Proof build-a-house: deed, four stages from a truck, keys, furniture, yard car, across a restart **(blocker)** | `agent-box/proofs/build-a-house.mjs` | 45 | sonnet | - | PL-11, PL-12, PL-16, PL-17, PL-19 |
| PL-21 | Nice-to-have: a housewarming row, the owner hands a spare key to a friend at the door | `Property/LF_HouseWarming.c` | 30 | sonnet | - | PL-20 |

### Chapter 2. Making detective

The M7 chapter #1035 on the island. The case board, evidence, witnesses, inspection stickers and smuggler
compartments already exist; the chapter adds the course, the desk, case files, warrants and the road check that
finds a compartment (D10, D11).

| Key | Card | Owns (main) | Min | Model | Risk | Depends |
|---|---|---|---|---|---|---|
| DE-1 | The detective course at the training desk: Sergeant and above, one written sheet, a qualification **(blocker)** | `Qualifications/LF_DetectiveCourse*.c` +1 | 45 | sonnet | - | - |
| DE-2 | Open cases: a logged crime with no arrest in 30 minutes becomes a case **(blocker)** | `Investigation/LF_CaseFile*.c` | 45 | sonnet | - | - |
| DE-3 | Case files saved as a section, closed after 7 real days **(blocker)** | `Investigation/LF_CaseFileSavePayload.c` | 45 | opus | persistence | DE-2 |
| DE-4 | The detective desk lists open cases and opens the case file paper **(blocker)** | `Investigation/LF_DetectiveDesk*.c` +1 | 45 | sonnet | - | DE-1, DE-2 |
| DE-5 | Evidence and a witness name a suspect: a lead on the case file | `Investigation/LF_CaseLead*.c` | 45 | sonnet | - | DE-2 |
| DE-6 | The warrant: the suspect is wanted when next seen, or their house door opens for 10 minutes **(blocker)** | `Investigation/LF_Warrant*.c` | 45 | opus | replication | DE-5 |
| DE-7 | A closed case pays the detective $75 inside the duty cap | `Investigation/LF_CasePay.c` | 30 | opus | money | DE-6 |
| DE-8 | A road check finds a smuggler compartment and forged coupons in it | `Vehicles/LF_RoadCheck*.c` | 45 | sonnet | - | - |
| DE-9 | The detective's plain sedan in the motor pool and the plain-clothes locker row | `pack/Prefabs/Vehicles/Police/LF_DetectiveSedan*` +1 | 30 | sonnet | - | - |
| DE-10 | Kit and town fit: the detective room at the station with the desk and the case board | `pack/Place_saint-philippe_detective.layer` +2 | 45 | sonnet | - | DE-4 |
| DE-11 | economy duty lines: case pay and the convoy escort inside the cap **(blocker)** | `tools/lib/economy-duty-060.mjs` | 30 | sonnet | - | DE-7, CV-7 |
| DE-12 | The *Courier* prints "Case closed" (no names) | `Signs/LF_NewspaperEditionCases.c` | 30 | sonnet | - | DE-3 |
| DE-13 | Proof detective-case: a robbed till, the case, a witness, the warrant, the arrest, across a restart **(blocker)** | `agent-box/proofs/detective-case.mjs` | 45 | sonnet | - | DE-6, DE-7, DE-10, DE-11 |
| DE-14 | Nice-to-have: a closed case adds to the officer's rank time | `Police/LF_RankTimeCases.c` | 30 | sonnet | - | DE-13 |

### Chapter 3. The convoy and the clinic

Two mid-ladder jobs between the till and the reserve. The evidence convoy exists as an AI scene in the debug world;
here it gets an island route, a crew job, an officer escort and loot. The clinic robbery uses the cabinet and the
shortage that already exist and adds the job, the presence rule and the standing cost (D12, D13).

| Key | Card | Owns (main) | Min | Model | Risk | Depends |
|---|---|---|---|---|---|---|
| CV-1 | Scout the convoy route: Saint-Philippe station to a central store on the coast road **(blocker)** | `docs/everon/places/convoy-route/**` | 45 | sonnet | - | - |
| CV-2 | Convoy route mapping: spawn, waypoints, target **(blocker)** | `docs/everon/places/convoy-route/mapping.json` | 30 | sonnet | - | CV-1 |
| CV-3 | The convoy job shell: crew of three, police weight 2, one run a day, under the big-job lock **(blocker)** | `Crime/LF_ConvoyJob*.c` | 45 | opus | replication | - |
| CV-4 | Stopping the truck: a blocked road halts the convoy, the AI escort defends | `Investigation/LF_EvidenceConvoyStop*.c` | 45 | opus | replication | CV-3 |
| CV-5 | The truck's seized rows become loot: cartons, goods and up to $4,000 marked **(blocker)** | `Investigation/LF_EvidenceConvoyLoot*.c` | 45 | opus | inventory, money | CV-3 |
| CV-6 | A convoy in progress at a restart ends cleanly; the locker rows are not duplicated **(blocker)** | `Investigation/LF_EvidenceConvoySavePayload.c` | 45 | opus | persistence | CV-5 |
| CV-7 | An on-duty officer can drive the escort instead of the AI, for a duty bonus | `Investigation/LF_ConvoyEscort*.c` | 45 | opus | money | CV-3 |
| CV-8 | The clinic robbery job: two robbers, one medic or two police on duty, the counter held while the cabinet opens **(blocker)** | `Crime/LF_ClinicRobbery*.c` | 45 | opus | replication | - |
| CV-9 | Stolen medicine sells to the south outpost's fence | `pack/Configs/Outposts/LF_OutpostSouthMedicine_Everon1989.conf` | 30 | sonnet | - | CV-8 |
| CV-10 | The shortage on the island: the door notice, medkit price and revive time for an hour | `pack/Configs/Crime/LF_ClinicShortage_Everon1989.conf` +1 | 30 | sonnet | - | CV-8 |
| CV-11 | Identified clinic robbers lose town standing | `Reputation/LF_ClinicRobberyStanding.c` | 30 | sonnet | - | CV-8 |
| CV-12 | Town fit: the convoy route markers and the central store **(blocker)** | `pack/Place_convoy-route.layer` +1 | 45 | sonnet | - | CV-2, CV-4 |
| CV-13 | Town fit: the clinic cabinet room and the door notice | `pack/Place_saint-philippe_clinic-robbery.layer` +1 | 30 | sonnet | - | CV-8, CV-10 |
| CV-14 | economy crime lines for the convoy and the clinic **(blocker)** | `tools/lib/economy-crime-060.mjs` | 30 | sonnet | - | CV-5, CV-9 |
| CV-15 | The *Courier* prints the convoy and the clinic stories | `Signs/LF_NewspaperEditionConvoy.c` | 30 | sonnet | - | CV-3, CV-8 |
| CV-16 | Proof convoy-hit: three robbers stop the truck against an officer escort, across a restart **(blocker)** | `agent-box/proofs/convoy-hit.mjs` | 45 | sonnet | - | CV-6, CV-7, CV-12, CV-14 |
| CV-17 | Proof clinic-robbery: presence refused in words, the run, the shortage start and end **(blocker)** | `agent-box/proofs/clinic-robbery.mjs` | 45 | sonnet | - | CV-9, CV-10, CV-11, CV-13 |

### Chapter 4. The forger

The period chain in place of the named drugs (D16 of 0.5, D4 here): paper from the mill, ink from the stationer, a
press in a rented cellar, cut and bundle; forged fuel coupons and work papers sell at the south outpost and at a fuel
station's back door. Police find them at road checks (DE-8) and the law book gets "Forgery".

| Key | Card | Owns (main) | Min | Model | Risk | Depends |
|---|---|---|---|---|---|---|
| FG-1 | The forger chain table: paper, ink, press, cut, bundle **(blocker)** | `pack/Configs/Chains/LF_Chain_Forger_Everon1989.conf` +1 | 45 | sonnet | - | - |
| FG-2 | Coupon and paper items from vanilla documents, US English print | `pack/Prefabs/Items/Forger/**` +1 | 45 | sonnet | - | FG-1 |
| FG-3 | Scout a cellar for the press (a locked building with a purpose) | `docs/everon/places/forger-cellar/**` | 30 | sonnet | - | - |
| FG-4 | Kit and town fit: the press, the cutting table and the drying line **(blocker)** | `pack/Place_forger-cellar.layer` +2 | 45 | sonnet | - | FG-2, FG-3 |
| FG-5 | Buyers: the south outpost and the back door at two fuel stations | `pack/Configs/Outposts/LF_OutpostSouthForger_Everon1989.conf` +1 | 30 | sonnet | - | FG-2 |
| FG-6 | "Forgery" in the law book, charged by bundle count | `pack/Configs/Law/LF_LawBook_Forgery_Everon1989.conf` | 30 | sonnet | - | FG-1 |
| FG-7 | economy crime line for the forger **(blocker)** | `tools/lib/economy-forger.mjs` | 30 | sonnet | - | FG-5 |
| FG-8 | Proof forger-run: the chain from paper to sale, a road check finds a bundle **(blocker)** | `agent-box/proofs/forger-run.mjs` | 45 | sonnet | - | FG-4, FG-6, FG-7 |

### Chapter 5. Masters of the trade

Level 20 and above, the part of the work scope that has no slot yet (chapters D and E of the
[work scope](scopes/work/experience-scope.md), N48 mastery). Titles, outfits, one active ability per trade, the
trade livery, and the gold vein at Ore Ridge (D14, D15).

| Key | Card | Owns (main) | Min | Model | Risk | Depends |
|---|---|---|---|---|---|---|
| MT-1 | Unlock rows for levels 20 to 30 in every trade, words for each | `pack/Configs/Jobs/LF_TradeUnlocks_Everon1989.conf` | 45 | sonnet | - | - |
| MT-2 | Titles at 25 and 30 on F2, the shift board and the town board **(blocker)** | `Level/LF_TradeTitle*.c` | 45 | sonnet | - | MT-1 |
| MT-3 | The active ability frame: one timed ability per trade, cooldown, HUD timer **(blocker)** | `Level/LF_TradeAbility*.c` | 45 | sonnet | - | - |
| MT-4 | Ability rows for mining, lumber, fishing, farming and hauling | `pack/Configs/Jobs/LF_TradeAbilities_Everon1989.conf` | 30 | sonnet | - | MT-3 |
| MT-5 | Abilities for medic and police that change time, never pay | `pack/Configs/Jobs/LF_ServiceAbilities_Everon1989.conf` | 30 | sonnet | - | MT-3 |
| MT-6 | Mastery outfits at level 30, sold at each trade's shop (vanilla clothes) | `pack/Configs/Shop/LF_Catalogue_Mastery_Everon1989.conf` +1 | 45 | sonnet | - | MT-1 |
| MT-7 | The trade livery at the respray bay at level 30 | `pack/Configs/Vehicles/LF_Liveries_Mastery_Everon1989.conf` | 30 | sonnet | - | MT-1 |
| MT-8 | Scout and map the Ore Ridge gold vein | `docs/everon/places/ore-ridge/**` | 45 | sonnet | - | - |
| MT-9 | Gold ore at mining 20, the smelter's gold bar and the jeweler's buy row **(blocker)** | `pack/Configs/Chains/LF_Chain_Gold_Everon1989.conf` +1 | 45 | sonnet | - | MT-1 |
| MT-10 | Town fit: the gold vein **(blocker)** | `pack/Place_ore-ridge_gold.layer` +1 | 45 | sonnet | - | MT-8, MT-9 |
| MT-11 | Skill leaderboards per trade on the town board | `TownBoard/LF_TradeLeaderboard*.c` | 45 | sonnet | - | MT-2 |
| MT-12 | economy lines: the master rung, gold, abilities at full uptime **(blocker)** | `tools/lib/economy-mastery.mjs` | 30 | sonnet | - | MT-4, MT-9 |
| MT-13 | Proof master-trade: level 20 to 30, an ability, a title, the outfit, a gold bar sold **(blocker)** | `agent-box/proofs/master-trade.mjs` | 45 | sonnet | - | MT-2, MT-6, MT-7, MT-10, MT-12 |
| MT-14 | Nice-to-have: a perk pick at level 20 (the second fork after level 10) | `Level/LF_PerkPick20.c` | 45 | opus | persistence | MT-13 |

### Chapter 6. Neighbours

The villages fill in. Four more towns get a purpose file, so every building there is a home, a shop, a resident's
house, civic or locked. Residents keep hours on the island. The market square opens stalls. The dirt race loop is the
nice-to-have (D16 to D19).

| Key | Card | Owns (main) | Min | Model | Risk | Depends |
|---|---|---|---|---|---|---|
| NB-1 | Purpose files for Meaux and Levie **(blocker)** | `docs/everon/places/meaux/purpose.json` +1 | 45 | sonnet | - | - |
| NB-2 | Purpose files for Chotain and Montignac **(blocker)** | `docs/everon/places/chotain/purpose.json` +1 | 45 | sonnet | - | - |
| NB-3 | Town fit: locks for the purpose-less buildings in Meaux and Levie | `pack/Locks_meaux.layer` +1 | 45 | sonnet | - | NB-1 |
| NB-4 | Town fit: locks for the purpose-less buildings in Chotain and Montignac | `pack/Locks_chotain.layer` +1 | 45 | sonnet | - | NB-2 |
| NB-5 | Spike: can residents walk on the island (navmesh and AI world on MainWorld)? **(blocker)** | `docs/architecture/residents-on-everon.md` | 45 | opus | - | - |
| NB-6 | Residents keep hours: at work by day, at home by night, walked or placed by the spike's answer **(blocker)** | `Residents/LF_ResidentTimetablePlace*.c` | 45 | sonnet | - | NB-5 |
| NB-7 | Timetables for the seven Saint-Philippe residents and two per village | `pack/Configs/Residents/LF_Timetables_Everon1989.conf` | 30 | sonnet | - | NB-6 |
| NB-8 | The market stall on the island: rent at the town hall, $50 a day, sell your goods at your price | `pack/Configs/Market/LF_Stalls_Everon1989.conf` +1 | 45 | opus | money | - |
| NB-9 | Town fit: four stalls on the Saint-Philippe square **(blocker)** | `pack/Place_saint-philippe_stalls.layer` +1 | 30 | sonnet | - | NB-8 |
| NB-10 | A stall's stock and rent survive a restart | `Market/LF_StallSave.c` | 45 | opus | persistence | NB-8 |
| NB-11 | economy line: stall prices stay inside the market band | `tools/lib/economy-stalls.mjs` | 30 | sonnet | - | NB-8 |
| NB-12 | Proof market-day-and-neighbours: a stall sale, residents at work and home across a day **(blocker)** | `agent-box/proofs/market-day.mjs` | 45 | sonnet | - | NB-7, NB-9, NB-10, NB-11 |
| NB-13 | Nice-to-have: the dirt race loop on the island with a record board | `pack/Configs/Racing/LF_RaceCourse_Everon1989.conf` +1 | 45 | sonnet | - | NB-12 |

### Chapter 7. One island, heard and played

Checkpoints, F2 rows, the file line, rumors, *Courier* columns, F3 pages; the replay sweep over the 0.5.0 chapters
(D3), the by-ear pass (D4), the daily rounds, the Saturday full run and the release.

| Key | Card | Owns (main) | Min | Model | Risk | Depends |
|---|---|---|---|---|---|---|
| IS-1 | Checkpoint saves for hours 40, 45 and 50 **(blocker)** | `agent-box/checkpoints/hour-40.json` +2 | 45 | sonnet | - | - |
| IS-2 | F2 "What to do next" rows past hour 40 | `pack/Configs/Quests/LF_QuestGiverTable_Everon1989.conf` | 30 | sonnet | - | - |
| IS-3 | F2 "My file" shows the house, the plot stage and the trade title | `PlayerMenu/LF_PlayerMenuFileTab.c` | 30 | sonnet | - | - |
| IS-4 | Voiced rumors that lead to the plots, the detective desk, the convoy, the forger and the gold | `pack/Configs/Dialogue/LF_Dialogue_RumorsBar.conf` +1 | 45 | sonnet | - | - |
| IS-5 | *Courier* column for new houses and the market | `Signs/LF_NewspaperEditionHomes.c` | 30 | sonnet | - | - |
| IS-6 | F3 pages and the manual: building, detective, convoy and clinic, forger, mastery | `docs/player-manual/12-building.md` +4 | 45 | haiku | - | - |
| IS-7 | Replay sweep, part 1: 0.5.0 Day 1 fixes and Doing time **(blocker)** | `docs/playtest/replay-050/part-1.md` | 45 | sonnet | - | - |
| IS-8 | Replay sweep, part 2: Turf **(blocker)** | `docs/playtest/replay-050/part-2.md` | 45 | sonnet | - | - |
| IS-9 | Replay sweep, part 3: the reserve **(blocker)** | `docs/playtest/replay-050/part-3.md` | 45 | sonnet | - | - |
| IS-10 | Replay sweep, part 4: supply and craft, rank and file **(blocker)** | `docs/playtest/replay-050/part-4.md` | 45 | sonnet | - | - |
| IS-11 | Replay sweep, part 5: One island and the 0.5.0 not-played list **(blocker)** | `docs/playtest/replay-050/part-5.md` | 45 | sonnet | - | - |
| IS-12 | By-ear pass on the 0.5 voices: prison people, ambience, rumors, Marcel, Pascal | `docs/playtest/by-ear-060.md` | 45 | sonnet | - | - |
| IS-13 | Round, day 2: hours 40 to 45 as built | `docs/playtest/rounds/060-day2.md` | 45 | sonnet | - | IS-1 |
| IS-14 | Round, day 3: hours 40 to 48 | `docs/playtest/rounds/060-day3.md` | 45 | sonnet | - | IS-1 |
| IS-15 | Mid-week run, day 4: hours 0 to 4 regression and 45 to 50 | `docs/playtest/rounds/060-day4.md` | 45 | sonnet | - | IS-1 |
| IS-16 | Round, day 5 18:00: hours 40 to 52 as built **(blocker)** | `docs/playtest/rounds/060-day5.md` | 45 | sonnet | - | IS-1 |
| IS-17 | Saturday full run, part 1: hours 40 to 45 with a restart **(blocker)** | `docs/playtest/rounds/060-sat-a.md` | 45 | sonnet | - | IS-1, IS-2, IS-3, IS-4, IS-5, IS-6 |
| IS-18 | Saturday full run, part 2: hours 45 to 49 **(blocker)** | `docs/playtest/rounds/060-sat-b.md` | 45 | sonnet | - | IS-17 |
| IS-19 | Saturday full run, part 3: hours 49 to 52 **(blocker)** | `docs/playtest/rounds/060-sat-c.md` | 45 | sonnet | - | IS-18 |
| IS-20 | Release notes, version bump and the release checklist **(blocker)** | `docs/releases/0.6.0-notes.md` +2 | 45 | sonnet | - | IS-19, IS-7, IS-8, IS-9, IS-10, IS-11, IS-12 |
| IS-21 | Nice-to-have: playtest-town parity for a plot and a stall | `addons/LifeFramework/Worlds/DebugWorld/DebugWorld_Layers/Grid_slice_is-21-060.layer` +1 | 45 | sonnet | - | IS-16 |

The round files take real dates when the build week is set (D1).

### Nice-to-have pull order

Pulled only while fix cards are clear and `slice list --ready` holds less than twice the running count: PL-21 (the
housewarming key), MT-14 (the level-20 perk pick), NB-13 (the dirt race), DE-14 (cases count toward rank time),
IS-21 (playtest-town parity).

### What waits for 0.7 (and why)

| What | Why not now |
|---|---|
| Named drug chains, landings, informants (#4152, N37, N44) | Still no recorded answer to the Workshop policy question; the forger takes the slot (D4) |
| Farm plots and crops, beehives (#809, #810, #801) | "Working the land" follows "A place of your own"; the house comes first |
| Building in a second town beyond Meaux | Eight plots first; more if they fill (D6) |
| The hideout as a raidable house, police raids on owned houses | The warrant opens a door; a raid with defenders is a bigger job |
| The bus line and event scenes (#1101, #1754) | Large; residents keeping hours comes first |
| Crew robbery roles and hands-up (#780 to #783) | The convoy and the clinic are the new mid-ladder; roles can then fit all of them |

## 5. Critical path and the week

### Critical paths

| Chain | Cards | Minutes | Fallback if it slips |
|---|---|---|---|
| The house | PL-3 → PL-4 → PL-5 → PL-17 → PL-20 | 225 | Feed-from-trunk slips: stages take materials from the hands and pockets only, said in the notes |
| The house, complete | PL-3 → PL-4 → PL-8 → PL-12 → PL-20 | 225 | Yard garage slips: the house ships without it; the town garage stays |
| Plots on the map | PL-1 → PL-2 → PL-15 → PL-17 → PL-20 | 210 | Meaux slips: four Saint-Philippe plots ship |
| Detective | DE-2 → DE-5 → DE-6 → DE-7 → DE-11 → DE-13 | 240 | Warrant on a door slips: the warrant marks the suspect wanted only |
| The convoy | CV-3 → CV-5 → CV-6 → CV-16 | 180 | Officer escort slips: AI escort only |
| The convoy route | CV-1 → CV-2 → CV-12 → CV-16 | 165 | |
| Forger | FG-1 → FG-2 → FG-4 → FG-8 | 180 | |
| Mastery | MT-1 → MT-9 → MT-10 → MT-13 | 180 | Gold slips: titles, outfits and abilities ship; gold in 0.6.1 |
| Neighbours | NB-5 → NB-6 → NB-7 → NB-12 | 165 | Spike says no walking: residents appear at work by day and at home by night (D17) |

The first cards of these chains (PL-1, PL-3, DE-2, CV-1, CV-3, CV-8, FG-1, MT-1, MT-8, NB-5) start first.

### Day by day

| Day | Lift holds on | Gates and proofs |
|---|---|---|
| 0 (0.5.0 release day) | none | 0.5.0 findings become FX cards |
| 1 | FX-1 to FX-9; the chain starts above; PL-6, PL-11, PL-13; DE-1, DE-8, DE-9; CV-7; FG-3; MT-3; NB-1, NB-2, NB-8; IS-1 to IS-12 (replay sweep first) | Interrogate PL-4, PL-11, CV-3, CV-8. Replay sweep parts 1 to 5 run in the 2p lanes |
| 2 | Everything whose dependencies merged on day 1; mapping cards PL-2, CV-2, MT-8 go to the lead to merge | `wt e2e` PL-4, PL-11, DE-3. IS-13 round |
| 3 | Kits, economy cards, the warrant and the convoy loot | `wt e2e` PL-8, PL-12, PL-13, CV-6, NB-10. IS-14 round |
| 4 | Town fits (at most three island looks at once), proofs | IS-15 mid-week run |
| 5 | Remaining proofs, nice-to-haves in pull order, fix cards first | IS-16 at 18:00; `economy` shows every new row on its rung; `audit placement --strict` clean; **must-have cutoff 22:00** |
| 6 (Saturday) | IS-17 to IS-19 at 08:00, fix cards only | Cut `release-0.6.0` from the newest `green` head at 15:00; RC on the 0grind alpha for the 19:00 UK session |
| 7 (Sunday) | IS-20 | Release checklist, Workshop publish of core and pack, 0grind updated at 0 players |

D3 gate: a chapter's cards enter the RC only when the replay sweep part covering what it builds on is merged
(chapter 1 on IS-10, chapter 2 on IS-7 and IS-9, chapter 3 on IS-9, chapter 4 on IS-10, chapters 5 and 6 on IS-11).

## 6. Pay ladder (unchanged rules, new rows)

- **Police** duty stays $350 to $450 an hour, the lowest paid. The detective's case pay (DE-7) and the convoy escort
  (CV-7) are bonuses inside the duty cap. `economy`: DE-11.
- **Medics** stay $480 to $600 an hour. Medic abilities change time, not pay (MT-5).
- **Civilian trades** stay above police at the same stage. Level-30 masters with gold and abilities sit on the master
  rung, above medics at the top (MT-12). The market stall pays the seller's own price inside the market band
  (NB-11).
- **Housing** is a sink, not income: building costs about 60% of buying the same house, paid in hauling time instead
  of cash (PL-19).
- **Crime** sits above the civilian rung with more swing: the convoy below the reserve, the clinic below the convoy
  with a standing cost, the forger about level with the tobacco run with less risk per hour and more per stop
  (CV-14, FG-7).

Any row that leaves its rung fails the chapter.

## 7. Risks

| Risk | Effect | Mitigation |
|---|---|---|
| The build-stage rules were written in M8 and never driven | Stages stall or eat materials | PL-4 first with an interrogate review; the rules' own test stays green |
| Plots on free ground sit on slopes or in the way of maintainer edits | Floating stage props, a blocked road | PL-1 picks only flat plots from the dossier; `audit placement --strict`; maintainer edits win |
| Furniture and the yard car add load to every save | Slow saves, restart bugs | The 30-piece cap (D7), one yard car (D8), each a section with an e2e |
| The convoy's AI driver gets stuck on the coast road | No convoy, no job | The scene already has stuck detection; CV-1 scouts a route the AI drives cleanly; fallback is a shorter route |
| Residents cannot walk on MainWorld | No timetable life | NB-5 spike first; placed-by-hour fallback (D17) |
| The forger reads as a money-printing exploit | The economy breaks | Coupons sell to two buyers with a daily purse, not as cash (D4, FG-7) |
| Police find the detective desk a chore | Cases rot | Cases come only from crimes with no arrest; a case closes itself after 7 days (D10) |
| The verification debt from 0.5 | Another "not replayed" list | The D3 gate on the replay sweep |
| Persistence load: build stages, furniture, the yard car, lockers, case files, the convoy, stalls | Restart bugs | Each is a section payload with an e2e and an interrogate review |

## 8. Decisions for the maintainer

Each has a recommended answer. With no answer within a day, the lead takes the recommendation and says so.

1. **D1 The window.** Recommend: cut the cards with no `hold` the day 0.5.0 is published, dispatch at once, and hold
   the RC on the first Saturday with at least five build days before it.
2. **D2 The cut.** Recommend: ship the seven chapters above. Farm plots, named drugs, raids and the bus wait for 0.7.
3. **D3 The verification gate.** Recommend: as in 0.5. A 0.6 chapter does not enter the RC until the 0.5 cards it
   builds on are replayed or listed for the maintainer (IS-7 to IS-11). Agents never close `needs-playtest` issues.
4. **D4 Named drugs.** Recommend: there is still no Workshop answer, so per 0.5's D16 the slot goes to one period
   chain, the forger (forged fuel coupons and work papers). Named drugs stay out until the answer is in writing.
5. **D5 How a house is built.** Recommend: only on bought plots, never by converting an existing house. Three tiers
   (cabin, cottage, farmhouse) and four stages each. A cottage takes about two hours of hauling with a truck and costs
   about 60% of buying a house of its size.
6. **D6 Plots.** Recommend: eight plots (four at Saint-Philippe's edge, two in Meaux, two on the west farm road), one
   plot per character, and an unbuilt plot lapses after 14 days with no work, with half the deed refunded.
7. **D7 Furniture.** Recommend: 30 placed pieces per house. Picking a piece up returns the item. Storage pieces keep
   their contents across a restart.
8. **D8 Yard garage.** Recommend: one car per house (built or bought), stored in the yard and kept across a restart.
   It does not replace the town garage slots.
9. **D9 Lockers.** Recommend: lockers at the docks, the station (police only) and each leased hideout, $40 a week.
   An unpaid locker goes to lost-and-found for 7 days.
10. **D10 The detective.** Recommend: Sergeant and above, a free course at the training desk. A case opens when a
    logged crime has no arrest in 30 minutes, and it closes itself after 7 real days. A closed case pays $75 inside
    the duty cap, so police stay the lowest paid.
11. **D11 The warrant.** Recommend: a warrant either marks the suspect wanted the next time they are seen, or opens
    their house door for 10 minutes. The owner is told. Only contraband is seized and nothing else is touched.
12. **D12 Convoy numbers.** Recommend: a crew of three from one gang, police weight 2, one run per real day under the
    big-job lock. The truck carries the seized goods and up to $4,000 marked. An on-duty officer can drive the escort
    for a $50 bonus, otherwise the AI escorts.
13. **D13 Clinic robbery.** Recommend (M7 P1 and P2): at least one medic or two police on duty, a 60-minute shortage
    (medkits cost more, a revive at the clinic takes longer, and a notice on the door says why), a town-standing loss
    for each identified robber, and never a block on revives.
14. **D14 Mastery.** Recommend: titles at 25 and 30, the outfit and the trade livery at 30, and one active ability per
    trade at level 20 (at most +25% for two minutes, ten-minute cooldown). Abilities for police and medics change
    time, never pay.
15. **D15 Gold.** Recommend: one gold vein at Ore Ridge for mining 20 and above, a gold bar at the smelter and a buy
    row at the jeweler, on the master rung.
16. **D16 Every building has a purpose.** Recommend: purpose files for Meaux, Levie, Chotain and Montignac. Any
    building with no purpose is locked (NB-1 to NB-4).
17. **D17 Residents.** Recommend: one spike card first (NB-5). If residents can walk on MainWorld they walk their
    timetable; if not, they appear at work by day and at home by night. Either way they keep hours.
18. **D18 Market stalls.** Recommend: four stalls on the Saint-Philippe square, rented at the town hall for $50 a real
    day, selling the renter's own goods at their own price inside the market band.
19. **D19 Racing.** Recommend: the dirt race loop stays a nice-to-have (NB-13).

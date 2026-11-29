# Next release: 0.4.0 (the week plan, proposal)

A proposal for the maintainer. No issue is cut and nothing is dispatched until the maintainer approves it and
answers (or accepts) the decisions in section 6. Only the **Day 1 fixes** block (section 2) may start before that:
it is the after-0.3.0 backlog ([after-030-backlog.md](after-030-backlog.md)), all bugs and proof gaps in what
players already have. Fix cards for 0.3.0 itself still go first, built with `--base release-0.3.0`
([0.3.0 branch](next-release-0.3.0.md) "Release checklist").

Sources: the [0.3.0 plan](next-release-0.3.0.md) (its "Later: 0.4" table, stretch list and decisions N38 to N49),
the five experience scopes ([work](scopes/work/experience-scope.md), [crime](scopes/crime/experience-scope.md),
[gangs](scopes/gangs/experience-scope.md), [police](scopes/police/experience-scope.md),
[world](scopes/world/experience-scope.md)), the [0.3.0 notes](../releases/0.3.0-notes.md), the 2026-11-27
playtests and the [release smoke](../playtest/release-smoke-2026-11-28.md), and the maintainer's standing
wishlist.

**In numbers.** Six chapters, **85 must-have cards** plus **16 Day 1 fix cards**, and 12 nice-to-have cards
in pull order. That is deliberately about half of 0.3.0's 162: 0.3.0 shipped with a "known issues" list and a
"not replayed" list as long as its feature list. In 0.4.0 every must-have card ends with a picture, a session or a
restart proof, and about a third of the week's lanes is kept for fix cards from the daily rounds. Week: Mon
2026-11-30 to Sun 2026-12-06, about eight agents, a release candidate on Saturday, the release on Sunday.

## 1. The pitch

0.3.0 ends at hour 10 with a crew, a flag and a truck, and then the crew has nothing to do together. **0.4.0 adds
hours 10 to 25 and makes the crew the centre of them.** Two friends rob a petrol station together the night they
found their gang, with no police needed to start it. They lease the still barn as a hideout, keep their take in a
members' stash and roll untaxed cigarettes at the barn's press from leaf they grew in a clearing. They sell the
cartons to Marguerite at the new south outpost, whose boat brings what the north camp won't sell. When one of them
is caught, the rest break that member out of the Saint-Philippe cell with charges on the door and a car waiting at a cove.
Players on the legal side get vehicles and pockets that carry what each chain needs, loaded the game's own way.
From hour 18 they can take a pilot license and buy a civilian helicopter. Anyone who buys a house can lock it and hand
spare keys to friends. The new loops are a crew evening (petrol station, then leaf, then the press, then the
outpost), a worker's climb (the right vehicle for the chain, then the license, then the helicopter), and the rare
server night of a break.

### Hours 10 to 25

| Hour | What the player does | Chapter | Hook into the next hour |
|---|---|---|---|
| 10 to 12 | **Crew:** two members walk into the Saint-Philippe fuel station, one holds the till, one watches the road on the gang radio, and they split the marked notes 40 m away. **Worker:** the haul ladder says the iron run wants a van; they load sacks into its own storage by hand | 1, 4 | The barkeeper: "The still barn's for rent, if you've got friends" |
| 12 to 14 | The crew leases the still barn ($300 a day from the fund): the flag goes up on its pole, the stash crate takes the take, the press stands in the back room. Leaf seedlings from the barn's shelf go into a hidden clearing | 2, 5 | The leaf needs a day to dry. The rumor: "Someone at the south farm pays more than the bars" |
| 14 to 16 | Dry the leaf at the rack, roll cartons at the press, sell them under the counter at the Chotain bar or, better, to Marguerite at the south outpost, who also sells the heist mask and smuggled goods. The farm compound's hidden garage keeps the gang van out of a stop search | 2, 5 | Underworld tier 2 (the north rifle rack). The *Courier*: "Contraband cigarettes found near Levie" |
| 16 to 18 | One member is caught with cartons and booked for 15 minutes. From the cell phone they page the crew. A free member asks Old Pascal at the bar what is missing, the crew brings two charges and a car, and the break runs against the police on duty. Recaptured: back to the cell and barred for a day | 3 | The radio: "Pascal says the cops count you now" |
| 18 to 20 | **Worker:** the export board by truck at master rates. The pilot license: a written sheet at the flight school and a check flight through four gates. **Officer:** tracking escapees on the pager, burning a leaf plot, recapture bonuses | 4, 3, 5 | The helicopter dealer's price board: UH-1H, $14,000 |
| 20 to 25 | The worker's own UH-1H in a hangar on the airfield, landing only on marked pads in towns. The crew buys a house, locks it, cuts two spare keys and sets it as their spawn. A second hideout (two per gang) picks its perk | 4, 2 | Past 25: turf, wars over hideouts, the Correctional Center and the reserve (0.5) |

**Solo and quiet-server fallbacks.** The leaf, the press, the south outpost, the haul ladder and the helicopter need
nobody else. The crew job needs two players and no police. The break needs police online by design, and a quiet
night does not block the rest of the evening.

---

## 2. Day 1 fixes (may start before approval)

The [after-030 backlog](after-030-backlog.md) rows 3 to 16, plus one replay round. Rows 1 and 2 are features and
sit in chapters 1 and 2. Keys `FX-`. Paths are under `addons/LifeFramework/Scripts/Game/Feature/` unless they start
with `pack/` (= `addons/LF_Everon1989/`), `tools/`, `agent-box/` or `docs/`.

| Key | Goal (one line) | Owns | Size | Model | Depends | Backlog row / issue |
|---|---|---|---|---|---|---|
| FX-1 | The motor pool's "a vehicle stands in the bay" check ignores what is not there, for medic and police bays | `Medic/LF_MedicFleet*.c`, `Police/LF_PoliceCarPool.c` | 45 | sonnet | - | 3 / #5196, #4623 |
| FX-2 | The dock bar gate stands open for an ambulance (a `town-` pass of one gate) | the dock place layer | 30 | sonnet | - | 4 / #5197 |
| FX-3 | Proof `ambulance-carry`: load a downed patient, drive with the siren, deliver to a bed, two clients | `agent-box/proofs/ambulance-carry.mjs` | 45 | sonnet | FX-2, FX-10 | 4 / #5197 |
| FX-4 | The bill names a desk that takes it, the death screen matches the cash rule, one bill per death | `Character/Spawning/LF_HospitalBill.c`, `Medic/LF_TreatmentBills.c` | 45 | opus (money) | - | 6 / #5198, #3152 |
| FX-5 | A pickaxe on sale at the Highstone miners' supply; "Sell these" with no row chosen says why | pack `Configs/Shop/` miners' supply rows, its sheet file | 30 | sonnet | - | 7 / #5199 |
| FX-6 | The arrival waypoint hides while downed, dead, cuffed or being arrested | `Map/LF_MapWaypointUI.c`, `Quests/LF_ArrivalGuide.c` | 30 | sonnet | - | 12 / #5201 |
| FX-7 | A greyed sell row gives its reason; map "Zoom out" clears the scale bar; the locker toast names the price | the three files #5201 names | 45 | sonnet | - | 12 / #5201 |
| FX-8 | The *Courier* prints a first edition in a fresh world (openings and prices) | `Signs/LF_NewspaperEdition*.c` | 45 | sonnet | - | 9 / #4235 |
| FX-9 | Stocked shelf goods are saved with the world and the gondolas start stocked | `Shop/LF_StoreShelfSave.c` | 45 | opus (persistence) | - | 10 / #3127, #4819, #4901 |
| FX-10 | Harness: `hurt <player> fall` with no instigator, and a cash grant | `agent-box/harness*` verb files | 45 | sonnet | - | 13 / #5202 |
| FX-11 | Harness: `walk`, `parkat <player>`, a hold that follows a running proof | `agent-box/session*.mjs`, verb files | 45 | sonnet | - | 13 / #5202 |
| FX-12 | The north camp at 22:00: look, fix the lamps that do not read | `Place_outpost-north_camp.layer` (`town-` pass) | 45 | sonnet | - | 11 / #4978 |
| FX-13 | A prisoner's HUD jail clock is right at once after a rejoin | `Police/LF_Jail*.c` (the clock write) | 30 | opus (replication) | - | 15 |
| FX-14 | First-hour pay above the police floor, and a first sentence a fresh account can bail (D12, D13) | pack orchard, fish buyer and tackle rows; pack `LF_JailBreak_Everon1989.conf` | 30 | opus (money) | D12, D13 | 14, 16 |
| FX-15 | Replay round, part 1: restart cars, vault drill, duty NPC buttons, farming, fishing, premium-buyer overflow, bench repair | `docs/playtest/rounds/2026-11-30.md` | 45 | sonnet | FX-10 | 8 / #5200 |
| FX-16 | Replay round, part 2: gang marks and bars, gang radio voice, second-player jail chores and bed, furniture storage, laundering, saw drops, camp at night | same report, part 2 | 45 | sonnet | FX-10, FX-12 | 8 / #5200 |

Every failure FX-15 or FX-16 finds becomes a fix card that morning. The parts of #5200 that need a human (sounds by
ear, a walk timed on foot, a human ten-hour run) go on the maintainer's playtest checklist.

---

## 3. The chapters

Card keys: `CN-` crew nights, `HO-` homes and hideouts, `BB-` behind bars, `WW-` wings and wheels, `SO-` south
and smoke, `IN-` integration. Size is minutes; every card is one slice of at most 45 min / 60 calls
([slice card](../process/slice-card.md)). Model: opus for money, RPC or replication, persistence and design;
sonnet for the rest; haiku for doc and voice-manifest cards. Each chapter ends in a `town` card that moves its
grid cells into the island in a `town-<N>` worktree; no other card edits a town layer.

| # | Chapter | Player value | Must | Nice |
|---|---|---|---|---|
| 1 | Crew nights | A gang's first evening is a job two friends can start tonight | 6 | 2 |
| 2 | A place of our own | Hideouts with a members' stash and a perk; a house you lock and share | 17 | 2 |
| 3 | Behind bars | The prison break as the server's rare crew event, on the cell players know | 14 | 2 |
| 4 | Wings and wheels | Vehicles and pockets sized to the chains, loaded natively; the pilot license and the helicopter | 18 | 2 |
| 5 | South and smoke | The south outpost and the leaf-to-carton chain that runs through the hideout | 14 | 2 |
| 6 | One island | The thread: F2, rumors, the *Courier*, F3, `economy`, the playtest rounds and the release | 16 | 2 |

### Chapter 1. Crew nights (backlog row 1)

**Player value.** The petrol-station crew job already runs in the grid (`LF_CrewRob*`, #3404, #3401). It reaches
the island: two or three members, one holds the till, the take grows while they hold, the alarm calls police but
needs none on duty to start. Epics #780, #781.

| Key | Goal | Owns | Size | Model | Depends | M/N |
|---|---|---|---|---|---|---|
| CN-1 | Pack crew-job values and words (#3407), and its row in the police-minimum table (rung 1b: 0 police, crew 2, 45 min per station) | pack `Configs/Crime/LF_CrewRob_Everon1989.conf`, pack test | 30 | opus (money) | - | M |
| CN-2 | Lookout and alarm feel: the alarm names the crew size, a lookout hears the officer coming on the gang radio | `Crime/LF_CrewRobLookout.c` | 45 | sonnet | CN-1 | M |
| CN-3 | Clerk and crew lines voiced ("Hands where I can see them", the clerk's answers) | pack `Sounds/Voice/Crime/Crew/*`, dialogue rows | 30 | haiku | CN-1 | M |
| CN-4 | Town: crew tills at the Saint-Philippe and road fuel stations | `Place_saint-philippe_fuel.layer`, `Place_roadfuel_fuel.layer` | 45 | sonnet | CN-1 | M |
| CN-5 | Proof `crew-rob-island`: two clients rob, split, a third-party alarm reaches dispatch | `agent-box/proofs/crew-rob-island.mjs` | 45 | sonnet | CN-4 | M |
| CN-6 | `economy` crime line for the crew till (expected clean per head on the crime rung) | `tools/lib/economy-crime*.mjs` | 30 | sonnet | CN-1 | M |
| CN-7 | The heist mask (the Meshy mask budget, D10), sold at the south outpost | pack `Prefabs/Items/Clothing/LF_HeistMask*`, assets | 45 | sonnet | SO-3 | N |
| CN-8 | The store safe as a crew job (rung 2 with a holder and a lookout) | `Crime/LF_CrewRob*.c` safe binding | 45 | sonnet | CN-5 | N |

### Chapter 2. A place of our own (backlog rows 2 and 5; wishlist: hideouts, members' stash, house locks)

**Player value.** A hideout is a reason to hold ground: a members' stash and one perk you can see in the room.
Three hideouts in 0.4.0, two per gang (D4): the still barn (the press), the farm compound (hidden garage), the
bunker (big stash). They are leased in 0.4.0; capture in a war comes with turf in 0.5. Homes: an owner locks and
unlocks at the house sign, sets spawn, and hands spare keys that can be held and given. Builds on `LF_Hideout`,
`LF_OrgHideoutLease`, the hideout stash, `LF_HouseLockAction`, `LF_KeyComponent`. Epics #4146, #3201.

| Key | Goal | Owns | Size | Model | Depends | M/N |
|---|---|---|---|---|---|---|
| HO-1 | Hideout registry by component through `LF_Places`; cap two per gang; the holder saved | `Hideouts/LF_HideoutRegistry*.c` | 45 | opus (persistence) | - | M |
| HO-2 | Lease board: lease, give up, read; $300 a day from the fund at the daily reset; two unpaid days release it | `Hideouts/LF_HideoutLeaseBoard*.c` | 45 | opus (money) | HO-1 | M |
| HO-3 | Members' stash in each hideout: rank rights (no prospects), kept across a restart | `Hideouts/LF_HideoutStashRights*.c` | 45 | opus (persistence) | HO-1 | M |
| HO-4 | Perk: big stash (three times the base) | `Hideouts/LF_HideoutStashSize.c` | 30 | sonnet | HO-3 | M |
| HO-5 | Perk: hidden garage (one gang vehicle parked, kept across restarts, skipped by a stop search) | `Hideouts/LF_HideoutGarage*.c` | 45 | opus (persistence) | HO-1 | M |
| HO-6 | Perk: the press, a hideout processing station only the holder can use | `Hideouts/LF_HideoutPerkStation*.c` | 45 | sonnet | HO-1 | M |
| HO-7 | Scout the bunker; refresh the still barn and farm compound dossiers | `docs/everon/places/hideout-*/` | 30 | sonnet | - | M |
| HO-8 | Kit: still barn back room with the press and stash | grid cell `slice-HO-8` | 45 | sonnet | HO-7 | M |
| HO-9 | Kit: farm compound shed garage and stash | grid cell `slice-HO-9` | 45 | sonnet | HO-7 | M |
| HO-10 | Kit: bunker stash room | grid cell `slice-HO-10` | 45 | sonnet | HO-7 | M |
| HO-11 | Town: the still barn and the farm compound | their place layers | 45 | sonnet | HO-2 to HO-9 | M |
| HO-12 | Town: the bunker | its place layer | 45 | sonnet | HO-2 to HO-4, HO-10 | M |
| HO-13 | Owner locks, unlocks and sets spawn at the house sign (#3208) | `Property/LF_HouseSignOwner*.c` | 40 | sonnet | - | M |
| HO-14 | A house key can be held, named for its house, and passed with "Give item" (#2435) | `Houses/LF_KeyComponent.c`, `Houses/LF_KeyItemUIInfo.c` | 45 | opus (replication) | - | M |
| HO-15 | Spare keys at the sign ($50, at most three) and "Change the locks" to revoke them | `Property/LF_HouseSpareKey*.c` | 45 | opus (money) | HO-13, HO-14 | M |
| HO-16 | Proof `house-keys`: lock, give a key, friend opens, stranger refused, restart keeps it | `agent-box/proofs/house-keys.mjs` | 45 | sonnet | HO-15 | M |
| HO-17 | Proof `hideout-night`: lease, stash, perk, restart, two members | `agent-box/proofs/hideout-night.mjs` | 45 | sonnet | HO-11 | M |
| HO-18 | Perk: radio relay (gang radio range doubled) as a fourth hideout's perk | `Comms/LF_GangRadioRelay.c` | 45 | sonnet | HO-1 | N |
| HO-19 | Hideout ambience beds (generator, kettle, a dog) | pack `Sounds/Ambience/Hideouts/` | 30 | haiku | - | N |

### Chapter 3. Behind bars (wishlist 12, #798, #1027; decisions D2, D3)

**Player value.** The rare server night: a member is in the cell, the crew gets him out against the police on
duty, and both sides remember it. It runs at the **Saint-Philippe station jail** (D2), on the break rules already
in-dev and shipped off (#3420 to #3422, `LF_PrisonBreak*`, `LF_PrisonEscape`, `LF_Breach`). The Correctional Center
and its prison life wait for 0.5. The gangs P cards and the police B cards are merged here.

| Key | Goal | Owns | Size | Model | Depends | M/N |
|---|---|---|---|---|---|---|
| BB-1 | Break event shell: preconditions (D3), phases prep, escape, extraction, outcome; one at a time under the big-job lock; cooldown | `Police/LF_PrisonBreakEvent.c` | 45 | opus (design, replication) | - | M |
| BB-2 | "Call my crew" on the cell phone pages every free member | `Police/LF_JailCallCrew.c` | 30 | sonnet | BB-1 | M |
| BB-3 | Old Pascal at the bar says what is missing (members, police, cooldown) and starts prep | `Police/LF_PrisonBreakContact.c` | 45 | sonnet | BB-1 | M |
| BB-4 | Prep notices: dispatch names the prisoners, prisoners told help is coming | `Police/LF_PrisonBreakNotice.c` | 30 | sonnet | BB-1 | M |
| BB-5 | The two charges open the doors only in the escape phase; the old two-charge path becomes this step | `Police/LF_JailBreak.c` | 45 | sonnet | BB-1 | M |
| BB-6 | Extraction: one of six points, the driver at 5 min, "Escape" hold | `Police/LF_PrisonBreakExtract.c` | 45 | sonnet | BB-1 | M |
| BB-7 | Police see escapees every 30 s; "Take back to cell" | `Police/LF_PrisonBreakTrack.c` | 45 | opus (replication) | BB-1 | M |
| BB-8 | Outcomes per prisoner: recapture bonus inside the duty cap, the bar, the summary notice, police XP | `Police/LF_PrisonBreakOutcome.c` | 45 | opus (money) | BB-6, BB-7 | M |
| BB-9 | Hold the auto restart during a break; resume after a crash | `Police/LF_PrisonBreakSave.c` | 45 | opus (persistence) | BB-1 | M |
| BB-10 | HUD event timer line ("Escape: 12:40") | `Notifications/LF_EventTimerLine.c` | 30 | sonnet | BB-1 | M |
| BB-11 | Six extraction points (pack data, 1 to 5 km from the jail) and their dressing | pack `Configs/Police/LF_PrisonBreak_Everon1989.conf`, grid cell `slice-BB-11` | 45 | sonnet | BB-6 | M |
| BB-12 | Old Pascal and the driver: NPCs, outfits, voiced lines; the siren and break radio lines | pack `Prefabs/Characters/Break/`, voice and sound folders | 45 | sonnet | BB-3 | M |
| BB-13 | Town: Pascal at the bar, the extraction points | the bar and point place layers | 45 | sonnet | BB-1 to BB-12 | M |
| BB-14 | Proof `prison-break`: prisoner and member on two clients, with the police count from config | `agent-box/proofs/prison-break.mjs` | 45 | sonnet | BB-13 | M |
| BB-15 | Scout the Correctional Center site for 0.5 (N38) | `docs/everon/places/prison/` | 30 | sonnet | - | N |
| BB-16 | Prison clothes on booking, civilian clothes back at release (N40) | `Police/LF_PrisonProperty*.c` | 45 | opus (inventory, persistence) | - | N |

### Chapter 4. Wings and wheels (wishlist: helicopter shop and pilot license; vehicle and inventory progression)

**Player value.** Each chain wants the next carrier up and the player can see why. A van takes 8 sacks to a car's
4, and the player drags them into the vehicle's own storage. The capacity table from 0.3.0 (`LF_Capacity.conf`) becomes
true for every vehicle sold and for pockets and packs, balanced across the chains. At the top of the legal climb:
the pilot license and a civil UH-1H (N46), with a hangar pad and marked landing pads. Epics #4144, #4142, #4143.

| Key | Goal | Owns | Size | Model | Depends | M/N |
|---|---|---|---|---|---|---|
| WW-1 | Capacity audit: the real native storage of every sold vehicle and every pocket and pack, against the ladder | `docs/balance/capacity-audit.md`, `tools/commands/capacity-audit.mjs` | 45 | sonnet | - | M |
| WW-2 | Capacity ladder v2: a row for every sold vehicle class and the player tiers; the validator checks the order and that each chain's best loop needs its rung | `Configs/Vehicles/LF_Capacity.conf`, `tools/validation/validate-capacity-ladder.mjs` | 45 | opus (design) | WW-1 | M |
| WW-3 | Pack storage overrides: cars, pickups and vans to the ladder (by component GUID) | pack `Prefabs/Vehicles/Wheeled/{S105,UAZ469,UAZ452,S1203}/*` | 45 | sonnet | WW-2 | M |
| WW-4 | Pack storage overrides: trucks and the helicopter | pack `Prefabs/Vehicles/{Wheeled/Ural4320,Wheeled/M923A1,Air}/*` | 45 | sonnet | WW-2 | M |
| WW-5 | Pockets and packs to the ladder; three backpack tiers on sale | pack catalogue and clothing rows | 45 | sonnet | WW-2 | M |
| WW-6 | Chain goods go into native vehicle storage (drag, or "Load into the trunk"), with a refusal that says why | `Vehicles/LF_VehicleLoad*.c` | 45 | opus (inventory, replication) | WW-2 | M |
| WW-7 | Economy pass: `economy` per chain per rung; buyer rows tuned so the ladder holds | pack `Configs/Market/` rows, `tools/lib/economy-*.mjs` | 45 | sonnet | WW-3 to WW-6 | M |
| WW-8 | Proof `haul-ladder`: each chain's goods loaded into its vehicle and sold, in a session | `agent-box/proofs/haul-ladder.mjs` | 45 | sonnet | WW-6 | M |
| WW-9 | Pilot license: the written sheet (paperwork) and the check flight through four gates | `License/LF_FlightCheck*.c` | 45 | sonnet | - | M |
| WW-10 | Scout the airfield (the flight school, hangar and pad spots) | `docs/everon/places/airfield/` | 30 | sonnet | - | M |
| WW-11 | Airfield kit: flight school desk, hangar, pad, windsock | grid cell `slice-WW-11` | 45 | sonnet | WW-10 | M |
| WW-12 | Helicopter catalogue and hangar pad storage, kept across a restart | `Vehicles/LF_HangarPad*.c`, pack `Configs/Vehicles/LF_Hangar_Everon1989.conf` | 45 | opus (money, persistence) | WW-9 | M |
| WW-13 | No landing in a town safe zone except on a marked pad | `Vehicles/LF_LandingRule*.c` | 45 | sonnet | WW-12 | M |
| WW-14 | Civil UH-1H repaint through the livery pipeline, with its credit row | pack `Prefabs/Vehicles/Air/*`, `docs/credits.md` | 45 | sonnet | - | M |
| WW-15 | Flight instructor and dealer: outfits and voiced lines | `tools/assets/dialogue/{flight_instructor,heli_dealer}/*` | 45 | sonnet | WW-10 | M |
| WW-16 | Town: the airfield and the landing pads in Saint-Philippe | the airfield and pad place layers | 45 | sonnet | WW-9 to WW-15 | M |
| WW-17 | Proof `first-flight`: license, buy, fly, land on a pad, hangar, restart | `agent-box/proofs/first-flight.mjs` | 45 | sonnet | WW-16 | M |
| WW-18 | `economy` lines for the helicopter (price in hours on each rung) and the license | `tools/lib/economy-air.mjs` | 30 | sonnet | WW-12 | M |
| WW-19 | Lighthouse supply run: a crate a day to each lighthouse, by truck or helicopter (work A4, D8) | `Jobs/LF_SupplyRun*.c`, pack rows | 45 | sonnet | WW-12 | N (pulled first) |
| WW-20 | Lighthouse drop spots placed | the lighthouse place layers | 45 | sonnet | WW-19 | N |

### Chapter 5. South and smoke (wishlist: the south outpost; the hideout press needs a chain)

**Player value.** The south outpost pairs with the north (GA-O8, O10, O6, O11), with its own trader and stock. The
press in the hideout needs a chain. It gets **untaxed tobacco**: leaf from a hidden clearing, dried at a rack,
rolled at the press, sold as cartons at the bars and the outposts (D6). That chain names no drug, so it is
safe under the Workshop policy, and it extends the 0.3.0 cigarette run. Named drug chains wait for the
policy answer (N37).

| Key | Goal | Owns | Size | Model | Depends | M/N |
|---|---|---|---|---|---|---|
| SO-1 | Scout and map the south outpost site | `docs/everon/places/outpost-south/` | 30 | sonnet | - | M |
| SO-2 | South dressing kit (the barn camp) | grid cell `slice-SO-2` | 45 | sonnet | SO-1 | M |
| SO-3 | South stock table: smuggled goods, the mask, nothing above a pistol (D11) | pack `Configs/Outposts/` south rows | 30 | opus (money) | - | M |
| SO-4 | Marguerite and two guards: NPCs, loadouts, voiced lines | pack `Prefabs/Characters/Outposts/South*`, voice | 45 | sonnet | SO-1 | M |
| SO-5 | South ambience bed | pack `Sounds/Ambience/Outposts/South*` | 30 | haiku | - | M |
| SO-6 | Town: the south outpost | its place layer | 45 | sonnet | SO-2 to SO-5 | M |
| SO-7 | Leaf: hidden crop rows on the existing hidden-crop system, seedlings on the barn shelf | pack `Configs/Farming/` leaf rows | 45 | sonnet | - | M |
| SO-8 | Leaf plant stages and the drying rack (vanilla props first) | pack `Prefabs/Chains/LF_DryingRack.et`, crop prefabs | 45 | sonnet | - | M |
| SO-9 | Chain rows: dry at the rack, roll at the hideout press, a carton out | pack `Configs/Resources/ResourceChains_Tobacco.conf` | 45 | sonnet | SO-7, SO-8, HO-6 | M |
| SO-10 | Buyers: cartons at the bars' counter outlets and both outposts, with demand caps; tier-2 standing | pack `Configs/Crime/` outlet rows, `Outposts/LF_OutpostBuyer.c` rows | 45 | opus (money) | SO-9 | M |
| SO-11 | Police: "Burn the plot" and leaf and cartons in the contraband class on the charge sheet | `Police/LF_BurnPlotAction.c`, goods class rows | 45 | sonnet | SO-7 | M |
| SO-12 | Town: two leaf clearings | their place layers | 45 | sonnet | SO-7, SO-8 | M |
| SO-13 | Proof `smoke-run`: plant, dry, press, sell south, with a restart in the middle | `agent-box/proofs/smoke-run.mjs` | 45 | sonnet | SO-6, SO-10, HO-11 | M |
| SO-14 | `economy` line for the tobacco chain on the crime rung | `tools/lib/economy-crime*.mjs` | 30 | sonnet | SO-10, CN-6 | M |
| SO-15 | The boat contact: a weekly crate at the cove near the south outpost | `Crime/LF_BoatContact*.c`, pack rows | 45 | sonnet | SO-6 | N |
| SO-16 | The watchdog farmer who calls in a clearing (crime C4) | `Residents/LF_Watcher*.c` | 45 | sonnet | SO-12 | N |

### Chapter 6. One island (cohesion, rounds, release)

**Player value.** The new hours are found in the world, not read off a list. A rumor at the bar points to the
barn, the *Courier* prints last night's break, and F2 offers the next step with a person to ask. Every day ends
with a two-client round that plays the arc as far as it is built.

| Key | Goal | Owns | Size | Model | Depends | M/N |
|---|---|---|---|---|---|---|
| IN-1 | Checkpoint saves for hours 10, 15 and 20 (gang, fund, a hideout, standing, a license, a vehicle) | `agent-box/checkpoints/*`, harness checkpoint verb | 45 | sonnet | - | M |
| IN-2 | F2 "What to do next" rows past hour 10: the crew job, the barn lease, the south outpost, the pilot license | pack `Configs/Quests/` starter rows | 30 | sonnet | CN-1, HO-2 | M |
| IN-3 | Rumor rows (voiced) that lead to the barn, the clearings, the south outpost, Pascal and the airfield | pack `Configs/Residents/LF_Rumors_Everon1989.conf` rows, voice | 45 | sonnet | - | M |
| IN-4 | *Courier* columns: a break, a crew robbery, a lease, contraband found (public facts only, N31) | `Signs/LF_NewspaperEdition*.c` sources | 45 | sonnet | FX-8 | M |
| IN-5 | F3 pages and the manual: "Your crew's hideout", "Behind bars", "Hauling", "Flying" | `docs/player-manual/*`, core and pack guide confs | 45 | haiku | chapter features | M |
| IN-6 | X-9 round 1 (= FX-15 and FX-16, Monday) | | | | | M |
| IN-7 | X-9 round 2 (Tue): hours 0 to 2 regression and hours 10 to 12 | `docs/playtest/rounds/2026-12-01.md` | 45 | sonnet | IN-1 | M |
| IN-8 | X-9 round 3 (Wed): hours 10 to 16 | `docs/playtest/rounds/2026-12-02.md` | 45 | sonnet | IN-1 | M |
| IN-9 | Mid-week run (Thu, two cards): hours 0 to 4 and 10 to 18 from checkpoints | `docs/playtest/rounds/2026-12-03*.md` | 45 x2 | sonnet | IN-1 | M |
| IN-10 | X-9 round 5 (Fri 18:00): hours 10 to 25 as built | `docs/playtest/rounds/2026-12-04.md` | 45 | sonnet | IN-1 | M |
| IN-11 | Saturday full run (five cards, 08:00 to 13:00): hours 0 to 25 from checkpoints, two clients, a dedicated server, a restart in the middle | `docs/playtest/rounds/2026-12-05*.md` | 45 x5 | sonnet | all must-have | M |
| IN-12 | Release notes, version bump (core 0.4.0, the pack's core range), the release checklist, website rows | `docs/releases/0.4.0-notes.md`, manifests | 45 | sonnet | IN-11 | M |
| IN-13 | Playtest town parity for the crew till and house keys | the playtest town layers (maintainer approval per card) | 45 | sonnet | CN-4, HO-13 | N |
| IN-14 | Pirate radio at the north outpost hinting at the south boat (gangs A6) | `Comms/LF_PirateRadio*.c` | 45 | sonnet | SO-15 | N |

IN-6 is counted under the Day 1 block; IN-9 counts two cards and IN-11 five, so the chapter holds 16 must-have
cards.

### Nice-to-have pull order

Pulled only while the fix cards are clear and `slice list --ready` holds less than twice the running count:
WW-19, WW-20 (the helicopter's paid job), CN-7 (the mask), HO-18, SO-15, BB-16, CN-8, SO-16, IN-13, BB-15, HO-19,
IN-14.

### What waits for 0.5 (and why)

| What | Why not now |
|---|---|
| The Correctional Center, transport, prison life, commissary (PO-P1 to P11) | A new walled site plus four persistence cards. The break works at the station cell first |
| Turf poles, street tax, war forfeits, hideout capture (GA-T1 to T6) | Turf matters with several active gangs; 0.4.0 gives the first gangs a home first |
| Named drug chains, landings, informants, the reserve heist (CR-C, D4 to D7, E, F2 to F4, G) | The policy check (N37), and the reserve needs four police online |
| The police helicopter (N47), tow and impound (PO-R6, R7), active abilities, gold, mastery | After the civil helicopter has been played; level 20+ content |

---

## 4. Critical path and the week

### Capacity

About eight agents on the Gaming account from the laptop thread. Opus takes the 20 risk cards (marked opus above
and in FX); sonnet the rest. The ledger median is about 25 minutes a card, so eight agents can merge about 30 cards
a day. The plan asks for about 20 a day, and the rest of the lanes go to fix cards. The pool limits are the same as
in 0.3.0: two two-player sessions at once and three Workbench lanes. The week has 9 town cards and 10 session
proofs besides the daily rounds, spread below so no day queues more than four of either.

### Critical paths

| Chain | Cards | Days | Fallback if it slips |
|---|---|---|---|
| The break | BB-1 → BB-5, BB-6, BB-7 → BB-8 → BB-13 → BB-14 | Mon to Thu | BB-9 (restart hold) slips: a restart ends the break with everyone back in the cell, logged and announced |
| The hideout and the smoke | HO-1 → HO-6 → SO-9 → SO-10 → HO-11, SO-6 → SO-13 | Mon to Thu | The press slips: the leaf is rolled at the rack, and the press ships in 0.4.1 |
| The helicopter | WW-9, WW-10 → WW-11, WW-12 → WW-13 → WW-16 → WW-17 | Mon to Thu | Pad storage slips: the helicopter parks at the airfield like a car in the street, and the hangar comes in 0.4.1 |
| The ladder | WW-1 → WW-2 → WW-3, WW-4, WW-5, WW-6 → WW-7 → WW-8 | Mon to Thu | Native loading (WW-6) slips: the ladder ships as sizes only, and loading stays on the existing cargo-bed path |

All four first cards start Monday at 06:00 and go first in the queue.

### Day by day

| Day | Date | Headline | Starts | Gates and proofs |
|---|---|---|---|---|
| 0 | Sun 11-29 | Plan review | Day 1 fixes may start; the maintainer answers section 6 or accepts it | 0.3.0 publish and its fixes go first |
| 1 | Mon 11-30 | **Fixes and foundations** | FX-1 to FX-16; CN-1, HO-1, HO-7, HO-13, HO-14, BB-1, WW-1, WW-9, WW-10, WW-14, SO-1, SO-3, SO-5, SO-7, SO-8, IN-1, IN-3 (33) | Interrogate HO-1, HO-14, BB-1. Round 1 = FX-15, FX-16 at 17:00; each failure is a card for Tuesday |
| 2 | Tue 12-01 | **The systems** | CN-2, CN-3, CN-6, HO-2, HO-3, HO-5, HO-6, HO-8, HO-9, HO-10, HO-15, BB-2 to BB-7, BB-9, BB-10, WW-2, WW-11, WW-12, SO-2, SO-4, SO-11 (25) | Interrogate HO-2, HO-3, HO-5, HO-15, BB-7, WW-12. `wt e2e` HO-1, HO-3. Two-player: FX-3 if Monday's lanes were full. IN-7 round 2 |
| 3 | Wed 12-02 | **Content on the systems** | CN-4 (town), HO-4, HO-16, BB-8, BB-11, BB-12, WW-3 to WW-6, WW-13, WW-15, WW-18, SO-9, SO-10, SO-12 (town), IN-2, IN-4 (18) | Interrogate BB-8, WW-2, WW-6, SO-3, SO-10. `wt e2e` HO-5, BB-9, WW-12. Two-player: HO-16. IN-8 round 3 |
| 4 | Thu 12-03 | **Into the island, mid-week run** | CN-5, HO-11, HO-12, BB-13, WW-7, WW-8, WW-16, SO-6, SO-13, SO-14 (towns at most three at once) (10) plus fix cards | IN-9 mid-week run from 13:00. Two-player: CN-5, SO-13. Helicopter and repaint pictures (full profile) |
| 5 | Fri 12-04 | **Close and polish** | HO-17, BB-14, WW-17, IN-5, nice-to-have in pull order, fix cards first (4 plus fixes) | Two-player: HO-17, BB-14 in the morning. IN-10 round 5 at 18:00, its fixes before the cutoff. `economy` shows every new line on its rung. `audit placement --strict` clean for every place touched. **Must-have cutoff 22:00** |
| 6 | Sat 12-05 | **Release candidate** | Fix cards only | IN-11 full run 08:00 to 13:00. Cut `release-0.4.0` from the newest `green` head at 15:00. RC on the 0grind alpha for the 19:00 UK session |
| 7 | Sun 12-06 | **Release** | Session fixes with `--base release-0.4.0`, then `wt sync-base main --source release-0.4.0` | The release checklist (0.3.0 plan, section 4, with 0.4.0 names); Workshop publish of core and pack; 0grind updated at 0 players; the Discord post (IN-12) |

---

## 5. Quality gates per chapter

| Chapter | Look pictures (`look`, before and after, polish checklist) | Two-client session proof | Restart proof (`wt e2e` or a real restart) | Review (interrogate, `tmp/review-<slug>.md`) |
|---|---|---|---|---|
| Day 1 fixes | FX-2, FX-5, FX-12 (night, full profile) | FX-3, FX-15, FX-16 | FX-9 (shelves), FX-13 (rejoin, a JIP check) | FX-4, FX-9, FX-13, FX-14 |
| 1 Crew nights | CN-4 both stations | CN-5 | none (nothing saved) | CN-1 |
| 2 A place of our own | HO-8 to HO-12 | HO-16, HO-17 | HO-1, HO-3, HO-5, HO-15 | HO-1, HO-2, HO-3, HO-5, HO-14, HO-15 |
| 3 Behind bars | BB-11, BB-13; the HUD timer in a full-profile session | BB-14 | BB-9 (two boots, mid-break) | BB-1, BB-7, BB-8, BB-9 |
| 4 Wings and wheels | WW-3 to WW-5 storage screens, WW-11, WW-14 (full profile), WW-16 | WW-8, WW-17 | WW-12 (hangar), WW-6 (loaded cargo) | WW-2, WW-6, WW-12 |
| 5 South and smoke | SO-2, SO-6, SO-8, SO-12 | SO-13 | SO-13 (mid-chain restart: leaf, rack, stash) | SO-3, SO-10 |
| 6 One island | every round report carries pictures | IN-7 to IN-11 | IN-11 (one restart mid-run) | the release checklist |

Every chapter also passes the standing rules. Every word is US English (`validate-us-english-signs`). Every world
interaction is an action row or a physical board, and the only new full screens are paperwork: the pilot written
sheet and the lease and charge papers. Assets come from vanilla first, then CC0, then our own Blender builds, and
Meshy only for the one mask. Every new place has a purpose. The core and pack red line holds
(`validate-addon-boundary`), and no other server's name is used. A beat fails a round if the player is lost, sees a
French word, gets a pop-up where an object should answer, waits more than 15 minutes for a reward, or hits a bug.

**Pay ladder.** Police duty stays at $350 to $450 an hour and medics at $480 to $600. The recapture bonus sits
inside the duty cap. High-tier civilian loops (the truck, the export board, the supply run) stay above both. Crime
(the crew till, tobacco, the south buyer) sits above the civilian rung at the same stage, with more swing.
`economy` flags any row that leaves its rung (CN-6, SO-14, WW-7, WW-18).

---

## 6. Open decisions for the maintainer

"Accept all" takes every recommendation. With no answer by Monday 09:00 the recommendation holds.

1. **D1 The cut.** Ship the six chapters; the Correctional Center, turf, named drugs, landings and the reserve go to
   0.5. *Why:* half the card count of 0.3.0, every card proved, one coherent crew evening.
2. **D2 Where the break runs.** At the Saint-Philippe station jail. *Why:* no new walled site in a week, and
   players already know the cell.
3. **D3 Break numbers (N41, still open).** A jailed member with 5 or more minutes left, 2 police on duty (a Sergeant
   or above counts double), 90 min server-wide cooldown, $50 per recaptured escapee to each officer inside the cap;
   recaptured: +10 min and a 24 h bar. *Why:* the cell caps at 15 minutes and the server is small; 3 police and 25
   minutes would never happen.
4. **D4 Hideouts.** Three in 0.4.0 (barn press, farm garage, bunker stash), leased at $300 a real day from the fund,
   two per gang, prospects without stash rights. *Why:* three perks are a real choice for two or three gangs.
5. **D5 Crew job police minimum.** None on duty to start (the alarm still calls), crew of 2, 45 min per station.
   *Why:* backlog row 1: friends must be able to start one tonight.
6. **D6 The press chain.** Untaxed tobacco (leaf, rack, press, cartons), not a named drug. *Why:* it is safe under the Workshop policy,
   it reuses the 0.3.0 cigarette buyers, and the named chains can follow once N37 is answered.
7. **D7 Helicopter.** The civil UH-1H at $14,000, license $750 (written sheet plus check flight), at the airfield the
   scout picks, landing only on marked pads in towns. *Why:* about 15 to 18 hours on the master rung puts it at hour
   20 to 25.
8. **D8 The helicopter's job.** Pull the lighthouse supply run (WW-19, WW-20) first among the nice-to-haves. *Why:* a
   $14,000 purchase needs a loop that pays it back.
9. **D9 Capacity ladder.** The work scope's table (pockets 10, small pack +10, large +20, car 4 sacks, pickup 6 plus
   a 2-unit bed, van 8 plus 6, truck 16 plus 12, helicopter 4) as the target, loaded natively, with the cargo bed
   for logs. *Why:* the audit (WW-1) shows where vanilla differs before any override.
10. **D10 Meshy mask.** Spend the mask budget on one 1989 heist mask, sold at the south outpost. *Why:* the budget
    allows it (N45) and the crew job wants it.
11. **D11 South stock.** Smuggled goods (cartons, radios, jeans, the mask) and nothing above a pistol; the north
    keeps the rifles. *Why:* the outposts differ, and the south is the crew's market, not an armory.
12. **D12 First-hour pay (backlog 14).** Lift the orchard and fishing to about $380 an hour through buyer rows and
    cheaper tackle. *Why:* a new player should not earn less than a patrol officer.
13. **D13 First bail (backlog 16).** Bail on a first booking capped at $1,500. *Why:* a fresh account ($2,000) can
    then pay, and repeat offenders still pay in full.
14. **D14 Playtest town parity.** Only the crew till and house keys (IN-13, nice-to-have), each with your approval
    per card. *Why:* the island is where 0.4.0 is played.

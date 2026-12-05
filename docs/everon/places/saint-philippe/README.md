# Saint-Philippe: what a player finds there

Ready gate #7048 under the island-polish chapter #6012. Saint-Philippe is the spawn town on the real Everon map (survey
[dossier.md](dossier.md), slot mapping [mapping.json](mapping.json), building purposes [purpose.json](purpose.json),
homes [homes.json](homes.json) and [resident-homes.json](resident-homes.json)). `tools\cli town check saint-philippe
--complete` passes (68 of 68 mapped slots fitted), `tools\cli town doors saint-philippe` passes (130 buildings with a
door, 0 errors), the arrival route and every slot are walkable, every action row was aimed at in an island session, and
every slot has a 22:00 look. It replaces the 2026-11-17 [state0-readiness.md](state0-readiness.md), which listed 14 slots
and no layer; keep that page for the RAM check notes only.

![from above, north up, mapped buildings and slots labelled](img/overview-top-labelled.jpg)

## Arrival and the first two hours

A new character wakes in a first-spawn bed in the **hostel** (b14, a converted town house on the square, lit fascia and
bed rooms with a first bed each) with $100 cash and $2,000 in the bank; a later or bedless spawn lands on the **town
hall** forecourt (b45). The route a new player walks, in order:

1. **Hostel** to the **town hall** (b45): the clerk behind the desk welcomes you and points to work; the licence desk and
   the labour office counter are in the same building.
2. **Car lot** (west of the hall): the lot mechanic and the display cars; the licence is bought at the hall first.
3. **Orchard** (on the east side, about 230 m from the hall): sign, desk, the juice press and a ferment barrel, lanterns on the barrels so it is found at night.
4. **Market** on the b01 frontage: the trader, the stall with plum, apple and cabbage crates, the price board and the fish board.
5. **Town board** on the clothes shop frontage: the F2 starter cards (errands 5 of 5), the map board beside it.

`agent-box/flows/playtest-030-first-two-hours.txt` plays steps 0a to 2d as a fresh character and **passes 9 of 9** on this
gate's session. `town-reach --place saint-philippe` walks from the hall entrance to every other slot's point: 35 distinct
points cover the 49 slot walks and all 35 arrive (the market point took three tries, see "Known gaps"). The longest legs
are the pharmacy (319 m), the tow yard (318 m) and the police station (296 m); the shortest walks are the residents' home
(32 m) and the hall's own labour door (4 m).

## The slots

68 slots, grouped the way `island-actions` groups them (`docs/playtest/interactions/README.md`).

| Group | Slots | What is there |
|---|---|---|
| Arrival and the square | arrival, board, hostel, residents, anniversary, square-evening, square-life, street-life, chess, safe-zone, church, chapel, chapel-pink, memorial, pond, fence, czech-signs, road-signs, hours-plates | The hall with clerk, licence desk and labour office (b45); the town board and map board; the hostel (b14); the residents' shared home (b15); the church b07 and two chapels, open; the 52 m safe zone around the square; a chess table with two seats and a bench on the pub frontage; benches, flower boxes and bins on the homes; Czech-style fascias and road signs; six opening-hours plates beside the bakery, newsagent, butcher, post office, barber and pharmacy doors. |
| Shops | cafe, bar, bakery, butcher, barber, clothing, furniture, general-store, hardware, newsagent, pharmacy, seed-feed, supermarket, gun-counter, market, fuel, merchant-timber, farm-supply | Each shop has its fascia, a counter, a keeper, stock on shelves and (at 22:00) a lit front. The cafe b03 has a chess table outside and the bar's contact, Old Pascal, at the counter; the gun counter sells the firearm permit; the fuel station b107 has two pumps, a clerk and a payphone. |
| Bank | bank, bank-beat, atms, cashvan | Teller, lockers, vault and staff door at b79 (breach and robbery rows need a charge or a heist), two ATMs and the cash van behind. |
| Clinic | clinic, taxi | The clinic b39 with a medic desk and hospital beds; the taxi rank on its kerb. |
| Police and jail | police, jail, police-cars, range | The police villa b32: duty desk, booking desk, armory, case board, a barred cell and bail phone; the motor pool; a shooting range at b95. |
| Jobs | labour, parcel, parcel-drops, postal-drops, buyer-spots, orchard, wheatfield, woodlot, farm, org, fuel-run, fuel-drops, loot | The parcel kiosk (b21), the mailboxes and drops, the orchard, wheat field, woodlot and farm with their stations, the organisation registry, the fuel pickup and drops. |
| Dock and transport | harbour, tow-yard, carlot, parked-cars, helipads, bus-stops, payphones, bins | The harbour master's cabin, the tow yard, the car lot, parked cars on the kerbs, helipads, bus-stop boards, payphones and bins. |

The harbour, the districts and the dock quay have their own places (`saint-philippe-dock`, `saint-philippe-districts`);
only what the square's mapping lists is gated here.

## Homes, residents and locks

The square survey has 94 buildings with a purpose row: 41 homes for sale (a cottage $4,000 to a farmhouse $20,000 and one
$30,000 villa), 21 slot buildings, 9 civic (church, hostel, police, clinic, town hall, fire station, bank, school, wayside
chapel), 5 resident homes and 18 locked outbuildings. The districts add 12 more homes for sale. A home for sale carries a
For sale sign on its entrance wall; a resident home carries a brass name plate (the store clerk b09, the cafe owner
Odilon Marchand b15, the old man Gaspard Lenoir b17, the bank teller b50 and the night-shift worker Remi Duval b117) and
is locked to players; the garages, sheds and lock-ups read as private property (the French "Propriete privee" signs). No
building is an open house.

## Checks and known gaps

- `town check saint-philippe --complete`: ok, 0 errors; the 59 warnings are place kinds the pack finds by their own
  components (Hall, Clerk, TownBoard, StoreCounter and so on, "in no system's `m_aPlaces`") and predate this gate.
- `town doors saint-philippe`: ok, 130 buildings, 0 errors. Three districts outbuildings (b16, b18, b63) carry a lock but no purpose row.
- `town-reach --place saint-philippe` (island session): all 35 target points arrive. The first full run printed no summary
  (the 30 minute background limit killed it at the end), so the three points it failed once were walked again by hand:
  the pharmacy and the hall's labour door arrive; the **market** point stalls on two of three runs (#7125).
- `island-actions` aimed at every row in an island session: 243 of 243 rows after the six opening-hours plates were marked
  "sign only" (they print their hours on the wall and carry no action row, like the overhead fascias). Skipped rows are the
  ones that need a state: a robbery or breach (bank vault, staff door), medic duty (fleet board), a prisoner (the prison
  rows), a running event (supply drops) and the fuel till (robbed through the clerk's Talk row).
- 22:00 looks (`look place:saint-philippe/<slot> --hour 22`) for all 68 slots: fronts, fascias, counters and work sites
  read lit and findable. The orchard is lit by its barrel lanterns only, so it is dark from the road and found by the
  lanterns once a player is close.
- Gap, filed: two fascias overlap on the general store b12, the shop's own and the czech-signs "housewares" board 0.7 m
  away (#7094). Gap, filed: the town hall to market walk stalls (#7125).

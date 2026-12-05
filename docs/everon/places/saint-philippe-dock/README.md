# Saint-Philippe dock: what a player finds there

Ready gate #7050 under the island-polish chapter #6012 (survey [dossier.md](dossier.md), slot mapping
[mapping.json](mapping.json), walk starts [reach.json](reach.json); the pictures in `img/` are the survey's `look`
shots). The dock is the harbour district of Saint-Philippe, on the north shore (scout centre 4390, 11100, radius 150 m,
about 350 m north of the town square). It has no hall and no board of its own: the town hall, board and shops belong to
[saint-philippe](../saint-philippe/), and the building purposes of the dock (`dk:` rows) live in that place's
[purpose.json](../saint-philippe/purpose.json).

![from above, north up, mapped buildings and slots labelled](img/overview-top-labelled.jpg)

## Arrival and the walk

A player comes down from Saint-Philippe by the quay road and reaches the dock at the light tower b01, the junction 40 m
inland of the pier head. The tower holds the dock, taxi, quay-fishing, fishing-quay and harbour-life slots around it, so
the first things in sight are the taxi stand on the kerb, the crane fishing spot and its lantern on the quay edge, and
the gulls on the apron.

`town-reach --place saint-philippe-dock` walks from the tower to every other slot: 13 walks, to the taxi stand, both
fishing quays, the harbour warehouse and shipment strip, the container yard, the wholesale warehouse, the workshop row
(fish counter) and the chandler. All arrive. The gate found one real fault, a start and not a route: the dossier gives
the tower no entrance, so every walk started at its centre, where the collision of the tower's legs closes the walker in
(rays from there hit solid within 0.7 m on all twelve bearings at three heights). Walks east and north slipped out; the
walks to the chandler and lockers (44 m south-west) failed on 6 of 10 runs, most of them 0.3 m moved in 48 s. `reach.json` gives the chandler, lockers
and fish-counter walks a start on the open ground 6 m south-west of the tower, which is where a player stands anyway;
after that nine of nine repeat walks arrived (chandler 3, lockers 3, fish counter 3) and the full run passed in a fresh
session (every slot arrives). No prop or route had to move.

## The slots

| Slot | Where | What is there |
|---|---|---|
| dock | the light tower b01 | The crane fishing spot on the quay, a lantern and the dock sign. |
| taxi | the kerb at b01 | The taxi stand: the job pad, the stand sign and the cab. |
| quay-fishing | quay edge by the dock marker | A fishing spot (cove table) with its bench, lantern and sign. |
| fishing-quay | the northern quay wall, past the crane | A second fishing spot (harbour table) with bench, lantern and sign. |
| harbor-life | the apron and pier head | The seagull flock, the harbour day and night ambience, a lamp on the pier and one on the apron. |
| fish-counter | b28, the workshop row (south) | The fishmonger behind a counter that buys the catch, a price board and a fascia. The building is closed to the public. |
| chandler | b03, the grey workshop (south-east) | The chandler's counter and clerk (rods, bait, rope, the fisher's licence) with a fascia. |
| lockers | the kerb at b03 | The locker bank, the lost-and-found box, a fascia and a lantern. |
| smokehouse | b05, the open metal shed east of the quay | The fish smoker (one fish and one log) with its smoking fire, a sign and three work lamps. |
| warehouse | b06, the harbour warehouse | The export board and three lamps on the loading dock. The building itself is staff only. |
| wholesale | b24, the garage warehouse (north-east) | The island's wholesale buyer for lumber, ore, metal and cement: a buyer and clerk with a price board, a second iron counter (buyer, clerk, board), five cement bags and a fascia. |
| containers | the container yard on plot p5 | A fenced yard with container nine, Marcel the tally clerk at his hut, a sign and two lamps. |
| shipment, raid | the open quay strip and the warehouse front | Scene markers for the shipment docks and raid events (spawn points, waypoints and targets). They carry no action rows. |

The harbour master's cabin b14 (place `saint-philippe_harbour`) stands east of the warehouse: the town's crates contract
runs from its office sign.

## Homes and locks

Every enterable dock building has a purpose in the Saint-Philippe `purpose.json`: the workshops and fitted slots above,
the harbour company offices (closed), the port guard house (restricted), the dock garages, the second warehouse b22 (staff
only), the barracks (military zone) and one villa (`Home_saint_philippe_dk_b45`). `town doors saint-philippe` covers them
with the centre and the districts (130 buildings, 0 errors, 15 `dk:` rows); `town doors saint-philippe-dock` on its own
exits 1 because the dock has no `purpose.json` of its own, which is by design (the same as the districts).

## Checks and known gaps

- `town check saint-philippe-dock --complete`: ok, 14 of 14 mapped slots fitted, 0 errors, 13 warnings. Ten are place
  kinds (Dock, TaxiRank, FishCounter, Chandler, LockerBank, Smokehouse, Warehouse, FishingSpot, WholesaleCounter) that no
  system lists in `m_aPlaces`; the pack finds them by their own components. Three are `needs-hook` destruction notes
  (shipment, raid, harbor-life: a vanilla building stands in the terrain and the slot has no place marker to carry the
  fitted-building component).
- `town-reach --place saint-philippe-dock`: the first run failed one walk (the lockers; a second run of chandler and
  lockers failed 5 of 8 walks); after the `reach.json` start the full run PASSES (see above).
- `island-actions --area dock` aimed at every row in an island session: PASS, 53 of 53 rows (counters, clerks, boards,
  signs and fascias, the locker bank, smoker and fire, the fishing spots' benches, lanterns and signs, the cement bags and
  the harbour office sign).
- 22:00 looks (`look place:saint-philippe-dock/<slot> --hour 22`, all 14 slots, 226 shots in one run): the quay reads
  lit and findable. The crane spot, dock sign and lantern sit under the quay-walk lamp with the apron's pallets and crates
  around them; the fish counter's fascia and price board glow on the workshop front and the fishmonger's counter is lit
  from inside; the wholesale warehouse lights its front doors and the buyer, clerk and boards inside. The dimmest site is
  the northern fishing-quay: its lantern and bench read but the sign plate and the wide shot are dark, and the crane
  frames it against the night sky. Not a gap that blocks a player (the lantern is how you find it), so no card.
  The pictures: [dock](../../../../website/public/docs-images/7050/dock-22h-after.jpg),
  [fish counter](../../../../website/public/docs-images/7050/fish-counter-22h-after.jpg),
  [wholesale](../../../../website/public/docs-images/7050/wholesale-22h-after.jpg),
  [fishing quay](../../../../website/public/docs-images/7050/fishing-quay-22h-after.jpg).

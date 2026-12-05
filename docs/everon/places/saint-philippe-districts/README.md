# Saint-Philippe districts: what a player finds there

Ready gate #7049 under the island-polish chapter #6012 (survey [dossier.md](dossier.md), slot mapping
[mapping.json](mapping.json); the pictures in `img/` are the survey's `look` shots). The districts are the residential
ring east of the Saint-Philippe square (scout centre 4650, 10700, radius 160 m). They have no hall and no board of their
own: the square, the shops and the fuel station belong to [saint-philippe](../saint-philippe/), and the building
purposes of the districts (`di:` rows) live in that place's [purpose.json](../saint-philippe/purpose.json).

![from above, north up, mapped buildings and slots labelled](img/overview-top-labelled.jpg)

## Arrival and the walk

A player comes in from Saint-Philippe on the west side of the ring. The two fitted slots are 79 m apart on the same
street: the house b14 (x 4618) and the mechanic's garage b20 (x 4697) to its east. `town-reach --place
saint-philippe-districts` walks from the house entrance to the garage entrance and passes: the walker closed 69 m of the
77 m straight line (72 m walked), with no obstacle and no `reach.json` waypoint.

## The slots

| Slot | Building | What is there |
|---|---|---|
| house | b14 (the 1I04sr green village house, 234 m2, two floors) | The Old Barn village house, for sale at $8,000 (purpose row `sp:b101`): a For sale sign on the wall beside the front entrance, and a kerosene lantern on a stool each side of the door, which is the lit spot on the street at 22:00. |
| garage | b20, the east workshop (92 m2) with the side workshop b19 beside it | The village mechanic: a mechanic behind the counter, a till that sells car parts on the mechanic stock, a parts shelf, tyre stack and tool rack, four ceiling lamps, a GARAGE fascia, and behind it a livery bay with a respray sign, welder, paint cans and a work lantern for repaints. |
| fuel | none | The same station as Saint-Philippe b107 (the town's fuel slot, #7048); the districts map nothing of their own. |
| farm-plot, taxi, shop, pub | none | Mapped `none` on purpose (the square owns the shops, the cafe and the pub; the dock owns the taxi stand). |

Also in the districts: the payphone at b26 (`Fit_saint_philippe_districts_payphones_drop_b26`), which belongs to the
town's payphones place.

## Homes and locks

The other districts houses are covered by the town's own gate: `town doors saint-philippe` covers the districts
buildings together with the centre and the dock (130 buildings, 0 errors) and every enterable building has a purpose and
a carrier there. `town doors saint-philippe-districts` on its own exits 1 because the districts have no `purpose.json` of
their own; that is by design (the `di:` rows are in the Saint-Philippe file), not a gap.

## Checks and known gaps

- `town check saint-philippe-districts --complete`: ok, 2 of 2 mapped slots fitted (two place-kind warnings: House and
  Garage kinds are in no system's `m_aPlaces`; the pack finds them by their own components).
- `town-reach --place saint-philippe-districts`: PASS, 1 of 1 walk (house to garage, 77 m straight, 72 m walked). The
  proof first failed on a tool bug: it built the stand entity name from the place slug with dashes, which the harness
  refuses. It now writes underscores (`observerStand`, with a selftest line); any dashed place can now be gated.
- `island-actions` aimed on every row in an island session: 8 of 8 PASS (garage till, mechanic, fascia, livery bay, bay
  lamp, respray sign; the house's For sale sign; the b26 payphone).
- 22:00 looks (`look place:saint-philippe-districts/<slot> --hour 22`): the garage reads lit (street lamp, bay lantern,
  four ceiling lamps, fascia legible under the eave) and the house reads lit (both door lanterns, the sale sign under
  the street light). The wide shot of the garage is dark from afar; the yard glow is how you find it. No gap that
  needed a card.

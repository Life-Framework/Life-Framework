# Entre-Deux: turf pole square, survey for 0.5

Scouting card #5686 (TU-9, parent #5645). Nothing is placed and no world file changed. The machine survey is
[dossier.md](dossier.md) / [dossier.json](dossier.json) (`tools\cli scout Entre-Deux --radius 60 --template village`,
Everon build 26639613). The radius is the 60 m the 0.5 plan fixes for the two new villages; the pictures are `look`
shots of vanilla `CoreOnEveron`.

## Verdict: suits a pole

Entre-Deux is the better of the two scouted squares. A chapel with a calvary shrine, a phone booth, mailboxes and
benches sit around a road fork on a hill, with houses on all sides, so a pole there has a natural meeting point and
good sight lines. It is 3.9 km straight line from the Saint-Philippe safe zone (4503, 10772), so no overlap.

The dossier's "24 buildings" overstates it: 7 are shed door entities (1.6 to 1.9 m wide, 0.1 m deep), not
buildings. The rest are 6 houses, a barn, a garage, a chapel, two greenhouses and 6 small sheds.

Same caution as Provins: it is 1.0 km from both Provins and Montignac, so the three form a tight triangle in the
island centre (see [Provins](../provins/README.md)).

## Where the square is

| Fact | Value |
|---|---|
| Survey centre | x 5766.8, z 7035.6, ground 222.0 m (the map label) |
| Road fork | t-junction r07/r01 at 5760.4, 7024.3 (11 m SSW of centre); r01 is the N-S main street, r02 the E-W road to the north |
| Social props | calvary shrine at 5746.3, 7035.2 (20 m W); chapel b16 (4.7 x 4.7 m) at 5747.4, 7082.4 with a phone booth and mailboxes beside it (46 m NW); benches 40 to 49 m out on the west and east |
| Houses | b08 (5787, 7019) and b11, b12, b18 on the road; b23 and b24 on the north side |
| Ground | 14.3 m of relief, 24% under 3 degrees, 46% 3 to 8, 3% over 15 (steepest 23.8 degrees at 5797, 6986, the south-east corner) |
| Free plots | one: p1 at 5719, 7042 (20 x 24 m, 48 m W, ground 215.3 to 218.2, next to b18) |

![from above, north up](img/overview-top.jpg)

![the main street, from the south](img/main-street-wide.jpg)

The top-down picture shows a grass triangle at the road fork a little south of centre, and the plain lawn east of
the r01 bend at about 5775 to 5795, 7020 to 7040 (in front of b08). Candidate pole spots for TU-10 to choose from:

1. **The grass triangle at the r07/r01 fork**, 5760, 7024 area: central, on the hill's crown, in sight of the
   shrine and most houses. Preferred. The free-plot finder missed it because it keeps 4.5 m off a road's centre line
   and the triangle is narrow, so TU-10 must measure it with `tools\cli place`.
2. **The lawn in front of b08**, east of r01: open and gently sloped, but 30 m from the shrine.
3. **p1** (5719, 7042): the only plot the finder offers, flat, but at the western edge beside a house.

The numbers come from the dossier, not a walk.

## Limits

- The chapel interior was shot (`interior-b16-*`) because the scout does that for any civic building; a pole needs
  none of it.
- Ground-level pictures show trees and sheds more than the fork; `overview-top.jpg` is the reference. The fit card
  re-shoots from the fork.

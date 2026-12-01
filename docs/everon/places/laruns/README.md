# Laruns: turf pole square, survey for 0.5

Extra scout under epic #5642, chapter 2 (turf, #5645), card TU-10 (#5687). The lead swapped Provins for Laruns as the
sixth pole village (comment on #5687, 2026-12-01): Provins is thin, has no civic building and clusters with
Entre-Deux and Montignac. Nothing is placed and no world file changed. The machine survey is
[dossier.md](dossier.md) / [dossier.json](dossier.json) (`tools\cli scout 7558,5541 --radius 60 --slug laruns
--template village`, Everon build 26639613, centre (7558, 5541) from `docs/architecture/everon-world.md`). The radius
is the 60 m the 0.5 plan fixes (PR #5491), the same as [Provins](../provins/README.md) and
[Entre-Deux](../entre-deux/README.md). The pictures are `look` shots of vanilla `CoreOnEveron`. The dossier's title
reads `xz-7558-5541` because the map has no label at this point; the place is Laruns.

## Verdict: suits a pole, better than Provins

Laruns has what Provins lacked: a real square. A small white chapel (b01) stands on a stone terrace at the fork of the
village roads, with a phone booth, a notice board, a bus stop sign, mailboxes, benches and flower planters around it, a
pub (b02, 304 m2, 3 floors) 37 m south-west, four houses and a garage. 12 buildings in 60 m (4 homes, 2 civic, 5 sheds
and a garage), 8 with a door entity, 21 outside entrances. 8 roads, 6 junctions, three free plots. Everything a pole
needs is there: a place a crew can stand, a rival can see, and a pub for them to be seen from.

Two cautions for the lead:

1. **It sits next to Chotain and Levie.** Laruns (7558, 5541) is 0.67 km from Chotain (7086, 6012) and 0.81 km from
   Levie (7464, 4739); Chotain to Levie is 1.33 km. The swap trades the Provins / Entre-Deux / Montignac triangle (1.0
   to 1.2 km sides) for an east triangle of the same tightness: Chotain, Laruns and Levie are one crew's short loop. It
   is 2.3 km from Entre-Deux, 4.97 km from Meaux and 6.06 km from the Saint-Philippe safe zone (4503, 10772), so there
   is no safe-zone overlap. It is 1.17 km south of the Correctional Center (7447, 6705), which suits a prison-break
   crew.
2. **The slope west of the pub is steep** (28.8 degrees at 7503, 5526). It is outside every pole candidate below.

## Where the square is

| Fact | Value |
|---|---|
| Survey centre | x 7558, z 5541, ground 82.2 m (the map's coordinate, no label) |
| Focal point | chapel b01 (Chapel_01_base, 4.7 x 4.7 m) at 7568.0, 5554.3 on a stone terrace behind a low retaining wall; the road fork wraps round it (the engine's own road r01/r02/r08 crossroads is at 7524.6, 5560.1, a second crossroads at 7568.9, 5504.5) |
| Village furniture | phone booth 7556.1, 5551.7; bench 7569.8, 5538.8; notice board 7570.4, 5548.9; benches 7562.0, 5526.4 and 7571.2, 5512.6; flower planters beside the benches and along the terrace; bus stop sign 7584.3, 5550.0; mailboxes 7582, 5548.5 |
| Civic | chapel b01 (16.6 m NE of centre), pub b02 (7539.6, 5508.4, 37 m SW) |
| Ground | 77.9 to 87.9 m (10 m of relief), 60% under 3 degrees, 22% 3 to 8, 2% over 15 (the 28.8 degree bank at 7503, 5526 is outside the square) |
| Free plots | p1 7580, 5523 (16 x 32 m, 28 m from centre); p2 7527, 5530 (14 x 30 m, by the pub); p3 7556, 5583 (24 x 12 m, by r01) |

![from above, north up](img/overview-top.jpg)

![from the east: the chapel terrace, the lawn below it and the road fork](img/overview-ob090.jpg)

![from the west: the pub's garden, the chapel and the sea](img/overview-ob270.jpg)

## Preferred pole spot: the village lawn, below the chapel terrace

**x 7582, z 5530** (ground 80.5 to 82.7 m, flat; plan on plus or minus 3 m, the fit card measures it with
`tools\cli place`). It is plot p1 of the dossier, the grass wedge between the village's two roads:

- bounded by a kerb on the east (7591 to 7595 along z 5501 to 5531, the road side), a pavement strip on the west
  (7562 to 7573), the stone retaining wall of the chapel terrace on the north (z 5540 to 5544) and the crossroads at
  7569, 5504 on the south, so about 17 x 33 m of open grass and nothing else on it (the one entity inside is a
  `ProbeExterior`, a lighting probe, at 7584, 5509);
- it is the village's gathering spot: the bench row (7570, 5539), the street lamp (7568, 5536) and the bin (7565, 5535)
  stand along its north-west edge, the chapel and its notice board look down on it from the terrace 28 m away, and a
  crew standing at the pole is in plain sight from both roads and from the crossroads;
- clear of cover: the one big linden (about 7572, 5543) shades the terrace corner and the bench, 16 m from the spot, so
  its canopy does not cover the pole;
- it is not a road: nothing to drive over, and no vanilla prop stands on the spot.

![the lawn, from the west](img/pole-lawn-wide.jpg)

![the lawn from the east: terrace, linden and the road behind](img/pole-lawn-ob090.jpg)

## Other spots

2. **The paved apron in front of the chapel** (about 7560, 5548; wide shot below). It is the square proper: a flat
   paved bay with flower planters, the chapel at one end, the phone booth beside it. It is also the road fork's widened
   turning area, so a pole there stands in the traffic. Keep it as the camera's focal point, not the pole's home.
3. **The grass wedge by the phone booth and bus stop** (about 7551, 5551), west of the chapel. Small and kerbed, with
   trees and street furniture on it; about 10 x 8 m by eye. A pole fits, but it is cramped.
4. **p2** (7527, 5530), the open 14 x 30 m lot beside the pub: flat (82.7 to 84.2 m) and 19.6 m from road r02, but
   off the chapel and the crossroads and next to the steep bank. A reserve if the lawn is refused.
5. **p3** (7556, 5583), 24 x 12 m beside r01: flat but on the village's back edge, 12.6 m from house b11.

![the paved apron in front of the chapel](img/pole-apron-wide.jpg)

![the apron from above: planters, chapel (top right), grass wedge (top left)](img/pole-apron-top.jpg)

## Limits

- Coordinates come from the dossier and the engine dump, to about 1 to 3 m. They are not a walk; TU-11's fit card
  measures the spot with `tools\cli place` and re-shoots it.
- The two close-up shots of the lawn sit under the linden and a birch, so they are mostly foliage; use the
  `overview-top.jpg` and `pole-apron-top.jpg` pictures for the layout.
- The pub's interior and the chapel's were shot by the scout ([dossier.md](dossier.md)); a pole needs neither.
- Nothing outside the 60 m radius was surveyed, by design.

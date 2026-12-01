# Reserve depot site: scout for 0.5

Scouting card #5697 (RV-1, chapter 3 "The reserve", parent #5646). Decision D13 in
[next-release-0.5.0.md](../../../roadmap/next-release-0.5.0.md): a walled vanilla compound outside a town with a
substation within 500 m; in-world text "reserve depot". Nothing is placed and no world file changed. RV-2 (#5698) maps
the vault and substation from this page.

The machine survey of the chosen site is [dossier.md](dossier.md) / [dossier.json](dossier.json)
(`tools\cli scout 5828,9770 --radius 80 --slug reserve-depot`, tight: the compound only). Pictures are `look` shots of
vanilla `CoreOnEveron`.

## How the shortlist was made

The island catalog holds buildings only, so substations were found by an entity dump (`look --dump 500`) around every
compound that could be a depot: the power plant, the north-east truck yard, the Montignac roadfarm, the east compound
(6459, 6482), the Levie, Chotain and airport military sites, the north outpost, the north-east military base, the
Saint-Philippe factory, the fish cannery, the other power-plant label (4355, 10098) and the D11 fallback (5355, 10543).
Only three had a transformer station or substation prefab (`TransformerStation110kV_E_01`,
`TransformerSubstation_01`) inside 500 m. The rest have only electric cabinets and pole lines, so they fail D13.

## Shortlist

| # | Candidate | Centre | Substation | Outside a town | Verdict |
|---|---|---|---|---|---|
| 1 | **The power plant compound** | 5828, 9770 (fence about 5780 to 5876 east-west, 9708 to 9831 north-south) | 110 kV station 80 m west (5748, 9787, own gate at 5780, 9786) and a transformer yard 90 m east (5910, 9738) | Étoupe 0.5 km NW, Kermovan 0.55 km E, no building of a town in sight | **Chosen** |
| 2 | North-east military base | 7490, 6748 (fence about 7430 to 7551, 6690 to 6807) | `TransformerSubstation_01` at 7511, 6773, inside the fence line | Chotain 0.8 km SSW | Rejected: it is the Correctional Center (#5330, [prison survey](../prison/README.md)) |
| 3 | Saint-Philippe factory yard | 4537, 10561 | `TransformerSubstation_01` at 4586, 10568, a 110 kV station at 4152, 10588 | No: 160 m from the Saint-Philippe centre (4480, 10715) | Rejected: inside a town |

![Candidate 1, the power plant compound, from above, north up](img/overview-top.jpg)

![Candidate 2, the north-east military base, from above, north up](img/candidate-ne-base-top.jpg)

![Candidate 3, the Saint-Philippe factory yard, from above, north up](img/candidate-factory-top.jpg)

Only one candidate passes D13 and the "not already a place" test, so the shortlist is one site and a decision, not a
three-way pick. The D11-style fallback (survey a second site) is not needed.

## The chosen site

| Fact | Value |
|---|---|
| Centre | x 5828, z 9770, ground 5.3 m on average, 66% under 3 degrees, relief 5.3 m within 80 m |
| Size inside the fence | about 95 by 122 m |
| What stands in it | the vanilla `DieselPowerPlant_01` (5807, 9798), a `GuardHouse_01_beige` (5846, 9820) at the gate end, a `PortableCabin_E_01_beige` (5811, 9743), an `ElectricCabinet_01_double` (5868, 9744), sheds, two tanks, kerb and paving |
| Walls | 96 wall and fence pieces in the radius: concrete wall (ConcreteWall_01 / _02), net fence, pole fence, tin wall, metal gates (`DoorSet_MetalGate`) |
| Substation | see "Substation slot" |
| Roads | 24 roads and 8 junctions in the radius; the N-S road r04 is the main street, at 5839, 9746 |
| Free plots | 5, listed in the dossier |
| Nearest places | power plant label 36 m SW, Étoupe 512 m NW, Kermovan 550 m E, Tyrone Bay 602 m SE |

### Substation slot

The substation gets its own slot, not a wider radius (PR #5491, plan section "Town and island cards"). RV-2 maps it
as a second place of the depot:

| Part | x, z | Note |
|---|---|---|
| 110 kV station with gate | 5748, 9787 (gate 5780, 9786) | `TransformerStation110kV_E_01_simple_v2` and its gate, 32 m outside the west fence; the breaker cabinet goes here |
| Transformer yard | 5910, 9738 | `Transformer110kV_E_01_scaled50_unplugged` and nine `TransformerTopPart110kV_E_01` east of the compound; dressing |

Scout the west station with its own `tools\cli scout 5748,9787 --radius 40` when RV-2 starts; this card does not.

## Risks for RV-2 and later cards

- **The coal buyer.** The coal chain has a scale house "by the power plant" (`docs/features/gathering-processing-resources.md`,
  `LF_Signs_PowerPlantCoal.conf`) and the prison-break extraction point `powerplant-pulloff` is at about 6083, 9970
  (1.5 km away, not in the radius). The coal yard's exact spot is outside this scout; RV-2 must read the live
  `LF_Places` rows before it seats the vault so the two do not share a door.
- **It is a plant, not a bank.** "Reserve depot" is a sign and a story over a vanilla industrial compound: the vault is
  a room the kit adds (RV-14), the diesel plant hall stays dressing. The guard house is the natural guard post (RV-9).
- **The fence is a mix, and the south is open.** By the dump, the north run is concrete wall (21 pieces) with pole
  fence, the east run is concrete wall (8), the west run is net fence (13), pole fence (5) and concrete wall (7), and
  the south edge has none. RV-2 and the wall survey (as the prison's DT-1) must close or dress the south before a sign
  says "walled".
- **Reachability.** The N-S road r04 passes the compound (5839, 9746) and 24 roads cross the radius, so a getaway truck
  can reach it; the road distance to the north outpost (the rota seller, RV-4) is not measured.
- **0.4.0 not shipped.** Nothing was placed, so this card is safe to merge before 0.4.0.

## Reproduce

```
tools\cli scout 5828,9770 --radius 80 --slug reserve-depot
tools\cli look 5834,9786,60 --world Worlds/CoreOnEveron/CoreOnEveron.ent --close 0 --dump 500 --dumpstep 25 --out tmp/x   # then grep dump.txt for TransformerS
```

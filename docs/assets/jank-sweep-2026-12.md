# Jank sweep, 2026-12

One list of every mod item and island prop that looks wrong, taken from the inventory preview sheets and from `look item`
on the placed pack props. Each row names the prefab, the picture, what is wrong and the fix route
(vanilla swap, CC0, Blender; Meshy only for fish and masks). Rows already carried by an open card in chapter #6024 name
that card and file nothing new. Slice #6257, 2026-12-02, `main` at `6d7af02b`.

## How it was taken

- `tools\cli shots previews`: every mod item's inventory preview, 122 items on six sheets (sheet 6 is the axe and
  pickaxe, both fine, so it is not kept). The log lists `CLIPPED` and `TINY/EMPTY` per item.
- `tools\cli look item Prefabs/<...>.et --states ground`: 16 placed pack props (mannequin, market, bakery, butcher,
  smokehouse, coal heap, loot pile, prison, container, drying rack, still barn, farm shed, bank vault, reserve vault) in
  one run, 16 of 16 shots. Only the six janky ones are kept as pictures; the rest read fine.
- Not seen: the other 365 pack prefabs (buildings, NPCs, uniforms, shelf goods, lights, signs). They are vanilla
  meshes or have their own area polish card; a later pass can sweep them by area.

## Sheets

| | |
|---|---|
| ![sheet 1](../../website/public/docs-images/6257/sheet-1-after.png) | ![sheet 2](../../website/public/docs-images/6257/sheet-2-after.png) |
| ![sheet 3](../../website/public/docs-images/6257/sheet-3-after.png) | ![sheet 4](../../website/public/docs-images/6257/sheet-4-after.png) |
| ![sheet 5](../../website/public/docs-images/6257/sheet-5-after.png) | |

## Janky items

### A. Empty preview: no mesh the preview camera can see

| Prefab | Picture | What is wrong | Fix route |
|---|---|---|---|
| `LF_FlourSack`, `LF_GrainSack` | sheet 2, bottom row | `TINY/EMPTY`: the slot draws nothing, the item is invisible in the inventory | Blender (one sack model, two prints), or vanilla `Sandbag`/`GravelBag` mesh with a tinted emat as a stop-gap |
| `Furniture_Plant_Item` | sheet 4, bottom row | `TINY/EMPTY`, same | vanilla potted-plant mesh swap |

### B. Furniture items: flat untextured colour and over-zoomed

| Prefab | Picture | What is wrong | Fix route |
|---|---|---|---|
| `Furniture_Bed_Item`, `_BedDouble_Item`, `_Table_Item` | sheet 4 and 5 | flat pink (bed, table) or pink quilting: a placeholder colour, not a 1989 look | vanilla swap: an Everon bed and table mesh with their real emats |
| `Furniture_Cupboard_Item`, `_Dresser_Item`, `_Wardrobe_Item`, `_Bookcase_Item`, `_Shelf_Item`, `_Mirror_Item` | sheet 4 and 5 | a flat ochre block with a black side, no door lines or grain | vanilla swap (cupboards and wardrobes exist in the base game), keep the footprint |
| `Furniture_Sofa_Item`, `_Armchair_Item`, `_Tv_Item`, `_Stove_Item`, `_Workbench_Item`, `_Fridge_Item`, `_KitchenUnit_Item`, `_Coffeetable_Item` | sheet 4 and 5 | `CLIPPED`: the camera sits inside the model, the slot shows a cropped corner; the stove is a bare white box | `CameraDistanceToItem` first, then vanilla swap where the mesh is a box |

### C. Food and cargo: untextured blocks

| Prefab | Picture | What is wrong | Fix route |
|---|---|---|---|
| `LF_Crackers`, `LF_Honeycomb` | sheet 2, row 3 | the same plain tan block for two different items | Blender (kitlib): a cracker packet and a honeycomb frame |
| `Apple` | sheet 2, row 3 | a red faceted cube, not an apple | vanilla apple mesh or Blender |
| `Cabbage` | sheet 2, row 3 | a green low-poly ball with a flat leaf texture. `docs/asset-inventory.md` says a Blender head with cupped leaves (#612), so the preview and the prefab disagree: check the prefab points at the new mesh | verify the `.xob` reference; else Blender |
| `Gunpowder`, `Limestone`, `Charcoal` | sheet 1 and 5 | a grey mound, a grey faceted rock and a blue-black rock with the same flat detail | CC0 ambientCG textures on a Blender rock |
| `FirewoodBundle`, `WoodKindling` | sheet 5 | beige flat polygons, not wood | vanilla firewood mesh swap |
| `LF_PhoneHandset` | sheet 1, first | a red bar with two black ends: a stand-in, not a handset | vanilla phone handset mesh swap |
| `LF_Parcel` | sheet 3, last | `TINY/EMPTY`: a postage-stamp sized parcel | scale and preview distance; vanilla cardboard box |

### D. Preview framing only (the mesh is fine, the slot is wrong)

`CLIPPED` or edge-on in the log; the fix is `CameraDistanceToItem` and `CameraOrbitAngles` in the prefab's
`PreviewRenderAttributes`, not a new model. `shots previews` re-checks them. Done in #6311 (two passes, 2026-12-02): `shots previews` reports no CLIPPED or TINY/EMPTY item across all 122 mod items.

- Over-zoomed: `LF_CoalSack`, `LF_OreSack`, `LF_GoodsCrate`, `LF_IronBarCrate`, `LF_JuiceCrate`, `LF_PlankCrate`,
  `LF_ReserveCashBox`, `Roadblock_Kit`, `SpikeStrip_Item`, `CoalLump`, `FencePost`, `HardwoodBoard`, `WoodPlank`,
  `WoodLog_01_Small`, `WoodLog_Hardwood`, `Axe`, `LF_Drill`, `LF_RadarGun`, `LF_Scanner`, the beer, moonshine and water
  bottles.
- Edge-on: `LF_Newspaper` and `LF_RoadMap` draw as a single line (sheet 3).
- Hairline: `LF_FishingRod` is a thread in the slot; `LF_FishTroutLarge` fills the slot while `LF_FishTroutSmall` is a
  speck, so the three sizes do not read as one fish (sheet 2). The fish themselves are Meshy models and fine.

### E. Placed island props

| Prefab | Picture | What is wrong | Fix route |
|---|---|---|---|
| `Props/Fishing/LF_Smokehouse` | ![smokehouse](../../website/public/docs-images/6257/look-smokehouse-after.jpg) | a plain grey concrete slab; nothing says smokehouse. It stands on the dock (#3592, #6104) | Blender: a timber smoke shed with a vent and a fire mouth |
| `Hideouts/StillBarnPress` | ![still barn press](../../website/public/docs-images/6257/look-stillbarnpress-after.jpg) | a vanilla green workbench stands in for the contraband press | Blender: a hand screw press (the Hideout machine row in `asset-inventory.md` is the same stand-in) |
| `Props/Commercial/LF_ButcherLegDisplay` | ![butcher leg](../../website/public/docs-images/6257/look-butcherleg-after.jpg) | a flat pink slab that reads as a fish fillet, not a leg of meat | vanilla meat mesh swap or Blender |
| `Props/Market/LF_FishDecor_Bass` (and the four `LF_FishDecor_*`) | ![fish decor](../../website/public/docs-images/6257/look-fishdecor-after.jpg) | a silver sliver, a few centimetres long, the stall has no visible fish | scale to the real fish length, or reuse the Meshy fish mesh at 1:1 |
| `Chains/LF_DryingRack` | ![drying rack](../../website/public/docs-images/6257/look-dryingrack-after.jpg) | a bare steel frame like a carpet beater; no line, no hooks, no fish hang on it | Blender: a timber rack with rope and hooks |
| `Props/Clothing/LF_Mannequin_Denim` (the other four mannequins) | ![mannequin](../../website/public/docs-images/6257/look-mannequin-after.jpg) | not janky: grey-blue plastic, reads as a mannequin. Noted so nobody files it | none |

Fine in the same run, no card: `LF_BakeryLoafDisplay`, `LF_ProduceCrate_Apple`, `LF_CoalHeap`, `LF_LootScrapPile`,
`LF_PrisonWorkbench`, `LF_PrisonLaundryMachine`, `LF_ContainerNine_Everon1989`, `FarmCompoundShed`, `LF_BankVault`
(round door pair, reads as a vault), `LF_ReserveVault`.

## Already carried by an open card

These showed as janky on the sheets and have a card in #6024: the taser and its cartridge (#6261, #6262), the spike
strip and its folded form (#6263, #6264), the footprint card and witness statement (#6265, #6266), the keycard and the
evidence bag (both draw the ID card mesh; #6267), the breaching charge (#6268), the scanner (#6272), the pager and
lockpick hand offsets (#6276), the seed packet (#6269), the reserve cash box (#6271), the moonshine still (#6260).

## New cards

Filed under #6024 from this sweep:

- #6307 (JS1): empty previews (flour sack, grain sack).
- #6308 (JS2): furniture items: real emats and meshes for the pink and ochre placeholders, and the empty plant slot.
- #6309 (JS3): food and cargo blocks (crackers, honeycomb, apple, cabbage check, firewood, kindling, handset).
- #6310 (JS4): raw minerals (gunpowder, limestone, charcoal) with CC0 textures.
- #6311 (JS5): preview framing pass over the `CLIPPED` and edge-on items.
- #6312 (JS6): placed props: smokehouse, still barn press, butcher leg, fish decor, drying rack.

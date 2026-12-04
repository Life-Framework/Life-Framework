# Villeneuf kiosk lettering (#6967)

The newspaper kiosk b04 on the square (`NewspaperBooth_E_01_redyellow`) carries the base-game fascia `OBCERSTVENI`
(Czech for refreshments). It is not a separate sign entity: the word is the booth mesh's `NameDecal` material
(`BoothNews_E_01_decal_v2.emat`), so `LF_BaseWorldClear` has nothing to hide, and hiding the whole booth would take the
kiosk away.

## Fix

A cover plate in the board slot's kit, `tools/town/kits/villeneuf-board.json`, row `kiosk-fascia`: an `LF_Sign_Fascia`
at scale 0.6 (2.6 x 0.5 m) on the kiosk's window front (building-local -x, x -2.1, y 2.48, z -0.14, yaw -90, over the
red band), sign id `newsstand_villeneuf`, title "Newsstand", red paint with cream lettering. The fascia lights itself
after 18:00 (`LF_NightLightComponent`). Strings `LF-Sign_NewsstandVilleneuf_*` are in the pack table
(`lf_everon1989_localization.st`); the sign def is `LF_Signs_NewsstandVilleneuf.conf`. The layer row comes from
`town fit villeneuf board --refit`; the board slot's own claim is unchanged.

Pictures: `website/public/docs-images/6967/villeneuf-kiosk-before.png` and `-after.png` (22:00 `look` close-up; `look`
draws the fascia text here, so the word is read in the picture).

## Other kiosks on the island

`NewspaperBooth_E_01` has two decal variants. Only the **redyellow** one (decal v2) carries `OBCERSTVENI`. The
**redwhite** one (decal v1) shows no lettering on any face: checked in the 22:00 `look place:figari/board`
(Figari b01, from the window side and from the door side). Morton b01, Meaux b01 and Montignac b55 are the same
redwhite prefab, so they need no plate.

Redyellow kiosks outside Villeneuf, still showing the Czech word, in no slot of their own:

| Place | Building | World x, z | Note |
|---|---|---|---|
| Saint-Philippe | b21 | 4424.9, 10753.7 | 67 m from the centre, west side of the town; the `czech-signs` slot is the place for a plate |
| Montignac / roadfarm | b160 / b20 | 5027.3, 7046.2 | 258 m from Montignac, a roadside kiosk on the farm road; needs a slot of its own |

The same row (`LF_Sign_Fascia`, scale 0.6, the booth's window front, yaw -90 from the booth) is the recipe.

# Saint-Philippe kiosk lettering (#6967)

The parcel depot b21 (`NewspaperBooth_E_01_redyellow`, west side of the square, slot `parcel`) carries the base-game
fascia `OBCERSTVENI` (Czech for refreshments). It is the booth mesh's `NameDecal` material, not a sign entity, so
nothing can be hidden; the word is covered instead.

## Fix

Four cover plates in the slot's kit `tools/town/kits/saint-philippe-parcel.json`, all `LF_Sign_Fascia` with the
existing `post_office` sign card (title "Post office"), red paint with cream lettering, lit after 18:00 by the
fascia's own `LF_NightLightComponent`:

| Row | Face | Offset (booth-local) | Scale |
|---|---|---|---|
| `kiosk-fascia` | window front `-x` | -2.1, 2.48, -0.14, yaw -90 | 0.6 |
| `kiosk-fascia-rear` | `+x`, the retaining-wall side | 1.82, 2.48, -0.14, yaw 90 | 0.6 |
| `kiosk-fascia-door` | door face `+z` | -0.55, 2.48, 2.09, yaw 0 | 0.7 |
| `kiosk-fascia-back` | `-z` | -0.14, 2.48, -2.37, yaw 180 | 0.6 |

The booth's own yellow `post-office-sign` plate on the door face stays. The recipe is the one of the Villeneuf kiosk
(`docs/everon/places/villeneuf/kiosk-text.md`, PR #6980), extended to every face because this booth is seen from the
street, the lane and the upper road behind the retaining wall.

Pictures: `website/public/docs-images/6967-sp/`.

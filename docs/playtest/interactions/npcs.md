# NPC talk reach: clerks, residents, foremen (#6289, chapter #6025)

Every placed person of Everon that hosts a Talk, Quest, Trade or Check row (`island-actions --area npcs`: 56 layer
entities), offered to a player who stands beside them, on a dedicated-server island session
(`session up --mission island --profile lowspec`, one joined client; the server is a separate process, not a host).
2026-12-03, main at `34e18c78`.

**Result: 56 PASS, 0 FAIL, 0 SKIP.** Run in two halves (rows 0-27, 28-55; the session cap is about 15 minutes), then the
five rows that first failed re-run after the proof fix below. No row needed a fix, so no code in the owned folders
(`Feature/Npc`, `Feature/Residents`) changed. The five mannequins of the clothing store wear a character mesh but carry no
talk row; they stay in the `shops` sweep (`shops.md`) and are not rows here.

## What the check is

The generic `island-actions` pass counts a person as offered when *any* action its entity hosts is picked, including the
**Witness** and limb contexts (`RightLeg`, ...) the reach sweep lands on. That is how a clerk behind counter glass passed
while the customer could not talk to them (#6620, Meaux hall clerk; PRs #6620, #6163). `--area npcs` (or `--talk` with
`--entity`) replaces it with the question a player asks:

1. `stand <entity> e1|w1|n1|s1` (1 m on each of four sides), wait, `aim` (the engine's own pick under the crosshair,
   the row the interact key presses).
2. A side counts when the **selected** row sits on a `RoleTalk`, `Talk`, `Quest`, `Trade` or `Check` context (any action
   class: `LF_RolesAction`, `LF_DialogueTalkAction`, `LF_PrisonBreakContactAction`, `LF_TruckCheckExaminerAction`). A till
   (`default` context), Witness or a limb never counts.
3. A counter or station worker (clerk, teller, shopkeeper, dealer, mechanic, instructor, fishmonger, examiner, vendor,
   warden, chandler, foreman, quartermaster, buyer, Marcel, Pascal) needs one side; everyone else three of four.
4. A worker who fails the four sides gets one more try: `ctxs` names the Talk context, `reach` puts the player on a clear spot
   within 2.6 m with a line of sight, `lookat` faces the context point, `aim` reads the pick. A seated instructor or a
   teller behind a window is talked to that way.

## Rows

| Row | Area | Sides at 1 m | Verdict |
|---|---|---|---|
| `Fit_airfield_desk_airfield_school_instructor` | transport | 0 to 2 of 4 [e w] | PASS (seated at the desk; when no side picks him, Talk is offered facing his chest from the west spot). Placement note on #6355 |
| `Fit_airfield_hangar_airfield_hangar_dealer` | transport | 4 of 4 | PASS |
| `Fit_chotain_garage_mechanic` | outlying | 4 of 4 | PASS |
| `Fit_chotain_hall_hall_clerk` | outlying | 4 of 4 | PASS |
| `Fit_chotain_shop_village_supermarket_shopkeeper` | outlying | 4 of 4 | PASS |
| `Fit_entre_deux_hall_hall_clerk` | outlying | 4 of 4 | PASS |
| `Fit_laruns_hall_hall_clerk` | outlying | 4 of 4 | PASS |
| `Fit_leaf_clearing_1_plot_leaf_watcher_farmer` | outlying | 4 of 4 | PASS |
| `Fit_leaf_clearing_2_plot_leaf_watcher_farmer` | outlying | 4 of 4 | PASS |
| `Fit_levie_garage_mechanic` | outlying | 4 of 4 | PASS |
| `Fit_levie_hall_hall_clerk` | outlying | 4 of 4 | PASS |
| `Fit_levie_shop_shop_clerk` | outlying | 4 of 4 | PASS |
| `Fit_meaux_garage_mechanic` | outlying | 4 of 4 | PASS |
| `Fit_meaux_hall_town_hall_clerk` | outlying | 3 of 4 [e w s] | PASS (#6620: the lobby side offers Talk) |
| `Fit_meaux_shop_meaux_shop_clerk` | outlying | 4 of 4 | PASS |
| `Fit_montignac_factory_foreman_clerk` | outlying | 4 of 4 | PASS |
| `Fit_montignac_garage_mechanic` | outlying | 4 of 4 | PASS |
| `Fit_montignac_hall_town_hall_clerk` | outlying | 4 of 4 | PASS |
| `Fit_montignac_shop_shop_clerk` | outlying | 4 of 4 | PASS (one run saw the shop till win the pick on all four sides while the clerk was still streaming in; the reach fallback and a longer first wait cover it) |
| `Fit_ne_compound_truckyard_examiner` | outlying | 4 of 4 | PASS (`Check` row, `LF_TruckCheckExaminerAction`) |
| `Fit_outpost_north_camp_outpost_npc_quartermaster` | outlying | 2 to 3 of 4 | PASS |
| `Fit_outpost_north_camp_outpost_npc_buyer` | outlying | 4 of 4 | PASS (`Trade` context) |
| `Fit_outpost_north_camp_outpost_npc_guard_s` | outlying | 4 of 4 | PASS |
| `Fit_outpost_north_camp_outpost_npc_guard_n` | outlying | 4 of 4 | PASS |
| `Fit_outpost_south_camp_outpost_npc_marcel` | outlying | 2 of 4 [e w] | PASS (`Trade` context) |
| `Fit_outpost_south_camp_outpost_npc_guard_n` | outlying | 4 of 4 | PASS |
| `Fit_outpost_south_camp_outpost_npc_guard_s` | outlying | 4 of 4 | PASS |
| `Fit_prison_cells_inmate_w1` | police-jail | 4 of 4 | PASS |
| `Fit_prison_cells_inmate_w3` | police-jail | 4 of 4 | PASS |
| `Fit_prison_cells_inmate_w4` | police-jail | 4 of 4 | PASS |
| `Fit_prison_cells_inmate_e1` | police-jail | 4 of 4 | PASS |
| `Fit_prison_cells_inmate_e3` | police-jail | 4 of 4 | PASS |
| `Fit_prison_gate_prison_gate_property_clerk` | police-jail | 4 of 4 | PASS |
| `Fit_prison_gate_prison_gate_warden` | police-jail | 4 of 4 | PASS |
| `Fit_saint_philippe_districts_garage_mechanic` | transport | 4 of 4 | PASS |
| `Fit_saint_philippe_dock_chandler_chandler_clerk` | dock | 4 of 4 | PASS |
| `Fit_saint_philippe_dock_fish_counter_fishmonger` | dock | 4 of 4 | PASS |
| `Fit_saint_philippe_dock_wholesale_clerk` | dock | 4 of 4 | PASS |
| `Fit_saint_philippe_dock_wholesale_iron_clerk` | dock | 4 of 4 | PASS |
| `Fit_saint_philippe_anniversary_mayor` | square | 4 of 4 | PASS |
| `Fit_saint_philippe_arrival_town_hall_clerk` | square | 4 of 4 | PASS |
| `Fit_saint_philippe_bank_bank_teller` | bank | 0 of 4 | PASS (behind the teller window; `RoleTalk` is picked facing the chest point from 4369.99, 14, 10650.9). Placement note on #6270 |
| `Fit_saint_philippe_bar_bar_pascal` | shops | 4 of 4 | PASS (`LF_PrisonBreakContactAction`, context `Talk`: Pascal's own row) |
| `Fit_saint_philippe_carlot_car_lot_mechanic` | transport | 4 of 4 | PASS |
| `Fit_saint_philippe_clinic_clinic_doctor` | clinic | 4 of 4 | PASS |
| `Fit_saint_philippe_clothing_village_clothing_store_clerk` | shops | 2 of 4 [e n] | PASS |
| `Fit_saint_philippe_farm_supply_farm_supply_clerk` | shops | 4 of 4 | PASS |
| `Fit_saint_philippe_fence_fence_yard_fence` | square | 4 of 4 | PASS |
| `Fit_saint_philippe_fuel_clerk` | shops | 4 of 4 | PASS |
| `Fit_saint_philippe_furniture_furniture_clerk` | shops | 4 of 4 | PASS |
| `Fit_saint_philippe_gun_counter_gun_counter_clerk` | shops | 4 of 4 | PASS |
| `Fit_saint_philippe_hardware_hardware_clerk` | shops | 4 of 4 | PASS |
| `Fit_saint_philippe_market_market_vendor` | shops | 4 of 4 | PASS |
| `Fit_saint_philippe_merchant_timber_timber_clerk` | shops | 4 of 4 | PASS |
| `Fit_saint_philippe_police_police_kit_desk_officer` | police-jail | 4 of 4 | PASS |
| `Fit_saint_philippe_supermarket_village_supermarket_shopkeeper` | shops | 4 of 4 | PASS |

## Performed

Pressed through the harness `use` verb (same `CanBeShownScript` / `CanBePerformedScript` as the interact key), one client on
the dedicated server, standing 1 m south of the person:

| Row | Result |
|---|---|
| Pascal, `LF_PrisonBreakContactAction` | `use` ok |
| Market vendor, `LF_RolesAction` | `use` ok |
| Bank teller, `LF_RolesAction` | `use` ok |

`LF_DialogueTalkAction` on the market vendor answers `cannot_show`: the vendor's talk row is the Roles row, not a
dialogue row, as `aim` says. The inmate's `LF_DialogueTalkAction` answered `not_found_on_client` straight after a `stand`
(the inmate was still streaming in); its row is the `aim` result above. The server console of both sessions holds no
`SCRIPT (E)` or `VME` line.

## Reproduce

```
tools\cli session up --mission island --profile lowspec --hold 15 --wait
node agent-box/session.mjs island-actions --area npcs --limit 28
node agent-box/session.mjs island-actions --area npcs --offset 28
node agent-box/session.mjs island-actions --talk --entity <LayerEntity>[,<LayerEntity>]
tools\cli session down
```

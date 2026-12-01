# Regression replay 2026-12-07: #3464 and #5065

**Card:** #5652 (FX-3 of the 0.5.0 plan, epic #5642). **Played:** 2026-12-01 on `origin/main` `5a232370`, one full-profile island
session on lf-testbox (`session up --mission island --profile full --hold 20`, one client, two `session restart`s, then
`session down`). Agents never close or relabel these issues; this file records the replay. Pictures are client screen captures.

## Verdicts

| Issue | Verdict | What the lead does |
|---|---|---|
| #3464 The memorial and the town gathers (`regression`) | **Still failing, half.** The walk, the toasts and the standing pass. The church bell is silent (the search never finds the island's bell) and the priest's voice does not start. The radios going quiet passes; their return, the gather walk and a second client were not replayed | Keep the label. Cut the card in "New slices" below. Do not promote |
| #5065 Level card says coal opens at Mining 2; medic ID (`regression`, fix merged in #5070) | **Coal card: fixed, replayed.** **Medic desk: not replayed** (the harness could not reach the desk action) | The coal half can be signed off. Leave the label until the medic clock-in is played once (new card below) |

## #3464: the memorial and the town gathers

**Steps played.**
1. `session up --mission island --profile full`, one client.
2. `relocated-walk-proof --island --scene anniversary_memorial --hour 12` with the pack fixture
   `{C1F4A86E27D903B5}Configs/Tests/LF_Test_AnniversaryWalkFixture.conf` and the island layer
   `Place_saint-philippe_anniversary.layer` (the PR #3819 command). The character was at the arrival spot.
3. `session restart`, then the same fixture started at 12:00 with the character teleported to the memorial first
   (`capture world` at the plague column; `stand` cannot resolve the layer's marker or church names, `entity_not_found`).
   Run twice, to read the rite with the player at the column.

**Log lines read (server `[LFDebug:Events]` unless marked).**

| Beat | Line | Result |
|---|---|---|
| Event phase | `event anniversary start:  -> memorial` | pass |
| Walk | `scene anniversary_memorial starts: 6 NPCs over 3 waypoints`; `all 6 walkers spawned, the route goes out (4 AI waypoint(s))`; `walk over: 6 reached the target, 0 timed out` (17 s walk, markers 0.00 to 0.03 m off the ground) | pass |
| Rite opens | `module anniversary_memorial_rite opens the rite at scene 'anniversary_memorial'` | pass |
| Radios quiet | `[LFDebug:Atmosphere] switch Fit_saint_philippe_general_store_general_store_radio on=0`; `memorial: 1 radio(s) quiet for 300 s` | pass (one radio; the others of the four slots are not near the ring) |
| Priest's line and toast | server `notify player 1: #LF-Anniversary_Memorial_Toast` and `#LF-Anniversary_Priest_Line`; client `toast received:` both | pass |
| Standing | `[LFDebug:Reputation] <uid> TOWN 0 -> 10 (anniversary_memorial)`; `served 1 at the memorial, 1 standing award(s)` | pass |
| Church bell | client `[LFDebug:Events] memorial bells: no church bell within 90 m of the memorial; silent` | **FAIL**, same line with the player standing at the column |
| Priest voice | server `voice SOUND_DLG_ANNIVERSARY_PRIEST_MEMORIAL (9.43 s) starts with the caption`; client `memorial voice SOUND_DLG_ANNIVERSARY_PRIEST_MEMORIAL did not start (out of earshot here, or {FF667F5D6DA11EB5}...Dialogue_anniversary_priest.acp failed to load)` | **FAIL**, no sound; the caption toast still shows |

**Why the bell is silent (read, not guessed).** `LF_MemorialBells` collects entities with a vanilla `SCR_BellSoundComponent`
(`LF_EventMemorial.c`, `CollectBell`). The island church's bell is not one: `Place_saint-philippe_church.layer` places
`Prefabs/Atmosphere/LF_BellHour.et` and `LF_BellService.et` 20 m from the memorial, and those carry
`LF_CalendarCarrierComponent` (the calendar's hour bell, which does ring: `calendar_hour_bell ... 1 carrier(s)`), not
`SCR_BellSoundComponent`. The rite looks for a component the church does not have. The PR #3813 manual steps expect "the
church bell strike a dozen times".

**Not replayed (said plainly).** The radios coming back on after 300 s (`radio(s) back on`); the gather phase after the
memorial (PR #3819 proved it with `walk over: 6 reached the target` on the same fixture, not repeated); a second client at
the memorial. The standing paid 0 -> 10 -> 20 -> 30 across three runs because each restart empties the award cooldown
(the cooldown is in memory), which is harmless: the real event runs once a game year.

**Pictures.**
1. [Six villagers spawned on the church forecourt](../../../website/public/docs-images/5652/memorial_walkers_spawn.png)
2. [The memorial from above, the walkers arrived](../../../website/public/docs-images/5652/memorial_walk_target_top.png)
3. [The player at the memorial while the walk runs](../../../website/public/docs-images/5652/memorial_player_at_memorial.png)

## #5065: coal card and medic ID

**Steps played.**
1. `levelset MINER 1`, then `levelset MINER 2` (a real level-up, so the card raises): `levelupcard state` read
   `card=shown last=MINER 2`.
2. The card on screen (picture 1): "Mining, Level 2, Apprentice. **Opens: Coal face permit: the East Rise coal seam opens
   at Mining 4**". That is the text from PR #5070; it names the level the East Rise rocks need (`m_iMinLevel 4`).
3. The F2 note: the string table row `LF-Activity_Mining_Ore_Note` reads "...level 4 opens the East Rise coal seam." and
   the pack test `LF_Test_EveronCoalCardText` pins it to the node's gate. The F2 screen itself was not opened in this
   session (the harness `ui text` returned `none` for the card), so the note is verified from the table and the test, not
   from a picture.
4. Medic desk: teleported next to `Fit_saint_philippe_clinic_lf_medic_duty_desk` and ran `look`, which lists
   `LF_DutyAction`. `use LF_DutyAction` (bare, and with the desk name) answered `error action_not_found`, and `stand
   Fit_saint_philippe_clinic_lf_medic_duty_desk` answered `entity_not_found`, so the clock-in was **not** played. What is
   known without the play: the handbook row `LF-Handbook_Everon_MedicBody2` now reads "Anyone may sign on: clock in at the
   medic duty desk in the clinic and take the medic kit"; PR #5070 and the issue say `LF_MedicDuty` has no `MEDIC_ACCESS`
   check; the existing `medic-proof` (on the old playtest world, not the island) clocks a character in.

**Pictures.**
1. [Mining 2 level-up card: the East Rise coal seam opens at Mining 4](../../../website/public/docs-images/5652/mining2_levelup_card.png)
2. [The clinic's medic duty desk, from the player side](../../../website/public/docs-images/5652/medic_desk_clinic.png)

## New slices (a failure becomes a card the same morning)

| Card | Capture | Owns | Notes |
|---|---|---|---|
| Memorial bell: ring the island church's bell | The rite finds no bell. Teach `LF_MemorialBells` to ring a `LF_CalendarCarrierComponent` bell (the church's `LF_BellHour`) or give the church a `SCR_BellSoundComponent`; the bell is core code, the church prop is the pack. Acceptance: with the player at the column, `memorial bells:` names a bell instead of `silent`; a `LF_Test_EventMemorial` case on a carrier | `Feature/Events/LF_EventMemorial.c`, `LF_Test_EventMemorial.c` | Sonnet is enough. Do not mark #3464 verified before this |
| Memorial priest voice: find why it does not start | `SOUND_DLG_ANNIVERSARY_PRIEST_MEMORIAL did not start` with the player at the column; the `.acp` and `.wav` exist, so check the sound event name in the `.acp`, the slot name, or the 3D range from the memorial marker. Acceptance: the client log shows the voice started | pack `Sounds/Dialogue/anniversary_priest/`, `LF_Rite_AnniversaryMemorial.conf` | one session to confirm |
| Harness: `stand` and `use` reach the clinic and the memorial markers | `stand` answers `entity_not_found` for layer entities that exist on the server (`Fit_saint_philippe_clinic_lf_medic_duty_desk`, the memorial markers, `Fit_saint_philippe_church_Place`), and `use LF_DutyAction` answers `action_not_found` though `look` lists it. Acceptance: a `medic-island-proof` clocks in at the clinic desk with no ID and reads `faction=MEDIC duty=1` | `agent-box/proofs/` | the medic half of #5065 closes on this |

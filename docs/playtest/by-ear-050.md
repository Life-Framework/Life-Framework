# By-ear pass, 0.3.0 and 0.4.0 voices and sounds (#5748, IS-12, D4)

Plan: `docs/roadmap/next-release-0.5.0.md` (D4: one card on a machine with a sound device; what no machine can judge is
the maintainer's checklist on 0grind).

## What an agent can and cannot say

On 2026-12-01 a `session up --mission island --profile full --sound` ran on PC1 (it has Realtek, AMD and NVIDIA audio
endpoints). The client process was recorded with the film pipeline's process loopback (`tools/film/audio.mjs`; the host's
mute and volume do not matter) while each line was started the way a player starts it. The verdict column is what a
machine can know:

- **audible**: the client log shows a valid sound handle (`plays: event ...` or `voice up`), and the recorded window
  has a level well above silence (the film guard calls under -60 dB mean silent).
- **not judged**: whether the voice fits the character, is clear, is not clipped, and sounds right in the room. Only ears
  decide that, so every row still has a tick box for the maintainer.

Clips stay on the machine that recorded them (`tmp/by-ear-5748/*.wav` in the slice worktree, 1 to 5 MB each; not in git).

## Recorded run, 2026-12-01

| # | Line | How it was started | Log | Window level (mean / peak) | Verdict |
|---|---|---|---|---|---|
| 1 | Fuel station clerk, `fuel_clerk/greet` (4.6 s) | talk at the Saint-Philippe fuel counter | `plays: event SOUND_DLG_FUEL_CLERK_GREET` | -18.3 dB / -0.1 dB | audible |
| 2 | Flight instructor, `flight_instructor/greet` (8.6 s) | talk at the airfield school desk | `plays: event SOUND_DLG_FLIGHT_INSTRUCTOR_GREET` | -16.7 dB / -0.1 dB | audible |
| 3 | Helicopter dealer, `heli_dealer/greet` (4.0 s) | talk at the hangar dealer | `plays: event SOUND_DLG_HELI_DEALER_GREET` | -18.1 dB / -0.3 dB | audible |
| 4 | South outpost, Marcel's talk (greeting is the `outpost_guard/greet` voice, 4.5 s) | talk to Marcel at the south camp | `plays: event SOUND_DLG_OUTPOST_GUARD_GREET` | -18.0 dB / -0.3 dB | audible; **see finding A** |
| 5 | Barkeeper, `barkeeper/greet` (9.6 s) | `sound-check-proof` talk at the Chotain pub | `plays: event SOUND_DLG_BARKEEPER_GREET` | window in the 110 s sound-check segment: mean -17.9 to -21.8 dB, peak -0.3 dB | audible |
| 6 | Pirate radio, hint 3 on 43000 kHz | `sound-check-proof` at the north outpost, radio tuned | `pirate radio plays #LF-PirateRadio_Hint3` then `voice up: event SOUND_DLG_PIRATE_RADIO_HINT3` | same segment, speech windows -17.9 to -21.8 dB | audible |
| 7 | Hideout bed: bunker generator | stand at the bunker at noon | `start ... Atmosphere_HideoutBunkerGenerator.acp`, `voice up (engine handle valid, looping)` | beds are quiet by design: segment windows -27 to -43 dB mean, peaks -12 to -22 dB | audible (log), level is low |
| 8 | Hideout bed: still barn kettle | at the still barn at noon | `voice up ... Atmosphere_HideoutKettle.acp` | as above | audible (log) |
| 9 | Hideout bed: still barn radio | at the still barn at noon | `voice up ... Atmosphere_HideoutStillRadio.acp` | as above | audible (log) |
| 10 | Hideout bed: farm compound dog | at the farm compound at noon | `voice up ... Atmosphere_HideoutDog.acp` | as above | audible (log) |

Rows 5 to 10 come from one `sound-check-proof` run (6/6 passed, `SUMMARY sound-check ok 6/6`); the recording is one
continuous clip and the proof does not stamp the time of each beat, so those rows carry the segment's range, not one number
per bed. A per-line cut needs the proof to print the time of each beat (a follow-up for whoever owns that proof).

### Findings

- **A. Marcel (south outpost) speaks with the outpost guard's greeting.** `Fit_outpost_south_camp_outpost_npc_marcel`
  talk plays `outpost_guard/greet`, not a line of its own. The pack has a voice folder `outpost_south_marguerite`, so
  either that dialogue is not wired to Marcel or the name in the plan means the harbour master. The maintainer decides
  which Marcel is meant (the harbour master is Marcel Roux, `harbour_master`); open a card if the south camp Marcel should
  have his own greeting.
- **B. Old Pascal has no talk row.** `use LF_DialogueTalkAction` on `Fit_saint_philippe_bar_bar_pascal` answers
  `action_not_found`: he is the bare contact character with two contact rows (the card for him is #5328), and his lines
  (`old_pascal_*`, 12 files) play from the prison-break flow, not from a talk scene. They were not reached in this run.

## Not reached by the agent run: the maintainer's checklist on 0grind

Play each with sound on and speakers or headphones, then tick. "Fit" means the voice suits the person and the line is
clear and not cut off.

### Voices (`addons/LF_Everon1989/Sounds/Dialogue/<id>/`, core fuel clerk in `addons/LifeFramework/Sounds/Dialogue/fuel_clerk/`)

- [ ] **Old Pascal** (bar, Saint-Philippe). Needs a jailed friend: be in the same organisation as a prisoner, ask Pascal.
  Lines: `ready`, `none_inside`, `sentence_short`, `officers`, `cooldown`, `big_job`, `not_member`, `not_free`, `off`,
  `running`, `unavailable`, `plan`. Try the refusals (not a member, no one inside, too few officers) and the accepted job.
- [ ] **Getaway driver** (`break_driver`: `get_in`, `not_you`). During a prison break, walk to the car as a crew member
  (`get_in`) and as someone who is not on the job (`not_you`).
- [ ] **Fuel attendant** (`crew_fuel_attendant`: `okay`, `hands_up`, `register`, `gone`). Start the crew till job at the
  Saint-Philippe fuel station with two players, armed.
- [ ] **Fuel station clerk** (core `fuel_clerk`). The greeting played in this run; also play `about_where`, `beg`, `bye`,
  `chat_news` and the rest of the folder.
- [ ] **Flight instructor** (`flight_instructor`: `brief`, `bye`, `fail`, `greet`, and two more). Book the lesson, take the
  trainer out, fail a gate on purpose to hear `fail`.
- [ ] **Helicopter dealer** (`heli_dealer`: `bye`, `greet`, `license`, `pitch`, and one more). Ask without the licence to
  hear `license`.
- [ ] **Marcel Roux, the harbour master** (`harbour_master`, 18 files: `greet`, `first_job`, `go`, `crates_*`,
  `contract_*`, `shipment.*`, `bye`). Talk at the dock; take the crate job, ask twice for the cooldown line.
- [ ] **Marcel at the south camp.** Decide which Marcel the plan means (finding A) and hear his greeting.
- [ ] **Pirate radio** (`pirate_radio_hint1` to `hint4`). Tune a powered gang radio to 43000 kHz within 2,500 m of the
  north outpost; hear each hint over the hours. Walk out past 2,500 m: it must go quiet.

### Sounds

- [ ] **Hideout beds**: bunker generator hum (radius 26 m), still barn kettle (20 m) and radio (24 m), farm compound
  dog (55 m). Each should be heard from the stated distance and fade with it; none should loop with a click.
- [ ] **Sirens**: the ambulance hi-lo (a medic on duty, driver seat, "Siren: on"; a second player should hear it arrive
  from a distance) and the police siren modes (Patrol, then Off Duty). `ambulance-siren-proof` and `police-siren-proof`
  drive both on a `--sound` session if the maintainer wants them without driving.
- [ ] **Jail and robbery alarms** (`Sounds/Alarm/Jail`, `Sounds/Alarm/Robbery`) are in the 0.3.0 list for the next round
  if a second pass is wanted; not in this card's list.

## How to rerun

```
tools\cli session up --mission island --profile full --sound --clients 1 --wait
node agent-box/session.mjs sound-check-proof
node agent-box/session.mjs npc-voice-proof
tools\cli session down
```

A clip per line needs a capture around each beat: `tools/film/audio.mjs` `startCapture({ pid, wav })` and an
`ffmpeg volumedetect` over each window, as `agent-box/proofs/atmosphere-proof.mjs` does.

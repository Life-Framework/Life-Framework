# Dialogue stage: a voiced NPC conversation

`tools\cli asset dialogue <npc>` turns one data file into a conversation the game can play:
recorded lines, the audio project, the dialogue config and the caption strings. What the scene
does and why: [`docs/architecture/npc-dialogue.md`](../architecture/npc-dialogue.md).

```
tools\cli asset dialogue <npc> --dry-run          what would be generated and what it costs; no network
tools\cli asset dialogue <npc>                    generate what changed, write everything
tools\cli asset dialogue <npc> --force <line>     a new take of one line (paid)
tools\cli asset dialogue <npc> --force all        a new take of every line (paid)
tools\cli asset dialogue status                   every NPC: voice, characters spent, stale lines
```

Run it in a worktree. Speech is generated here and committed. The game never calls ElevenLabs.

## What it does

| Step | Does |
|---|---|
| check | Refuses a dialogue that would strand the player or waste characters: a reply to a missing node, a node nothing reaches, more than four replies, a node whose every reply is conditional, markup in a spoken line, a line nobody says |
| generate | ElevenLabs text-to-speech, one request per changed line. Logs the account balance before and after |
| process | ffmpeg: trim silence, normalise to -20 LUFS, mono 44.1 kHz 16-bit wav |
| import | Writes `Sounds/Dialogue/<npc>/<npc>_<line>.wav` with its `.meta`, and `Dialogue_<npc>.acp` with one sound event per line. The next `test` or `session up` registers them |
| lip timing | Measures each wav's loudness every 50 ms and stores it as the line's mouth envelope |
| config | Writes `Configs/Dialogue/LF_Dialogue_<Name>.conf` |
| strings | Appends `LF-Dialogue_<Name>_<Line>` and `LF-Dialogue_<Name>_Say<Reply>` to the string table, or updates their English text. Then run `tools\cli regen-localization` |

## Cached and resumable

- A line is bought again only when its text, voice, model or voice settings change. The hash is
  kept in `tools/assets/dialogue/<npc>/elevenlabs.json`, which is committed, so a fresh worktree
  pays nothing for lines already in the addon.
- Raw downloads are kept in `tmp/assets/dialogue/<npc>/` by hash. A run that died after paying
  picks the download up again.
- The provenance file is saved after every line.
- `budget_chars` caps what one NPC may ever cost (at most 6,000). A run that would cross it stops
  before any call. When that happens the lines are too long; do not just raise the number.
- `tools\cli validate` fails when a `dialogue.json` and the committed files disagree
  (`dialogue-pipeline-selftest.mjs`). The fix it prints is to run the stage.

## A new NPC

1. **Write `tools/assets/dialogue/<npc>/dialogue.json`.** Copy the clerk's.

   ```json
   {
     "id": "baker", "name": "Baker", "speaker_key": "#LF-Shop_Baker_Name",
     "voice": { "id": "...", "name": "...", "public_owner_id": "...", "model": "eleven_multilingual_v2" },
     "budget_chars": 2000, "hear_range_m": 12, "start": "greet",
     "nodes": [
       { "id": "greet", "line": "greet", "options": [
         { "text": "buy", "next": "after", "action": "ShopOpen" },
         { "text": "bye", "next": "bye" } ] },
       { "id": "after", "options_from": "greet" },
       { "id": "bye", "line": "bye" }
     ],
     "lines": { "greet": { "text": "Good morning. Fresh bread today." }, "bye": { "text": "Good day." } },
     "replies": { "buy": "A loaf, please.", "bye": "Goodbye." }
   }
   ```

   - A node says its `line` (or nothing) and offers up to four `options`. A node with no options
     ends the talk after its line. `options_from` copies another node's options.
   - An option has a reply `text`, the `next` node, and optionally a `condition`, an `action` and
     a `param` handed to both.
   - A line with `for_key` is spoken whenever an action hands that string key back. This is how
     an existing feature's toast becomes speech without the feature knowing about dialogue.
   - Write for the ear: short sentences, no brackets, numbers as words. 1989 Everon: an official
     is formal, a shopkeeper is brisk, nobody says "okay".
2. **Pick a voice** (below) and run `--dry-run`, then the stage. Read the character count first.
3. **Hooks.** For each `condition` or `action` name, write `class LF_DialogueHook_<Name> :
   LF_DialogueHook` in the feature that owns the work (`Feature/Quests/LF_QuestDialogue.c` is the
   model). `Allows` answers a condition. `Run` does the work on the server and must check
   everything itself; it may add string keys to `spoken` for the NPC to say. Reuse the feature's
   existing server entry point, as `QuestConverse` reuses `RequestConverse`.
4. **Put `LF_DialogueComponent` on the NPC prefab** with `m_sDialogueId` set to the npc id (add the id and
   the generated conf to `Configs/Dialogue/LF_DialogueIndex.conf`; `m_sDialogue` with a path still works),
   and make the NPC's talk action call `LF_DialogueScene.Begin(npc)` on the client when
   `LF_DialogueComponent.ConfigOf(npc)` is not null (`LF_QuestAction.PerformAction` is the model;
   the action must be local-effect-only). Keep the old path as the fallback.
5. **Test.** A WORLD test like `LF_Test_DialogueClerk`: the config loads, every hook exists, the
   action does what the old interaction did. Red-proof it.
6. **Look and listen.** `session up --profile full --clients 2 --sound`, then drive it as
   `agent-box/proofs/dialogue-proof.mjs` does. `node agent-box/harness.mjs dialogue` prints the
   scene's state; `dialogue pick 0`, `dialogue skip`, `dialogue closeup 1`, `dialogue mouth 1` drive
   it. An agent cannot hear: list the wav paths in the PR for the maintainer.
7. **Classify.** The dialogue file, conf and sounds of a town NPC are pack content: add the rows
   to `docs/architecture/core-pack-inventory.md`. Credit the voice in `docs/credits.md`.

## Hooks a dialogue can name

A reply's `condition` or `action` is a class `LF_DialogueHook_<Name>`. The ones the core ships (a pack's
dialogue or patch can only name these; `validate` and the runtime refuse any other name):

| Name | File |
|---|---|
| `QuestConverse`, `QuestTurnedIn`, `QuestNotTurnedIn`, `QuestTurnedInOnly` (param `a,b,c`: `a` handed in, `b` and `c` not: an exclusive choice of endings, #3809) | `Feature/Quests/LF_QuestDialogue.c` |
| `IdCardMissing`, `IdCardReplace` | `Feature/Identity/LF_IdCardClerk.c` |
| `RobArmed`, `RobReady`, `RobBlocked`, `RobStart`, `RobRefused` | `Feature/Crime/LF_RobDialogue.c` |
| `Contract` (condition: standing gate passes; action: start the contract), `ContractLocked` (condition: gate does not pass yet) | `Feature/Reputation/LF_DialogueHook_Contract.c`, `LF_DialogueHook_ContractLocked.c` |

## Naming a dialogue by id

The NPC prefab's `LF_DialogueComponent` sets `m_sDialogueId` (`clerk`), not a file path. The core index
`Configs/Dialogue/LF_DialogueIndex.conf` maps each id to its `.conf`; a new NPC gets an entry there. A pack
overlay of the index (class `LF_DialogueIndexConfig`, listed in the mission header like any overlay) adds an
id, replaces the file an id points at, or removes it (`docs/config/override-model.md` "By id, text only,
and the offline check").

## Text-only lines

A line with no recording (`m_sEvent` empty and `m_fSeconds` 0) is a caption that holds for reading time and
plays nothing. A whole dialogue can be text only: `"text_only": true` in its `dialogue.json` (no `voice`, no
`budget_chars`) writes a conf with no events, no audio project and no wavs, and costs nothing. The core clerk is
one (`tools/assets/dialogue/clerk/`): neutral wording, no voice. A pack gives it its voice with a voiced patch
(below). A patch that adds a line without a `voice` is text only too.

## Patching a core dialogue from a pack

A pack that rewords the core clerk, adds a reply or drops a node does not copy the dialogue. Write
`tools/assets/dialogue/<id>/dialogue.json` with `"patches": "<core npc>"` and the pack as `addon`:

```json
{ "id": "clerk_everon", "name": "ClerkEveron", "patches": "clerk", "addon": "LF_Everon1989",
  "lines": { "greet": { "text": "Good day. This is the town clerk's desk. What can I do for you?" } },
  "nodes": [ { "id": "work", "op": "remove" } ],
  "replies": {} }
```

```
tools\cli asset dialogue clerk_everon --dry-run     check the patch against the core dialogue
tools\cli asset dialogue clerk_everon               write Configs/Dialogue/LF_Dialogue_ClerkEveron.conf, the strings, and (with a voice) the pack's recordings
```

- A line is a `patch` when the core has its id and an `add` when it does not (`"op": "remove"` removes). A
  node takes `"op"` the same way and a node with `options` replaces its reply list (a reply has no id).
- A pack made with `tools\cli pack new <Name>` is taken by `--addon LF_<Name>` (its `.gproj` is read; no list to edit). Its string table may still be the empty one `pack new` wrote.
- A node with `options` replaces the core node's list, so write every reply the node should keep, and give each a text in `replies` (a reply the patch does not list is refused). `"options_from"` may name a core node.
- Without a `voice` every patched line is text only: no ElevenLabs call, no budget, no wav. The core's
  recording (if it has one) keeps playing for the lines the patch does not touch; a reworded line shows its
  new caption over the old voice, so reword only where that reads right.
- **A pack that owns the voice** adds `"voice"` (as in "Voices") and `"budget_chars"` to the patch. Every line
  it keeps is then recorded into the pack: `addons/<pack>/Sounds/Dialogue/<id>/<id>_<line>.wav`, an audio
  project `Dialogue_<id>.acp` and the conf `Configs/Dialogue/LF_Dialogue_<Name>.conf`, which also sets
  `m_sSoundProject` and each line's event, length and mouth over the core's text-only dialogue. The provenance
  (hashes, characters spent) is `tools/assets/dialogue/<id>/elevenlabs.json`. Put the words the voice says in the
  patch's `text` (the pack's caption); the core keeps its neutral row. The core clerk's voice is the worked
  example: `clerk` is text only, `clerk_everon` records it in `LF_Everon1989`. Only a patch of a `text_only` core
  dialogue may voice it, so the core never ships recordings of a pack's voice.
- The tool refuses a patch of a line or node the core lacks, an add of one it has, a reply to an unknown
  node, a removed node a core node still leads to, a patch in the core addon, a budget with no voice and a
  voice with no budget. The captions go into the pack's string table.
- List the written `.conf` in the pack's mission header `m_aLF_ConfigOverlays`. `tools\cli validate`
  (`validate-dialogue-patch.mjs`) reads it against the core dialogue, and `dialogue-pipeline-selftest.mjs`
  checks the file still matches the json.
- The Everon pack's clerk is the worked example (`tools/assets/dialogue/clerk_everon/`).

## A pack's own full dialogue

A dialogue that patches no core one but belongs to a pack (the old man on the bench, #1962) is a normal
`dialogue.json` with `"addon": "LF_Everon1989"` and no `patches`. The stage writes its `.conf`, recordings
and audio project into that pack and its captions into the pack's `Language/*.st`; the core table is only read
for keys that already exist. Its `voice` may be Piper (`{"engine": "piper", "id": "en_US-ljspeech-high"}`, free,
ljspeech only). A pack conf that names a speaker and a start is read whole by `validate-dialogue-patch`.
It is reached by id only once the pack's index overlay lists it and the NPC prefab carries `LF_DialogueComponent`.

## Voices

- `GET /v1/voices` lists the account's voices; the premade ones are American and British.
- The voice library has accented English: `GET /v1/shared-voices?language=en&accent=czech` (also
  `french`, `search=slavic`). Put the voice's `voice_id` and `public_owner_id` in the spec and the
  stage adds it to the account on first use. A library voice has a notice period; lines already
  generated stay usable after it is withdrawn, new ones cannot be made.
- One voice per NPC. Say why you picked it in the spec's `voice.why`.
- `settings` are ElevenLabs voice settings. The clerk uses stability 0.55, similarity 0.75,
  style 0.15. Changing them regenerates every line.
- `settings` also takes `speed` (0.7 to 1.2): the old man on the bench reads at 0.85, the night-shift worker at 0.9.
  The four Everon speakers (clerk, café owner, old man, night-shift worker) each have their own library voice and
  settings (#1015); `voice.why` in each spec names the pick. A voice in `docs/credits.md` reads "Voice generated with ElevenLabs".

## A line with a Piper voice (free)

A line may carry its own `"voice": {"engine": "piper", "id": "en_US-ljspeech-high"}`. The stage then makes it with Piper
(MIT, offline, `tools\cli film-make --setup` installs it into `tools/film/.tts`): no key, no characters, no budget.
The same block as the dialogue's top-level `voice` gives every line Piper (the Everon clerk, #1959: one voice per character); a single-line voice is for a mixed dialogue, which sounds like two people, so avoid it for one NPC. Only licence-safe voices are accepted
(`tools/assets/pipeline/piper.mjs`: `en_US-ljspeech-high` and `-medium`, trained on public-domain LJ Speech); `lessac`, `libritts_r`
and any voice fine-tuned from them are refused (docs/credits.md "Voice-over"). Each line's provenance in `elevenlabs.json`
records `"engine": "piper"`. Credit the voice in `docs/credits.md`. The clerk's welcome (#1959) is the worked example.

## Key and cost

- The key is read at call time from `~/.life-framework/elevenlabs-key` (`LF_ELEVENLABS_KEY_FILE`
  overrides). It is never printed or put in an error; the selftest proves it.
- Every paid call is appended to `tmp/assets/dialogue/<npc>/chars.jsonl`, and each line's running
  total is in `elevenlabs.json` (`chars_total`).
- The clerk: 10 lines, 1,165 characters of text. The account is shared with the sound stage.

## What the stage does not do

- It does not judge the performance. Listen; `--force <line>` buys another take.
- It does not write hooks, put the component on the prefab, or write tests.
- It does not translate. Captions go through the string table; the voice is English.

## A voice effect: `voice.fx` (2026-11-30, #5288)

A voice that is not a clean studio take sets `"fx": "radio"` in `voice`. The stage then runs the effect in ffmpeg after the
trim and loudness step and bakes it into the wav: a narrow band, a crushed bit depth, hiss and sparse crackle under the voice,
1.2 s of static before the first word and 2.8 s after the last, so a looped line never goes quiet between plays. The effect is
part of the line's hash (a new `fx` re-makes the line; a line without one keeps its hash). The effects are `FX` in
`tools/assets/pipeline/dialogue.mjs`; an unknown name is refused before any character is bought. The pirate station
(`tools/assets/dialogue/pirate_radio/`) is the one user.

## A spoken source needs a line (2026-11-27)

`tools\cli validate` also runs `validate-npc-lines-voiced`. A hook that puts keys in `spoken` declares them above its class
(`// lf-spoken: #LF-Key #LF-Other`; `// lf-not-spoken: #LF-Key` for a system caption; a trailing `*` or `{param}` matches
a family). Every dialogue that names the hook as an `action`, every quest giver's description, hand-in and idle string, every
rumor row and every `LF_Dialogue.Announce` key needs a line with that `for_key`. A `for_key` line also carries a `key_pin`,
the hash of the string it paraphrases: when the string changes the check fails, so re-read the line, `--force <line>` it if
the words moved, then `node tools/validation/validate-npc-lines-voiced.mjs --update`. A line that follows a different string
than its key (the foremen follow the unlock rows) sets `"pin_key"`.

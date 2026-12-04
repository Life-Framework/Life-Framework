# Agent box

Portable setup for a GPU (or any) machine that should build, play, and inspect
Life Framework the way a player sees it. Clone the repo, run one script, and
the Workbench MCP servers plus a small player harness are available.
Player-equivalent actions are `LF_AgentHarness` under
`addons/LifeFramework/Scripts/Game/Feature/AgentHarness/`.

```powershell
powershell -ExecutionPolicy Bypass -File agent-box\setup.ps1
```

That clones the Enfusion MCP servers (`tools\cli mcp install`), checks they
boot, and writes Cursor MCP config:

- `.cursor/mcp.json` in this checkout
- `%USERPROFILE%\.cursor\mcp.json` (existing servers are kept)

Restart the agent session after setup. MCP servers load at session start.

`.cursor/mcp.json` contains absolute paths for this machine. `.cursor/.gitignore`
keeps that file untracked. Do not commit it.

## Fresh machine

1. Install Git, Node 18+, and the Reforger game, tools, and dedicated server.
2. Clone and `git config core.hooksPath .githooks`.
3. Run `agent-box\setup.ps1`.
4. Open `addons/LifeFramework/LifeFramework.gproj`, build, and play DebugWorld
   once so the harness script is compiled into the running session.

`node agent-box/harness.mjs selftest` checks the command formatter and the
report judges with no game running. `node agent-box/harness.mjs status` prints
which installs resolved.

## T3 project

Register the clone as a project titled **Life Framework**. The saved scripts
are in `agent-box/t3-project.json`: toolchain status, agent-box setup, harness
selftest (on new worktrees), DebugWorld layers, play, validate, and harness
status. New threads should use a worktree so the script pillar can run. The
main checkout stays the world editor.

## Three pillars

| Pillar | What it proves | Command |
| --- | --- | --- |
| Script | Logic behaves across states | `node agent-box/harness.mjs pillar script --run` (worktree only) |
| 3D world | Placement, interaction, and the shot match | `node agent-box/harness.mjs shot world <EntityName>` |
| UI | Menus look right after real navigation | `node agent-box/harness.mjs shot ui <name>` |

Script runs are the existing `[LFTEST]` suite. They refuse the main checkout
because that copy is the world editor. Create a worktree with
`node tools/cli.mjs wt new <feature>` first.

World and UI shots need a rendering play session. A headless dedicated server
has no pixels.

```powershell
node agent-box/harness.mjs play
node agent-box/harness.mjs layers
node agent-box/harness.mjs layer Shop_GeneralStore_Debug
node agent-box/harness.mjs shot ui debug_menu
node agent-box/harness.mjs shot world Town_ATM_Bank
```

`tools\cli shots area <name | x,z>` is the one-call area rig for the polish pass: golden-hour clean
shots from a fixed angle set, a `contact.jpg` sized for agents, `index.json`, and numeric placement
checks (floating, sunk, clipping, tilt, reach). `shots crop` zooms; see `docs/agent-area-polish.md`.
`tools\cli audit placement` (`agent-box/place-audit.mjs`) runs those checks, plus overhangs, overlaps, doors,
roads and scale, on every layer entity of the town at once, on the test server with no session: a ranked
list in about 10 s (`docs/placement-audit.md`).
`tools\cli look <area | x,z | all>` (`tools/visual/look.mjs`) takes area pictures from a hidden Workbench with no
session, about 25 s an area; `docs/visual-testing.md` says which of the three to use when.

`launch` starts Workbench on this checkout's project with DebugWorld open
(`wb_launch`; a no-op when a Workbench already answers on the bridge port). It
is the one place the harness launches Workbench.

`play` stops play mode if it is up, opens `Worlds/DebugWorld/DebugWorld.ent`,
then enters play mode. It passes this machine's toolchain paths so the
Workbench bridge compiles into the open mod. It reads the mode, stops only
when play is already up, opens DebugWorld, reads the mode again, and then
plays, all in one bridge process: a fresh bridge process starts in an unknown
mode and refuses `wb_play` until `wb_state` has run in that same process.

`layers` reads `Worlds/DebugWorld/DebugWorld_Layers` and lists named entities
that carry an `*Action` inline or on their addon prefab (one parent hop).
Vanilla actions such as `SCR_DoorUserAction` stay invisible to that catalog;
`stand` still finds those entities by name. `layer <EntityName>` stands beside
that entity, waits until `look` shows that action (the same list the F key
would offer), performs it, and screenshots the UI. `shot world <EntityName>`
uses the entity coordinates when you omit x y z. `layer <EntityName> [ActionClass] [side]` and a flow's `stand <EntityName> [side]` take the `stand` side (`e` default, `w`, `n`, `s`, whole metres like `w2`); with no side `layer` tries `e`, `w`, `n`, `s` until the action shows. A counter clerk's prompt is customer side only, so the east default is the clerk's back when the clerk faces west (the playtest town registry clerk, #4677). The same goes for a clerk behind a desk: at the default 1 m every side (`e`, `w`, `n`, `s`) falls back to the one clear spot, which is behind the arrival town hall clerk (`Fit_saint_philippe_arrival_town_hall_clerk`, faces north, the spot 1 m in front is blocked: the log says `stand spot beside ... was taken or blocked`), so `LF_QuestAction` answers `cannot_show` from all four (#4766: it looked like a regression and is not one; since #4180 a clerk or teller is stood in front of before any other side). Give a distance, `stand <Clerk> n2` (2 m, on the customer side; `e2`, `w2` and `s2` land on the same spot), and the Talk row and the licence desk's driving row show. A step-by-step `use LF_QuestAction <Clerk>` after `stand <Clerk> e2` is what `flow arrival-island` does. `shot ui debug_menu` opens the
debug menu first.

`node agent-box/harness.mjs kit` enters play (or reuses a session that is
already up) and photographs the UI kit sample: the full sheet, a rewritten
balance, a status row with the action hidden, keep and take, and focus on the
field. Nothing in the world opens that screen. The flow is
`agent-box/flows/ui-kit.txt`.

## Named flows

Named flows are the short version of a pillar. Each file in `agent-box/flows/`
is the sequence a player would take (also the `player_flow` MCP tool):

```powershell
node agent-box/harness.mjs flow ui-intake
node agent-box/harness.mjs flow ui-debug-menu
node agent-box/harness.mjs flow ui-debug-menu-nav
node agent-box/harness.mjs flow ui-shop
node agent-box/harness.mjs kit
node agent-box/harness.mjs flow world-atm
node agent-box/harness.mjs flow chain-apple
node agent-box/harness.mjs chains
node agent-box/harness.mjs chains --run
```

Steps: `stand`, `look`, `ui`, `ui text`, `wait-text <text>`, `click`, `type`,
`press F|WheelUp|WheelDown|F10`, `use`, `input`, `open`, `layer`, `shot ui`
(also `ui-shot <name>`), `shot world`, and `wait <ms>`. A shot line
prints `image: <absolute png>` when the capture file is on disk. If the engine
wrote a BMP and the `.png` sibling is missing, the harness converts it.

## Same actions a player gets

### One checkout per command channel

Every Workbench and every game client on the default profile reads the same
`Documents/My Games/.../profile/agent-box/command.txt`, so two worktrees
driving play sessions at once would move each other's character. The first
command from a checkout takes the machine-wide `agent-box-play` lock
(`tmp/wt/locks/` in the main checkout) and hands it to the Workbench or game
process whose command line names that checkout's `addons`. Another
checkout's command then returns `error play_owned_by_other_checkout <root>`.
The lock frees itself when that process exits. A Workbench opened from the
launcher has no project on its command line and runs unclaimed. Clients with
their own `-profile` (the multi-client session) have their own channel.

Session clients once shared one session dir on the machine, so a command from
one worktree reached another worktree's client 1 (a click and a registration)
when a new session started between two runs, and each `up` overwrote the other
checkout's `session.json`, client profiles, and save. Each checkout now has its
own dir (`%LOCALAPPDATA%\LifeFramework\session\<checkout folder>`), `up`
refuses while another checkout's session is live, and the channel is
session-scoped:

- Every `session.mjs up` records a fresh id and the starting checkout in
  `session.json` and launches its clients with `-lfSession <id>`.
- `--client <n>` (and `setBoxes`) addresses each command as
  `<cmd id> s:<session id> <verb> ...`. Before writing, `sendCommand` reads
  `session.json` and refuses with `error session_owned_by_other_checkout
  <root>` when the live session was started from another checkout, or
  `error no_live_session` when none is running.
- A command with no `--client`, run while this checkout has a live session, goes to **client 1** of it; a session with
  more than one client prints `harness: this session has N clients and no --client was given; using client 1` on stderr
  (`defaultClientArgs`, `LF_HARNESS_NO_DEFAULT_CLIENT=1` turns it off). It used to write the default profile's command file,
  which no session client reads: `flow` waited out every step for 10 minutes with no output, and the session, which saw no
  command, was closed by the pool as idle. A `flow` whose first step gets no answer from any session stops there with one
  line instead of running on.
- A client runs only commands addressed to its own id
  (`LF_AgentCommand.SessionAccepts`); anything else answers
  `error wrong_session` and logs `[LFDebug:AgentHarness] refused command ...`.
  Workbench and default-profile clients have no id and refuse addressed
  commands.
- `session.mjs down` and `restart` refuse a live session another checkout
  started (`--force` overrides). `restart` keeps the id.

LOGIC test `agent-harness/session-scope`; `session.mjs selftest` and
`harness.mjs selftest` cover the address and the refusal.


The play session polls `$profile:agent-box/command.txt` (Workbench profile and
the game profile). Hooks:

- `press F` calls `SCR_InteractionHandlerComponent.ActionPerform`, the same
  listener the interact key uses. `press WheelUp` and `press WheelDown` call
  `ActionScroll`, which moves the highlighted entry. `press F10` opens the
  debug menu.
- `look` lists `ScriptedUserAction`s within 4m whose `CanBeShownScript` is
  true. That is the list the interact key would offer.
- `ui` lists the visible widgets `click` accepts: the registration form button
  (`SCR_ButtonTextComponent`), debug menu buttons, buttons whose name ends in
  `Button` under a Life Framework handler, and every button of an open UI kit
  sheet whatever its name (they carry `LF_UIButtonRelay`: ATM keys, the price
  list's `Item0Row_Action`, `IdClose`, the sign card's `Close`, the garage's
  `Buy`).
- `ui text` (`harness.mjs ui text`, MCP `player_ui` with `text: true`) reads
  the screen: each clickable with its label, and on a UI kit sheet each field
  with what is typed and each printed line, as `kind:name=text` joined by
  ` | ` (`line:Balance=BALANCE ....... $1,200 | field:RegAge=30 |
  button:DepositButton=DEPOSIT`). The name is the part name the screen gave
  it, the same name `type` and `click` take. `#keys` are translated.
- `dialogue-wait <line|choosing|waiting|closed> [node]` polls `dialogue` until the conversation scene is in
  that phase (on that node), then waits out the 350 ms input guard; times out with `dialogue_not_<phase>`.
  `dialogue <verb> [value]` sends a scene verb (`dialogue pick 0`).
- `wait-text <text> [--timeout ms]` polls `ui text` until a label, field, or
  line contains the text (case-insensitive) or a widget has that name. Use it
  after `use` opens a screen and after a button the server answers
  (`wait-text DEPOSITED`). Times out with `text_not_found <text>`.
- `ui-shot <name>` is `shot ui <name>`: the client's screen with the UI on it.
  Only a game client captures the UI; Workbench play writes the 3D view only.
- `click <WidgetName> [index]` fires that button. Text buttons call
  `m_OnClicked`, the invoker the menu inserted. Other buttons call `OnClick`
  on the menu handler, the same call the engine makes for a mouse click.
  `index` picks a later visible widget when several share a name (`BuyButton`).
- `type <FieldName> <Text>` writes one plain token (letters, digits, `_`) into
  the edit box of a visible field, such as the registration form's
  `RegFirstName`, `RegLastName`, `RegAge`. `click SignButton` then signs it.
- `use` finds a `ScriptedUserAction`, checks `CanBeShownScript` and
  `CanBePerformedScript`, then calls `PerformAction`. Named confirm, same
  checks, no dependence on which row is highlighted. An action with
  `HasLocalEffectOnlyScript` (ATM terminal, shop price list, sign Read) runs
  on the client, the way the F key runs it; other actions run on the server.
- `click` also takes a UI kit list row's `<row>_Action` button (the price
  list's `Item0Row_Action`).
- `stand <EntityName>` asks the server to move the local character beside
  that entity so a 3m action radius can succeed, 1.2 m along +X and turned to
  face it, so `press F` aims at the entity. A side token with a trailing 2 (`n2`) stands 2 m
  out instead, to prove an action with a longer reach. It does not inject movement keys.
  A sign (an `LF_SignComponent`) is stood in front of: 1.4 m along its own face, on the ground, turned to look at it
  whichever way it faces (until 2026-12-02 the turn was the side's compass yaw, so a plate not facing a compass point
  read `aim none` on all four sides, #6380).
  The spot is snapped to the floor and checked clear of other characters and props;
  when the side is taken (a second player at the same target) or blocked, `stand` steps
  around the target, then out in wider rings, and logs `stand spot beside ... using ...`.
- `stand` and `use` as a JSON spec take `entityName` (`side`, `className`) or the generic `words` array
  (`{ verb: "stand", words: [<entity>, <side>] }`, `{ verb: "use", words: [<class>, <entity>] }`); a spec with no name is
  refused before it is sent. Until 2026-12-01 a `words` spec went out as `stand undefined` and read as `entity_not_found`
  / `action_not_found`, which the regressions replay took for a desk the harness could not reach. Layer entities of the
  island (`Fit_saint_philippe_clinic_lf_medic_duty_desk`, `Fit_saint_philippe_anniversary_memorial_target`,
  `Fit_saint_philippe_church_Place`) resolve by their layer name. `session.mjs medic-island-proof` clocks a newcomer with
  no ID card in at the clinic desk (#5065).
- `Resident_<id>` as the entity name of `stand` and `use` addresses a spawned resident by their `LF_ResidentDef` id (`stand Resident_night_shift`, `use LF_DialogueTalkAction Resident_night_shift`): spawned residents have no layer name, and a bare `use` reaches the nearest one. Server side (`LF_ResidentHarness`); a client-local action such as the talk takes the nearest host of the action on the client (a client knows no resident ids), so `stand` beside the resident first; `entity_not_found` / `action_not_found` while the resident is not live (not due, or no player near their spot), so a proof retries after a wait.
- `input` sets one allowlisted menu action (`MenuUp`, `MenuDown`, `MenuLeft`,
  `MenuRight`, `MenuSelect`, `MenuBack`, `LF_OpenDebugMenu`, and the digit keys
  `LF_Keypad0`..`LF_Keypad9`) for 300 ms and at least three client frames, so a slow frame
  cannot swallow it. Movement actions are refused.
  **View pitch:** `input CharacterTurnUp <deg>` turns the view by that much (relative);
  `input CharacterPitch <deg>` sets it (absolute, clamped to ±85). Use the absolute one for a
  sweep: a relative turn sent while the client stalls can be lost, and every later step then
  lands that far off. On #4803 the suspect stared at the floor and `aim` read `none` for minutes.
  **A held tool is in the lower edge of the first-person view, not at the horizon** (#4832): after
  `hold weapon`, `capture ui` at pitch 0 or up shows no hands and no tool, which read as "the tool
  does not render". The vanilla pickaxe shows at `CharacterPitch -40` (lower right); the vanilla axe
  and every tier axe sit lower and show only near `CharacterPitch -75`, the handle rising from the
  bottom edge. Sweep `0,-40,-75` for a held-tool picture. `hold weapon` draws the FIRST slotted
  weapon and `itemdrop` cannot empty that slot, so one tool per `session up`.
  **Camera:** `input SwitchCameraType` is accepted but did not switch to third person (the axe card, 2026-11-27: the
  capture stayed first person). A shot that needs the character's body in view comes from `look`, not from a session;
  the held tool itself is in the first-person view when the pitch is down (above).
  **Talking to an NPC:** drive a dialogue the way a player does. Start the talk, then
  `dialogue-wait choosing <node>` (the line plays first; a Select while it plays only skips it),
  then `input MenuDown` / `MenuUp` to move the focus and `input MenuSelect` to answer, or
  `input LF_Keypad1` for reply 1 (`LF_Keypad0` is Goodbye). The scene ignores a fresh press for 350 ms
  after each change, which `dialogue-wait` waits out. `dialogue pick <row>` and `dialogue bye` stay as
  the fallback. `dialogue-choose <node> <digit> <next>` is the whole answer step: it waits for the reply list on `<node>`, presses `LF_Keypad<digit>` (never 0), falls back to `dialogue pick <digit - 1>` after two dropped presses, and fails unless the scene reads `<next>` (or `closed`) afterwards (#4953). The flows `arrival-chain` and `playtest-030-first-two-hours` do this. **A dropped digit is not the game:** on 2026-11-25 `session.mjs dialogue-keys-proof` pressed `LF_Keypad1` once (no retry) at 0, 250 and 500 ms after the reply list showed, on a one-client and a two-client full-profile island session (the second a fresh account): 166 of 166 landed. The scene reads the key every frame (`LF_DialogueScene.Tick`, context activated each frame, act on the key going down), so a 3-frame hold cannot be missed; the only built-in drop is a press inside the 350 ms guard after a line or the reply list appears, which `dialogue-wait` already waits out. A stalled client is what loses a key, hence the retry and the `dialogue pick` fallback; keep both.
- `shoot <playerId>` (dev gate) deals one lethal KINETIC hit from the local character to that
  player through `HandleDamage`, the path a bullet takes, so the safe zone and the murder hook
  see it. Replies `shot player=N refused=R alive=A downed=D` (a lethal hit downs a player, #255).
- `reload [config|dialogue|config,dialogue]` (dev gate; no name means both) asks the server to read the owner `config.json`
  and the dev caption file `$profile:LifeFramework/dev/dialogue.json` again and stream them (#970). Replies at once with
  `reload asked: <what>`; the server's log has `[LFDebug:Config] reload ...`. `dialogue caption <#key>` (client) reports
  `caption=<text> overrides=N`: what this client shows for the key; `dialogue shown` reports the last caption the scene put on screen. Proof: `session.mjs live-reload-proof`. `session.mjs config-harness-proof` (`up --clients 1`) is the config harness's client stage (#300): each fixture in `tools/test/config-fixtures` with a `client` block is served as the owner config and client 1 reads a shop price or whether an action is offered (`docs/config/owner-config.md`)
  (`up --clients 1`); `docs/worktrees.md` "Live reload".
- `peers` (read-only, runs on the client) lists every player body this client has streamed in as
  `player=N downed=D life=ALIVE|INCAPACITATED|DEAD`: the replicated downed flag and the vanilla
  life state as THIS client sees them, so a late joiner's view of a downed player is readable.
  `state` also reports the own `downed=` and `life=`. Both end with `cuffed=0|1`, the replicated
  handcuffs flag (#664).
- `hold <name>` (runs on the client) takes a carried gadget whose prefab name contains `<name>`
  into the left hand, as a quick-slot key does; a prefab whose file name is exactly `<name>` wins
  over one that only contains it. Replies `held <name>` or `not_carried`. `hold weapon` draws the first slotted weapon, so after a second weapon-slot tool is given with `itemgive` it re-draws the first one (the reply names the prefab it drew: check it; `itemdrop` cannot clear a weapon-slot item, so use a fresh `session down` + `up` per tool); `hold none` puts the weapon in hand away (vanilla `SelectWeapon(null)`), replying `holstered`. Right after a swing, a reload or an interaction the hands are busy and the draw is refused (`drew <prefab> false`): the sender (`sendCommand`, so every proof) then holsters, waits 0.9 s and draws again, up to 4 tries (#4867).
- `send checkpoint <hour>` (harness build, #4825) applies `agent-box/checkpoints/hour-<hour>.json`. Every `session up` (and `restart`) mirrors the whole folder to the server's `$profile:LifeFramework/checkpoints/` (the test runner does the same, #4845), so it works in any session with no `--seed`; the reply is only `asked for...`, the verdict is `[LFDebug:Checkpoint] checkpoint applied to <uid>: cash C, bank B, 0 part(s) failed` in the server log. A character must exist first (`arrive`), or the server logs `character NULL`.
- `state` answering `no_session` is a timeout, not a missing session: the client's main thread freezes 25-30 s when the last carried cash leaves the character (an ATM deposit-all, `checkpoint 0`), and nothing is read from the command file meanwhile. `state` only reads, so `sendCommand` asks again up to 4 times (about 40 s) before reporting it; any other verb sent during the freeze still times out as `no_session` (#4867).
- `invstore list|put <part>|take <part>|pickup <part>|aim <part>|act <part> <ActionClass>|split <part>|open|close` (client; `LF_InvStoreHarness.c`, playtest 2026-11-27 round 5): the inventory-screen moves a playtest needs, through the same inventory manager calls the screen makes, so the server's access checks decide. `list` names the nearest world storage within 4 m and its items; `put`/`take` move the first item whose prefab path contains `<part>` into or out of it; `pickup` performs the vanilla pick-up on the nearest loose matching item (a dropped house key); `aim` starts "Place where I aim" on a loose placeable (finish with `spikeaim state|turn|place`); `act` starts a carried item's action by class (`act GangRadio LF_GangRadioTuneAction`). Send as `{ verb: "invstore", words: [...] }`. `open` and `close` open and close the inventory screen the way Tab does (a 300 ms harness key can read as the quick-slot hold); `split <part>` opens the split-quantity dialog on the first carried stack of two or more matching <part> (#6305).
- `wear <part>` / `wear list` (client; `LF_WearHarness.c`, #5211): put on the first carried clothing item whose prefab path contains `<part>` (case-insensitive) through `SCR_InventoryStorageManagerComponent.EquipCloth`, the call the Equip button makes, so the server's checks decide; what sat in that slot goes into the pack. Replies `ok wear <file> area=<slot> replaced=<file|none>` (or `already_worn`); `wear list` answers `ok worn n=<count> [<file>,...]` from the loadout slots. Send as `{ verb: "wear", words: ["LF_HeistMask"] }`.
- `revive <playerId>` (server, harness gate; `LF_ReviveHarness.c`, #5211): stands a downed player up the way a medic's revive does (`LF_Downed.Clear`: the flag, the bleed-out clock and the unconsciousness go, the sliver of health stays) with no medic, bill or first-aid item. `error not_downed` when the player stands. `resetplayer` leaves the downed state alone; this is the way back up after `hurt`. Send as `{ verb: "revive", words: ["<playerId>"] }`.
- `bodycheck` / `bodycheck fix camera|stand|leave` (client; `LF_BodyCheckHarness.c`, proof-preconditions-2): what a proof's start-of-run check reads on this client's own character that the server's `state` cannot: `camera=<class> stance=<STAND|CROUCH|PRONE> seat=<0|1> weight=<kg> maxload=<kg>`. `fix camera` hands the view back to the player camera (a dialogue, film or clean-shot `SCR_ManualCamera` left on), `fix stand` stands a living body up, `fix leave` gets out of a vehicle. Dev tooling; `agent-box/proofs/_preconditions.mjs` `ensureBody` / `requireBodies` use it with `state` and `resetplayer` (see "Proof preconditions" in `docs/playtest/proof-health-2026-11-27.md`).
- `itemon <{GUID}path>` / `itemoff <{GUID}path>` (server, dev gate) switch the item's use state (`LF_AssetAnimComponent.SetActive`: the
  handcuffs' strands swing open), looking in the inventory first, then for one lying within 3 m.
- `itemgive <{GUID}path>` and `itemdrop <{GUID}path>` (server, dev gate) put one item of a prefab in
  the character's inventory, or drop the carried one the way the inventory screen does (it rests by
  its RestingUP; the reply has its position and angles). It cannot drop an item that sits in a weapon slot (an axe,
  a pickaxe, a rifle): that stays slotted and `hold weapon` draws it again. `heldxf` (client) reports where the held
  gadget sits in the character's frame: its origin and axes, and the `LeftHandProp` bone's, which is
  how the hand poses in `tools/assets/pipeline/states.mjs` were measured. Proof:
  `session.mjs asset-states-proof <{GUID}path>[,...] [hand,ground,inventory,use] [out dir]` (one
  picture per state; `tools\cli asset states <slug> --shots` runs it on a fresh session,
  `docs/asset-pipeline/states.md`).
- `prisonbreak escape|end` (harness build, #5315 follow-up; `{ verb: "prisonbreak", words: ["escape"] }`) forces the prison break event into its escape phase (a test config with the break on and no police count, a 300 s window, a marker extraction point 30 m from the caller when none is placed) or ends it and takes the marker away. The island jail's two charges are refused outside that phase (`#LF-JailBreak_NotNow`), so `island-jail-breach-proof` forces it; the real start is the contact NPC's "Start the job". Server log: `[LFDebug:AgentHarness] prisonbreak forced into the escape phase`. `prisonbreak reset` (#5747) clears what a jail proof leaves behind, for the caller's body: ends the break and the island cooldown, the jail doors' cooldown, locks an open door, lifts the break bar and the escaped status and ends a running sentence like a paid bail (the prison outfit goes, the property bag comes back). `prison-break-proof` and `island-jail-breach-proof` run it on both clients at the start and the end (`resetJailState` in `session.mjs`), so they pass in either order in one session.
- `seen [radius]` (read-only, runs on the client) reports what THIS client's copy of the world says: replicated account state (`me=faction/duty/wanted`), carried `cash`, own `downed`/`life`/`bleed`, nearby vehicles (`eng`, `lock`, `ign`, `stolen`, nearest first), doors (`locked`), breach targets (`breach=<id>:open=O:yaw=Y`, the yaw the swing child stands at on this client), town NPCs with their worn clothing (`npc=...:wear=A+B`), loose money `bags`, the chop yard `chop` percent, the last `toast` and radio `dispatches`, and (late-joiner sweep, 2026-11-27) each vehicle's shown `plate`, every door's `doors=` state, and the nearest `housesign`, `house`, `siteflag` and `hideout` (`peers` adds `worn=`, the handcuffs model this client draws). Unlike `state` (the server's word) a missed `BumpMe` or RPC shows here. Proofs call `clientSees(on, wait, n, judge)` from `session.mjs` to poll it until the replicated value lands (`clientSeesPeer` does the same for `peers`). #522 added client reads to `carry`, `cash-van`, `lockpick`, `hotwire`, `downed`, `medic` and `chop` proofs.
- `framegap` (client) answers `ok max=<ms>`: the longest wall time between two harness polls (400 ms of game time apart) since the last `framegap`, then starts over. Call it before a step and after it: under 1000 ms, no frame hung. Every gap of 1 s or more is also logged as `[LFDebug:Perf] client frame gap <ms> ms` (#4824).
- `perf <seconds> [label]` (runs on the client) samples this client's frame time once a frame for the window and returns `frames`, `meanMs`, `p50Ms`, `p95Ms`, `p99Ms`, `maxMs`, `fps` and `memKB=start->end (delta)` (`System.MemoryAllocationKB`). Compare a window with the thing in view against one without it. A session's `-maxFPS` cap (30 full, 15 lowspec) hides any frame faster than the cap, so measure on `session up --profile full --levers uncapped`. `session.mjs board-perf` is the poster-board measurement (`docs/architecture/visual-boards-budget.md`).
- `guide open [page]|close|state|autoopen on|off` (welcome guide, `send guide ...`): a session client (`session up`, `-lfSession`) never gets the welcome sheet by itself, so `shot world` and `shot ui` pictures are clean from the first spawn; the guide stays pending for the character and `guide open` or F3 still show it (#4645). `guide autoopen on` (before `arrive`) turns the auto open back on for a proof of the guide itself (`welcome-guide-proof`). A real player's client is unchanged. Pull a picture to a PNG before `session down`: it clears the capture folder.
- `perfstress count <x> <y> <z> <r>` or `perfstress count <EntityName> <r>` (client) counts entities, static ones, lights, lights on, shadow casters, physics bodies (dynamic), replicated and per-frame entities in a sphere; `perfstress at <x> <y> <z> <p|s>`, `perfstress spawn <lights> <shadows> <props>` and `perfstress clear` build a local stress room; `perfstress server <props>` puts props on the server only. `session.mjs perf-stress everon|playtest [--paired] [--shop <EntityName>] [phases]` runs the building measurement on `--levers uncapped,slog,suncapped` (`slog` adds the server's `-logStats 2000`, `suncapped` lifts its frame cap; `uncapped` also turns Vsync off) (`docs/architecture/performance.md` "Buildings and places").
- `session.mjs clutter-scan [x z r] [--minutes N]` (any mission, `--clients 1` or more): client 1 runs the `clutterscan` verb (`LF_ClutterScanVerb.c`, the island audit's `ClutterLines`) now and every 5 min, and prints each cone, pallet, crate, sack or bin standing on a road in the open that is not road furniture; exit 1 when one is found. It is the runtime half of the `road-clutter` audit rule: what a player sees after the spawners have run.
- Proof verbs are one module each, `agent-box/proofs/<verb>.mjs`, default-exporting `{ name, usage, run(ctx), film? }` (`ctx.args` is the rest of the command line). `session.mjs` discovers the folder and prints them under `--help`, so a new proof adds a file and touches no shared list (`validate-registries`).
- `session.mjs mp-robbery-proof` (`roster 2`, then `up --clients 2`; it joins client 3 itself): the replicated robbery and medic features on a dedicated server, read on every client. The held fuel robbery panel shows only on the robber, the fuel alarm is heard and stops on both clients, the vault door swings open on both and for a joiner after the breach, the practice patient is downed, revived and reset alike on all three, four role NPCs wear the same clothing everywhere, and a police repair shuts the door on all three. Prints a pass/fail table.
- `session.mjs moonshine-proof` (3 clients, `roster 3` before up): clients 1 and 2 mash and distil the moonshine chain at `Moonshine_Site`; client 3 clocks in, waits at the hideout door (no smell), then walks to the barrels and gets the `#LF-Chain_Smell_Officer` cue; the workers' own smell raises one dispatch lead that radios the officer. Shots: the still smoking and the workers. Verb `moonshine` hands one mash of goods.
- `session.mjs resident-anchor-sweep [--file <layer-substring>[,..]] [--list]` (`up --mission island --profile lowspec`, #6078): stands the client beside every `LF_ResidentAnchorComponent` of the island layers and prints one `SWEEP ok|BAD` line each: the anchor height, the terrain under it (`probe ground`) and the solid the spawner's floor snap finds (`probe trace`, 0.5 m over the anchor down 2 m). An anchor passes within 0.25 m of either; a SUMMARY line counts the BAD ones (exit 1). 52 anchors take about 2.5 minutes. `--list` prints the anchors and needs no game.
- `session.mjs clinic-bed-proof` (`up --mission island --clients 2 --profile full`, #5153): client 2 downs client 1 beside the Saint-Philippe clinic bed, clocks in, and puts them in it; the patient's height over the medic's feet is read several times in the 3 s they lie (the highest reading counts, at least 0.3 m: on the mattress; the medic's copy of the patient trails the server by up to 0.5 s, #5473) and after the step-down (on the floor, or a `no room` warning). Pictures `clinic_bed_before` and `clinic_bed_stepped_down` (free camera, 1-1.7 m off) and `clinic_bed_patient_view` in `el-captures`; selftest `tools/validation/clinic-bed-proof-selftest.mjs`; the proof stands at the bed again before each action, so the proof stands at the bed again before each action.
- **Proofs added 2026-11-27 (evening)**, all island sessions (`up --mission island`), each prints PASS or FAIL per step:
  - `crime-playtest-proof [--name <prefix>]` (`--clients 2 --profile full --hold 20`): the whole crime and police loop as two players (fuel-till rob, call, hands up, cuff, search, escort, booking, bail, clock-out pay), reading BOTH clients (`state`, `peers`, `seen`) and a picture on each at every step (`docs/playtest/agent-playtest-crime-2026-11-27.md`).
  - `turf-war [--selftest]` (`up --mission island --clients 2 --profile full`, #5935): a lapsed war forfeits the loser's newest pole (the declaration goes through the real war desk with the pack's fee, the 900 s answer window is moved by `turfwar lapse`; radio `raised` and `lost` lines), the crew holds three villages (`turfwar hold <pole> <gang> [seconds]` keeps the other holders, unlike `turfdemo`), and the street tax from three cartons at Chotain's pub covers a day of the still barn's rent (`turfwar rentday` runs the real rent sweep one day on). Verb `turfwar state|hold|prep|declare|lapse|fund|rentday` (`LF_TurfWarHarness.c`, harness gate). Every verdict is a server log line; pictures `turf_war_*_held_by_*` read "Turf: held by <gang>" at four poles. Sibling of `turf-pole` (one pole, restart, take-down). Needs a fresh session: the barn lease and the pub's daily carton cap outlive one run.
  - `downed-call` (`--clients 2 --profile full`, #5152): client 2 is downed through `shoot`; the server must place a medic call (`LF_DownedCalls`), pin it to the medic board and raise its map mark; client 1 (clocked in) reads the pager toast in `seen`; a revive closes the call.
  - `downed-flow-proof` (`--clients 2 --profile full --hold 20`, #5154/#5155): `aim` (the in-game menu, in menu order) offers Revive first and selected with the medic looking straight down at the body in the open (`look` is declaration order, capped at 12 hits: never read it for menu order), client 2's `seen downedhud=` shows the wait then the ready line, and after `down` the three console logs carry no `GetCharacterControlType` exception (it prints their directory; grep them).
  - `clinic-bed-proof` (above) and `lot-sheet-proof` (`lotsheet` verb, below) are `--profile full` because they take pictures.
  - `map-search-proof [--words hostel,clerk,market]` (`--profile lowspec`, one client): types each word into the map's "Find a place" blank through `maplegend search <word>`, which now answers `results=N names=A|B|C` (the rows the list shows); exit 1 when a word finds nothing. `maplegend open|close|search|toggle|status|icons|hover|solo` are client verbs (`LF_MapLegendUI`, `docs/features/map.md`).
  - `jip-sweep-proof` (`--clients 2 --profile lowspec`; it joins client 3 late; `--selftest` runs the token parsers with no game): client 1 buys a car and a house and opens a door, client 2 cuffs client 1, the clock goes to night; client 3 joins late and must read what client 1 reads. The read-backs are the `seen` tokens `plate=`, `doors=`, `housesign`, `house`, `siteflag`, `hideout`, and `peers` `worn=` (see `seen` above; `docs/testing/jip-sweep-2026-11-27.md`). `clientSees` and `clientSeesPeer` in `session.mjs` poll them.
  - **`session down` deletes each client's screenshot folders** (each client's `el-captures`; the session's logs go with them). Copy the pictures out first: `node agent-box/session.mjs pull <dir>` (client `el-captures`, `console.log`, the server log, and `proof-captures/`: pictures a proof parked before a `session restart` clears the capture folders; `prison-term --shots` does this), or `--profile full` shots to `tools\cli evidence` before you `down`. A picture you needed after `down` means rerunning the session.
- `session.mjs bed-proof` (2 clients): the medic loads a downed client into the hospital ambulance, the bleed-out stays paused, the medic puts them in `Hospital_Bed_2`, the patient wakes with the reduced bill.
- `truckcheck <gate>[,<gate>...]` (dev gate, harness build) drives the sending player's lent truck-check truck through the named gates (0 to 3) in the order given, 3 m every 200 ms from where it stands (`LF_TruckCheckHarness`); replies `truckcheck points=<n> metres=<m>` at once and the gates answer in the server log. `truckcheck 0,1` then `truckcheck 0` is a gate out of order. Send it as `{ verb: "truckcheck", words: ["0,1"] }` (`truck-check-proof`).
- `vehicle` and `drive` (client; `LF_DriveHarness.c`) drive a car the way a player does, on the client at the wheel (that client owns the car while it drives, so a dedicated server sees a player's inputs). Options are `key=value` words, so they fit the five words a feature verb gets.
  - `vehicle enter driver|passenger [at=x,z] [r=<m>] [veh_<text>]` seats the character in the nearest vehicle to the character or to `at=x,z`, within `r` metres (default 8); `veh_<text>` narrows it to a prefab path. It answers once the seat is taken. A car just handed out on a pad can take a few seconds to stand there; `enterWhenThere` in `proofs/drive-proof.mjs` asks again.
  - `vehicle exit [force]` gets out (refused above 3 km/h without `force`); `vehicle stop` brakes to a standstill and sets the handbrake; `vehicle engine on|off`; `vehicle lights on|off` (headlights, for night drives).
  - `vehicle state` answers `seat= veh= speed=<kmh> pos=x,y,z heading= engine= gear= handbrake= health= owner= lights= drive=<status> driven=<m> mode= ticks= prep=`. `owner=1` is this client owning the car; `drive` is `idle`, `driving`, `braking`, then `arrived`, `close`, `distance`, `stopped`, `timeout`, `stuck` or `lost_vehicle`.
  - `drive to <x,z>`, `drive path <x,z;x,z;...>` or `drive road <x,z>` with `[speed=<kmh>] [timeout=<s>] [legtimeout=<s>] [tol=<m>] [dist=<m>] [mode=input|sim] [steer=flip] [wait]`. `road` asks the server for a route along the AI road network (it is loaded on the server only; dev gate, `RpcAsk_LF_DriveRoute`) and keeps 1.5 m right of the middle line. The server search is A* with a heap over the road points in a box that grows with the distance: a whole-island route (Saint-Philippe to the east compound, 6.1 km, 13,400 points) takes about 40 ms, so there is no length limit any more. The way onto the road and off it is a straight line, so the planner joins at the nearest road point that line reaches with nothing in the way (traced at 0.3 and 0.8 m, 1.4 m either side of the middle; a parked vehicle counts, the driven one does not), keeps three such points at each end and searches pairs until one connects (a road stub that leads nowhere is skipped), and when every line is blocked looks for a waypoint 15 to 45 m out with a clear line both ways. The server log names what blocked each skipped road point (`drive road joins near ... skip blocked road points:`) and, when there is no way out at all, every waypoint tried (`drive road finds no way out near ...`): the NE truck yard is such a place (from the truck pad only the line due west to the gate is clear). `drive plan <x,z> [from=x,z] [near=x,z]` answers the route only (`plan points= route= straight=`; with `near=` the route points within 45 m of that spot), seated or not. The route is resampled every 2 m; the drive steers by pure pursuit of a point that walks the route (3 m + 0.75 s of speed ahead, 4.5 to 14 m), with the steer angle for the car's wheelbase, so it follows a bend instead of cutting across it. The speed is what every bend ahead allows (its radius over 6 m either side, `sqrt(grip x radius)`, grip 2.6 m/s² for a car and 1.7 for a truck over 4.5 t), braked for in time, and the stop at the last point, which it must reach within `tol` (default 2.5 m). `dist=<m>` stops after that many metres instead. Stuck (pedal down and standing 3 s, not in the first 6 s while the engine starts, or 1.5 m of progress missing for 7 s), it backs up 4 s (7 s for a truck) or 5 m with the wheels against the bend (straight on the second try, the other way on the fourth; up to 6 times), and a road drive from its second back-up, or 15 m off its route, asks the server for a new route from where it stands (up to 6). The budget: `timeout` (default 60 s plus the route at 11 km/h), and each 400 m leg 45 s plus the leg at 2.5 m/s (`legtimeout`). A drive that ends early says why and where: `why=stalled_blocked_by_<prefab>_at_<m>m_<left|middle|right>` (rays from both front corners and the middle), `terrain_at_<m>m_h<height>`, `clear_pitch_<deg>`, `leg_<n>_over_<s>s_...`, and `stuckat=x,z|...`. **Long vehicles** (a truck among sheds; the size comes from the car's own bounds and wheelbase, never from a prefab name): a route that starts, or resumes, more than 75 degrees off the nose at under 6 km/h is first checked for the room the body needs to swing round: the corners and the side middles are traced along the smallest-radius circle (`wheelbase x 1.7`), forward, at a low and a bumper height. With room the pursuit turns it as before. Without it the drive does a three-point turn (`drive turn about ...` in the log): forward and reverse legs, each as long as the body's arc has room for (the other way round than the last; two metres at a walking pace when neither has, the stall test ending the leg against the obstacle), wheels toward the way on going forward and away from it in reverse, until the way on is within 40 degrees of the nose (at most 14 legs, 3 turns per drive). The creep's heading fan sweeps the body along the arc to each of its six cheapest headings and takes the first with room (the cheapest when none has). A normal drive stuck twice with more than 320 m of route left (a road drive after its first re-plan) creeps a local stretch of the route, 5 vehicle lengths and at least 25 m, then goes back to the normal drive (`drive escape through|failed_...`, `escapes=<n>` in the end line; up to 3). A refused re-plan is not asked again for 4 s (it burnt all six in one second). **Final approach:** the off-road tail of a road drive (a straight drive with `approach=1`; any drive stuck twice with under 320 m of route left, unless `approach=off`) is crept at 9 km/h (`creep=<kmh>`): every 250 ms the heading comes from a fan of short rays (17 headings 15 degrees apart round the way on, at both sides of the track and the middle, 0.55 and 1.2 m above the floor, entities only) and the ground's climb over 6 m (over 24 degrees is shut), a heading that got stuck is avoided for 30 s, and up to 10 back-ups of its own. Within `near=<m>` of the goal (default 3 x `tol`, at least 8 m) with the way shut the drive ends `close` (answered ok; `err=` is the distance left). Nose up past 6 degrees the car is climbing: first gear held, more pedal, a crawl of 0.6 km/h counts as moving and the stuck tests wait longer. A back-up reverses at most 6 km/h and a car rolling backwards is held with the handbrake, never the brake (that is the reverse pedal of an automatic box). `drive wait` adds `approach=<m> creepbackups=<n> near=<m>`, `vehicle state` `creep=1`. The creep ends after 8 back-ups in a row that gain under 10 m on the goal. A shut door, gate or boom barrier (a `DoorComponent`) in front ends any drive at once, `why=shut_door_<prefab>_at_<m>m_<corner>`; `openShutGate` in `proofs/drive-proof.mjs` gets out, opens it with `SCR_DoorUserAction` and gets back in (`drive-night-tour` does). `drive probe <x,z> [r=<m>]` (default 4) lists what stands at a stall spot: `name@<d>m,h<height>,at=x;y;z[,door]`. `vehicle state` shows `fuel=` (share of the tank); an empty tank ends a drive as `out_of_fuel` instead of six back-ups (a T601 ran dry after 31 km on 2026-11-27). `mode=input` (default) gives the car's own input actions each frame (`CarThrust`, `CarBrake`, `CarSteering`, `CarHandBrake`); `mode=sim` sets the wheeled simulation directly, as vanilla's cinematic tracks do. A drive answers `ok driving points= straight= route=` at once; `drive wait` (or a trailing `wait`) answers when it ends: `<status> driven=<m> time=<s> err=<m from the last point> max=<kmh> at=x,z backups= mode= progress=<m> route=<m> leg=<n>/<legs> replans= [why=] [stuckat=]`; `vehicle state` shows `drive=driving|braking|backing|routing`. From the CLI (10 s reply timeout) start it, then poll `vehicle state`; a proof uses `driveAndFollow` from `proofs/drive-proof.mjs`.
  - `tipcar [name] [radius]` (server, dev gate; `LF_TipCarHarness.c`, #6409) names the nearest vehicle within `radius` m (default 10) `HarnessCar`, so `ctxs HarnessCar` finds a bought car, and without `name` rolls it (empty) onto its roof for an unflip press. `ctxs` lists at most 16 contexts; a car has more, so the vanilla `Unflipper` is often cut off: aim at the car's origin instead (its sphere is 5 m). `session.mjs vehicle-rows-press-proof` (`up --mission island --clients 2`) aims, scrolls and presses F as a player does: A unlocks the bought S105 at `door_l01`, B sits at the wheel for Hotwire at `starter_switch`, A pushes the tipped car back over at `Unflipper`; each press is read from its server log line. 2026-12-02: unlock and unflip PASS; Hotwire cannot be pressed through the harness, because a seated `lookat` does not move the view, `aim` reads nothing in a seat, and `look` stops at 12 rows (`use` performs it but calls the action directly). `LF_Test_VehicleActionContexts` proves the seated rows' binding instead.
  - `session.mjs drive-proof [--speed kmh] [--mode input|sim]` (on `up --mission island`) buys a car at the Saint-Philippe lot, drives it by road to the districts garage and stops on the respray pad, then gets out; it prints the car's position, speed and status every 2 s. 2026-11-27: 383.5 m in 55.5 s, top speed 35 km/h, stopped 1.8 m from the pad, one back-up off a kerb by the lot. `island-impound-proof --phase collect` now drives the released car 100 m (105 m, two back-ups leaving the yard).
  - `session.mjs drive-night-tour [--speed 55] [--legs 1,2,3,4,5,6] [--buy] [--hour 22]` (on `up --mission island --profile full --hold 20`, one client): one bought car, headlights on, the clock pinned to 22:00 (re-pinned every 30 s; the island's day is 24 h long, so it does not drift), a car is bought with 0.75 of a tank and burns about 0.03 a km, so the whole tour (about 22 km) needs a fresh car for the last two legs (`--buy --legs 5,6`); driven by road by road Saint-Philippe, east compound, East Rise, Highstone, north outpost, NE truck yard, square. Each leg prints a `LEG` line; pictures from the driver's seat every 75 s, one 25 to 110 m before the end of the leg (the turn-off and the gate), and at each arrival one from the seat, one standing beside the car and one standing at each counter, sign or NPC of the site, copied to `tmp/night-drive/` as BMP (round: `docs/playtest/rounds/2026-11-27-night-drive.md`). A leg that ends `stuck`, `close`, `distance` or `timeout` 25 to 400 m short of its goal finishes on foot: out of the car, `walk to <x,z> [seconds] [tol]` (the character turns to the spot, holds forward, sprints while far, turns aside off a trunk; `walk state` answers `walk=idle|walking|arrived|timeout left=<m> at=x,z`), logged `ONFOOT` and counted as `onfoot_arrived` within 8 m; a leg stuck farther out in trees is driven again (`RETRY`, three times). The creep's fan prefers a heading over a road, track or path ground material.
  - `session.mjs drive-long-proof [--runs 3] [--speed 50] [--to x,z] [--buy] [--return] [--no-plans]` (on `up --mission island`): plans the long routes (east compound 6.1 km, north outpost 6.8 km, NE truck yard 0.9 km, the truck pad to town) and drives Saint-Philippe to the east compound gate `--runs` times, each from a car bought on the lot pad (`--return` drives the same car back instead); one `RUN` line each. 2026-11-27: 3 of 3 arrived at a 65 km/h cap, 6.2 to 6.3 km in about 545 s, the only back-ups nudging past the earlier runs' cars on the goal. `drive-haul-proof` leaves the truck yard by the gate (`to`) before its road leg, and drives to the trees by road. `drive-haul-proof --cycles 3` (after `truck-check-proof`) runs the whole haul three times in a row and ends with `STUCK <n> of <legs> driven legs`; 2026-11-27: 0 of 17 (14 arrived, 3 close at 10.7 to 14.6 m), 33 of 33 steps.
- `walk <player> <x> <z>` (dev gate, harness build; `LF_PlayerWalkHarness`) walks the named player's character (name or part of it, any case, or player id; with an id give the spot too: `walk 2 4578 10747`) to the spot. A player's body belongs to that player's client, which overwrites a server move (#5773: the verb answered ok and the character never moved), so the server asks the owning client to walk it with its own input (the `walk to x,z` walk, no sprint, within 1.5 m, at most 300 s; the answer ends `owner`, the arrival line `walk to x,z arrived` is in that client's log and `walk state` on that client answers it). Any other character (a test body) is stepped at 1.7 m/s every 100 ms with no teleport and no animation and logs `walk <name> arrived at ..`. `parkat <player> [metres]` (when no placed entity has that name) sets the sender's newest car 4 m (default) to that player's right, no placed entity needed. `harness.mjs` keeps the session lease busy while a `walk`, `drive`, `vehicle` or `flow` runs (`inFlightBusyMs`), so a running proof is not closed at the hold cap; `--hold` still caps a hung one.
- `parkat <EntityName> [metres]` (dev gate, harness build) sets the sending player's newest car in the world that many metres (default 8) ahead of a placed entity along its forward axis, facing as it faces, at rest (`LF_ParkAtHarness`); replies `parkat plate=<plate>`. `park` sets a car beside a garage and `parkat` behind another car when a proof does not need the drive itself (`vehicle` and `drive` above drive for real) (`run-plate-island-proof`). Send it as `{ verb: "parkat", words: [entity, metres] }`. `markstolen` (same class) marks the sending player's newest car stolen, what a hotwire sets without its skill roll, and replies `markstolen plate=<plate>`; `run-plate-island-proof` uses it so the STOLEN read is tested every run.
- `exportorder draw <kind>` (server, harness build or dev gate) opens one order of the template whose id starts with `<kind>` (`planks`) as the FIRST line of the book, so the board's first real take row takes it; `export-crane-proof --kind planks` uses it to reach the truck branch (120 planks), after `truck-check-proof` in the same session (`noReset`: the runner's reset would clear the truck key). The give line counts what was spawned, not what stayed in the pockets (the carry limit drops the excess), so the proof reads "brought N of M" from the first hand-in refusal.
- `exportorder give truck` (server, dev gate) puts the held export order's whole count into the storage of the nearest vehicle within 12 m, what a player does with the inventory screen when loading a truck; the hand-in at the crane spot then counts the truck's goods, not the pockets (flows-1127, `docs/playtest/rounds/2026-11-27-flows.md`).
- `siren <EntityName> <mode>` (dev gate) sets a placed vehicle's siren mode on the server through the driver key's rule (`LF_SirenManagerComponent.ApplyRequest`); replies `siren changed=C on=O broadcasts=N`. `session.mjs siren-proof` runs it on the ambulance and the police car and checks client 2.
- `rpcstring <chars> down|up` (dev gate, #2674) sends one string of that many characters in a single RPC: `down` from the server to this client (owner RPC), `up` from this client to the server. Replies `down|up sent=N got=M hash=ok|bad` when the reply arrives; a string that never arrives leaves the command to time out. `session.mjs rpc-string-proof` walks 1 KB to 256 KB in both directions and prints the table for `docs/architecture/enforce-string-limits.md`.
- `toast <info|success|warning|error|police|ems|robbery|sms> [text]` (client; `LF_NotificationHarness.c`) shows one slip with no title of its own on this client, for a picture of the fallback title (none for info, success, warning and error; plain words for the alert kinds). Reply `ok toast=<kind>`.
- `dialogue` (runs on the client) reports the conversation scene: `closed`, or node, phase (`line`, `choosing`, `waiting`), replies shown, whether the camera is taken, and how many voiced lines and lip frames this client has played. `dialogue pick <row>`, `dialogue skip`, `dialogue closeup 0|1` (a proof-only face close-up with the scene widgets hidden, to film the mouth; the conversation itself never zooms), `dialogue mouth <0..1>` (holds a pose), `dialogue rig|nodrig|blinkrig <Bone:ax,ay,az,tx,ty,tz;...>` (angles are radians) and `dialogue bones <part>` (lists skeleton bone names) drive it and pose the face for a shot. Proof: `session.mjs dialogue-proof` (`up --profile full --clients 2`).
- `lotsheet open|rows|close` (server dev gate, `LF_HARNESS` build only; `LF_VehicleLotHarness`, `Feature/Vehicles/LF_VehicleLotHarness.c`) opens the sheet of the car lot or truck yard nearest the character as a player does: the client asks the server, which checks the counter's reach like `LF_VehicleBuyAction` and runs `LF_VehicleLot.Show`; the sheet comes back over the same RPC. `open` answers when the sheet is up: `ok lotsheet title=<title> rows=<n> ## Car0=<label> | <status> | <button or no button> ## ...` (a truck row reads `<name> (needs truck license)` for a character without it); `rows` reads the open sheet again (`error not_open` with none); `close` closes it. Stand at the lot counter first (walk or `teleport`); out of reach it answers `error not_opened` after 5 s and the server log says `lotsheet harness: the nearest lot ... is N m away`. It never buys. Take the picture with `shot ui` (`--profile full`) while the sheet is open. From the CLI: `harness.mjs send lotsheet open`. Proof: `session.mjs lot-sheet-proof` (`up --mission island --profile full`): stands at the Saint-Philippe car lot and the north-east truck yard, opens each, checks the rows (the car lot sells no trucks and shows no hint; every truck yard row says `(needs truck license)`), takes a `ui` picture of each and closes. Pull the BMPs with `session.mjs pull <dir>` before `down`.
- `bookcharge <weapontheft|vehicletheft|shoplifting|robbery>` (server, `LF_HARNESS` build only; `LF_BookChargeHarness`, #4699) files one open crime report of that offence against the sending player and makes them wanted, so a proof can put a fineable charge on a charge sheet (the island's real crimes are jail only). Replies `bookcharge offence=<id> reports=<n> wanted=<w>`. Proof: `session.mjs booking-desk-proof` (`up --mission island --clients 2 --profile full`): an officer cuffs a suspect, both stand at the booking desk, the officer signs a charge sheet, and the suspect answers with the interact key (looking down about 30 degrees; a level ray passes over a 0.75 m desk) on both paths, pay now and the cell.
- `flightsheet open [question]|close|state` (client, `LF_FlightWrittenSheet`, #5373) puts the pilot check's written sheet on this client's screen with no booking, no fee and nothing sent to the server: `open 4` turns it to question 4 of 5 (earlier ones count as the first choice), `state` answers `open:<question>` or `closed`. Take the picture with `shot ui` under `--profile full`; the real path is the flight school desk's Book row. From the CLI: `harness.mjs --client 1 send flightsheet open 4`.
- `quizsheet open|right|wrong|pass|fail|close`, `givecashsheet open [cash]|close`, `idsheet open|close`, `rotasheet open [days]|close` (client, #6304) put the rules quiz page, the hand-over cash sheet, the officer's ID question and the rota papers on this client's screen with no server round trip, for the picture. `node agent-box/session.mjs ui-sweep rich papers` opens them all with `flightsheet` and lints each (`up --mission island --profile full`).
- `heli buy|takeout|putaway|list|pads|allow <x> <z>|exitrow|fly <x> <z> <height>|state|hover <x> <z> <height> <ms>|gates|trainer` (server, harness gate and `LF_HARNESS` build; `LF_HeliHarness`, `Feature/Vehicles/LF_HeliHarness.c`, #5295) is the first-flight proof's hand on the airfield. `buy`, `takeout` and `putaway` run the hangar's own server functions (`LF_HangarPad`, after the rows' reach check: stand by the hangar pad first; the three rows share one action class, so `use` cannot choose one) and answer `<row> done|refused charged=<n> vehicle=<id> reason=<key>`; `list` answers `stored=<id|none> inworld=<n> lot=<id>`; `pads` lists every placed landing pad; `allow` answers the landing rule's verdict at a spot (`town= nearpad= allowed=`); `fly` sets the helicopter the sender sits in that high above the ground at x,z at rest (a height under 1 is a set-down on the skids): **a teleport, not a flight**. Proof: `session.mjs first-flight --phase fly`, `session.mjs restart`, `first-flight --phase back` (`up --mission island --profile full`): the desk's $750 booking and written sheet pressed through `FlightSheetChoice<n>`, `licence PILOT` as the stand-in for the check flight (a newcomer has no helicopter to fly it in), the $14,000 buy, take out, pilot seat, landing legs, hangar store, and after the restart the hangar listing and a second take out. The two Saint-Philippe pad legs (off-pad town landing refused with the get-out rows holding, pad landing allowed) run on main since the pads merged (#5539). `hover` holds the seated helicopter at a point for ms (re-set every 100 ms, a stand-in for a hover), `exitrow` answers `exitrows= refused= mayexit= seatrows= seatrefused= speedsq= agl= switching=` (seat* counts the sender's own seat's rows; the readings are the vanilla get-out row's speed, height and mid-switch checks, #5974): the pilot's helicopter's get-out and jump-out rows asked whether they would let the sender out (the landing rule's hold; the harness `vehicle exit` is a teleport that never asks a row, and `use SCR_GetOutAction` is `cannot_show` to a seated pilot), `gates` lists the check-flight markers by order, `trainer` reports the sender's school trainer and open check flight.
- `staffapprove <uid>` (server, harness gate; `session.mjs staff-approve <client n | uid> [--client N]`) approves that account's open police application through `LF_PoliceApplicationStaff.ApproveByUid`. The sender is the caller the staff API checks, so it works only from an engine administrator or a `staff.txt` account and replies `error #LF-PoliceApp_NotAdmin` for anyone else. A session has no `server.json` to put `game.admins` in (`-config` is fatal with `-addons`), and the engine refuses a script grant of `ADMINISTRATOR`, so `up --mission playtest --admin-client 1[,2]` makes those clients administrators another way: it seeds `LifeFramework/harness-admins.txt` with their session identities, the harness build (`LF_HarnessStaff`) gives them `SESSION_ADMINISTRATOR` on connect, and `AdminChatChannel.IsAdminPlayer` counts that role in a `LF_HARNESS` build only (a real server never does). `up --no-instant-approval` runs the application form's gated path on the playtest mission (which approves on submit) and `up --skip-playtime-gate` lets a fresh account past the minimum playtime; seeded as `harness-flags.txt`, read only in a `LF_HARNESS` build, never a change to the gameplay default. Proof: `session.mjs staff-approve-proof` (`up --clients 2 --mission playtest --admin-client 1 --no-instant-approval --skip-playtime-gate`).
- `licence <NAME>` (client): asks for one licence by its `LF_ELicenseType` name, the request the `/licence` chat command sends (`LF_AskLicenceGrant`), since `chat` refuses `/` lines. The server's dev gate decides (dev worlds and harness builds); read `/licence: player N granted NAME` in the server log. Used by the `permit` step of `building proof`.
- `levelset <JOB> <level>` / `levelset <JOB> xp <n>` (client; **LF_HARNESS build only**, #4773) sets the caller's trade to exactly that level (the XP that reaches it, from the jobs config) or total XP, up or down, for any trade the config lists (`MINER`, `LUMBER`, `SMELTING`, `DELIVERY`, ...). It skips the daily XP cap and is not counted toward it (a later `levelupcard grant` still earns the whole day's cap), and still fires the level event, so the level-up card and the replicated level refresh as for a real level-up. Use it to reach the level-10 gates (the labour-office perk pick) instead of `levelupcard grant`, which the cap stops at 2,000 MINER XP (level 6). The verb and its RPC are compiled out without `-scrDefine LF_HARNESS` (no admin fallback), so a real server has neither. Reply `asked to set <JOB> to level N (daily cap skipped)`; read the result with `levelupcard state` (`last=<JOB level>`) or the server log `[LFDebug:JobLevels] harness set ...`. Test `level/harness-level-set`, selftest `tools/validation/level-set-harness-selftest.mjs`. Session proof `node agent-box/session.mjs level-set-proof [counterEntity] [JOB]` (`up --mission island --profile full`): `levelset MINER 10`, `stand Fit_saint_philippe_labour_labour_counter n2` (customer side, #4776), `look` lists `LF_PerkPickAction`, `use LF_PerkPickAction` takes a perk (server log `[LFDebug:PerkPick] ... took double_yield in MINER`).
- `coalgive [n]` (server, dev gate; `LF_MiningHarnessVerbs.c`, #3244) puts 1 to 20 Coal Lumps in the pack like `nuggets` does for iron and logs `[LFDebug:Mining] harness coal <uid> added=A held=H`. `session.mjs iron-chain-proof` (`up --mission island --profile full`) mines an iron rock and a coal rock with the pickaxe, is refused at the smelter at SMELTING 1, sets SMELTING 8 with `levelset` (the gate is 3000 XP, the cap 2000 a day), smelts and checks the bar and the XP (`docs/features/gathering-processing-resources.md`).
- `chat [admin|global|local|ooc] <text>` (client, harness build or dev tools; `LF_HarnessChat`) types one chat line as this client through the real send path (`SCR_ChatComponent.SendMessage` on that channel's id). Left out, a `!` line goes to the Admin channel and anything else to global. `!handled <n>`, `!wadd`, `!preject <uid>` are Admin channel commands, so the server's `AdminChatChannel` re-checks the sender: from a client that is not an administrator they do nothing. `/` lines (the chat box's own commands) are refused, and `#` lines go as plain text on global (not exercised yet). The reply only says the line was sent; read the verdict in the server log. Proof: `staff-approve-proof` sends `!preject` from both clients.
- `pickup [item]` (client; `LF_HarnessPickup`, #1143) is the F-key pickup: the vanilla `SCR_PickUpItemAction` of the nearest loose item within 3 m whose prefab file name contains `item`, checked and performed on this client as the interaction key does, so the inventory manager asks the server for the insert. It replies once the item sits in the inventory (`pickup took item=<prefab> dist=<m>`), or names the refusing check (`cannot_perform anim_ready= can_insert= code= reason=`, `none_in_reach`, `not_inserted`). Use it, not `shelf` (a server-side insert), wherever a player would take goods.
- `quizclear` (server, harness build only; `LF_QuizHarness`, #1567) forgets the sending client's own account's rules-quiz pass in the server's memory and in the progression store (`LF_Quiz.Reset`, what the staff reset does), so the next connect or `session.mjs rejoin <n>` is sent the quiz again. Replies `quiz pass cleared for <uid> had=1` (`had=0` when there was nothing to forget). It is refused as `error harness_only` in any build without `-scrDefine LF_HARNESS` (`session up --mission playtest` passes it), so no real server runs it, an administrator included. The quiz questions come from the flagship pack, so the session boots with `--pack LF_Everon1989`.
- `giveup` presses the give-up key for the local player (#256); the server refuses it before `m_fGiveUpDelaySeconds`. `state` reports `bleed=` (seconds left as this client reads them, -1 when not downed).
- `resetcrime` (dev gate, #867) runs the crime-state steps of the world-reset service (`Core/LF_WorldReset.c`, #937): every account's wanted level, wanted posters and dispatch log, till and vault cooldowns and stock, search cooldowns, evidence, loose loot, spike strips and calls. The reply is `cleared name=count ...` per step. It never moves a car or regrows a rock; the full reset (those too) is the death-screen respawn when alone, or the debug menu and globe button. The per-proof reset (`_reset.mjs`) uses it, because the debug menu's wanted button is refused for a non-admin; the reset prints `crime state cleared (...)` or `still dirty: ...`.
- `die` asks the server to kill the local character for real, downed or not (dev gate; `LF_Downed.Finish`), so a session
  can prove the death screen and the hospital respawn. `state` also reports
  `pos=x,y,z`, `bills=` (hospital bills carried), and `tickets=` / `owed=`
  (unpaid police tickets carried, the amount on the oldest).
  `session.mjs ticket-proof` drives M1-19 on a 2-client session (roster player 2,
  short ticket deadlines in `LF_Police.conf` for the run).
- `open DebugMenu` toggles, the same as the debug key. `open DebugMenu show`
  opens it and leaves it open, which is what a UI screenshot uses. `hide` closes
  it only when it is up.

### Verbs that drive a screen press the real widget (#5099)

The "What to do next" rows had no button for five days (2026-11-22 to 27) and no proof noticed, because `activities
pick` called the sheet's handler instead of pressing the row. A verb that drives a screen now presses the widget a
mouse presses, so a missing button, a hidden column or the wrong focus fails the proof as `error widget_not_found
<widget name>`. Audit of every verb that touches a screen (2026-11-27):

| Verb | Before | Now |
|---|---|---|
| `activities pick <n>` / `go` | handler (`LF_UIScreen.Notify`) | clicks `PlayerMenuNext_<n>_Action` / `PlayerMenuNextGo`; `pick <n> direct`, `go direct` keep the handler call |
| `playermenu pick <n>` (skill, errand rows) | handler | clicks `PlayerMenuSkill_<n>_Action` / `PlayerMenuQuest_<n>_Action`; `pick <n> direct` keeps the handler call |
| `click <widget> [index]` | widget | unchanged; answers `widget_not_found <widget>` (the name is in the answer now) |
| `type`, `ui`, `ui text` | widget | unchanged |
| `guide`, `chargesheet`, `pausemenu`, `kit`, `open` | open or close a screen, no row to press | unchanged: the buttons are pressed with `click` |
| `use` / `interact` / `look` | the F-key action list | unchanged: that is the player's path for a world action and the ATM and car lot rows |
| `dialogue pick <row>` | calls `PickRow` | the talk scene has no row widgets (a player presses a digit key or MenuSelect); `dialogue-keys-proof` measures the key path, `dialogue pick` stays a shortcut |
| `levelset`, `repgrant`, `licence`, `bookcharge`, `exportorder`, `playermenu seed`, ... | server-side grants | not screens |

The proof `session.mjs ui-click-smoke [fresh]` (`up --mission island --profile lowspec --hold 20`) opens each main
screen in one session and presses its first actionable row or button through the UI path: the F2 Next list (every row
must carry its button; last row, first row, Start; a new character takes the clerk's welcome talk first, the list is
empty until it has papers), the F2 errands and skills, a shop's price list, the licence rows of the gun counter's list,
the car lot sheet, the ATM rows (the in-world action list, no sheet) and the charge sheet's row action and Sign
button. `PASS|FAIL|N/A <screen>: ...` per screen, then `ui-click-smoke proof: PASS|FAIL`. It fails on any
`widget_not_found`. The pure helpers have a selftest, `tools/validation/ui-click-smoke-selftest.mjs`.

Results come back on `result.txt` as `<id> ok ...` or `<id> error <reason>`.
`error no_session` means play mode is not running, or this build does not
contain `LF_AgentHarness` yet.

MCP tools on the `life-agent-box` server match these commands: `box_status`,
`layer_list`, `layer_play`, `player_press`, `player_look`, `player_ui`,
`player_wait_text`, `player_click`, `player_stand`, `player_use`, `player_input`, `player_open`,
`pillar_shot`, `pillar_script`, `player_flow`.

The two Enfusion servers stay the source for API search, prefabs, and live
Workbench editing (`wb_entity_create`, layers, and the rest). This folder does
not replace them.

## Filming

### In-engine (use this)

The game client films itself. `LF_FilmRecorder`
(`Scripts/Game/Feature/Film/LF_FilmRecorder.c`) calls `System.MakeScreenshot`
from a per-frame callqueue tick at a fixed rate into `$logs:el-film/<name>/`
(the window's backbuffer: world, HUD, menus, toasts), and on stop writes
`index.txt` with every shot's real time and the frame-time stats.
`tools/film/engine.mjs` encodes the BMPs into an mp4 at true speed (concat
demuxer with per-frame durations, NVENC, `libx264` fallback), makes the GIF
preview, and deletes the BMPs. No window, focus, or visible desktop is
involved, so it works on the hidden `LF-Agents` desktop. A game client only:
Workbench play writes the 3D view without UI (Screenshots, below), and a
dedicated server refuses with `error no_renderer`.

```powershell
node agent-box/session.mjs up --clients 2
node agent-box/journey.mjs job earn fund atm shop --film      # one mp4 per step + the joined run, linked from journey.html
node tools/film/film.mjs flow world-atm --engine --client 1   # an agent-box flow, filmed in-engine
node agent-box/session.mjs film 20 --client 2                 # 20 s of what client 2 sees
node agent-box/session.mjs proof --film                       # a session proof, filmed (client 1; --film-client n)
node tools/film/film.mjs publish agent-box/reports/film/<clip>.mp4 --pr <N> --yes
node agent-box/session.mjs down
```

The harness verb is `film start <name> <fps> [max seconds]` / `film stop` /
`film status`; `stop` answers `ok $logs:el-film/<name> shots=… seconds=…
fps=… gameFps=… frameMs=… shotFrameMs=… maxGapMs=… stalls=… failed=…`.
`shotFrameMs` is the mean time of the frame right after a shot, `frameMs` of
every other frame, so their difference is what a shot costs. Default 15 fps
(`--film-fps`, `--fps`), at most 30, at most 300 s per recording.

Measured 2026-11-08, RTX 3080, two 1280x720 clients capped at 30 fps
(`-maxFPS 30`) on the hidden desktop: capture 14.7-15.1 fps, game 29.5-30
fps, `shotFrameMs` 33.3-33.5 vs `frameMs` 33.2-34.5, one 243 ms stall in a
64 s journey (the shop menu opening, not a shot frame). At the 30 fps cap a
shot costs nothing visible; uncapped it would show up as `shotFrameMs` above
`frameMs`. A 1280x720 BMP is 2.76 MB, so 15 fps writes about 41 MB/s until the
step is encoded (about 20 ms per frame with NVENC); a journey step's frames are
deleted as soon as its clip is written. A 64 s, six-step journey clip was
7.8 MB.

### Game audio

In-engine films are silent: the session starts clients with `-noSound`. For a clip with sound start the session
with `--sound` (`tools\cli session up --sound ...`), then `node tools/film/street-clip.mjs --audio`. A separate
process loopback capture of the client's pid (`tools/film/lf-procaudio.cs`, run through `lf-procaudio.ps1`, Windows
10 build 20348+) writes `<clip>.wav`; the harness verb `film slate` beeps at the start and end of the take and logs
the frame time in `index.txt`, and `tools/film/audio.mjs` aligns the WAV to the frames and writes `<clip>.audio.mp4`
(H.264 copied, AAC added; the WAV stays as the separate track for mixing). The shoot fails when the captured audio's
`mean_volume` is under -60 dB or the slate is not heard, and warns when the default output is muted.
It does not depend on the audio endpoint volume, and other host sounds are not recorded. One unrecorded warm-up beep plays before the capture (the first play of the sound lands about 0.5 s late), and the mux uses the mean of the start and end offsets. A 1080p take is about 5.8 MB per frame on disk before encoding: check free space first (a 30 fps 28 s take is 4 GB; the disk filled once on 2026-11-10 and killed a take).

Scenes: `harness.mjs --client 1 scene start street [hour|-] [weather]` fixes the light for a take (street defaults 16:00 Clear, day frozen); `scene stop` (or `reset`) despawns the actors and gives the clock and weather back.

### Screen capture

`tools/film/film.mjs` records the game window while a flow plays. It does not
talk to the engine; the harness drives the player and ffmpeg records the
screen (desktop duplication `ddagrab`, NVENC when the GPU has it). Screen
capture records whatever is on top, but film never takes focus: on a second
monitor it lifts the game window without activating it, on the primary monitor
it records the rectangle as it is. Screen capture cannot see the hidden
`LF-Agents` desktop: `ddagrab` (DXGI desktop duplication) and `gdigrab` (GDI
BitBlt of the screen) both read only the input desktop the user sees, and a
window on another desktop is never composited into it.
`record --window "Arma Reforger" --pid <n>` picks one client when several
share the title.

An unfocused game window also stops presenting to the desktop: a screen-capture
journey clip on a `--visible` 1280x720 session (2026-11-08) held one frame for
68 s while the harness screenshots showed every screen. That is why the journey
and session films are in-engine (above). Screen capture is still the tool for a
focused window, such as Workbench play on the user's own screen.
If `ddagrab` delivers no frame within 5 s (seen on a box with a virtual
display adapter), it falls back to `gdigrab` of the same rectangle.

Film a flow in a game client playing DebugWorld (Workbench play works too;
pass its play window title):

```powershell
node tools/film/film.mjs fetch          # once: portable ffmpeg into tools/film/.bin (git-ignored)
node tools/film/film.mjs probe          # which encoders actually open on this box
# Game client on DebugWorld (a separate process; no dedicated server needed):
#   ArmaReforgerSteam.exe -world Worlds/DebugWorld/DebugWorld.ent
#     -worldSystemsConfig {2104C177A245B6D1}Configs/Systems/LifeFrameworkSystems.conf
#     -addonsDir <worktree>\addons -addons LifeFramework -window -noBackend
node agent-box/harness.mjs flow ui-intake                     # spawn the character
node tools/film/film.mjs flow film-debugworld --window "Arma Reforger"
node tools/film/film.mjs publish agent-box/reports/film/<clip>.mp4 --pr <N>   # dry run; --yes uploads
```

Use the release `ArmaReforgerSteam.exe`; the Diag build stops on a modal
dialog for a vanilla HUD VME. The exact title `Arma Reforger` wins over
`Arma Reforger Workbench`. The first in-game clip held the machine-wide
`server-2001` lock (`tools/wt.mjs` `acquireLock`) while the client ran, as a
precaution; whether a `-world` client listens on 2001 is not verified.

A clip lands in `agent-box/reports/film/` with a `.preview.gif` and a `.json`
of the flow steps. Check a few frames before publishing
(`ffmpeg -ss 8 -i <clip>.mp4 -frames:v 1 -update 1 f.png`). `publish` uploads both to the rolling `film-evidence`
prerelease and comments on the PR with the GIF inline. `flow film-smoke` is a
capture-only smoke flow that needs no game. Showcase camera passes use
`LF_FilmCameraRunner` (`Scripts/Game/Feature/Film/`): harness verbs `camera orbit|follow x y z size seconds`
and `scene start street|stop|status` (scripted actors, `LF_FilmActor`). `node tools/film/street-clip.mjs`
records the walker-and-car clip (`docs/film-pipeline.md`, "Driving").

## Screenshots

Every shot runs on a **rendering instance** (Workbench play mode or a game
client). `System.MakeScreenshot` captures the screen, so a headless dedicated
server or the `cli test` server cannot produce pixels. Texture checks are
visual only for the same reason.

`LF_ScreenshotCapture`
(`addons/LifeFramework/Scripts/Game/Feature/ScreenshotCapture/LF_ScreenshotCapture.c`)
is the capability. `StartCapture(LF_ScreenshotShot)` runs an async capture:
optional prefab spawn, optional camera aim (reuses the first registered
camera and restores it after), preload, settle, `System.MakeScreenshot`, file
check. Output lands in `$logs:el-captures/<name>_<n>.bmp`, outside the repo
(Workbench: `Documents/My Games/ArmaReforgerWorkbench/logs/el-captures/`), so
captures cannot pollute the addon or the resource database. Every failure
returns a clean `error:<reason>` through `LF_Debug` and never crashes (no
camera on a renderless instance gives `error:no_camera`). The LOGIC test
`screenshot/fail-safe` proves that on the headless server.

The engine writes BMP at native window resolution. The harness and the
`wb_capture` tool convert it to a PNG beside it (pure Node + `zlib`, BI_RGB
24/32 bpp; an exotic variant falls back to the raw BMP path).

**Workbench play captures no UI.** `System.MakeScreenshot` in a Workbench
play session writes the 3D view only: a `shot ui` with the debug menu or the
sign card open shows the world behind it (2026-11-08). Judge a Workbench menu
from `ui` (the widget list) and the `[LFDebug:UIKit]` lines; photograph menus
in a game client.

Harness shots: UI shots leave the camera where it is. World shots teleport the
character to the camera offset, face the target, and screenshot the player
view, at noon, in Clear weather. `shot world <name> x y z ox oy oz` sets the
offset; `0 0 2` reads printed text on a prop whose face points +Z. The posed
character takes no damage for 8 s, so the drop from a high offset does not
kill it. The character camera ignores
`CameraManager.SetCamera`, so `LF_ScreenshotCapture.SetCamera` does not move
that view.

### `wb_capture` (Workbench MCP)

`wb_capture` lives on the `enfusion-workbench` MCP server (its
`EMCP_WB_Capture.c` handler uses a start/poll protocol because
`System.MakeScreenshot` writes the file asynchronously). Use that server for
the whole flow so its `wb_launch` deploys the handler:

1. `wb_launch` (gprojPath = the project; a worktree project works if
   `LF_ScreenshotCapture` is compiled in), then `wb_play`.
2. Place the object in edit mode first (`wb_entity_create`) and capture at its
   position, or pass `prefab` + `position` to spawn a fixture at capture time
   (deleted after the shot).
3. Capture, then read the returned PNG:

   ```
   tools\cli call wb_capture '{"position":"128 1 133","cameraOffset":"12 4 12","name":"vehicle_check"}' enfusion-workbench
   ```

   `timeOfDay` (0-24) and `weather` (e.g. `Clear`) pin the environment so
   repeat captures compare. `aimAtTarget: false` captures the current view.

A black or empty image means no renderer was active: check you are in play
mode, not edit.

## Roadmap street visual pass

`node agent-box/harness.mjs report roadmap` is the street visual pass. In a
rendering play session it stands at every `Roadmap_` entity, runs `look`,
takes a world shot, and writes `agent-box/reports/roadmap.html` with each
picture beside that text, plus one wide shot of the row. Names after
`roadmap` limit the walk to that row. A world shot teleports the character to
the camera offset and screenshots the player view.
`LF_ScreenshotCapture.SetCamera` does not move that view. A filtered row's
wide shot stands just north of that row when the street is further north,
because the player camera faces -Z. If a new PNG matches the previous PNG, the
report records `camera_stuck` once and stops.

A row fails when the mesh is white or missing, look offers no interaction on
that site, a menu is blank, or the site is more than 30 m from the rest of the
street. The character's own actions do not count. `Roadmap_Jail_Door` and
`Roadmap_Jail_Cell` pass as painted-light when look returns an action, even if
the center is near-white. A white result on any other site still fails. Menus
are judged from the widget list and `classify` of the `shot ui` picture.

`node agent-box/harness.mjs selftest` marks an empty look and a site 80 m away
as failures. Do not boot the test server for this report. Do not restart
Workbench between sites.

## Town manifest

`agent-box/town.mjs` (`TOWN`) is the one list of M1 sites: spawn, post office,
traders, ATM, shops, vehicle lot, the robbery and breach sites, police
station, jail, org registry, hideout, garage, mining, and farm. Each site names
an entity (`entity`; the spawn is the named town spawn `Spawn_Town`) or, for
unnamed placements like the clerk, a prefab (`prefab`, every placement counts
and the site sits at their centre).
It also lists the actions `look` must offer there, the `LF_Signs.conf` id of
its sign (or `null`), and its journey step. It holds no positions. Sites and
signs resolve against the layer scan (`loadWorld` in `layers.mjs`), so moving
a site to another layer or street needs no manifest edit. A sign is any
placed entity whose `LF_SignComponent.m_sSignId` (inline or from its prefab)
matches.

```powershell
node agent-box/harness.mjs town                 # offline: resolve every site against the layers
node agent-box/harness.mjs report town          # play mode: writes agent-box/reports/town.html
node agent-box/harness.mjs report town atm bank # only those site ids
```

Offline (`town`, `tools\cli validate` via `validate-town-manifest.mjs`), a
site fails when its entity is missing or placed more than once, the layer (or
its addon prefab) lacks an expected action, or it is more than 30 m from
its nearest neighbour. In play mode, `report town` stands at each named site,
waits for the expected actions in `look`, takes a world shot, and opens a menu
action the way `report roadmap` does. It then stands at the sign, checks that
`look` offers `LF_SignReadAction` there, opens Read, and judges the card from
the widget list and a `shot ui`. A row fails when the site is white or
missing, `look` lacks an expected action, or a menu is blank.

A site may name `when`, the player state its actions need (the armory needs
an on-duty officer, the escort car a restrained suspect). The report walks as
a civilian, so a missing action there is a warning (`needs <when>`), not a
failure. An action on an unnamed prefab child (the duty desk's punch clock)
counts for its site; one named after another entity does not. Before opening a
menu the report stands at the site again, because the world shot moved the
character to the camera, and it waits up to 4.5 s for a server-filled sheet.

Sign checks: no sign with that id within 8 m, a card with no title or no
section text (keys resolved through the string table), Read not offered, or a
card blank in play. `TOWN.requireSigns` is `true` since M1-09 placed the
signs (`Signs.layer`), so these fail the row, offline and in play. Set to
`false`, they print as `sign: pending (...)` warnings instead. `selftest` covers a missing sign, a blank card, a sign 9 m away, an 80 m
outlier, an empty look, an action on another entity, and the flag.

## DebugWorld chains

`node agent-box/harness.mjs chains` checks the probe list against the layer
files, with no game: every required DebugWorld layer has a named stand target
or a recorded gap. `chains --run` is the play-mode e2e: it spawns through
the registration form when no character exists, then stands beside each named
probe, reads `look`, and calls `use` on the expected action.
`agent-box/flows/chain-apple.txt` is the apple gather-then-trade sequence on
its own. Probes live in `agent-box/chains.mjs`.

### Probes `chains --run` can reach

| Layer | Entity | Action `look` must show |
| --- | --- | --- |
| ATM | `Town_ATM_Bank` | `LF_ATMAction` |
| Apple | `AppleGatherTree`, `AppleTradeContainer`, `AppleProcessor` | gather, open trader, process |
| Plum | `PlumGatherTree`, `PlumTradeContainer` | gather (prefab only), open trader |
| Farming | `CabbageCrop_Debug` | gather |
| Cement | `CementPlant_Debug`, `CementPile_Debug` | process, gather |
| Gravel | medium and large piles | gather |
| Sand | `SandPile_Debug` | gather |
| Mining | `IronOre_Debug`, `GoldOre_Debug`, `CopperOre_Debug`, `Furnace`, `Pickaxe_Debug` | gather, process, pick up |
| Logging | `LogPile_Debug`, axe, `Sawmill_Debug`, `CuttableTree_1` | gather a log, pick up, process, stand only (melee tree) |
| CrimeChain | `CrimeTrader_Debug`, `CrimeFurnace_Debug` | open trader, process |
| Jobs | `GatherPoint_AppleTree` | gather |
| Shops | general store, black market | `LF_ShopAction` |
| Police | `Roadmap_Police_Desk` | `LF_DutyAction` (Clock in / Clock out) |
| Police | `Roadmap_Police_WantedBoard` | `LF_WantedBoardReadAction` |
| Survival | food and water points | gather |
| Houses | `House_Door_Locked` | `SCR_DoorUserAction` |
| Crimes (not `CrimeChain.layer`) | money, weapon, vehicle points | rob actions |
| Trader | `TraderChainCounter` | open trader |

Ore probes stand at the ore meshes (`IronOre_Debug` and friends), not the
empty rock shells 6-8 m away.

### Not an F-key action

- Cuttable pines (`CuttableTree_1` to `_3`) are axe hits through
  `LF_DestructibleResourceComponent`. The probe stands beside the first tree;
  it does not swing.
- `House_Door_Locked` uses vanilla `SCR_DoorUserAction`, which the mod prefab
  does not write, so `layers` omits it; `stand` and `use` address it by name.
- `RobberyPoint_Vehicle` is 7 m from `CrimeScene`; stand on the point, not the
  parent.

### Fixture facts the probes depend on

| Probe | Why it performs |
| --- | --- |
| `CabbageCrop_Debug` | First three crop stage times are 0 and ripe is 30 min, so both are gatherable within a few frames. The crop prefab still inherits `LF_DeleteAction`, which deletes the plant and grants nothing. |
| `SurvivalPoint_Water` | 3.2 m off `SurvivalStation`, inside the look sphere. |
| `CementPlant_Debug` | `Sandbag.et` is a child of the gravel bag with an explicit 1x1 volume slot. The old 2x1 bag was rejected by the inventory, so the plant never saw its third input. |
| `Furnace`, `CrimeFurnace_Debug` | Iron, gold, and copper nuggets use `SLOT_1x1`. `IronOre_Debug` grants 4 nuggets, enough for both furnaces. `use LF_ProcessAction` hits the first action, the iron smelt. |
| `Sawmill_Debug` | `LogPile_Debug` grants `WoodLog_01_Small.et` before any weapon pickup, so the log stays in hand. A later pickup drops it. |
| `Roadmap_Police_Desk` | The chain opens the debug menu and clicks `FactionPoliceButton` first (sets police and duty without the inventory swap); the desk then offers Clock out. A real officer must be on the police roster (whitelist file) to clock in. |
| `RobberyPoint_Money` / `_Weapon` / `_Vehicle` | These DebugWorld points set `m_iMinPoliceOnDuty` to 0 (the action classes default to 2 / 1 / 3), so they run while the character is civilian. |

### Launching Workbench for a live run

Launch Workbench from the Arma Reforger install directory with `-gproj`
pointed at the worktree and the default profile. That loads the base-game
addon and the profile EnfusionMCP addon on port 5775. Calling `wb_play` on a
world already open in edit mode can hang the bridge; kill that process and
relaunch. Last full run (2026-10-10): 36 probes, `stand_fail=0`,
`missing_action=0`, `use_fail=0`.

## Listen host with the online service

`session up` servers run `-noBackend`, so a player's identity never changes during a
session. A real listen host (the launcher's "Play on my own", hosting from the game menu)
gets the platform identity about a second after the join, and playtest build 4 broke
there. `node agent-box/listen-host.mjs [--addons <dir>] [--profile <dir>] [--sign-after <s>] [--shared]`
boots the flagship scenario (`LF_Everon1989.conf`) the way the launcher's solo mode does (Steam signed in, hidden desktop,
640x360, fresh profile), answers the rules quiz one click at a time, signs form R-89 through the file channel after the delay
(the harness writes to `<profile>/profile/agent-box`), prints the identity, account and
spawn lines, and exits 0 when the character spawned. Point `--addons` at an unzipped
playtest build to test a release. It runs outside the pool's lanes and refuses while any
Arma Reforger process runs; `--shared` (a big pool box) checks for 4 GB of free RAM instead.
Over ssh the client starts through an interactive scheduled task (`tools/lib/interactive-launch.mjs`). To run it on a pool box:
`syncAndRun(root, machine, { script: "agent-box/listen-host.mjs", args: ["--shared"], suffix: "-listen" })` from `tools/remote/pool.mjs`
after `tools\cli rdb` has built the pack's `resourceDatabase.rdb` (a run folder without it dies at "Unable to initialize Enfusion"). A joiner cannot be added on one PC: a second client is the
same Steam account, so the same identity; a friend joining stays a manual step.

## Listen-host session (`up --host`)

What only a host's own character shows (a replication callback the server never sends to itself, an RPC
rule that differs on a listen host, `docs/architecture/rpc-routing.md`) is checked with
`session up --host [--clients N] [--mission ...] [--profile ...]`. Client 1 boots as the listen server:
one game process with `-server <mission> -addr 127.0.0.1:<lane port> -a2sPort ...` plus the session's
script defines (`LF_SESSION_IDENTITY`, and `LF_HARNESS` on playtest, island and everon), `-noBackend`,
`-lfSession`, its own profile and window. `--clients N` adds N joiners (client 2..N+1), so `--host`
alone is the host by itself and `--host --clients 1` is two players. It takes a pool session lane like any
`up` (same ports, queue, hold cap and RAM gate, `--wait`, `--priority`) and needs a machine with the
`clients` cap. The joiners start as they do for a dedicated server, once the host logs
`Entered online game state.`.

- The harness addresses the host like any client: `harness.mjs --client 1 <verb>`, `clientBox(dir, 1)`,
  `arrive(on, 1, wait)`. Because the host is also the server, `sessionPaths(dir).server` is
  `client1` while the session is live: the server log, the owner `config.json` and the roster seeds a
  proof reads or writes there are the host's `logs` and `profile`, so existing proofs run unchanged.
  `session status` prints the host as both `server` and `client 1` (one pid).
- Closing client 1 ends the server: `restart` and `rejoin 1` refuse on a host session; `join n` and
  `rejoin n` of a joiner work. `session down` closes everything.
- Proofs that passed on a dedicated server run with the host as one of the players: `downed-call` (host
  clocks in as the medic, joiner is downed) passed this way on 2026-11-28. `downed-hud-host` is the
  host-only case of #5172: the joiner downs the host and the host's own client must read the "Bleeding out"
  line, its clock, then "Hold X to give up". Both run on `up --host --clients 1 --mission island --profile full`.
- Not covered: the launcher's online identity (the session runs `-noBackend`; `listen-host.mjs`, the
  section above, boots that) and a joiner on a different Steam account (every client here is this PC's account).

## Multi-client session (dedicated server)

One dedicated server and up to three game clients run side by side on one PC
(verified 2026-11-08 on an RTX 3080, 16 GB, Windows 11). Steam starts a second
`ArmaReforgerSteam.exe`; each client gets its own `-profile`, a window in a row
along the top, and joins `127.0.0.1:2001` with `-client`.

Client size is `--res WxH`, 1280x720 by default; use `--res 1920x1080` for
final evidence. `System.MakeScreenshot` writes the window's backbuffer, so a
`shot ui` is the size of the client and includes every menu, sheet, and toast.
Clients run on the hidden `LF-Agents` desktop: a 1920x1080 window never covers
the user's screen or takes focus, and screenshots still work there.
`--visible` starts the clients on the user's desktop instead (with `-noFocus`),
for screen capture; in-engine filming (Filming) needs neither.

```powershell
node agent-box/session.mjs roster 2             # put player id 2 on the police roster (before up)
node agent-box/session.mjs up                 # server and ONE client (the default; ready in ~12 s, two clients ~20 s)
node agent-box/session.mjs up --clients 2     # server, then clients; waits for both registration forms (only when the proof needs two players)
node agent-box/session.mjs up --hold 40       # raise this session's hold cap (20 min by default, 45 at most; it only bites while another up queues)
node agent-box/session.mjs up --clients 2 --mission playtest   # LF_PlaytestTown, harness build
node agent-box/session.mjs up --host --clients 1 --mission island --profile full   # client 1 is a LISTEN host (one process serves and plays), plus 1 joiner: see "Listen-host session"
node agent-box/session.mjs up --profile full                  # shots, filming, journey, any picture that goes in a PR (the default is lowspec: 640x360, lowest textures; docs/worktrees.md "Session profiles")
node agent-box/session.mjs up --clients 2 --res 1920x1080      # evidence size, hidden desktop (implies --profile full)
node agent-box/session.mjs up --clients 2 --visible            # on the user's desktop, for screen capture
node agent-box/session.mjs restart            # playtest: shutdown save, load, same clients rejoin
node agent-box/harness.mjs --client 1 ui      # any harness verb, aimed at one client
node agent-box/session.mjs state 2            # faction, duty, wanted, rank, cash, bank, job, org, last toast
node agent-box/session.mjs proof              # client 1 robs Roadmap_Test_Till, client 2 (police) gets the alert
node agent-box/session.mjs police-proof       # client 2 clocks in at the desk, client 1 robs the till, both read the wanted board
node agent-box/session.mjs island-cop-proof  # island (up --mission island --clients 2 --profile full): A signs up (alpha approve-on-submit), clocks in, unlocks a police UAZ; B robs the fuel till through the attendant; hands up, cuff, search, arrest, jail; A paid at clock-out
node agent-box/session.mjs murder-proof       # client 1 kills client 2 at the fuel station (wanted 3), then shoots on the square (refused); needs m_bDownedEnabled 0 in LF_Medic.conf for the run
node agent-box/session.mjs downed-proof       # M2 #255: client 1 downs client 2 (alive, INCAPACITATED, no murder); client 1 and a late-joining client 3 (`session.mjs join 3`) read it downed; the downed player's death is the murder, then the hospital respawn
node agent-box/session.mjs down               # closes every process the session started
```

- `flow arrival-chain` drives the M1-18 arrival chain on a fresh client, from form R-89 to
  the clerk's welcome.
- `up` runs from a worktree and holds a session lane lock while the server lives
  (`server-2001` on UDP 2001, or `server-2011` on 127.0.0.1:2011 when lane 1 is taken and
  free RAM allows a second session, `docs/worktrees.md` "Lanes"); `--wait` queues behind a
  test, host or other session. `down` frees it.
- The server runs the bare DebugWorld, not `LF_PlaytestTown.conf`, so the world's
  game mode keeps dev tools open and the harness passes `LF_DevGate`. On the
  playtest mission a non-admin's `stand` and `use` come back as
  `error dev_gate_closed` (LOGIC test `harness/dev-gate-dedicated`).
- `up --mission playtest` runs `LF_PlaytestTown` the way `tools\cli host start`
  does (dev gate closed, debug menu closed, host stop file) and adds
  `-scrDefine LF_HARNESS` on the server and every client. In that build the
  harness RPCs (`stand`, pose, `use`) pass their own gate
  (`LF_DevGate.HarnessBuild`, `[LFDebug:AgentHarness] stand allowed: LF_HARNESS
  build`); the debug menu stays refused. The define changes the script
  checksum, so a client without it (a real player) is refused at the door, and
  `host start` never passes it (host selftest; the suite pins
  `HarnessBuild()` false in `harness/dev-gate-dedicated`). Police and cash
  fixtures from the debug menu do not exist there.
- `restart` (playtest mission only) writes the host stop file, waits for the
  server to close after its `SHUTDOWN` save, closes the clients, boots the
  server with `-loadSessionSave`, and relaunches the same client profiles in
  the same order, 15 s apart, so player ids and the `LF_SESSION_IDENTITY`
  accounts match. It waits for `flow start for player <n>` per client.
  Then it records each client's identity from the new server log again
  (`session.mjs identity`) and fails when a client came back as another
  account (#4954).
- Server and clients pass `-noBackend` and `-scrDefine LF_SESSION_IDENTITY`.
  Without the backend every client has the NULL identity and the same Steam
  name, so the define gives each player id its own identity. The define must be
  on both sides; a mismatch is refused with `remote script source code checksum
  does not match`.
- The session dir is `%LOCALAPPDATA%\LifeFramework\session\<checkout folder>`
  (`LF_SESSION_DIR`), one per checkout, outside every worktree, with no junctions. Client logs are written when the
  client exits; read them after `down`.
- Memory: each client takes about 2.1 GB private, the server about 0.8 GB. With
  Workbench also open the server logged `Out of memory. Free system ~300 MB`
  during client load and kept running.
- Police: there is no faction screen. A police roster is the server profile's
  `LifeFramework/whitelist.txt` with the client's session identity. Seed it in the `up` that boots the
  server: `up --clients 2 --mission playtest --roster 2` (player ids, comma separated; `--seed <file>`
  copies any file into `LifeFramework/` the same way). The leg that boots the server writes the files
  right before it starts the server, on whichever machine it runs on (a `--machine lf-testbox` session
  included, which is why a roster written on this PC before `up` never reached it). `roster <id>...` on a
  live session rewrites the file and makes the server reload it within 2 s (`[LFDebug:Host] roster
  reloaded`). That client can then Clock in at `Roadmap_Police_Desk`. `proof` still
  uses the debug menu (`FactionPoliceButton`), which sets the role without the
  inventory swap. The wanted card's posters are logged on the reading client
  (`[LFDebug:WantedBoard] poster N: ...`); read the client log after `down`.
- `shot world` and `stand` move the body on the owning client (the server
  pose alone is overwritten by a remote client), so `--client <n> shot world`
  photographs from the hidden `LF-Agents` desktop. M1-25 took its village
  evidence this way (2026-11-08).

## M2 QA driver

`node agent-box/qa-m2.mjs comms|report|square|normalize` runs on a live session (`roster 2` before `up`): `comms` is payphone to dispatch board to take to the caller's toast, then a medic call to the pager card; `report` is `/report` with a flagged incident and the cooldown refusal; `square` is the spawn-square payphone (#489); `normalize` clocks any on-duty client out. Results of the 2026-11-10 run: `docs/playtest/m2-qa-2026-11-10.md`.

## Journey (multi-client)

`node agent-box/journey.mjs` (or `harness.mjs journey`, `harness.mjs report
journey`) plays the M1 journey on a running `session.mjs up --clients 2` and
writes `agent-box/reports/journey.html`. Each step is driven from a game client
the way a player does it: `stand` (facing the site), `use`, then the screen's
own buttons and fields (`click`, `type`, `wait-text`). It reads `state` on
the clients it touches before and after, judges the change, and takes
`ui-shot`s: the screens a step opens (form, ATM terminal, price list, cash
sheet, ledger) and one picture from each client it touched at the end of every
step, refusals and toasts included. The report puts the pictures beside the verdict, the state table
(changed cells marked), and every command with its result.

```powershell
node agent-box/session.mjs up --clients 2          # bare DebugWorld
node agent-box/journey.mjs                         # every step that fits the session
node agent-box/journey.mjs atm shop                # only those (arrive runs first when needed)
node agent-box/journey.mjs --list
node agent-box/session.mjs down

node agent-box/session.mjs up --clients 2
node agent-box/journey.mjs job earn atm shop --film   # in-engine: an mp4 per step + the joined run in reports/film/, linked from the report
node agent-box/session.mjs down

node agent-box/session.mjs up --clients 2 --mission playtest
node agent-box/journey.mjs job earn atm restart    # restart: save, stop, load, rejoin, compare
node agent-box/session.mjs down
```

| Step | Client | Done by | Passes when |
| --- | --- | --- | --- |
| `arrive` | 1, 2 | faction Civilian, Town, R-89 form typed and signed | both are CIVILIAN |
| `job` | 1 | `LF_JobSignUpAction` at `Roadmap_Job_Depot` | `job` is not UNEMPLOYED |
| `earn` | 1 | start run, stand at `Roadmap_Job_Drop`, drop off | cash rises |
| `fund` | 1 | debug menu `GiveCashButton` (fixture; bare DebugWorld only) | cash +1000 |
| `atm` | 1 | ATM terminal: key the amount, `DepositButton`, `wait-text DEPOSITED` | bank +amount, cash -amount (1200, or 100 when less is carried) |
| `shop` | 1 | price list `Item0Row_Action`, `PayButton` | cash falls |
| `vehicle` | 1 | `LF_VehicleBuyAction` at `Roadmap_Vehicle_Lot` (S105, 1000 from the bank) | bank -1000; "blocked" when the bank holds less |
| `give` | 1, 2 | stand at `Player<id>`, `LF_GiveCashAction`, type 50, hand over | -50 / +50 |
| `police` | 2 | debug menu `FactionPoliceButton` (fixture; bare DebugWorld only) | POLICE on duty |
| `clockin` | 2 | `LF_DutyAction` at `Roadmap_Police_Desk` (playtest only; `session.mjs roster 2` before `up`) | POLICE on duty |
| `rob` | 1, 2 | `LF_RobAction` at `Roadmap_Test_Till` (the fuel till is robbed through its attendant, `fuel-robbery-proof`) | wanted and cash rise; an on-duty officer's last toast is the robbery alert |
| `board` | 1, 2 | officer and civilian read `Roadmap_Police_WantedBoard` | officer sees "WANTED - police notices" with the robbery, civilian the public board |
| `dispatch` | 2 | read `Roadmap_Police_DispatchBoard`; the radio call came with the robbery | `dispatch` >= 1, `lastdispatch` is the robbery and place, no name |
| `ticket` | 1, 2 | officer `LF_PlayerRoleAction` on the holder, offence row 0; holder reads the card, pays at the desk | holder cash -owed, no unpaid ticket |
| `org` | 1 | org desk: type the name in the ledger's field, Sign | `org` is the new name |
| `orgc` | 3 | same at the desk for civilian C (3-client sessions only) | client 3 `org` is CellarCrew |
| `hideout` | C | ledger row `OrgHideoutRow_Action`, Take the lease | the ledger reads "Yours" |
| `stash` | C | `apples`, then `stash` (harness stand-in for the inventory drag; the member check still decides) | `stash=` +1 |
| `contraband` | C | `LF_ConvoyStartAction` at the barn, `LF_ConvoyDeliverAction` at the pub | cash +200 |
| `garage` | 1 | `park` (harness stand-in for driving), then `LF_VehicleStoreAction` at `Roadmap_Garage` | store offered, `garage=` +1 |
| `arrest` | 1, 2 | officer `LF_JailArrestAction` on client 1 | `jail=` seconds > 0 |
| `jail` | 1 | wait | in the cell, sentence counts down |
| `restart` | all | `session.mjs restart` (playtest mission only) | cash, bank, org, job, rank, stash, garage, parked unchanged; a sentence is served or loaded (server log `apply-save`) |

"C" is client 3 when the session has three clients (`up --clients 3`) and client 1 otherwise; the state line also prints `jail`, `garage` (cars stored), `parked` (plate of the car in the world) and `stash` (items in the hideout stash). `stash` and `park` are harness verbs behind the harness gate (`LF_HARNESS` build), like `apples`.

This is the harness M1-23 (#108) proves the journey with, not that proof. Police clock-in, board, dispatch, ticket, arrest and jail, and civilian C (hideout, stash, contraband) are steps since #348; the first full playtest run (2026-11-10, 3 clients) passed 21 of 21 (docs/playtest/journey-2026-11-10.md).
Debug-menu fixtures make
the bare DebugWorld run reach the car in one pass; the playtest run has no
fixtures, so a step that needs more money than a courier run pays reports
"blocked". First runs (2026-11-08): bare DebugWorld 10 of 12 (org: the desk was
still the old menu, #168), playtest restart kept cash, bank, and org but lost
the signed-up job; the `jobsignups` payload (save version 11) keeps it since.

- `session.mjs world-reset-proof` (#937, one client): rob the till, die, press Respawn; the world reset restocks the till and clears wanted. Also the demo of the playtest world reset.

## Stable client identity and rejoin

A harness client is keyed by a session slot, not by its player id: the server hands out the lowest slot
no connected player holds (`LF_PlayerIdentity.SlotOf`, logged as `[LFDebug:Account] session slot S for
player P: <uid>` and `session slot S released: player P left`), so a client that quits and rejoins is
the same account under a new player id. `session.mjs identity [n]` prints each client's player id, slot
and identity (recorded at join in `session.json`); `session.mjs rejoin <n>` closes client n, waits for the
server to release the slot, starts it again and exits 0 only when the identity is the same. A proof that
needs "the same player came back" calls it and then reads the server log (`spawning player <new id>` is a
returning account; `registration form sent` is a new one). `session.mjs rejoin-proof` is the worked example
(`up --clients 2 --mission playtest --roster 2`).

## Scratch host under the watch (#1588)

`tools\cli session crash-host-setup` needs no session: it boots its own playtest host and a plain
client, the setup a crash-then-rejoin proof (#1563) builds on. The logic is
`agent-box/proofs/_scratch-host.mjs` (`startScratchHost`, `joinPlainClient`, `registerClient`,
`readState`, `teardown`).

- **Host.** `host watch` on a scratch `LF_HOST_DIR` under
  `%LOCALAPPDATA%\LifeFramework\scratch-host\<slug>-<time>\host`. The host is a real `host start`:
  no `-scrDefine`, so `LF_HARNESS` never reaches it.
- **Port and lock.** The proof takes a pool session lane (`pool.acquireSessionLaneSync`, the queue
  `session up` waits in) and passes it down as `LF_SERVER_SLOT_HELD=<lock>:<token>`. `host start` then
  boots on that lane's port (`-addr 127.0.0.1:<port>` past lane 1) and leaves the lock with the proof,
  so a watch restart needs no new lock and never takes 2001 under a live session. The proof extends
  this checkout's session lease while it runs.
- **Client.** A game client with no `-scrDefine` (the same script checksum as the host), its own
  scratch `-profile` (its own `agent-box/command.txt`) and `-lfSession <id>`. That flag is a CLI
  parameter, not a define. The harness poll needs no define, so `ui`, `type`, `click` and `look`
  answer, and `arrive` registers the player.
- **State.** `state` is a server request behind `LF_DevGate`. A hosted header closes dev tools and
  the player is not an admin, so it answers `dev_gate_closed` by design. The proof then reads the
  scratch host's own console.log (`hostLogState`): uid, faction (the role kit), bank balance, cash
  top-ups.
- **Teardown.** By the pids it started or read from `host.json`, never by image name. Then the lane
  is released and the scratch dir removed (`LF_SCRATCH_KEEP=1` keeps it).
- **Red run.** `--no-host` starts no watch, so the client never joins and the proof fails at
  "client joined".

## Crash, then rejoin (#1563)

`tools\cli session crash-rejoin-proof` runs on the scratch host above (no session needed). It seeds the
host's `config.json` with `autosaveInterval: 30`, registers a plain client, notes the bank, waits for a save
that began after the bank line (a killed process writes no shutdown save), kills the host by the pid in
`host.json`, and judges the restart. The harness `state` verb stays refused (the dev gate), so what survived
is read from the host's console.log:

- **Before.** The player's uid, faction and last ledger bank balance.
- **Crash backup.** `backups/*-crash` holds the saves and a `crash-log` folder (the watch writes both).
- **Host back.** A new pid in `host.json` and the ready line in a new console.log.
- **Save loaded.** `save loaded:` and `applied N account record(s)` / `applied N bank account record(s)` with
  N of at least 1.
- **Rejoin.** The same client, relaunched on its own profile: `spawning player`, no `registration form sent`,
  and no `starting-bank` or `debug-topup` ledger line for the uid (a lost account would be paid again). The
  ledger prints only on a movement, so a restored account has no line after the load; the proof then holds the
  balance as unchanged. Cash is not checked: the log does not record it.
- **Red run.** `--no-restart` gives the watch `--max-restarts 0`: it records the crash and leaves the host
  down, and the proof fails at "host back".

The client needs Steam, which runs on the box (`lf-testbox`), not on every PC: run it there (the pool's
`syncAndRun`) when the local `client1/.../console.log` says `SteamAPI_Init failed`.
- `perfstress lights <on|noshadow|off> [r]` (client) turns the shadows (`noshadow`) or the whole light (`off`) off for every `LightEntity` within r m (default 80) of the character and remembers the old state; `on` restores them. `session.mjs perf-night-audit` interleaves the three states per spot and hour (`docs/perf/night-audit-2026-11-27.md`). Only meaningful on a box nothing else is loading: the pool's other sessions and Workbench jobs can pin the client at the 100 ms frame floor whatever the lights do.

# Core and pack inventory

Every folder and file group in `addons/LifeFramework/`, classified with the red
line in [`core-vs-pack.md`](core-vs-pack.md). Taken on 2026-11-08 from `main`
at `b0f5b8e`. **Batch 1 moved (#323, 2026-11-14):** the rows marked *moved* below now live in
`addons/LF_Everon1989/` at the same relative path and GUID, except the village layers, which sit in
the pack world `Worlds/Everon1989Town/Everon1989Town_Layers/` (a SubScene of the core DebugWorld,
`pack-move-spike.md` section 1). **Batch 2 moved (#323, 2026-11-14):** the supermarket prefabs and model. The other pack rows each have a core user, so they move with the batch that splits it: the bank vault kit is spawned by the core tests `LF_Test_SystemsEconomy` and `LF_Test_SystemsWorld` and placed by the core `Street_Bank.layer` (a core example vault first, with the layers); the clerk dialogue is listed by the core `LF_DialogueIndex.conf` (configs); the atmosphere sounds were named by core prefabs and layers, which now ask for sound slots (`Configs/SoundSlots/LF_SoundSlots.conf`, #323); the core slot defaults still name them, so the files move with batch 4 and the defaults become pack overlay rows; `medic_flow` is named by the core `LF_Signs.conf` (configs). **Batch 3 moved (#323, 2026-11-14):** the bank vault kit (prefabs and model; the core tests use the annex example vault `Annex_Bank_Vault`, and `Roadmap_Bank_Vault` with its hood is placed by the pack layer `Village_Buildings`) and `medic_flow` (the signs catalogue takes pack overlays; the pack's `Configs/Signs/LF_Signs_Everon1989.conf` gives the core `hospital` sign its picture). **Clerk voice split (#323, 2026-11-14):** the generator now writes a voice into the addon that owns it (`asset dialogue` on a pack patch with a `voice`), the core clerk is a neutral text-only conversation, and the Everon recordings and wording are the pack patch `LF_Dialogue_ClerkEveron.conf` with its sounds in `LF_Everon1989/Sounds/Dialogue/clerk_everon/` (moved with their GUIDs); `LF_Test_DialogueClerk` needs no voice. **Batch 4 moved (#323, 2026-11-14):** the atmosphere sounds (`Sounds/Atmosphere/`, GUIDs unchanged); the sixteen core sound slots lost their defaults and the pack overlay `Configs/SoundSlots/LF_SoundSlots_Everon1989.conf`, listed in the pack headers, fills them. The move is an M3 freeze under epic #223,
after the maintainer signs off on M1: load the pack (#322), move in batches
(#323), split the string table (#325), prove the core boots alone (#326), and
load a pre-move save (#327).

- **core:** stays in `addons/LifeFramework/`.
- **pack:** moves to `addons/LF_Everon1989/` as is, `.meta` included.
- **split:** two things in one file or group. The core keeps a neutral part,
  the pack gets the flagship part. "How a split works" in the rule doc has the
  seams.

## Headline

| Class | Rows | Files (excluding `.meta`) |
| --- | --- | --- |
| core | 89 | 932 |
| pack | 6 | 16 |
| split | 22 | 71 |

Files are the 1,019 tracked files under `addons/LifeFramework/`, `.meta` files
not counted.

Most of the tree is core already: the systems, the tests, the UI kit, base
prefabs, and DebugWorld's terrain. The flagship is concentrated in three places
that have to be split, not moved: the string table, the value `.conf` files,
and the DebugWorld village, which the tests depend on.

## What blocks the move

1. **21 test files find 23 named entities in the village.** `Roadmap_Police_Desk`,
   `Roadmap_Bank_Vault`, `Roadmap_Vehicle_S105`, `Sign_SafeZone_Spawn` and others
   live in the `Street_*`, `Signs`, and chain layers, not in the annex. Moving
   the village takes those tests with it, which breaks test 1 (delete the pack,
   every test still passes). Each fixture needs a neutral twin in the annex
   first. **Done (#323 batch 0, 2026-11-12):** `Annex.layer` holds an `Annex_*`
   twin of every fixture a test finds by name, `LF_TestAnnex` names them, and
   `validate-annex-fixtures` keeps an empty baseline (it reads nested
   `$grp` and child entities too). **Done (#323 batch 0d, 2026-11-12):** core
   Scripts no longer quote a village entity name: convoy markers carry
   `m_bDrop`/`m_bNearDrop`, the test car lot is the lot flagged
   `m_bTestCarLot`, `LF_Jail.SyncPlacedCell` re-applies the placed
   `LF_JailCellComponent`, the cash van route names its stops and van on the
   placed box, and the harness finds the stash and garage through components.
   `validate-core-village-names` keeps that list empty. The hideout the desk
   leases and contraband starts from is the door with `m_bOrganizationHideout`
   (LF_Places `OrgHideout`); its id (`Roadmap_Hideout`) is a layer value and the saved key (#1055). `validate-map-independence` (#1046) now holds the
   rest of the map knowledge in core Scripts (find-by-name, world coordinates, place names)
   to a shrink-only baseline; the harness folder is exempt as dev tooling.
2. **Every config loads one hard-coded core path.** `LF_JobsConfig`,
   `LF_PoliceConfig`, `LF_SignCatalog`, `LF_GarageConfig`, `LF_SurvivalConfig`,
   `LF_RespawnConfig`, and `LF_ResourceChainCatalog` each hold a
   `static const ResourceName CONFIG_PATH = "{GUID}Configs/..."`, and
   `LF_LicensePlateManagerComponent` loads `VehicleSettings.conf` by literal. A pack
   has no way to override a value until the config layer
   (`m3-outline.md` section 2) gives them one lookup.
3. **Shop prices match by path.** `ShopPrices.conf` rules use substrings such as
   `Prefabs/Items/Roleplay/` and `Prefabs/Items/Seeds/`. A prefab that moves to
   the pack keeps its GUID but changes its path, so its price silently falls
   back to the default. Rules must match the moved paths, or match by GUID.
4. **The vehicle catalogue is script.** `LF_VehicleCatalog.c` names five vanilla
   cars and their five locked `LF_` variants as constants. The catalogue is a
   pack choice, so it needs a config list before the variants can move.
5. **The 1989 look is script.** `LF_UITheme` ("the one 1989 sheet") and
   `LF_UISkin` (paper forms, a green-phosphor ATM) hold the period palette as
   constants. Another setting cannot reskin the UI without a skin config.
6. **The playtest mission is the test world.** `LF_PlaytestTown.conf` (the
   developer playtest header) and `EL_DebugTest.conf` (the suite) both load
   `DebugWorld.ent`. The pack needs its own world that holds the village; the
   core keeps DebugWorld with the annex.

Smaller surprises: `Npc_Default_01`, the base of the duty NPC, both quest
givers, and the NPCs placed in the chain layers, wears the Soviet M88 uniform; `PoliceDutyNPC.et` has the name "Police Sergeant"
as a literal, not a string key; all three mission headers share the
`EveronLife_TitleImage` art; and several GUIDs were typed by hand in a pattern
(`E1A105BE1A000001` for `EL_S105_beige.et`, `A11CE00100000001` for the
resource-chain nodes). They are unique today, but golden rule 2 says GUIDs come
from the tool.

## Scripts (`Scripts/Game/`)

Script is core by the rule. The values and strings it hard-codes are listed
under "Hard-coded flagship values in script".

| Path | Class | Reason |
| --- | --- | --- |
| `Core/` | core | Game mode, NPC base, debug |
| `Components/` | core | Building, farming, inventory, plates |
| `Configs/` | core | Config classes |
| `Persistence/` | core | The save layer |
| `HUD/`, `UI/` | core | Generic HUD, chat panel, toasts |
| `Vehicle/`, `World/` | core | System glue |
| `Tests/` (161 files) | core | The suite |
| `Feature/ATM` | core | System |
| `Feature/Account` | core | System |
| `Feature/AgentHarness` | core | Tooling |
| `Feature/Banking` | core | Docs only |
| `Feature/Character` | core | Spawning, hand carry, inventory |
| `Feature/CharacterCreation` | core | System; the form title is a pack string |
| `Feature/Chat` | core | System |
| `Feature/Crime` | core | System; payouts move to config |
| `Feature/Debug`, `Feature/DebugWorld` | core | Test fixtures |
| `Feature/Farming` | core | Farm plots: plant, grow, harvest, save (#614) |
| `Feature/Film`, `Feature/ScreenshotCapture` | core | Tooling |
| `Feature/Gathering`, `Feature/Mining`, `Feature/Processing`, `Feature/Resources` | core | Systems; drop tables are config |
| `Feature/Hideouts` | core | System |
| `Feature/Houses` | core | System |
| `Feature/Interaction` | core | System |
| `Feature/Jobs` | core | System; pay and the taxi car move to config |
| `Feature/Level`, `Feature/License` | core | Progression systems |
| `Feature/LicensePlate` | core | System; the plate format is a generator class |
| `Feature/Money`, `Feature/Quantity` | core | System |
| `Feature/Notifications` | core | System |
| `Feature/Organizations` | core | System; prices move to config |
| `Feature/Police` | core | System and rank mechanics; caps move to config |
| `Feature/Quests` | core | Quest engine; quest content is prefab data |
| `Feature/Shop`, `Feature/Trader` | core | System |
| `Feature/Signs` | core | Sign system; titles are pack data |
| `Feature/SirenLights` | core | System |
| `Feature/Survival` | core | System |
| `Feature/Toys` | core | Jump pad |
| `Feature/UIKit` | split | The kit is core; `LF_UITheme` and `LF_UISkin` hard-code the 1989 look |
| `Feature/VehicleLock` | core | System |
| `Feature/Vehicles` | split | Lot, garage, and impound are core; `LF_VehicleCatalog` is the flagship catalogue |
| `Feature/Whitelist` | core | System; faction names come from `LF_EFactionType` (see below) |

## Prefabs

| Path | Class | Reason |
| --- | --- | --- |
| `Building/` | core | Building preview |
| `Buildings/Supermarket/` | pack, moved (batch 2) | The 1989 Everon supermarket from `tools\cli building` (ArchBuilder, `tools/buildings/supermarket/spec.json`, which now sets `"addon": "LF_Everon1989"`): the building is this server's look. Its placement left the core `Annex.layer` (`Annex_Supermarket`) for the pack layer `Village_Buildings` as `Village_Supermarket`, same coordinates; `building-proof` defaults to the new name. `Supermarket_Store.et` (#1143) is the placed one: the building plus our store components, written by the pipeline's `store` stage |
| `Characters/Core/` | core | Player and NPC bases |
| `Characters/Presets/` (3) | core | Neutral spawn bodies the game mode lists |
| `Characters/Npcs/Npc_Default_01.et` | split | Base of every NPC, dressed in the M88 uniform; core needs a neutral base |
| `Characters/Npcs/PoliceDutyNPC.et` | split | Desk NPC slot is core; "Police Sergeant" and the uniform are pack |
| `Characters/Quests/QuestGiver_Start.et` | core | Test quests |
| `Characters/Quests/QuestGiver_Clerk.et` | split | Carries the arrival story; `LF_Test_ArrivalChain` needs a neutral example |
| `Crafting/` | core | Station prefabs a system depends on |
| `Weapons/Handguns/Taser/` | split | The stun weapon `LF_Test_Stun` loads is the core's example; the police-issue taser and its strings are pack (#341) |
| `Comms/` | core | Payphone, station telephone, phone line and dispatch boards: interactables the Comms system depends on (#147). Which props are phones in the village is layer data |
| `Debug/` | core | Test fixtures |
| `Items/Core/` | core | Item bases |
| `Items/Currencies/`, `Items/Roleplay/` | core | Cash, ID card, ticket, slip, keys, handcuffs (the restraint's requirement, #664) |
| `Items/Contraband/`, `Items/HouseKeyItem.et` | core | System items |
| `Items/Food/`, `Items/Drinks/`, `Items/Seeds/` | core | Gather and survival items; neutral produce |
| `Items/Resources/` | core | Chain items |
| `MP/` | core | Game mode, chat, spawn point |
| `Particles/`, `VFX/` | core | Gather effects |
| `Police/` | core | Duty desk, jail cell, alarms, wanted board |
| `Processing/`, `Processor/` | core | Example chains and processors |
| `Props/Commercial/`, `Props/Construction/`, `Props/Hideouts/` | core | Interactables |
| `Props/Debug/` | core | Playtest-only stands (bank robbery kit, #605), gated by the debug flag |
| `Props/Signs/LF_Sign*.et` (10) | core | Generic boards and faces |
| `Props/Signs/LF_BoardFace.et` | core | The 16:9 render-target face a board draws on (wanted posters, #758) |
| `Props/Signs/EL_WhitelistSign.et` | core | Action sign |
| `Props/Signs/EL_MiningSign.et` | pack, moved (batch 1) | Soviet undermined-area warning sign; its placement left the core `MiningChain.layer` for the pack layer `Village_Signs` |
| `Prefabs/Props/Money/LF_ATM.et`, `Assets/Props/Money/ATM/` | core | The cash machine (a free-standing 1989 kiosk against a wall): the cash-to-account boundary is what the game can do. A neutral French machine whose faces read BANQUE REGIONALE; no place name, no real bank brand. Built by `tools/assets/atm-wall/build.py` (no Meshy); where an ATM stands is the pack's (`Place_saint-philippe_atms.layer`) |
| `Props/Roleplay/SpikeStrip/` | split | The deployed strip and the folded item are the core's working deployable that `LF_Test_SpikeStrip` loads (#646); the 1989 stinger look, its place in the rank kits and the DebugWorld display strip are pack (#647) |
| `Prefabs/Props/Commercial/LF_SafeBox.et` | core | The store box safe: the vanilla `Safe_01` mesh with the heist rob, breach and `LF_HeistVaultComponent` set to the `store_box` safe type. A generic robbable shop safe: what the game can do. Where a shop gets one is the pack's |
| `Configs/Crime/LF_SafeTypes.conf` | core | The three safe tiers (`store_box`, `bank_room`, `reserve_vault`) as neutral numbers. `LF_Everon1989/Configs/Crime/LF_SafeTypes_Everon1989.conf` is the pack overlay (1989 till takings; the bank vault's $15,000 bag, refilled after 3 h, #5336) |
| `Props/Safes/LF_StoreBox.et` (in `LF_Everon1989`) | pack | The 1989 store box: inherits the core `LF_SafeBox.et` (`store_box` type) so a shop fit-out places a pack prefab and gets the pack's takings overlay. Its mesh is the vanilla olive `CabinetMetal_01` steel cabinet with its own `.emat`, because the core `Safe_01` renders plain white (#2728). Pack because the pack names it and its grid cell and test live there |
| `Props/Roleplay/BankVault/LF_BankVault_RoomDoor.et` (in `LF_Everon1989`) | pack | The vault-room door kit: the generated vault door on a meshless root with the rob, breach and `bank_room` components, for a building to fit into a room. Pack because it uses the pack's door mesh |
| `Props/Roleplay/BankVault/` (in `LF_Everon1989`) | pack | The 1989 bank vault kit, placed as `Roadmap_Bank_Vault` in the pack layer `Village_Buildings`: the round door in its frame and wall, the steel room, the deposit box wall, the cash trolley, and the assembled vault closed and open. The assembled vault carries the rob, breach and swing components and is the town bank vault (#925); `LF_BankVault_Light` is its two ceiling lights (each with a vanilla caged bulkhead fixture); `LF_BankVault_SmallRoof` is the door hood (the vanilla `SmallRoof_01` mesh); the vault room and front use a vanilla concrete material in place of the dark generated one. The gameplay components (`LF_BankVaultComponent`, `LF_BreachTargetComponent`) are core |
| `Assets/Props/Roleplay/BankVault/` (in `LF_Everon1989`) | pack | Meshes and materials of the vault kit (door generated with Meshy, `docs/credits.md`; the rest built by `tools/assets/bank-vault/build.py`) |
| `Prefabs/Props/Commercial/LF_Mannequin.et`, `LF_MannequinGarment.et`, `Assets/Props/Mannequin/` | core | Shop-window mannequin: the base-game male body and head meshes in one matte off-white material, no face texture, standing in the body's bind pose; `LF_MannequinGarment` holds one worn clothing model as a static mesh at the body origin. Display only, any store can dress one |
| `Prefabs/Props/Clothing/LF_Mannequin_*.et` (in `LF_Everon1989`) | pack | The clothing store's dressed mannequins (denim, suit, raincoat), base-game worn models and colour materials on `LF_Mannequin` |
| `Prefabs/Items/LF_TouristMap.et` (in `LF_Everon1989`) | pack | The "Tourist map of Everon": the vanilla folded paper map with the core `LF_TouristMapAction`, which pencils every live discoverable place onto the player's map as heard of (#2242, M14). Pack because the item and its name are this server's; the action and the rule are core |
| `Assets/Props/Roleplay/SpikeStrip/` | split | Mesh of the strip above (generated with Meshy, `docs/credits.md`): example in core, the police stinger in pack |
| `Resources/` | core | Ore, trees, logs |
| `Structures/` | core | Doors, jail door, bank, concrete plant |
| `Tools/` | core | Axe, pickaxe |
| `Trader/` | core | Trader bases |
| `Vegetation/` | core | Crops and fruit trees |
| `Vehicles/Core/`, `Vehicles/Test/` | core | Vehicle base and test fixtures |
| `Vehicles/LicensePlate/`, `Vehicles/SirenLights/` | core | System parts |
| `Vehicles/Wheeled/{S105,S1203,UAZ452,UAZ469,M923A1,V2101,T601}/LF_*.et` | split | Locked variants: the catalogue and liveries; core keeps one example car |
| `Vehicles/Wheeled/M151A2/` | split | The police car; core needs a police-car slot, the model is a catalogue pick |
| `Weapons/Handguns/Taser/` | split | Mesh of the stun weapon above: example in core, police-issue item in pack |
| `Configs/Vehicles/LF_VehiclePrices.conf` | split | The multiplier shape is core; the seven vehicle rows are the flagship catalogue's prices (#688, #981) |

## Configs

| Path | Class | Reason |
| --- | --- | --- |
| `Chat/` | core | Channels |
| `Core/EditorManagerCore.conf` | core | Engine setup |
| `UI/LF_UITheme.conf` | split | The theme shape (`LF_UIThemeRecord`, the reader) is core; the 1989 paper, brass and phosphor values are the flagship's look, kept as the core default until the M3 move. A pack overlay patches a theme by id (#966) |
| `Dialogue/LF_DialogueIndex.conf` | core | The dialogue registry (#957): id to file; a pack overlay adds, replaces or removes an id |
| `Dialogue/LF_Dialogue_ClerkEveron.conf` (in `LF_Everon1989`) | pack | The Everon clerk as a pack patch of the core clerk (`tools/assets/dialogue/clerk_everon/`): the Everon wording and the voiced lines, listed in the pack's mission header |
| `Dialogue/LF_Dialogue_OldMan.conf` (in `LF_Everon1989`) | pack | The old man on the bench: a pack's own full dialogue (`tools/assets/dialogue/old_man/`, #1962), voiced; flavour of this server, so the core knows nothing of it |
| `Sounds/Dialogue/old_man/` (in `LF_Everon1989`) | pack | His six recordings (ElevenLabs, voice Alder) and audio project (#1962) |
| `Prefabs/Characters/Airfield/`, `Dialogue/LF_Dialogue_FlightInstructor.conf`, `LF_Dialogue_HeliDealer.conf` and `Sounds/Dialogue/flight_instructor/`, `heli_dealer/` (in `LF_Everon1989`) | pack | The airfield's flight instructor and helicopter dealer (#5292): their outfits, voiced dialogues and index overlays; this server's people, so the core knows nothing of them |
| `Sounds/Dialogue/clerk_everon/` (in `LF_Everon1989`) | pack | The clerk's thirteen recordings and audio project (the ten from #323 batch 4, moved out of the core's `Sounds/Dialogue/clerk/`, and the three welcome lines of #1959), all ElevenLabs, voice Julien - Serious (#1959, #1015) |
| `Sounds/Dialogue/{gendarme,dockworker,dock_fishmonger,dock_chandler,passerby,relocated_walker,resident_anselme,resident_mireille,resident_store_clerk,resident_teller,shopkeeper_everon}/` and `Configs/Dialogue/LF_Dialogue_ShopkeeperEveron.conf` (in `LF_Everon1989`) | pack | The recordings and audio projects of the island NPCs that had text-only dialogues (2026-11-22, `tools/assets/dialogue/<npc>/`); the shopkeeper's is a voiced patch of the neutral core shopkeeper, listed in the mission header like `ClerkEveron` |
| `Sounds/Dialogue/dispatcher/` and `Configs/Dialogue/LF_Dialogue_Dispatcher.conf` (in `LF_Everon1989`) | pack | The dispatcher's radio lines for police calls (#4422, `tools/assets/dialogue/dispatcher/`): the voice, the place names (sign titles) and the index entry are pack; the core `LF_DispatchVoice` only looks lines up by key |
| `Configs/Dialogue/LF_Dialogue_Role<Role>.conf` (10: teller, store clerk, police, medic, mechanic, fence, townsfolk, trader, farmer, office) and their rows in `LF_DialogueIndex.conf` (in `LifeFramework`) | core | The role conversations as text-only dialogues (`tools/assets/dialogue/role_<role>/`, neutral text with term placeholders), played by `LF_Roles` for a role whose `roles.json` row names a `dialogue` (2026-11-22) |
| `Sounds/Dialogue/role_<role>_everon/` and `Configs/Dialogue/LF_Dialogue_Role<Role>Everon.conf` (9, in `LF_Everon1989`) | pack | The island's voices for the role conversations: a voiced patch of each core role dialogue, one voice per role, listed in the mission header (2026-11-22) |
| `Dialogue/LF_Dialogue_CafeOwner.conf` (in `LF_Everon1989`) | pack | The café owner Odilon Marchand's own dialogue (#1961, `tools/assets/dialogue/cafe_owner/`): the zone, the move and three pointers. Pack content: it names the story and the town's places. Not yet in the dialogue index (follow-up with her talk action) |
| `Sounds/Dialogue/cafe_owner/` (in `LF_Everon1989`) | pack | The café owner's seven recordings and audio project (#1961, ElevenLabs, voice Mariva Viva Muse) |
| `Dialogue/LF_Dialogue_NightShift.conf`, `Dialogue/LF_DialogueIndex_NightShift.conf` (in `LF_Everon1989`) | pack | The night-shift worker's (Rémi Duval) dialogue and the pack index overlay that adds the id `night_shift` (#1963) |
| `Dialogue/LF_DialogueIndex_CafeOwner.conf`, `Dialogue/LF_DialogueIndex_OldMan.conf` (in `LF_Everon1989`) | pack | Pack index overlays that add the ids `cafe_owner` and `old_man`, so the townsfolk prefabs' `LF_DialogueComponent` resolves their voiced dialogues (#2164) |
| `Dialogue/LF_Dialogue_HarbourMaster.conf`, `Sounds/Dialogue/harbour_master/` (in `LF_Everon1989`) | pack | Marcel Roux the harbour master: his full dialogue (`tools/assets/dialogue/harbour_master/`, #3050), voiced (ElevenLabs, voice LaRauque): the crate run and the harbour crates contract offer; his index overlay is `LF_DialogueIndex_HarbourMaster.conf` |
| `Sounds/Dialogue/night_shift/` (in `LF_Everon1989`) | pack | The night-shift worker's five recordings and audio project, ElevenLabs, voice Raspy (#1963) |
| `Npcs/LF_Npc_Townsfolk_ShipmentGoBetween.et`, `Dialogue/LF_Dialogue_ShipmentGoBetween.conf`, `Dialogue/LF_DialogueIndex_OldMan/LF_DialogueIndex_ShipmentGoBetween.conf`, `Residents/LF_Residents_Everon1989/LF_Residents_ShipmentGoBetween.conf` (in `LF_Everon1989`) | pack | Hugo Valmy, the shipment's go-between (#3804, story sheet #3438): his prefab, captioned dialogue, the index folder overlay that adds the id `shipment_go_between` and his resident row (pub regular). A character of this server's story; the core knows none of it. Voiced in #3809 (`tools/assets/dialogue/shipment_go_between/`, ElevenLabs voice Cyril) |
| `Sounds/Dialogue/shipment_go_between/` (in `LF_Everon1989`) | pack | Hugo Valmy's five recordings and audio project (#3809). Pack content: the voice of one character of this server |
| `Dialogue/LF_Dialogue_TallyClerk.conf` and `Sounds/Dialogue/tally_clerk/` (in `LF_Everon1989`) | pack | Marcel Brun, the container yard tally clerk (#4199, crime B4): his conversation (fee line, key line) and five recordings. Pack content: one character of this server. His body `Configs/Npcs/LF_Npc_Townsfolk_TallyClerk.et` and index fragment `Configs/Dialogue/LF_DialogueIndex_OldMan/LF_DialogueIndex_TallyClerk.conf` came with #4381 |
| `Dialogue/LF_Dialogue_CoalYardClerk.conf` and `Sounds/Dialogue/coal_yard_clerk/` (in `LF_Everon1989`) | pack | Gaston Roux, the power plant coal yard clerk (#4491): three voiced lines. Pack content: one character of this server. His body `Configs/Npcs/LF_Npc_Townsfolk_CoalYardClerk.et` and index fragment `Configs/Dialogue/LF_DialogueIndex_OldMan/LF_DialogueIndex_CoalYardClerk.conf` came with the same card |
| `Dialogue/LF_Dialogue_Registrar.conf` and `Sounds/Dialogue/registrar/` (in `LF_Everon1989`) | pack | Gaspard Perrin, the registry registrar (#4457, gangs C14): founding line, flag-wall pick and held-flag lines, six recordings. Pack content: one character of this server. His body `Configs/Npcs/LF_Npc_Townsfolk_Registrar.et` and index fragment `Configs/Dialogue/LF_DialogueIndex_OldMan/LF_DialogueIndex_Registrar.conf` |
| `Prefabs/Items/Story/LF_ContainerNineKey.et` (in `LF_Everon1989`) | pack | The container nine key Marcel sells for $400 (#4381): a place of this server. The trade itself is the core action `FeeForItem` (`Feature/Dialogue/LF_DialogueFeeTrade.c`) |
| `Prefabs/Props/Crime/LF_ContainerNine_Everon1989.et` (in `LF_Everon1989`) | pack | Container nine on the dock container yard (#4441): a vanilla 20 ft container with the short-container component set to this server's key and stock (cartons and vodka). A place of this server |
| `Npcs/LF_Npc_Townsfolk_Barkeeper.et`, `Dialogue/LF_Dialogue_Barkeeper.conf`, `Dialogue/LF_DialogueIndex_OldMan/LF_DialogueIndex_Barkeeper.conf`, `NpcOutfits/LF_Outfit_Barkeeper.conf`, `Market/LF_BuyerDemand_Bars_Everon1989.conf` and `Sounds/Dialogue/barkeeper/` (in `LF_Everon1989`) | pack | Josselin Vidal, the village barkeeper who buys cigarette cartons and vodka under the counter (#4439, crime B5; the plan's Josette). Pack content: one character, his voice and the bars' prices of this server; the outlet logic is the core `LF_CounterOutletComponent` (#4200) |
| `Dialogue/LF_Dialogue_Shopkeeper.conf` | core | A store's shopkeeper, neutral and text only (#1143, `tools/assets/dialogue/shopkeeper/`): greeting, how to pay, what the store sells, and the line a store's staff say on a walk-out. The prefab `Characters/Npcs/LF_Shopkeeper.et` is core too; the pack places it in its supermarket |
| `Dialogue/LF_Dialogue_Clerk.conf` | core | The neutral, text-only clerk conversation (generated from `tools/assets/dialogue/clerk/`, `text_only`); the Everon voice is a pack patch (#323) |
| `Weapons/Ammo/` | core | Ammunition list override the engine needs for any mod projectile, and the stun weapon's magazine config |
| `Inventory/` | core | Navigation bar |
| `NameTags/` | core | Tag rules |
| `System/` | core | Inputs, menus, key binding menu |
| `Systems/` | core | Systems and persistence configs |
| `Spawning/LF_Respawn.conf` | core | Neutral timers |
| `Survival/LF_Survival.conf` | core | Neutral rates |
| `Vehicles/VehicleSettings.conf` | core | Plate generator choice |
| `Jobs/LF_Jobs.conf` | split | Holds the flagship duty pay and benefit (decision 2026-11-08) |
| `Police/LF_Police.conf` | split | Holds the flagship ticket deadlines and caps |
| `Police/LF_WantedPosters.conf` | core | Neutral budget: 4 posters, 30 m draw radius (#758) |
| `Shop/ShopPrices.conf` | split | Flagship prices; path-matched rules |
| `Resources/ResourceChains.conf` | split | Chain shape is core; yields and prices are pack |
| `Signs/LF_Signs.conf` | split | Sign defs tests use; the titles are the village's |
| `Vehicles/LF_Garage.conf` | split | Flagship impound fee |
| `Account/LF_Characters.conf` | split | Characters per account (#331): the core supports any number and defaults to 1; the flagship's one-life rule is the pack's value |

## Language

| Path | Class | Reason |
| --- | --- | --- |
| `everonlife_localization.st` (1468 keys after #325) | split, done | Functional and neutral keys stay. 195 per-sign `LF-Sign_*` rows and the Everon-named, arrival and clerk copy moved to `LF_Everon1989/Language/lf_everon1989_localization.st`; the core keeps a neutral row under the same key (the pack's text wins when it loads) |
| `everonlife_localization.*.conf` (7) | split | Generated from the `.st`; regenerated per table |

The flavour keys that name the setting today: `LF-Sign_TownMap_*` ("Welcome to
Everon"), the registration form ("Civil Registry of Everon, Form R-89"), the ID
card ("Republic of Everon, Identity Card"), the police station line ("the
Everon police"), the org ledger ("Organization Register - 1989 ledger"), the
arrival quest's welcome text, and `EL-Keybinds_Title` ("Everon Life").

The photo identity card (#902) is core: the registry, the card sheet, the UI kit `PORTRAIT`
part, the neutral registry stamp (`Assets/UI/Illustrations/LF_IdStamp.*`, "CIVIL REGISTRY,
OFFICIAL, R-89") and `Configs/Identity/LF_PhotoIdCard.conf` (fee and show time). One piece is
flagship: the card number prefix `EV ` (`LF_PhotoIdCard.NUMBER_PREFIX`), a split. Saved card
numbers carry the prefix, so the move makes it a pack value that a server keeps for the life of
its save.

## Missions

| Path | Class | Reason |
| --- | --- | --- |
| `EL_DebugTest.conf` | core | The suite's header |
| `LF_PlaytestTown.conf` | pack, moved (batch 1) | The developer playtest header, hidden from the scenario list since #374 (`LF_Everon1989.conf` is the one listed flagship; this id still boots for `host`, `playtest`, `session --mission playtest`, the e2e `--mission playtest` and existing saves) and the one that keeps the playtest helpers on; its world is the pack world. The core suite reads the neutral fixture `LF_HostedTest.conf` (core) instead |
| `LF_PlaytestTown_Preview.{edds,jpg}` | pack, moved (batch 1) | The Workshop scenario picture of the Everon town (2026-11-10); moves with `LF_PlaytestTown.conf` |
| `LF_EveronIsland.conf` | pack | The hidden island header: MainWorld under the flagship's overlays (#2204); `EveronLifeGameMode.conf` is retired |
| `LF_HostedTest.conf` | core | Test fixture (#323 batch 1): a hosted header on DebugWorld with dev tools closed, read by `host/playtest-mission` and `harness/dev-gate-dedicated` |
| `addons/LF_Everon1989/Missions/LF_Everon1989.conf` | pack (in the pack) | The flagship header, the only scenario Workshop players see (#322, #374, #1339). It closes the playtest helpers (`m_bLF_PlaytestHelpersOff 1`) and leaves `m_bLF_FirstPlayerPolice` and `m_bLF_InstantPoliceApproval` off, so a real server gets no test cars, top-up, spawn hub or auto-police; the listen-host proof boots it. Since batch 1 it loads the pack world `Everon1989Town.ent` and uses the moved preview art. A host whose save was made on `LF_PlaytestTown.conf` keeps that header until the save is cleared |
| `EveronLife_TitleImage.{edds,jpg}` | split | Every header uses it; the core needs neutral art |

## Worlds

| Path | Class | Reason |
| --- | --- | --- |
| `DebugWorld/DebugWorld.ent`, `DebugTerrain/` | core | The flat test terrain |
| Annex layers: `Annex`, `Crimes`, `HousesKeys`, `Jobs`, `NPCs`, `PRFeatures`, `Police`, `Tests`, `WhitelistChat` | core | Every top-level entity sits inside the annex fence |
| `Factions`, `Shops` | core | Empty layers |
| `Quests` | split | One giver in the annex, the clerk on the square |
| `Village_Buildings`, `Village_Dressing`, `Village_Roads` | pack, moved (batch 1) | Vanilla buildings, props, and roads; no test names them. Now in the pack world `Everon1989Town` (SubScene of DebugWorld), with `Village_Signs` |
| `Village_PhotoScenes` | pack, town | Set dressing shot for the Workshop pictures (2026-11-15), static NPCs with no scripts: `PhotoScene_Police_Officer` (LF_Npc_Police_2, beside the police car), `PhotoScene_Hospital_Doctor` (LF_Npc_Medic_1, south of the ambulance) and `PhotoScene_Bank_Robber` (LF_Npc_Robber_1, facing the vault door). The drill once on the rob-kit chest (`PhotoScene_Bank_Drill`) is gone (#4156): it was a free working drill whose pick-up covered the kit. Enfusion layers hold no comments, so the entity names and this row are the comment |
| `Street_*` (13, with `Street_SpawnHub`) | split | Village sites that hold test-named fixtures |
| `Signs` | split | Village signs; `LF_Test_SafeZone` finds two |
| Chain layers: `AppleChain`, `CementChain`, `CrimeChain`, `FarmingChain`, `GravelChain`, `LoggingChain`, `MiningChain`, `PlumChain`, `SandChain`, `TraderChain` | split | On the village outskirts; tests find some of their nodes |
| `ATM`, `Gamemode`, `Roadmap`, `Survival`, `default` | split | Village placement of entities tests use; the game mode entity is core |
| `MainWorld/` | pack, moved (batch 1) | Vanilla Everon with the game mode, a spawn and the Eden AI world and navmesh; the apple-farm layer is gone (#2204) |

## Assets

| Path | Class | Reason |
| --- | --- | --- |
| `Buildings/Supermarket/` | pack, moved (batch 2) | Model and `.xob.meta` of the supermarket above |
| `Buildings/Materials/` | pack, moved (#1143) | ArchBuilder's `AB_*` materials over vanilla `_SharedData` textures, shared by every generated building. Only pack buildings use them, so they moved with the first one (same GUIDs); the import writes a building's materials into its own addon |
| `Crafting/` | core | Station meshes |
| `Items/` | core | Cash, ID card, food, roleplay meshes |
| `Props/CementMound/`, `Props/Military/Sandbags/` | core | Chain item textures |
| `Props/GreenScreen/` | core | Filming tooling |
| `Props/TitlePoster/` | split, mesh moved (batch 1) | The poster mesh (`titleposter.{fbx,txo,xob}`) moved; `Data/` (the Everon title texture and `.emat`) stays in the core because the core `Signs/LF_BoardFace.xob` bakes that material. A neutral board material frees it |
| `Resources/` | core | Ore and wood meshes |
| `Signs/` | core | Sign face material; `LF_BoardFace.xob`, a copy of the title poster's 16:9 quad with its own GUID (the title poster itself is pack) |
| `Tools/` | core | Axe, pickaxe |
| `UI/` | core | Stats bars, chat icons |
| `UI/Illustrations/medic_flow.*` (in `LF_Everon1989`) | pack | The hospital's CALL, TREAT, BED diagram, set on the core `hospital` sign by the pack overlay `Configs/Signs/LF_Signs_Everon1989.conf`; the `tools\cli ui-image` route that made it is core (#579) |
| `Vehicles/Attachments/`, `Vehicles/EmergencyLightsKnob/`, `Vehicles/LicensePlate/` | core | Siren and plate parts |
| `Vehicles/Wheeled/M151A2/` | split | Light-bar mount for the flagship police car |
| `World/` | core | Terrain surface |

## Other folders

| Path | Class | Reason |
| --- | --- | --- |
| `Anims/` | core | Generic carry and NPC graphs |
| `Particles/` | core | Gather effects |
| `Sounds/` | core | Siren |
| `Sounds/Atmosphere/` | pack, moved (batch 4) | The Everon town's two radio tracks and fifteen background loops (`docs/architecture/atmosphere.md`); the emitter scripts and `Prefabs/Atmosphere/` that play them are core. The core `atmo_*` sound slots have no default; the pack overlay `Configs/SoundSlots/LF_SoundSlots_Everon1989.conf` fills them |
| `Sounds/Weapons/Handguns/Taser/` | split | Sounds of the stun weapon (shot, handling, stun buzz): they follow the taser, example in core, police-issue item in pack |
| `Assets/Items/Roleplay/Drill/`, `Anims/LF/Drill/`, `Anims/Workspaces/Work/LF_DrillPush.*`, `Particles/LF/Drill_fx_bit.ptc`, `Sounds/Items/Drill/` | core | The vault drill and its scene (#340): model, push clips, sparks, motor and grinding loops. They follow `Prefabs/Items/Fence/LF_Drill.et`, the robbery's tool; the component that plays them (`Feature/AssetAnim/`) is core |
| `Assets/Items/Resources/CementBag/` | core | The cement bag item, a CC0 Poly Haven model through the source stage (`docs/asset-pipeline/sources.md`): the quarry's cement chain is core. |
| `Assets/Items/Fishing/`, `Prefabs/Items/Fishing/` | core | The fishing rod (a hand tool), bait tin and trout in three sizes (#2928): fishing is a core system (`Feature/Fishing/`, #2927); which species and spots a server has is pack data. |
| `Prefabs/Systems/Fishing/LF_FishingFloat.et`, `Assets/Items/Fishing/FishingFloat/`, `Prefabs/Props/Commercial/LF_FishCounter.et`, `LF_Chandler.et`, the FISHER rows of `Configs/Jobs/LF_Jobs.conf`, the `trout` species and `pond` table of `Configs/Fishing/LF_Fishing.conf`, the grid cell `GridWorld_Layers/Grid_slice_fi4.layer` | core | The owner-side float prop (a local entity, never replicated), the two shop counters (the outlets `fish_counter` and `chandler` are the mechanism; a pack puts its own counter models and prices on them) and the FISHER job track with its `fish_catch` XP row (#2995). The core ships one trout species with real prefabs so a bare core server's pond gives a fish the counter buys; the pack overlays the 1989 species and tables (#800). The grid cell is the proof ground, not a place on the map. |
| `Prefabs/Systems/Fishing/LF_FishingSpot.et`, the fishing rows of `Configs/Catalogue/LF_ItemCatalogue.conf` | core | The fishing-spot marker (table, radius, stock) and the catalogue rows that put the trout on the `fish_counter` outlet and the rod and bait tin on the `chandler` (#2929): the mechanism and the neutral price ladder are core; where the spots are and what a server charges is pack data (a pack overlay changes them by id). |
| `Sounds/Alarm/Robbery/`, `Prefabs/Police/LF_SiteAlarm_{Bank,Fuel,Hospital,Store,Van}*.et` | core | The site alarm of each robbery type (#740): bank bell, fuel station intruder alarm, hospital rising three-note chime (synthesised), store retail two-tone alarm (synthesised), van horn, each with a loud twin. They play through `LF_SiteAlarmComponent` and are picked by the `m_aAlarmKinds` rows of `LF_Police.conf`; the kinds' ids and offences are data, so a pack changes which robbery sounds which alarm without code |
| `Prefabs/Jobs/LF_Workplace.et` | core | The generic workplace (#1111): a desk, a punch clock with the clock-in action, `LF_WorkplaceComponent` (job id, place registration, optional NPC slot). The police and medic duty desks inherit it; a pack inherits it for its own job (`pack new --job`) |
| `Sounds/Dialogue/clerk/` | moved | Moved to `LF_Everon1989/Sounds/Dialogue/clerk_everon/`: the core clerk is text only (#323) |
| `UI/Layouts/` | core | Generic kit and screens; colours come from `LF_UITheme` |
| `LifeFramework.gproj`, `thumbnail.png` | core | Project |

## Hard-coded flagship values in script

Items to move to config, or to list as deliberately fixed, before the pack can
set them. File and constant, then the value.

| File | Constant or literal | Value | Moves to |
| --- | --- | --- | --- |
| `Feature/Jobs/LF_CivilianJob.c` | `PAY_PARCEL`, `PAY_FUEL`, `PAY_TAXI` | 40, 60, 80 | `LF_Jobs.conf` `runPays` (moved #3147; the constants are the fallback) |
| `Feature/Jobs/LF_CivilianJob.c` | `TAXI_PREFAB` | vanilla `S105_beige.et` | jobs config (catalogue pick) |
| `Feature/Jobs/LF_CivilianJob.c` | `DEPOT_PREFAB` | vanilla post office counter | jobs config |
| `Feature/Jobs/LF_JobGuards.c` | `FruitPrefab()` | apple, tomato, plum, rowan berries | jobs config |
| `Feature/Crime/LF_Contraband.c` | `PAYOUT` | 200 | crime config |
| `Feature/Crime/LF_Hospital.c` | `DEFAULT_PAYOUT`, `DEFAULT_COOLDOWN` | 200, 60 s | crime config |
| `Feature/Organizations/LF_Organization.c` | `PRICE_EXTRA_STORAGE`, `PRICE_PROCESSING_SLOT`, `PRICE_PARKED_VEHICLE` | 500, 250, 750 | org config |
| `Feature/Organizations/LF_OrgRules.c` | `FOUNDING_FEE` | 250 | org config |
| `Feature/Police/LF_PoliceRanks.c` | `PATROL_FINE_CAP`, `DUTY_SECONDS` | 1000, 3600 s | `LF_Police.conf` (it already has a cap default) |
| `Feature/Police/LF_PoliceMenu.c` | `MAX_FINE` | 5000 | `LF_Police.conf` |
| `Feature/Police/LF_FineTicket.c` | `MAX_OPEN_PER_HOLDER` | 3 | `LF_Police.conf` |
| `Feature/Vehicles/LF_VehicleCatalog.c` | seven cars and seven `LF_` variants | S105, UAZ-469, S1203, UAZ-452, M923A1, Dana 2101, Sputnik T601 | vehicles config |
| `Feature/Vehicles/LF_Garage.c` | `FALLBACK_FEE` | 250 | `LF_Garage.conf` (fallback only) |
| `Feature/Mining/LF_MiningForge.c` | `IRON_BAR`, `IRON_SECONDS` | iron bar, 5 s | resource chains |
| `Feature/UIKit/LF_UITheme.c`, `LF_UISkin.c` | palette, paper and phosphor skins | the 1989 look | a skin config |
| `Feature/Police/LF_WantedReports.c` | `GridPlace()` | "grid X-Z", described as how a 1989 map reads | fixed: neutral grid text |
| `Feature/Whitelist/LF_WhitelistManager.c` | `LF_EFactionType` | `CIVILIAN`, `POLICE`, `MILITARY`, `MAFIA` | fixed enum; display names are pack strings |
| `Prefabs/Characters/Npcs/PoliceDutyNPC.et` | `Name` | "Police Sergeant" (literal) | a pack string key |

Script holds no place names. Every user-facing string in `Feature/` is already a
`#` key; the flavour sits in the string table.
| `Dialogue/LF_Dialogue_OutpostQuartermaster.conf`, `LF_Dialogue_OutpostBuyer.conf`, `LF_Dialogue_OutpostGuard.conf`, `Sounds/Dialogue/outpost_*/` and the index fragment `Dialogue/LF_DialogueIndex_OldMan/LF_DialogueIndex_Outposts.conf` (in `LF_Everon1989`) | pack | The north outpost's three speakers (#4459, gangs O11b): quartermaster, contraband buyer and the two gate guards (one shared conversation), each with their own voice, 14 recordings in all. Pack content: people of this server; the core only plays them through `LF_DialogueComponent` |
| `Prefabs/Characters/Break/` and `Sounds/Dialogue/old_pascal/`, `break_driver/`, `break_radio/`, `Configs/Dialogue/LF_Dialogue_OldPascal.conf`, `LF_Dialogue_BreakDriver.conf`, `LF_Dialogue_BreakRadio.conf`, the index fragments `Dialogue/LF_DialogueIndex_OldMan/LF_DialogueIndex_OldPascal.conf`, `_BreakDriver.conf`, `_BreakRadio.conf` and the three dialogue ids in `Police/LF_PrisonBreak_Everon1989.conf` (in `LF_Everon1989`) | pack | The prison break cast (#5327, #5415; `tools/assets/dialogue/old_pascal`, `break_driver`, `break_radio`): Old Pascal and the driver prefabs, their voiced lines and the radio lines, and the overlay that names them; the core only owns the contact component and rows and speaks a dialogue the pack names |
| `Configs/Dialogue/LF_Dialogue_PirateRadio.conf`, `Sounds/Dialogue/pirate_radio/`, the index fragment `Dialogue/LF_DialogueIndex_OldMan/LF_DialogueIndex_PirateRadio.conf` and `m_sDialogueId` / `m_fRangeM` in `Comms/LF_PirateRadio_Everon1989.conf` (in `LF_Everon1989`) | pack | The north outpost's pirate station (#5288; `tools/assets/dialogue/pirate_radio`): the four hint recordings, with the shortwave effect baked in, and the reach of the signal. The core only owns the lookup, the listener and the speaker (`Feature/Comms/LF_PirateRadio*.c`) and plays the dialogue the pack names |

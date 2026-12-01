# Public surface

What a content pack may rely on. Everything else in the core is internal and may change
in any release. The machine list is [`public-surface.json`](public-surface.json); the check is
`tools/validation/validate-pack-manifest.mjs` (#963). Rule: [`core-vs-pack.md`](core-vs-pack.md).

## Pack manifest

A pack ships a `.conf` of class `LF_PackManifest` (flagship:
`addons/LF_Everon1989/Configs/LF_PackManifest.conf`) and its mission header names it in
`m_LF_PackManifest`.

| Field | Meaning |
|---|---|
| `m_sPackId` | the pack's addon id, for log lines |
| `m_sCoreMin` | lowest core version supported, `x.y.z`, inclusive; empty is no lower bound |
| `m_sCoreBelow` | first core version not supported, `x.y.z`, exclusive; empty is no upper bound |

When the running core (`LF_PackManifest.CORE_VERSION`) is outside the range, the core logs one
line and loads none of that mission's config overlays:

`[LFDebug:Packs] pack 'LF_Everon1989' refused: it needs core >= 0.1.0, < 0.2.0, this core is 0.3.0; its config overlays are not loaded`

A header with no manifest loads as before (the core's own test missions). A manifest that is
named but does not load as an `LF_PackManifest` also refuses.

## What is public

| Surface | Public names | Status |
|---|---|---|
| Config classes | the root `.conf` classes in `public-surface.json` `configClasses`, with their field names, plus the pack manifest and mission header | listed |
| Bus events | `Feature/<Area>/LF_<Area>Events.c` declarations | to be listed |
| Dialogue hooks and params | the dialogue config and action params | to be listed |
| Prefab slots | `LF_PrefabSlotsConfig` (`Configs/PrefabSlots/LF_PrefabSlots.conf`): a pack patches `m_Prefab` by slot id; the slot ids are the core file's `m_sSlot` rows | class listed; slot ids to be listed (#964) |
| Sound slots | `LF_SoundSlotsConfig` (`Configs/SoundSlots/LF_SoundSlots.conf`): a pack patches `m_Project` by slot id | class listed; slot ids to be listed (#323) |
| Residents | `LF_ResidentsConfig` (`Configs/Residents/LF_Residents.conf`): a pack adds, replaces or removes a resident by `m_sId` (home and work place kinds, prefab, timetable); a `replace` swaps the whole record | class listed (#2906) |
| Gang war rules and sites | `LF_OrgWarConfig` (`Configs/Organizations/LF_OrgWars.conf`): a pack sets the fee, answer window, length, cooldown and member minimum field by field; `LF_SitesConfig` (`Configs/Sites/LF_Sites.conf`): a pack adds, patches or removes a contested site by hideout id (#2687) | class listed |
| Rumors | `LF_RumorsConfig` (`Configs/Residents/LF_Rumors.conf`): a pack lists its rumor rows by `m_sId` (place id, line key, crime flag, givers); the pack file is `Configs/Residents/LF_Rumors_Everon1989.conf`, read by the pack test until the rumor overlay hook applies it in game (#4476) | class listed |
| Property plots | `LF_PropertyConfig` (`Configs/Property/LF_Property.conf`): a pack adds, patches or removes a plot by `m_sPlotId` (tier and price; #2976); the house tiers stay core | class listed |
| Prison break | `LF_PrisonBreakConfig` (`Configs/Police/LF_PrisonBreak.conf`): a pack turns the break on, sets the police weight, double rank, minimum time left, cooldown, escape term and bar field by field, and lists its extraction point place ids (`m_aExtractPointIds`, each with a name string) (#5326) | class listed |
| Prison clothes | `LF_PrisonPropertyConfig` (no core file; overlays only): a pack names the outfit a booked prisoner wears (`m_sOutfitPrefab`); empty keeps prisoners in their own clothes (#5331) | class listed |
| Commissary | `LF_CommissaryConfig` (no core file; overlays only): a pack sets the tokens a prison work shift pays and the hatch's coffee and cigarettes prices field by field; the core defaults are 1, 1 and 2 (#5664) | class listed |
| Crew robbery | `LF_CrewRobConfig` (`Configs/Crime/LF_CrewRob.conf`): a pack sets the crew minimum, take per second, cap and response window field by field (#5219) | class listed |
| Pirate radio | `LF_PirateRadioConfig` with `LF_PirateRadioRow` (pack overlay `Configs/Comms/LF_PirateRadio_Everon1989.conf`, no core file): a pack names the station frequency in kHz, the outpost that runs it, the weekday a boat week starts and one coded-line key per week (#5288) | class listed |
| Medic ranks | `LF_MedicConfig` (`Configs/Medic/LF_Medic.conf`): a pack adds, patches, replaces or removes a rung of the medic ladder by rank id (title key, pay per second, duty seconds to the next rung, kit); the core ships none, so the pack's rungs are the ladder (#3047) | class listed |
| Casualty calls | `LF_CasualtyCallConfig` (`Configs/Medic/LF_CasualtyCalls.conf`): a pack turns the generator on and lists casualty rows (`LF_CasualtyCallRow`: an `LF_Places` kind, a summary string key, a weight); fields the overlay writes replace the core value, `m_aRows` replaces the empty list (#4829) | class listed |
| Rank fleet | `LF_RankFleetConfig` (no core `.conf`): a pack lists one car prefab per police rank id; a later row for the same rank wins; the core ships no car (#4205) | class listed |
| Police helicopter | `LF_PoliceHeliConfig` (no core `.conf`): a pack names the helicopter prefab and the lowest police rank id that draws it at the hangar pad; a later overlay replaces an earlier one; the core ships no helicopter (#5734) | class listed |
| Outpost stock | `LF_OutpostStockTableConfig` (no core `.conf`): a pack lists one stock table per outpost id (rows of prefab or prefab slot, name key, price, lowest underworld tier); a later table for the same id wins; a crate with no table sells the core default stock (#4453) | class listed |
| Boat contact | `LF_BoatContactConfig` (no core `.conf`): a pack lists one row per cove spot (place id, UK weekday, hour, minute, window minutes); the core drops nothing without a row (#5287) | class listed |
| Reserve rota | `LF_ReserveRotaConfig` (no core `.conf`): a pack names the outpost id whose quartermaster sells the reserve depot's rota papers, the price, lowest underworld tier, valid days and the guard shifts (start hour, end hour, guards); the last overlay wins; without one the rota is sold nowhere (#5700) | class listed |
| Reserve job | `LF_ReserveJobConfig` (no core `.conf`): a pack sets the reserve depot job's crew, police weight on duty, vault boxes, marked cash per box and alarm window seconds; the last usable overlay wins; without one D14's numbers apply (#5707) | class listed |
| Livery shop | `LF_LiveryShopConfig` (no core `.conf`): every file of this class under an addon's `Configs/Vehicles/` adds liveries by model (catalog prefab, livery prefab, name, price, faction) and sets the respray price and bay radius (#4473) | class listed |
| Vehicle colours | `LF_VehicleColoursConfig` (`Configs/Vehicles/LF_VehicleColours.conf`, empty in the core): a pack adds, patches, replaces or removes a model's colour list by catalog prefab (name key, swatch, locked spawn prefab, price delta); the lot and the respray bay read it (#1826, #4618) | class listed |
| Medic fleet | `LF_MedicFleetConfig` (no core `.conf`): a pack lists one ambulance prefab per medic rank id; a later row for the same rank wins; the core ships no car (#4432) | class listed |
| Taxi fares | `LF_TaxiFareConfig` (`Configs/Jobs/LF_TaxiFares.conf`): a pack sets the floor, rate per metre, cap and short hop field by field (#3164) | class listed |
| Export orders | `LF_ExportOrderConfig` (no core file): a pack sets the open slots, refill minutes, level gate, job, premium, XP, late standing and its order kinds (`m_aTemplates`: goods, count, wholesale, game minutes) (#4410) | class listed |
| Supply run | `LF_SupplyRunConfig` (no core file): a pack sets the job track, level gate, XP and its lighthouses (`m_aSites`: place id, name, pay, run minutes); the drop spot component carries the site's id (#5299) | class listed |
| Trade unlocks | `LF_TradeUnlocksConfig` (no core `.conf`): a pack lists rows of trade, level 2 to 30 and a text key; a later row for the same trade and level wins (#4185) | class listed |
| Bus fares | `LF_BusStopConfig` (`Configs/Travel/LF_BusStops.conf`): a pack sets the base fare, fare per km, cap, the wait and its cap, the stop reach, cancel radius, cooldowns, pursuit radius and fade field by field | class listed |
| Market goods | `LF_MarketConfig` (`Configs/Market/LF_Market.conf`): a pack adds, patches or removes a good's price curve by the good's prefab GUID, and may switch the market on with `m_bEnabled` on the overlay root (#3018) | class listed |
| Locker rent | `LF_LockerConfig` (`Configs/Lockers/LF_Lockers.conf`): a pack sets the rent price, rent period, grace days, reclaim fee and locker weight field by field on the overlay root (#3192) | class listed |
| Loot tables | `LF_LootConfig` (`Configs/Loot/LF_Loot.conf`): a pack adds, replaces, patches (fill size, refill time) or removes a loot table by container kind `m_sKind` (#3341, #3344) | class listed |
| Delivery distances | `LF_JobsConfig` overlay root `m_fRunMinDistance` (the delivery run's least start-to-drop distance, 0 to 100000 m) and `LF_PostalRunConfig` (`Configs/Jobs/LF_PostalRun.conf`) overlay root `m_fMinDistance` (the postal van run's least distance to the far office, 50 to 20000 m): a small world sets both on its mission header (#4326) | class listed |
| Parked cars | `LF_ParkedCarConfig` (`Configs/Vehicles/LF_ParkedCars.conf`): a pack adds, patches or removes a parked civilian car by its locked prefab GUID; each parked-car marker picks one at random (#3365, #3532) | class listed |
| Fishing tables | `LF_FishingConfig` (`Configs/Fishing/LF_Fishing.conf`): a pack adds, patches, replaces or removes a species or a table by id (`m_aSpecies`, `m_aTables`; a cove is a table, a species lists its bite hours); rods, baits and the global numbers stay core (#3451) | class listed |
| Crops | `LF_CropCatalogue` (`Configs/Farming/LF_Crops.conf`): a pack adds, patches or removes a crop by `m_sCropId` (seed, growth and water window, harvest item and yield, two or more stage prefabs; a crop with a blank stage is dropped; #3176) | class listed |
| Premium buyers | `LF_BuyerDemandConfig` (`Configs/Market/LF_BuyerDemand.conf`): a pack adds, patches or removes a buyer's demand row by buyer id plus good (price, cap, refill per hour, optional curve good; #3267, #3269) | class listed |
| Market stalls | `LF_StallConfig` (`Configs/Market/LF_Stalls.conf`): a pack sets the root fields on an overlay (`m_bEnabled`, market day (0 is every day), hours, fee, listing and price limits, cut); a field it leaves out stays core (#3182) | class listed |
| Dirty money | `LF_LaunderConfig` (`Configs/Crime/LF_Launder.conf`): a pack sets the dirty-money switch, buyer period, cut, batch size and time, daily cap and informant fee and tier field by field; `LF_BuyerPrices` (`Configs/Crime/LF_BuyerPrices.conf`): a pack sets the reach and repeat gap and adds or replaces a price row by the chain good's prefab (#2922) | class listed |
| Courses | `LF_QualificationConfig` (`Configs/Qualifications/LF_Qualifications.conf`): a pack adds, patches or removes a course by id (faction, minimum rank, fee, study minutes, unlocks) (#3436) | class listed |
| Licence seizure | `LF_LicenceSeizureRules` (`Configs/Crime/LF_LicenceSeizure.conf`): a pack adds, patches or removes the rule a crime code takes licences by, with its ban days (#3436) | class listed |
| Clinic shortage | `LF_ClinicShortageConfig` (no core file; the field defaults are the core values): a pack lists one whole overlay to set the shortage time, the counter price percent, the clinic revive percent, the clinic radius and the outlet ids it raises; the last overlay wins (#4445) | class listed |
| Hospital cabinet loot | `LF_HospitalLootConfig` (no core file; with none the core default haul stays): a pack lists one whole overlay of lines (prefab, count, narcotic flag) for what a robbed cabinet yields; the last overlay wins (#4447) | class listed |
| Pharmacy presence | `LF_HospitalPresenceConfig` (no core file; the field defaults are the core values): a pack lists one whole overlay to set who must be on duty before the pharmacy cabinet opens (min medics, min police), its big-job cooldown and the lock hold after arming; the last overlay wins (#4446) | class listed |
| Compartment cars | `LF_VehicleCompartmentConfig` (`Configs/Vehicles/LF_VehicleCompartments.conf`): a pack names the vehicle prefabs that take a hidden compartment, its size and the chop-shop fitting price (#3436) | class listed |
| Crew robbery | `LF_CrewRobConfig` (`Configs/Crime/LF_CrewRob.conf`): a pack sets the minimum crew, take per second, take cap, police response window and idle time-out field by field (#5219) | class listed |
| Heist jobs | `LF_HeistConfig` (`Configs/Crime/LF_Heist.conf`): a pack adds a job by site id, with a clock, a police minimum and ordered stage rows (kind door, vault or getaway, plus the world id it binds to); `LF_HeistKinds` names the components and gates the kinds resolve to (#3414) | class listed |
| Fuel stock | `LF_FuelConfig` (`Configs/Fuel/LF_Fuel.conf`): a pack turns fuel stock on and sets the prices, delivery load, depot wholesale, tanker prefab and each station's capacity and starting litres by station id (#3331) | class listed |
| Recycle recipes | `LF_RecycleConfig` (`Configs/Processing/LF_Recycle.conf`): a pack adds a recipe by catalogue item id, a return percent (1 to 99) and the parts it breaks into; the load check refuses a recipe worth as much as the item (#3347, #3351) | class listed |
| Quest giver quests | `LF_QuestGiverConfig` (`Configs/Quests/LF_QuestGiverTable.conf`): a pack adds quests to a giver already in the world by giver id (`m_sGiverId`); a quest id the giver already has is refused (#3124, first used by the Everon clerk's settling-in chain, #3125) | class listed |
| What to do next | `LF_ActivityConfig` (`Configs/Activities/LF_Activities.conf`): a pack adds, patches (whole) or removes an activity by id (`m_sId`): name, pitch, pay an hour, place, gates and its guided steps (`LF_ActivityStep`); the core file has no rows | class listed |
| Terms list | `LF_TermsConfig` (`Configs/Terms/LF_Terms.conf`): a pack patches a term's forms by id, each form a key in its own table; the term ids are the core file's `m_sId` rows | class listed; term ids to be listed (#958) |
| Events | `LF_EventsConfig` (`Configs/Events/LF_Events.conf`): a pack adds, patches or removes an event by id (#1952); a pack may also ship `LF_EventScene`, `LF_EventPrecondition`, `LF_EventDispatchSeize` and `LF_EventMemorial` confs for its events (#1957, #3785, #3806) | classes listed |
| Systems list | the system ids the owner switches on and off | to be listed (#960) |

A surface not yet listed is internal until it is. Adding a name is free; removing or renaming
one is covered below.

## Changing the surface

- A pack's `.conf` files may only use root classes that are listed. `validate` fails on a pack
  `.conf` whose root class is a core `LF_` class that is not.
- `public-surface-baseline.json` holds every name released so far. A name that is in the
  baseline and in neither `configClasses` nor `deprecated` is a removed public name, and
  `validate` fails on it.
- To retire a name, move it from `configClasses` to `deprecated` as
  `{ "name": "LF_OldConfig", "replacement": "LF_NewConfig", "since": "0.2.0", "removeIn": "0.3.0" }`
  and keep it working for one minor version, logged once at boot. Add a line to the release
  notes. Once `removeIn` has shipped, the entry and its baseline name go together.
- Every listed class must still be declared in core script, so a rename that forgets the list
  fails too.

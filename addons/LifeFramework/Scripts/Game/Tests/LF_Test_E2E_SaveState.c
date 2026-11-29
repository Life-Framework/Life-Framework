// red-proof: e2e/pass1-write-save, Observed 2026-11-08 with `tools\cli test --no-build --tier all`: skipping
// manager.SaveGame() failed it with `[LFTEST] FAIL e2e/pass1-write-save`,
// `- SaveGame() accepts the manual save request`. Restored; green.
// e2e/pass2-verify-load (save version 5), observed 2026-11-07 with `tools\cli wt e2e restart-safety`:
// dropping order.Insert("jail") and writing version 4 left pass 1 green and failed
// pass 2 with `SUMMARY tier=persistence passed=7 failed=1 total=8`,
// `[LFTEST] FAIL e2e/pass2-verify-load`,
// `[LFTEST]   - e2e prisoner is still serving after the save load`. Restored; both
// passes green again.
// e2e/pass2-verify-load (save version 6, carried inventory), observed 2026-11-08 with
// `tools\cli wt e2e m1-04-carried-inventory`: with the LifeFramework.conf stack config still on
// `ParentHandling "Ignore always"` the engine saved the pocket MoneyStack as a root and
// self-spawned it on the ground, failing pass 2 with `[LFTEST] FAIL e2e/pass2-verify-load`,
// `- no 237 cash stack came back in the world on its own (no dupe) (expected 0, got 1)`.
// Stacks now save with their parent; both passes green.
// e2e/pass2-verify-load (save version 7, progression), observed 2026-11-08 with
// `tools\cli wt e2e m1-10-progression`: DeserializeStore stopping one payload early
// (`index >= version - 1`) left pass 1 green and failed pass 2 with
// `SUMMARY tier=persistence passed=10 failed=1 total=11`,
// `- e2e courier is still level 2 after the save load (expected 2, got 1)`,
// (#4607, pre-move: the main guard's `e2e --pre-move 502ebf39` failed pass 2 with `- e2e courier is still level 2
// after the save load (expected 2, got 3)`: the ref seeds 500 XP, the 30-level curve reads it as level 3. The exact
// level now needs COURIER_CURVE_FLAG; pre-move and plain e2e green on 2026-11-23.)
// `- e2e senior officer stays senior after the save load (expected 1, got 0)`,
// `- e2e turned-in quest stays done after the save load`. Restored; both passes green.

// e2e/pass2-verify-load (save version 27, organization ranks, #750a), observed 2026-11-12 with
// `tools\cli wt e2e m3-org-rights`: the rank masks did not survive (persist/character-slots, before
// this test, re-applied a version 23 save of the live store) and pass 2 failed with
// `- e2e officer keeps the territory right only orgranks holds`, `- e2e member stays without the stash right`.
// The legacy-loading tests now put the organizations back; both passes green, and green with --legacy-save.

// e2e/pass2-verify-load (save version 28, job XP, #749), observed 2026-11-12 with
// `tools\cli wt e2e m3-job-levels`: the shutdown save held 2 job xp rows instead of 4 (tests after
// this one reloaded "progression" or an older save, which seeds only CIVILIAN and DELIVERY) and
// pass 2 failed with `- e2e farmer xp survives the restart (expected 120, got 0)` and
// `- e2e miner xp survives the restart (expected 650, got 0)`. LF_TestLegacySnapshot and the
// progression tests now put the job XP back; both passes green, and green with --legacy-save.
// e2e/pass2-verify-load (save version 29, wanted looks, #758), observed 2026-11-13 with
// `tools\cli wt e2e board-looks-save`: a legacy-loading test after this one reloaded a version 23
// save of the live store, which has no "wantedlooks", and pass 2 failed with
// `- e2e the robber's look survives the restart (expected '9B5BB216CC7FF18E|1=9F546CCA2582D16F', got '')`.
// LF_TestLegacySnapshot now puts the crime reports back; both passes green, and green with --legacy-save.
[LF_TestInfo(LF_TestTier.PERSISTENCE)]
class LF_Test_E2E_SaveStateWrite : LF_Test
{
	//! Set on the courier by this pass 1 (#4607): its XP was seeded on the 30-level DELIVERY curve. The pinned
	//! --pre-move ref seeds the old curve's level 2 (500 XP), which this curve reads as a different level.
	static const string COURIER_CURVE_FLAG = "e2e-delivery-curve-4596";

	protected static const string ACCOUNT_UID = "e2e-uid";
	protected static const string SLOTS_UID = "e2e-slots-uid";
	protected static const string CARRIED_CHARACTER_ID = "e2e-carried-character";
	protected static const string SERIAL_BUYER_UID = "e2e-serial-buyer";
	protected static const string COURIER_UID = "e2e-courier";
	protected static const string OFFICER_UID = "e2e-officer";
	protected static const string DUTY_UID = "e2e-duty-officer";
	protected static const string MEDIC_UID = "e2e-duty-medic";
	protected static const string DUTY_CASH_UID = "e2e-duty-cash-officer";
	//! Cash the mid-shift officer left in the duty locker at the save (#5148).
	protected static const int DUTY_LOCKER_CASH = 100;
	protected static const string INTRO_KNOWER_UID = "e2e-intro-knower";
	protected static const string GARAGE_OWNER_UID = "e2e-garage-owner";
	protected static const string GARAGED_ID = "e2e-garaged-car";
	protected static const string STREET_ID = "e2e-street-car";
	//! Playtime (#692, save version 26): 90 min on police duty in two stretches and 30 min civilian.
	static const string PLAYTIME_UID = "e2e-playtime-account";
	//! Grace clock (#2443, "graceclock" payload, save version 48): 7 minutes of one character's own play.
	static const string GRACE_KEY = "e2e-grace-character";
	//! Held cargo deposit (#2408, #2481, "jobruns" payload, save version 49): a courier mid-run with 150 held.
	static const string DEPOSIT_UID = "e2e-deposit-courier";
	static const int DEPOSIT_HELD = 150;
	//! Job levels (#749, "joblevels" payload, save version 28): XP in three jobs, one of which
	//! (CIVILIAN) the progression record's pre-#749 single level also carries.
	static const string JOBS_UID = "e2e-job-levels";
	//! Organization ranks (#750a, "orgranks" payload, save version 27): a founder, an officer
	//! promoted face to face, and a member, with masks the four saved bools cannot hold.
	static const string ORG_NAME = "E2E Ladder";
	static const string ORG_FOUNDER = "e2e-org-founder";
	static const string ORG_OFFICER = "e2e-org-officer";
	static const string ORG_MEMBER = "e2e-org-member";
	static const ResourceName JUICE_PREFAB = "{1DBD99E6347DE1AD}Prefabs/Items/Drinks/AppleJuice.et";
	//! The look on the robbery report (#758, "wantedlooks" payload, save version 29): the robber's
	//! character and jacket as GUIDs, for the portrait on the wanted board's face.
	static const string WANTED_LOOK = "9B5BB216CC7FF18E|1=9F546CCA2582D16F";
	//! The holder of the identity card in the carrier's pocket (#902, "idcards", save version 30).
	static const string ID_HOLDER = "e2e-card-holder";
	//! The time on the robbery's case (#148, "caseboard" payload, save version 31).
	static const string CASE_TIME = "14:05";
	//! The garaged car's state (#752a, "vehiclestate" payload, save version 33).
	static const int VEHICLE_TOWED_AT = 1800000000;
	static const int VEHICLE_INSPECTED_AT = 1800000600;
	static const int VEHICLE_COMPARTMENT = 1;
	//! The ladder organization's leased site and its held ground (#751, "heldground" payload, save version 34).
	static const string HELD_SITE = "e2e-held-ground-site";
	static const int HELD_SECONDS = 3600;
	static const int HELD_POINTS = 12;
	//! A second site the same organization holds as captured ground (#2816, "tenancy" payload, save version 58).
	static const string CAPTURED_SITE = "e2e-captured-site";

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "e2e/pass1-write-save";
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		SCR_BaseGameMode gameMode = SCR_BaseGameMode.Cast(GetGame().GetGameMode());
		ctx.NotNull(gameMode, "the DebugWorld game mode resolves for the save trigger");
		if (!gameMode)
			return;

		LF_PersistenceManagerComponent manager = LF_PersistenceManagerComponent.Cast(gameMode.FindComponent(LF_PersistenceManagerComponent));
		ctx.NotNull(manager, "the game-mode entity carries LF_PersistenceManagerComponent for the save trigger");
		if (!manager)
			return;

#ifdef LF_E2E_LOAD_BOOT
		// The reload boot must not re-seed: re-establishing the contract here would
		// mask a broken load by overwriting whatever the save restored.
		ctx.Pass("save state established by the save boot and loaded by this boot");
#else
		// The save boot seeds the contract directly instead of depending on the
		// narrative test: later all-tier tests (rob-reward, banking) reset the
		// account managers, and an async manual save can complete after those
		// resets. Seeding here plus the blocking shutdown save on graceful close
		// captures exactly the 300/1/CIVILIAN contract the loop must reach.
		// The deposit below is recorded by the money ledger (save version 14) and must survive the restart.
		LF_Ledger.EnsureSubscribed();
		LF_ATMManager atmManager = LF_ATMManager.GetInstance();
		LF_BankAccount bank = atmManager.CreateAccount(ACCOUNT_UID);
		ctx.NotNull(bank, "e2e bank account created for the save");
		if (bank)
		{
			ctx.True(atmManager.Deposit(ACCOUNT_UID, 300), "e2e bank balance 300 deposited for the save");
			ctx.Equal(300, atmManager.GetAccount(ACCOUNT_UID).GetBalance(), "e2e bank balance reads 300 before the save");
		}

		LF_PlayerAccountManager playerAccounts = LF_PlayerAccountManager.GetInstance();
		LF_PlayerAccount account = playerAccounts.GetOrCreate(ACCOUNT_UID);
		ctx.NotNull(account, "e2e player account created for the save");
		if (account)
		{
			account.SetWantedLevel(1);
			account.SetFaction(LF_Faction.CIVILIAN);
			playerAccounts.SaveAndReleaseAccount(account);
		}

		// A serving sentence rides the "jail" payload (save version 5) across the restart.
		array<ref LF_JailRecord> sentences = LF_Jail.ExportAll();
		sentences.Insert(LF_JailRecord.Create(ACCOUNT_UID, 3600, true));
		LF_Jail.ApplyAll(sentences);
		ctx.True(LF_Jail.IsServing(ACCOUNT_UID), "e2e prisoner is serving before the save");

		// An incident rides the "incidents" payload (save version 13); the reload boot queries it.
		LF_IncidentLog.Append(LF_IncidentConfig.KIND_DEATH, System.GetUnixTime(), ACCOUNT_UID, "e2e-killer", Vector(4321, 0, 1234), 0, "e2e-rifle", true);

		// A carried inventory rides the "carried" payload (save version 6). The character stays
		// alive in the world through the shutdown save, so the reload boot also sees whether the
		// engine brings its items back on its own (a dupe next to the restored snapshot).
		IEntity carrier = LF_TestCarriedInventoryKit.SpawnLoaded(ctx);
		LF_TestDebrisProbe.Keep(carrier);
		// A stamped drill rides in the backpack (#470): its serial must survive the restart on the item.
		if (carrier)
		{
			ctx.Equal(1, LF_InventoryUtils.AddAmount(carrier, LF_Bank.DRILL_PREFAB, 1), "e2e carried drill added before the save");
			InventoryStorageManagerComponent carrierManager = LF_InventoryUtils.GetResponsibleStorageManager(carrier);
			array<IEntity> carriedDrills = LF_InventoryUtils.FindItemsByPrefab(carrierManager, LF_Bank.DRILL_PREFAB);
			LF_SerialComponent drillStamp;
			if (!carriedDrills.IsEmpty())
				drillStamp = LF_SerialComponent.Cast(carriedDrills[0].FindComponent(LF_SerialComponent));

			ctx.NotNull(drillStamp, "e2e carried drill has a serial component");
			if (drillStamp)
			{
				string drillSerial = LF_FenceSerials.Issue(SERIAL_BUYER_UID, LF_Bank.DRILL_PREFAB);
				ctx.True(drillStamp.SetSerial(drillSerial), "e2e carried drill is stamped before the save");
			}

			// The same drill is flagged stolen (#1855): the flag must survive the restart ("itemstolen").
			if (!carriedDrills.IsEmpty())
			{
				LF_StolenGoods.Mark(carriedDrills[0]);
				ctx.True(LF_StolenGoods.IsStolen(carriedDrills[0]), "e2e carried drill is flagged stolen before the save");
			}

			LF_WantedReports.Add(SERIAL_BUYER_UID, LF_WantedReports.OFFENCE_ROBBERY, "", "", "Bank", false);
		}

		// An unpaid tag rides "storeunpaid" (#479): the carrier pockets a juice off the general store
		// shelf and stays inside the store through the shutdown save, so the exit sweep leaves it alone.
		LF_StoreComponent tagStore = LF_Stores.Find("general_store");
		ctx.NotNull(tagStore, "e2e general store is placed for the unpaid tag");
		if (carrier && tagStore)
			PocketUnpaidJuice(ctx, tagStore, carrier);

		// An identity card rides in the pocket (#902): its number on the item ("itemserials"), what
		// is printed and the photo in the registry ("idcards", save version 30).
		if (carrier)
		{
			ctx.True(LF_IdCard.Grant(carrier, ID_HOLDER, "Ada", "Register", 33), "e2e carrier is handed an identity card before the save");
			LF_PhotoIdRow cardRow = LF_PhotoIdCard.Current(ID_HOLDER);
			ctx.True(cardRow != null && !cardRow.m_sLook.IsEmpty(), "e2e the card's row holds the photo before the save");
			LF_Debug.Info(LF_PhotoIdCard.FEATURE, "e2e save: identity card " + LF_IdCard.NumberOf(LF_IdCard.FindShown(carrier, ID_HOLDER)));
		}

		// A house key bound to a house rides in the pocket (#2410): its binding must survive the restart
		// ("itemkeys", save version 46).
		if (carrier)
		{
			IEntity houseKey = LF_Utils.SpawnEntityPrefab(LF_Test_E2E_SaveStateVerify.HOUSE_KEY_PREFAB, carrier.GetOrigin());
			LF_KeyComponent houseKeyComponent;
			if (houseKey)
				houseKeyComponent = LF_Component<LF_KeyComponent>.Find(houseKey);
			ctx.NotNull(houseKeyComponent, "e2e a house key spawns for the carrier");
			if (houseKeyComponent)
			{
				houseKeyComponent.SetHouseIdentifier(LF_Test_E2E_SaveStateVerify.HOUSE_KEY_HOUSE);
				InventoryStorageManagerComponent keyStorage = LF_InventoryUtils.GetResponsibleStorageManager(carrier);
				ctx.True(keyStorage && keyStorage.TryInsertItem(houseKey, EStoragePurpose.PURPOSE_DEPOSIT), "e2e the bound house key is carried before the save");
			}
		}

		if (carrier)
			ctx.True(LF_StorageSnapshot.CaptureCarried(CARRIED_CHARACTER_ID, carrier), "e2e carried inventory captured before the save");

		// Progression rides the "progression" payload (save version 7): a level 2 courier, a
		// senior officer, and a turned-in quest.
		// SeedCourier leaves the courier signed up for parcels: the "jobsignups" payload (save version 11).
		LF_TestProgressionKit.SeedCourier(ctx, COURIER_UID);
		LF_TestProgressionKit.SeedSeniorOfficer(ctx, OFFICER_UID);
		LF_Progression.NoteTurnedIn(COURIER_UID, LF_TestProgressionKit.QUEST_ID);
		LF_Progression.NoteFlag(COURIER_UID, LF_Quiz.PASS_FLAG);
		LF_Progression.NoteFlag(COURIER_UID, COURIER_CURVE_FLAG);
		// An introduction rides the "introductions" payload (save version 8): Bea still knows Ada.
		LF_Introductions.Introduce(INTRO_KNOWER_UID, ACCOUNT_UID);
		ctx.True(LF_Introductions.Knows(INTRO_KNOWER_UID, ACCOUNT_UID), "e2e introduction known before the save");
		// The hideout stash rides the same payload under hideout:<id>. Its three items stay in the
		// placed crate through the shutdown save; the reload boot counts them there.
		IEntity stash = LF_TestHideoutStashKit.FindStash();
		ctx.NotNull(stash, "e2e hideout stash is placed");
		if (stash)
			LF_TestHideoutStashKit.SeedThree(ctx, stash);
		// Garage it to keep it (vehicles payload, save version 4): one car garaged, one left on the street.
		LF_VehicleOwnership.Register(GARAGED_ID, GARAGE_OWNER_UID, GARAGED_ID, LF_VehicleCatalog.S105, LF_VehicleCatalog.S105_LOCKED, "roadmap-lot", "EE GA 1601", "#EL-Vehicle_S105", true);
		LF_VehicleOwnership.Register(STREET_ID, GARAGE_OWNER_UID, STREET_ID, LF_VehicleCatalog.S105, LF_VehicleCatalog.S105_LOCKED, "roadmap-lot", "EE ST 1602", "#EL-Vehicle_S105", true);
		ctx.True(LF_VehicleOwnership.Store(GARAGED_ID, GARAGE_OWNER_UID), "e2e car garaged before the save");
		ctx.True(LF_VehicleOwnership.SetState(GARAGED_ID, LF_EVehicleTowState.TOWED, VEHICLE_TOWED_AT, VEHICLE_INSPECTED_AT, VEHICLE_COMPARTMENT), "e2e garaged car takes a tow, an inspection and a compartment");

		// Both duty inventories ride the carried payload (police_duty, civilian worn) and the
		// magazine rounds the itemstate payload (save version 9): clock in, pick up 2 apples,
		// leave 9 rounds, clock out. A wanted report with its identified flag rides "wanted" (10).
		LF_PlayerAccount dutyAccount = LF_TestPoliceKit.Account(DUTY_UID, true);
		IEntity dutyBody = LF_TestCarriedInventoryKit.SpawnLoaded(ctx);
		LF_TestDebrisProbe.Keep(dutyBody);
		if (dutyBody)
		{
			ctx.EqualStr("", LF_DutyLocker.ClockIn(dutyAccount, dutyBody), "e2e officer clocks in before the save");
			ctx.Equal(2, LF_InventoryUtils.AddAmount(dutyBody, LF_TestCarriedInventoryKit.APPLE_PREFAB, 2), "e2e officer picks up 2 apples on shift");
			BaseMagazineComponent magazine = LF_TestPoliceKit.FindMagazine(dutyBody);
			ctx.NotNull(magazine, "e2e police kit carries a magazine");
			if (magazine)
				magazine.SetAmmoCount(9);
			ctx.EqualStr("", LF_DutyLocker.ClockOut(dutyAccount, dutyBody), "e2e officer clocks out before the save");
		}

		// The medic duty inventory rides the same carried payload in its own slot (medic_duty, #258).
		LF_PlayerAccount medicAccount = LF_TestPoliceKit.Account(MEDIC_UID, false);
		IEntity medicBody = LF_TestCarriedInventoryKit.SpawnLoaded(ctx);
		LF_TestDebrisProbe.Keep(medicBody);
		if (medicBody)
		{
			ctx.EqualStr("", LF_DutyLocker.ClockIn(medicAccount, medicBody, LF_Faction.MEDIC), "e2e medic clocks in before the save");
			ctx.Equal(2, LF_InventoryUtils.AddAmount(medicBody, LF_TestCarriedInventoryKit.APPLE_PREFAB, 2), "e2e medic picks up 2 apples on shift");
			ctx.EqualStr("", LF_DutyLocker.ClockOut(medicAccount, medicBody, LF_Faction.MEDIC), "e2e medic clocks out before the save");
		}

		SeedLockerCash(ctx);

		LF_WantedReportRecord robbery = LF_WantedReports.Add(ACCOUNT_UID, LF_WantedReports.OFFENCE_ROBBERY, "#AR-Jacket_M88", "", "Fuel station", true);
		robbery.m_sAppearance = WANTED_LOOK;

		// The case board (#148, "caseboard" payload, save version 31): the robbery's time and one
		// pinned footprint card must come back.
		array<ref LF_CaseBoardRow> caseRows = {};
		LF_CaseBoardRow caseTime = new LF_CaseBoardRow();
		caseTime.m_iReport = robbery.m_iSequence;
		caseTime.m_sNote = CASE_TIME;
		caseRows.Insert(caseTime);
		LF_CaseBoardRow caseCard = new LF_CaseBoardRow();
		caseCard.m_iReport = robbery.m_iSequence;
		caseCard.m_iNumber = 9;
		caseCard.m_sKind = LF_Evidence.KIND_FOOTPRINT;
		caseCard.m_sNote = "#AR-Boots_Jungle";
		caseCard.m_iPinned = 1;
		caseRows.Insert(caseCard);
		LF_CaseBoard.ApplyAll(caseRows);

		// A logged evidence bag (#269) must be on file after the restart.
		LF_EvidenceLockerRow lockerRow = new LF_EvidenceLockerRow();
		lockerRow.m_iNumber = 1;
		lockerRow.m_iReport = 77;
		lockerRow.m_sOffence = LF_WantedReports.OFFENCE_ROBBERY;
		lockerRow.m_sPlace = "Fuel station";
		lockerRow.m_sKind = LF_Evidence.KIND_CASING;
		lockerRow.m_sOfficerUid = OFFICER_UID;
		array<ref LF_EvidenceLockerRow> lockerRows = {};
		lockerRows.Insert(lockerRow);
		LF_EvidenceLocker.ApplyAll(lockerRows);

		// A locker rental (#2659, "lockers" payload, save version 57) must come back with its paid-until.
		array<ref LF_LockerRentalRow> lockerRentalRows = {};
		lockerRentalRows.Insert(LF_LockerRentalRow.Create("e2e-locker-site", OFFICER_UID, 1900000000));
		LF_LockerBank.ApplyAll(lockerRentalRows);

		// A half-finished chain batch (#417) must come back: barrel 3 of the Annex_Chains_Site, 3 of 8 units in.
		LF_ChainStationComponent chainBarrel = LF_ChainStations.Find(LF_TestAnnex.CHAINS_BARREL_3);
		ctx.NotNull(chainBarrel, "e2e chain barrel 3 is placed before the save");
		if (chainBarrel)
		{
			LF_ChainStationRow chainRow = new LF_ChainStationRow();
			chainRow.m_sStationKey = LF_TestAnnex.CHAINS_BARREL_3;
			chainRow.m_sChainId = "cider";
			chainRow.m_sStepId = "press";
			chainRow.m_iWork = 3;
			chainRow.m_iNeeded = 8;
			chainBarrel.Import(chainRow);
		}

		// The general store (#202) sells two apples and a restock is not due: the saved stock is 2 of 6.
		LF_StoreComponent saveStore = LF_Stores.Find("general_store");
		ctx.NotNull(saveStore, "e2e general store is placed before the save");
		if (saveStore)
		{
			saveStore.FirstFill();
			saveStore.ForceStock("{C9D661E5B0714711}Prefabs/Items/Food/Apple.et", 2);
			ctx.Equal(2, saveStore.GetStock("{C9D661E5B0714711}Prefabs/Items/Food/Apple.et"), "e2e store apple stock reads 2 before the save");

			// A folded pile (the clothing store): four trousers, one sold, three stay piled through the save.
			saveStore.AddTestLine(LF_Test_StoreFoldedStack.TROUSERS, 4, 4, LF_Test_StoreFoldedStack.CounterPile(), 4);
			saveStore.ForceStock(LF_Test_StoreFoldedStack.TROUSERS, 3);
			ctx.Equal(3, saveStore.GetShelfCount(LF_Test_StoreFoldedStack.TROUSERS), "e2e a folded pile of three stands on the counter before the save");
		}

		// Farm plots (#614, "farmplots" payload): plot 2 is ripe, plot 3 is 80 s in (half grown), plot 1 is empty.
		LF_FarmPlotComponent ripePlot = LF_FarmPlots.Find("farm_plot_2");
		LF_FarmPlotComponent growingPlot = LF_FarmPlots.Find("farm_plot_3");
		LF_FarmPlotComponent emptyPlot = LF_FarmPlots.Find("farm_plot_1");
		ctx.NotNull(ripePlot, "e2e farm plot 2 is placed before the save");
		ctx.NotNull(growingPlot, "e2e farm plot 3 is placed before the save");
		ctx.NotNull(emptyPlot, "e2e farm plot 1 is placed before the save");
		if (ripePlot && growingPlot && emptyPlot)
		{
			LF_FarmPlotRow ripeRow = new LF_FarmPlotRow();
			ripeRow.m_sPlotKey = "farm_plot_2";
			ripeRow.m_sCropId = ripePlot.GetCropId();
			ripeRow.m_iGrownSeconds = 600;
			ripePlot.Import(ripeRow);
			LF_FarmPlotRow growingRow = new LF_FarmPlotRow();
			growingRow.m_sPlotKey = "farm_plot_3";
			growingRow.m_sCropId = growingPlot.GetCropId();
			growingRow.m_iGrownSeconds = 80;
			growingPlot.Import(growingRow);
			emptyPlot.Import(null);
			ctx.True(ripePlot.IsRipe(), "e2e plot 2 is ripe before the save");
			ctx.Equal(1, growingPlot.GetStage(), "e2e plot 3 is half grown before the save");
		}

		// Characters per account (#331): slot 1 keyed by the account uid, with its bank under that
		// uid, wanted 1 and senior rank. A normal save adds slot 2 (its own key, bank 480, wanted 4)
		// and plays it ("characters" payload, save version 24). The legacy save (--legacy-save) is
		// written at version 23 and has one character, as every save before #331 did.
		LF_PlayerAccount slotsAccount = LF_PlayerAccount.Create(SLOTS_UID);
		playerAccounts.AddToCache(slotsAccount);
		slotsAccount.AddCharacter(LF_PlayerCharacter.Create("{9B5BB216CC7FF18E}Prefabs/Characters/Core/Character_Roleplay.et", "Ada", "First", 36), true);
		slotsAccount.SetWantedLevel(1);
		slotsAccount.SetPoliceRank(LF_PoliceRanks.SENIOR);
		atmManager.CreateAccount(SLOTS_UID);
		atmManager.Deposit(SLOTS_UID, 120);
#ifndef LF_E2E_LEGACY_SAVE
		LF_PlayerCharacter slot2 = LF_PlayerCharacter.Create("{9B5BB216CC7FF18E}Prefabs/Characters/Core/Character_Roleplay.et", "Bob", "Second", 40);
		slotsAccount.AddCharacter(slot2, true);
		slotsAccount.SetWantedLevel(4);
		atmManager.CreateAccount(slot2.GetRecordKey());
		atmManager.Deposit(slot2.GetRecordKey(), 480);
		ctx.False(slot2.GetRecordKey() == SLOTS_UID, "e2e slot 2 has its own key before the save");
#endif

		// Playtime accrues per account and job through the clock's write path; the restart must keep it.
		LF_Playtime.Credit(PLAYTIME_UID, "POLICE", 3600);
		LF_Playtime.Credit(PLAYTIME_UID, "POLICE", 1800);
		LF_Playtime.Credit(PLAYTIME_UID, LF_Playtime.JOB_CIVILIAN, 1800);
		ctx.Equal(7200, LF_Playtime.Total(PLAYTIME_UID), "e2e playtime account has 2 h before the save");
		LF_GraceCharacterClock.Credit(GRACE_KEY, 420);
		ctx.Equal(420, LF_GraceCharacterClock.Seconds(GRACE_KEY), "e2e grace character has 7 min before the save");

		SeedOrgLadder(ctx);
		LF_Test_ReputationPersist.SeedE2E(ctx);
		LF_Test_GarageSlotsPersist.SeedE2E(ctx);
		LF_Test_LockerContentsPersist.SeedE2E(ctx);
		LF_Test_FurnitureStoragePersist.SeedE2E(ctx);
		LF_Test_BinEmptiesOnRestart.SeedE2E(ctx);
		// A car on the street holds an apple (#2809): the shutdown save captures its cargo into "carried".
		IEntity cargoPayer = LF_TestCharacterFixture.Spawn(ctx);
		if (cargoPayer)
		{
			LF_Test_VehicleCargoPersist.SeedE2E(ctx, cargoPayer);
			LF_TestCharacterFixture.Delete(cargoPayer);
		}

#ifndef LF_E2E_LEGACY_SAVE
		// A cargo run in progress holds a deposit ("jobruns" payload, save version 49, #2408, #2481): the
		// restart ends the run, and the load must give the deposit back to the bank (500 + 150 after) and
		// take the parcel the courier still carries out of the saved inventory (never both).
		atmManager.CreateAccount(DEPOSIT_UID);
		ctx.True(atmManager.Deposit(DEPOSIT_UID, 500), "e2e the deposit courier banks 500 before the save");
		ctx.True(LF_CivilianJob.SignUp(DEPOSIT_UID, LF_EJobType.PARCEL), "e2e the deposit courier signs up for parcels");
		ctx.True(LF_CivilianJob.StartRun(DEPOSIT_UID, LF_EJobType.PARCEL), "e2e the deposit courier starts a run before the save");
		LF_CivilianJob.RecordDeposit(DEPOSIT_UID, DEPOSIT_HELD);
		ctx.Equal(DEPOSIT_HELD, LF_CivilianJob.GetDeposit(DEPOSIT_UID), "e2e the run holds the deposit before the save");
		LF_StorageSnapshotRecord courierGear = LF_StorageSnapshotRecord.Create(DEPOSIT_UID, LF_StorageSnapshot.SLOT_CARRIED);
		courierGear.m_aItems.Insert(LF_StorageItemRecord.Create(LF_Bank.DRILL_PREFAB, 1, -1, 0, 0));
		courierGear.m_aItems.Insert(LF_StorageItemRecord.Create(LF_CivilianJob.PrefabFor(LF_EJobType.PARCEL), 1, -1, 0, 1));
		LF_StorageSnapshot.Set(courierGear);
#endif

		LF_JobLevels.Forget(JOBS_UID);
		ctx.Equal(340, LF_JobLevels.AddXp(JOBS_UID, LF_JobLevels.JOB_CIVILIAN, 340, "e2e"), "e2e worker earns 340 civilian xp before the save");
		ctx.Equal(120, LF_JobLevels.AddXp(JOBS_UID, LF_JobLevels.JOB_FARMER, 120, "e2e"), "e2e worker earns 120 farmer xp before the save");
		ctx.Equal(650, LF_JobLevels.AddXp(JOBS_UID, "MINER", 650, "e2e"), "e2e worker earns 650 miner xp before the save");

		// The async manual save is the belt; the blocking shutdown save on game
		// close (OnGameEnd) is the suspenders the reload boot loads.
		manager.SaveGame();
		ctx.True(manager.IsSaveInProgress(), "SaveGame() accepts the manual save request");
#endif
	}

	//------------------------------------------------------------------------------------------------
	//! #750a: the founder promotes the officer through the server path; the pack-style masks (the
	//! officer may manage territory, the member may not open the stash) only the "orgranks" rows hold.
	protected void SeedOrgLadder(LF_TestContext ctx)
	{
		LF_Organization org = LF_OrganizationManager.Create(ORG_FOUNDER, ORG_NAME);
		ctx.NotNull(org, "e2e organization founded before the save");
		if (!org)
			return;

		string orgId = org.GetId();
		ctx.True(LF_OrganizationManager.Invite(orgId, ORG_FOUNDER, ORG_OFFICER), "e2e officer-to-be joins before the save");
		ctx.True(LF_OrganizationManager.Invite(orgId, ORG_FOUNDER, ORG_MEMBER), "e2e member joins before the save");
		ctx.True(LF_OrganizationManager.Promote(orgId, ORG_FOUNDER, ORG_OFFICER), "e2e founder promotes the officer before the save");

		int officerRights = LF_OrganizationConfig.DefaultRights(LF_OrganizationConfig.RANK_OFFICER) | LF_OrgRights.Bit(LF_EOrganizationPermission.MANAGE_TERRITORY);
		array<ref LF_OrganizationRankRow> rows = {};
		rows.Insert(LF_OrganizationRankRow.Create(orgId, LF_OrganizationConfig.RANK_OFFICER, 1, officerRights));
		rows.Insert(LF_OrganizationRankRow.Create(orgId, LF_OrganizationConfig.RANK_MEMBER, 2, 0));
		LF_OrganizationManager.ApplyRanks(rows);
		ctx.True(org.Allows(ORG_OFFICER, LF_EOrganizationPermission.MANAGE_TERRITORY), "e2e officer may manage territory before the save");
		ctx.False(org.Allows(ORG_MEMBER, LF_EOrganizationPermission.USE_STASH), "e2e member may not use the stash before the save");

		// #751: the organization leases a site, opens it, and has held it an hour for 12 points.
		ctx.True(LF_Hideout.Assign(HELD_SITE, orgId), "e2e the organization leases the held site before the save");
		ctx.True(LF_Hideout.TryUnlock(ORG_FOUNDER, HELD_SITE), "e2e the founder unlocks the held site before the save");
		ctx.True(LF_Hideout.SetHeldGround(HELD_SITE, orgId, HELD_SECONDS, HELD_POINTS), "e2e the organization holds its site before the save");
		ctx.True(LF_Hideout.HandOver(CAPTURED_SITE, orgId, "e2e"), "e2e the organization captures a second site beside its base before the save");
		LF_Test_HideoutRegistryTwoPerGang.SeedE2E(ctx, orgId);
	}

	//------------------------------------------------------------------------------------------------
	//! The carrier takes a juice off the shelf inside the store; the tag is keyed by the carried
	//! snapshot's character id (the fixture body has no player to give it a key).
	protected void PocketUnpaidJuice(LF_TestContext ctx, LF_StoreComponent store, IEntity carrier)
	{
		store.FirstFill();
		carrier.SetOrigin(store.GetOwner().GetOrigin() + "0 0.2 1.2");
		ctx.True(store.Contains(carrier.GetOrigin()), "e2e the carrier stands in the general store");
		IEntity juice = store.GetShelfItem(JUICE_PREFAB, 0);
		InventoryStorageManagerComponent storage = LF_InventoryUtils.GetResponsibleStorageManager(carrier);
		ctx.True(juice != null && storage != null, "e2e a shelf juice and the carrier's inventory resolve");
		if (!juice || !storage)
			return;

		ctx.True(storage.TryInsertItem(juice), "e2e the carrier pockets a juice off the shelf");
		store.DetectTaken();
		LF_Stores.RefreshAll();
		array<LF_StoreUnpaidItem> tags = {};
		LF_Stores.CollectFor(store.GetStoreKey(), carrier, tags);
		ctx.Equal(1, tags.Count(), "e2e the juice is tagged unpaid before the save");
		foreach (LF_StoreUnpaidItem tag : tags)
			tag.m_sCarrierKey = CARRIED_CHARACTER_ID;
	}

	//------------------------------------------------------------------------------------------------
	//! #5148: an officer clocks in with exactly DUTY_LOCKER_CASH on them and is still on duty at the
	//! save. The cash waits in the duty locker (civilian_stash); the carried police gear holds none.
	protected void SeedLockerCash(LF_TestContext ctx)
	{
		LF_PlayerAccount account = LF_TestPoliceKit.Account(DUTY_CASH_UID, true);
		IEntity body = LF_TestCarriedInventoryKit.SpawnLoaded(ctx);
		LF_TestDebrisProbe.Keep(body);
		if (!body)
			return;

		int held = LF_MoneyUtils.GetCash(body);
		if (held > 0)
			LF_MoneyUtils.RemoveCash(body, held, "test");
		ctx.Equal(DUTY_LOCKER_CASH, LF_MoneyUtils.AddCash(body, DUTY_LOCKER_CASH, "test"), "e2e the mid-shift officer carries the locker cash");
		ctx.EqualStr("", LF_DutyLocker.ClockIn(account, body), "e2e the mid-shift officer clocks in before the save");
		string characterId = account.GetActiveCharacter().GetId();
		ctx.Equal(DUTY_LOCKER_CASH, LF_DutyLocker.LockerCash(characterId), "e2e the cash is in the duty locker before the save");
		ctx.Equal(0, LF_MoneyUtils.GetCash(body), "e2e the officer on duty carries no cash before the save");
		ctx.True(account.IsOnDuty(), "e2e the officer is still on duty at the save");
	}
}

//------------------------------------------------------------------------------------------------
[LF_TestInfo(LF_TestTier.PERSISTENCE)]
class LF_Test_E2E_SaveStateVerify : LF_Test
{
	//! #2410: the carried house key and the house it opens.
	static const ResourceName HOUSE_KEY_PREFAB = "{3735389521255DBE}Prefabs/Items/HouseKeyItem.et";
	static const string HOUSE_KEY_HOUSE = "e2e-carried-key-house";

	protected static int s_iLooseApples;

	//------------------------------------------------------------------------------------------------
	protected static bool CountLooseApple(IEntity entity)
	{
		if (entity && LF_Utils.GetPrefabName(entity) == "{C9D661E5B0714711}Prefabs/Items/Food/Apple.et" && LF_InventoryUtils.GetStorageHierachyRoot(entity) == entity)
			s_iLooseApples++;

		return true;
	}

	protected static ref array<EntityID> s_aLoosePile;

	//------------------------------------------------------------------------------------------------
	protected static bool CollectLoosePile(IEntity entity)
	{
		if (entity && LF_Utils.SamePrefab(LF_Utils.GetPrefabName(entity), LF_Test_StoreFoldedStack.TROUSERS) && LF_InventoryUtils.GetStorageHierachyRoot(entity) == entity)
			s_aLoosePile.Insert(entity.GetID());

		return true;
	}

	protected static const string ACCOUNT_UID = "e2e-uid";
	protected static const string SLOTS_UID = "e2e-slots-uid";
	protected static const string CARRIED_CHARACTER_ID = "e2e-carried-character";
	protected static const string SERIAL_BUYER_UID = "e2e-serial-buyer";
	protected static const string COURIER_UID = "e2e-courier";
	protected static const string OFFICER_UID = "e2e-officer";
	protected static const string DUTY_UID = "e2e-duty-officer";
	protected static const string MEDIC_UID = "e2e-duty-medic";
	protected static const string DUTY_CASH_UID = "e2e-duty-cash-officer";
	//! Cash the mid-shift officer left in the duty locker at the save (#5148).
	protected static const int DUTY_LOCKER_CASH = 100;
	protected static const string INTRO_KNOWER_UID = "e2e-intro-knower";
	protected static const string GARAGE_OWNER_UID = "e2e-garage-owner";
	protected static const string GARAGED_ID = "e2e-garaged-car";
	protected static const string STREET_ID = "e2e-street-car";

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "e2e/pass2-verify-load";
	}

	//------------------------------------------------------------------------------------------------
	//! #331 after the restart. Slot 1 always comes back keyed by the account uid with its bank,
	//! wanted level and rank. A version 24 save also brings slot 2 back, still the one played, with
	//! its own key, bank and wanted level; a version 23 save (--legacy-save) has only slot 1.
	protected void VerifyCharacterSlots(LF_TestContext ctx)
	{
		LF_PlayerAccount account = LF_PlayerAccountManager.GetInstance().GetFromCache(SLOTS_UID);
		ctx.NotNull(account, "e2e character-slots account present after the save load");
		if (!account)
			return;

		LF_PlayerCharacter slot1 = account.GetCharacterAt(0);
		ctx.True(slot1 != null, "e2e slot 1 present after the save load");
		if (!slot1)
			return;

		ctx.EqualStr("Ada First", slot1.GetFullName(), "e2e slot 1 is the first character");
		ctx.EqualStr(SLOTS_UID, slot1.GetRecordKey(), "e2e slot 1 is keyed by the account uid after the restart");
		ctx.Equal(1, slot1.GetStanding().m_iWantedLevel, "e2e slot 1 keeps wanted 1 across the restart");
		ctx.Equal(LF_PoliceRanks.SENIOR, slot1.GetStanding().m_iPoliceRank, "e2e slot 1 stays senior across the restart");
		LF_BankAccount slot1Bank = LF_ATMManager.GetInstance().GetAccount(SLOTS_UID);
		ctx.NotNull(slot1Bank, "e2e slot 1 bank present after the save load");
		if (slot1Bank)
			ctx.Equal(120, slot1Bank.GetBalance(), "e2e slot 1 bank holds 120 after the restart");

#ifdef LF_E2E_LEGACY_SAVE
		ctx.Equal(1, account.GetCharacterCount(), "e2e the version 23 save loads one character");
		ctx.EqualStr(SLOTS_UID, account.GetActiveCharacterKey(), "e2e the old character is the one played, under the account uid");
#else
		ctx.Equal(2, account.GetCharacterCount(), "e2e both characters back after the restart");
		LF_PlayerCharacter slot2 = account.GetCharacterAt(1);
		ctx.True(slot2 != null, "e2e slot 2 present after the save load");
		if (!slot2)
			return;

		ctx.EqualStr("Bob Second", slot2.GetFullName(), "e2e slot 2 is the second character");
		ctx.EqualStr(slot2.GetId(), slot2.GetRecordKey(), "e2e slot 2 keeps its own key after the restart");
		ctx.EqualStr(slot2.GetRecordKey(), account.GetActiveCharacterKey(), "e2e slot 2 is still the one played");
		ctx.Equal(4, slot2.GetStanding().m_iWantedLevel, "e2e slot 2 keeps wanted 4 across the restart");
		ctx.Equal(LF_PoliceRanks.PATROL, slot2.GetStanding().m_iPoliceRank, "e2e slot 2 has no rank of slot 1's");
		LF_BankAccount slot2Bank = LF_ATMManager.GetInstance().GetAccount(slot2.GetRecordKey());
		ctx.NotNull(slot2Bank, "e2e slot 2 bank present after the save load");
		if (slot2Bank)
			ctx.Equal(480, slot2Bank.GetBalance(), "e2e slot 2 bank holds 480 after the restart");
#endif
	}

	//------------------------------------------------------------------------------------------------
	//! #692 after the restart: the playtime accrued before the save is back per job, not doubled. A
	//! version 23 save (--legacy-save) has no playtime payload, so the account starts at zero.
	protected void VerifyPlaytime(LF_TestContext ctx)
	{
		string uid = LF_Test_E2E_SaveStateWrite.PLAYTIME_UID;
#ifdef LF_E2E_LEGACY_SAVE
		ctx.Equal(0, LF_Playtime.Total(uid), "e2e the version 23 save has no playtime");
#else
		ctx.Equal(5400, LF_Playtime.JobSeconds(uid, "POLICE"), "e2e 90 min of police duty survive the restart");
		ctx.Equal(1800, LF_Playtime.JobSeconds(uid, LF_Playtime.JOB_CIVILIAN), "e2e 30 min civilian survive the restart");
		ctx.Equal(7200, LF_Playtime.Total(uid), "e2e the playtime total is 2 h after the restart");
		LF_Debug.Info(LF_Playtime.FEATURE, string.Format("e2e restart: %1 has %2 s (POLICE %3 s, CIVILIAN %4 s)", uid, LF_Playtime.Total(uid), LF_Playtime.JobSeconds(uid, "POLICE"), LF_Playtime.JobSeconds(uid, LF_Playtime.JOB_CIVILIAN)));
#endif
		// #2443: the character grace clock survives the restart; a save older than it seeds only real characters.
		string graceKey = LF_Test_E2E_SaveStateWrite.GRACE_KEY;
		if (LF_E2E.SaveHas("graceclock"))
			ctx.Equal(420, LF_GraceCharacterClock.Seconds(graceKey), "e2e the character grace clock survives the restart");
		else
			ctx.Equal(0, LF_GraceCharacterClock.Seconds(graceKey), "e2e a save older than graceclock has no grace clock for it");
		LF_Debug.Info(LF_Grace.FEATURE, string.Format("e2e restart: grace clock of %1 is %2 s (boot save version %3)", graceKey, LF_GraceCharacterClock.Seconds(graceKey), LF_SaveStamp.BootSaveVersion()));
		VerifyJobDeposit(ctx);
	}

	//------------------------------------------------------------------------------------------------
	//! #2408 after the restart: the run a courier was on is over, and the deposit it held is in the bank
	//! (500 banked + 150 held), not kept, and the parcel it carried is gone from the saved inventory (#2481).
	//! A save older than "jobruns" (a --legacy-save, or the --pre-move ref build, whose pass 1 never wrote
	//! the courier) holds no run and no deposit: the restart leaves none.
	protected void VerifyJobDeposit(LF_TestContext ctx)
	{
		string uid = LF_Test_E2E_SaveStateWrite.DEPOSIT_UID;
		if (!LF_E2E.SaveHas("jobruns"))
		{
			ctx.False(LF_CivilianJob.HasActiveRun(uid), "e2e a save older than jobruns has no run in progress after the restart");
			ctx.Equal(0, LF_CivilianJob.GetDeposit(uid), "e2e a save older than jobruns holds no deposit after the restart");
			LF_Debug.Info("Jobs", string.Format("e2e restart: boot save version %1 predates jobruns, no deposit to refund", LF_SaveStamp.BootSaveVersion()));
			return;
		}

#ifdef LF_E2E_LEGACY_SAVE
		ctx.False(LF_CivilianJob.HasActiveRun(uid), "e2e the version 23 save has no run in progress");
#else
		LF_BankAccount bank = LF_ATMManager.GetInstance().GetAccount(uid);
		ctx.NotNull(bank, "e2e the deposit courier has a bank account after the restart");
		if (bank)
			ctx.Equal(500 + LF_Test_E2E_SaveStateWrite.DEPOSIT_HELD, bank.GetBalance(), "e2e the held cargo deposit is refunded to the bank by the restart");

		ctx.False(LF_CivilianJob.HasActiveRun(uid), "e2e the run does not survive the restart");
		ctx.Equal(0, LF_CivilianJob.GetDeposit(uid), "e2e no deposit is held after the restart");
		LF_StorageSnapshotRecord gear = LF_StorageSnapshot.Get(uid, LF_StorageSnapshot.SLOT_CARRIED);
		ctx.NotNull(gear, "e2e the courier's carried inventory is saved");
		if (gear)
		{
			ctx.Equal(0, gear.CountPrefab(LF_CivilianJob.PrefabFor(LF_EJobType.PARCEL)), "e2e the restart took the parcel back with the deposit: never both");
			ctx.Equal(1, gear.CountPrefab(LF_Bank.DRILL_PREFAB), "e2e the rest of the courier's gear is kept");
		}

		LF_Debug.Info("Jobs", string.Format("e2e restart: %1 bank is %2 (boot save version %3)", uid, LF_ATMManager.GetOrCreate(uid).GetBalance(), LF_SaveStamp.BootSaveVersion()));
#endif
	}

	//------------------------------------------------------------------------------------------------
	//! #749 after the restart: the job XP is back and the levels derive from it. A version 23 save
	//! (--legacy-save) has no "joblevels" rows: CIVILIAN migrates from the progression record's
	//! single level, and the jobs that level never held start at 0.
	protected void VerifyJobLevels(LF_TestContext ctx)
	{
		string uid = LF_Test_E2E_SaveStateWrite.JOBS_UID;
		ctx.Equal(340, LF_JobLevels.XpOf(uid, LF_JobLevels.JOB_CIVILIAN), "e2e civilian xp survives the restart");
		ctx.Equal(3, LF_JobLevels.LevelOf(uid, LF_JobLevels.JOB_CIVILIAN), "e2e worker is civilian level 3 after the restart");
#ifdef LF_E2E_LEGACY_SAVE
		ctx.Equal(0, LF_JobLevels.XpOf(uid, LF_JobLevels.JOB_FARMER), "e2e the version 23 save has no farmer xp");
		ctx.Equal(0, LF_JobLevels.XpOf(uid, "MINER"), "e2e the version 23 save has no miner xp");
#else
		ctx.Equal(120, LF_JobLevels.XpOf(uid, LF_JobLevels.JOB_FARMER), "e2e farmer xp survives the restart");
		ctx.Equal(2, LF_JobLevels.LevelOf(uid, LF_JobLevels.JOB_FARMER), "e2e worker is farmer level 2 after the restart");
		ctx.Equal(650, LF_JobLevels.XpOf(uid, "MINER"), "e2e miner xp survives the restart");
		ctx.Equal(4, LF_JobLevels.LevelOf(uid, "MINER"), "e2e worker is miner level 4 after the restart");
#endif
		LF_Debug.Info(LF_JobLevels.FEATURE, string.Format("e2e restart: %1 CIVILIAN %2 xp level %3, FARMER %4 xp, MINER %5 xp; courier DELIVERY %6 xp level %7", uid, LF_JobLevels.XpOf(uid, LF_JobLevels.JOB_CIVILIAN), LF_JobLevels.LevelOf(uid, LF_JobLevels.JOB_CIVILIAN), LF_JobLevels.XpOf(uid, LF_JobLevels.JOB_FARMER), LF_JobLevels.XpOf(uid, "MINER"), LF_CivilianJob.GetExperience(COURIER_UID), LF_CivilianJob.GetLevel(COURIER_UID)));
	}

	//------------------------------------------------------------------------------------------------
	//! #751 after the restart: the lease and the open lock as before; the held ground is back, or with
	//! --legacy-save (a version 23 save, no "heldground" payload) the site loads unheld.
	protected void VerifyHeldGround(LF_TestContext ctx)
	{
		string site = LF_Test_E2E_SaveStateWrite.HELD_SITE;
		LF_Organization org = LF_OrganizationManager.GetByCharacter(LF_Test_E2E_SaveStateWrite.ORG_FOUNDER);
		ctx.NotNull(org, "e2e the holding organization is back after the restart");
		if (!org)
			return;

#ifdef LF_E2E_PRE_MOVE
		// --pre-move: a ref build from before #751 (its save version below the payload's) leased no
		// site and held no ground; a later ref build wrote both, checked as on a plain restart.
		if (!LF_E2E.SaveHas("heldground"))
		{
			ctx.True(LF_Hideout.HeldGroundOf(site) == null, "e2e the ref build's save has no lease on the held site");
			ctx.Equal(0, LF_Hideout.ExportHeldGround().Count(), "e2e the ref build's save loads every site unheld");
			return;
		}
#endif
		ctx.EqualStr(org.GetId(), LF_Hideout.GetOwner(site), "e2e the held site keeps its lease after the restart");
		ctx.False(LF_Hideout.IsLocked(site), "e2e the held site keeps its open lock after the restart");
		LF_HeldGroundRow held = LF_Hideout.HeldGroundOf(site);
		ctx.NotNull(held, "e2e the held site is known after the restart");
		if (!held)
			return;

#ifdef LF_E2E_LEGACY_SAVE
		ctx.EqualStr("", held.m_sHolderOrgId, "e2e the version 23 save loads the site unheld");
		ctx.Equal(0, held.m_iHoldSeconds, "e2e the version 23 save loads no hold time");
		ctx.Equal(0, held.m_iHoldPoints, "e2e the version 23 save loads no points");
#else
		ctx.EqualStr(org.GetId(), held.m_sHolderOrgId, "e2e the organization still holds its site after the restart");
		ctx.Equal(LF_Test_E2E_SaveStateWrite.HELD_SECONDS, held.m_iHoldSeconds, "e2e the hold time is kept after the restart");
		ctx.Equal(LF_Test_E2E_SaveStateWrite.HELD_POINTS, held.m_iHoldPoints, "e2e the banked points are kept after the restart");
#endif
		LF_Debug.Info("Hideout", string.Format("e2e restart: %1 lease %2 holder '%3' hold %4 s points %5", site, LF_Hideout.GetOwner(site), held.m_sHolderOrgId, held.m_iHoldSeconds, held.m_iHoldPoints));
	}

	//------------------------------------------------------------------------------------------------
	//! #2816 after the restart: the base lease stays a base, the captured site stays captured, and both are
	//! still the organization's. Callers gate this on the loaded save's version.
	protected void VerifyTenancy(LF_TestContext ctx)
	{
		LF_Organization org = LF_OrganizationManager.GetByCharacter(LF_Test_E2E_SaveStateWrite.ORG_FOUNDER);
		ctx.NotNull(org, "e2e the capturing organization is back after the restart");
		if (!org)
			return;

		ctx.EqualStr(org.GetId(), LF_Hideout.GetOwner(LF_Test_E2E_SaveStateWrite.CAPTURED_SITE), "e2e the captured site keeps its lease after the restart");
		ctx.True(LF_Hideout.IsCaptured(LF_Test_E2E_SaveStateWrite.CAPTURED_SITE), "e2e the captured site is still captured after the restart");
		ctx.False(LF_Hideout.IsCaptured(LF_Test_E2E_SaveStateWrite.HELD_SITE), "e2e the base lease is still a base lease after the restart");
		ctx.Equal(1, LF_Hideout.SitesOf(org.GetId(), true).Count(), "e2e the organization holds one captured site after the restart");
		LF_Test_HideoutRegistryTwoPerGang.VerifyE2E(ctx, org.GetId(), LF_Test_E2E_SaveStateWrite.HELD_SITE);
	}

	//------------------------------------------------------------------------------------------------
	//! #2410: the carried house key comes back bound to its house. A legacy save (--legacy-save, no
	//! build stamp) restores it unbound, as that build did; a ref build from before the house payloads
	//! (--pre-move) carried no key.
	protected void VerifyHouseKey(LF_TestContext ctx, IEntity restored)
	{
		if (!LF_E2E.SaveHas("houses"))
		{
			ctx.Pass("e2e a save older than the house payloads carries no house key");
			return;
		}

		array<IEntity> keys = LF_InventoryUtils.FindItemsByPrefab(LF_InventoryUtils.GetResponsibleStorageManager(restored), HOUSE_KEY_PREFAB);
		ctx.Equal(1, keys.Count(), "e2e the carried house key is back after the restart");
		if (keys.IsEmpty())
			return;

		LF_KeyComponent key = LF_Component<LF_KeyComponent>.Find(keys[0]);
		string bound;
		if (key)
			bound = key.GetHouseIdentifier();

		if (LF_E2E.SaveHas("itemkeys"))
			ctx.EqualStr(HOUSE_KEY_HOUSE, bound, "e2e the carried house key still opens its house after the restart");
		else
			ctx.EqualStr("", bound, "e2e a save older than itemkeys restores the house key unbound");
	}

	//------------------------------------------------------------------------------------------------
	//! #750a after the restart: the three members on their rungs, rights checked through the
	//! manager. A version 27 save brings the whole masks back from "orgranks"; a version 23 save
	//! (--legacy-save) has record version 1 organizations, so the masks come from the four bools.
	protected void VerifyOrgLadder(LF_TestContext ctx)
	{
		LF_Organization org = LF_OrganizationManager.GetByCharacter(LF_Test_E2E_SaveStateWrite.ORG_FOUNDER);
		ctx.NotNull(org, "e2e organization is back after the restart");
		if (!org)
			return;

		string founder = LF_Test_E2E_SaveStateWrite.ORG_FOUNDER;
		string officer = LF_Test_E2E_SaveStateWrite.ORG_OFFICER;
		string member = LF_Test_E2E_SaveStateWrite.ORG_MEMBER;
		ctx.EqualStr(LF_Test_E2E_SaveStateWrite.ORG_NAME, org.GetName(), "e2e organization keeps its name");
		ctx.Equal(3, org.GetMemberCount(), "e2e organization keeps its three members");
		ctx.Equal(3, org.GetRankCount(), "e2e organization keeps its three rungs");
		ctx.EqualStr(LF_OrganizationConfig.RANK_FOUNDER, org.GetRankId(founder), "e2e founder is still founder");
		ctx.EqualStr(LF_OrganizationConfig.RANK_OFFICER, org.GetRankId(officer), "e2e promoted officer is still officer");
		ctx.EqualStr(LF_OrganizationConfig.RANK_MEMBER, org.GetRankId(member), "e2e member is still member");
		ctx.Equal(0, org.RankPosition(founder), "e2e founder tops the ladder");
		ctx.Equal(1, org.RankPosition(officer), "e2e officer is the second rung");
		ctx.Equal(2, org.RankPosition(member), "e2e member is the bottom rung");
		ctx.Equal(LF_OrgRights.ALL, org.RightsOf(founder), "e2e founder holds every right");
		ctx.True(org.Allows(officer, LF_EOrganizationPermission.INVITE), "e2e officer may still invite");
		ctx.False(org.Allows(officer, LF_EOrganizationPermission.WITHDRAW), "e2e officer still may not withdraw");
		ctx.False(org.Allows(officer, LF_EOrganizationPermission.MANAGE_RANKS), "e2e officer still may not manage ranks");
#ifdef LF_E2E_LEGACY_SAVE
		ctx.False(org.Allows(officer, LF_EOrganizationPermission.MANAGE_TERRITORY), "e2e the version 23 save has no mask past the four bools");
		ctx.True(org.Allows(member, LF_EOrganizationPermission.USE_STASH), "e2e the version 23 member gets the stash every member had");
#else
		ctx.True(org.Allows(officer, LF_EOrganizationPermission.MANAGE_TERRITORY), "e2e officer keeps the territory right only orgranks holds");
		ctx.False(org.Allows(member, LF_EOrganizationPermission.USE_STASH), "e2e member stays without the stash right");
#endif
		LF_Debug.Info("Organizations", string.Format("e2e restart: %1 founder=%2 officer=%3 member=%4", org.GetName(), LF_OrgRights.Describe(org.RightsOf(founder)), LF_OrgRights.Describe(org.RightsOf(officer)), LF_OrgRights.Describe(org.RightsOf(member))));
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
#ifdef LF_E2E_LOAD_BOOT
		// The reload boot passes -scrDefine LF_E2E_LOAD_BOOT (and boots with
		// -loadSessionSave). In the save boot or a normal all-tier pass the live
		// state could satisfy these assertions with no save/load behind them, so
		// they must only run when the save was actually loaded.
		LF_BankAccount bank = LF_ATMManager.GetInstance().GetAccount(ACCOUNT_UID);
		ctx.NotNull(bank, "bank account e2e-uid present after the save load");
		if (bank)
			ctx.Equal(300, bank.GetBalance(), "bank balance 300 after the save load");

		array<ref LF_LedgerEntry> ledgerLines = {};
		LF_Ledger.Last(ACCOUNT_UID, LF_Ledger.ACCOUNT_BANK, 20, ledgerLines);
		ctx.True(ledgerLines.Count() >= 1, "the money ledger kept the e2e deposit across the restart");
		if (ledgerLines.Count() >= 1)
		{
			ctx.Equal(300, ledgerLines.Get(0).m_iDelta, "the ledger line is the 300 deposit");
			ctx.EqualStr("bank-deposit", ledgerLines.Get(0).m_sReason, "the ledger line keeps its reason");
		}

		if (bank)
			ctx.True(LF_Ledger.VerifyBank(ACCOUNT_UID, bank.GetBalance()), "the ledger rebuilds the stored bank balance after the restart");

		LF_PlayerAccount cached = LF_PlayerAccountManager.GetInstance().GetFromCache(ACCOUNT_UID);
		ctx.NotNull(cached, "player account e2e-uid present after the save load");
		if (cached)
		{
			ctx.Equal(1, cached.GetWantedLevel(), "wanted level 1 after the save load");
			ctx.Equal(LF_Faction.CIVILIAN, cached.GetFaction(), "account faction CIVILIAN after the save load");
		}

		ctx.True(LF_Jail.IsServing(ACCOUNT_UID), "e2e prisoner is still serving after the save load");
		ctx.EqualFloat(3600, LF_Jail.GetRemaining(ACCOUNT_UID), 0.01, "e2e sentence resumes with the same remaining time (an offline prisoner serves no time)");

		array<ref LF_IncidentRecord> incidents = LF_IncidentLog.Query(Vector(4321, 0, 1234), 5, 0, -1, LF_IncidentConfig.KIND_DEATH);
		ctx.True(incidents.Count() >= 1, "e2e incident from boot 1 is queryable by position after the save load");

		LF_StorageSnapshotRecord carried = LF_StorageSnapshot.Get(CARRIED_CHARACTER_ID, LF_StorageSnapshot.SLOT_CARRIED);
		ctx.NotNull(carried, "e2e carried snapshot present after the save load");
		ctx.Equal(0, LF_TestLooseStackCount.Count(LF_TestCarriedInventoryKit.MONEY_PREFAB, 237), "no 237 cash stack came back in the world on its own (no dupe)");
		if (carried)
		{
			IEntity restored = LF_TestCharacterFixture.Spawn(ctx);
			if (restored)
			{
				LF_StorageSnapshot.Apply(restored, carried);
				ctx.Equal(237, LF_MoneyUtils.GetCash(restored), "e2e 237 cash carried across the restart");
				ctx.Equal(3, LF_InventoryUtils.GetAmount(restored, LF_TestCarriedInventoryKit.APPLE_PREFAB), "e2e 3 apples carried across the restart");
				VerifyHouseKey(ctx, restored);
				ctx.Equal(1, LF_TestCarriedInventoryKit.CountInside(restored, LF_TestCarriedInventoryKit.BACKPACK_PREFAB, LF_TestCarriedInventoryKit.WATER_PREFAB), "e2e water bottle still inside the backpack after the restart");
				array<IEntity> backDrills = LF_InventoryUtils.FindItemsByPrefab(LF_InventoryUtils.GetResponsibleStorageManager(restored), LF_Bank.DRILL_PREFAB);
				ctx.Equal(1, backDrills.Count(), "e2e carried drill is back after the restart");
				if (!backDrills.IsEmpty())
				{
					LF_SerialComponent backStamp = LF_SerialComponent.Cast(backDrills[0].FindComponent(LF_SerialComponent));
					ctx.True(backStamp != null && !backStamp.GetSerial().IsEmpty(), "e2e carried drill keeps its serial after the restart");
					if (backStamp)
					{
						LF_FenceSerialRow bookRow = LF_FenceSerials.Find(backStamp.GetSerial());
						ctx.NotNull(bookRow, "e2e the serial book still names the carried drill's serial");
						if (bookRow)
							ctx.EqualStr(SERIAL_BUYER_UID, bookRow.m_sBuyerUid, "e2e the serial still leads to its buyer");
					}

					ctx.False(LF_WantedReports.IsIdentified(SERIAL_BUYER_UID), "e2e the buyer's report is not identified before the locker checks the drill");
					ctx.Equal(1, LF_FenceSerials.IdentifyItem(backDrills[0], "e2e evidence locker"), "e2e the evidence locker names the buyer from the restored drill");
					ctx.True(LF_WantedReports.IsIdentified(SERIAL_BUYER_UID), "e2e the buyer's report is identified by the restored drill");

					// #1855: the drill flagged stolen before the save is still stolen; a save older than
					// the itemstolen payload (--legacy-save) restores it unflagged, as that build did.
					if (LF_E2E.SaveHas("itemstolen"))
						ctx.True(LF_StolenGoods.IsStolen(backDrills[0]), "e2e carried drill is still flagged stolen after the restart");
					else
						ctx.False(LF_StolenGoods.IsStolen(backDrills[0]), "e2e a legacy save restores the drill unflagged");
				}

				VerifyIdCard(ctx, restored);
				ctx.Equal(0, LF_StorageSnapshot.Apply(restored, carried), "e2e second apply spawns nothing");
				ctx.Equal(237, LF_MoneyUtils.GetCash(restored), "e2e cash unchanged by the second apply");
				VerifyUnpaidJuice(ctx, restored);
				LF_TestCharacterFixture.Delete(restored);
			}
		}

		// The courier's XP survives any save; an older build's pass 1 seeds it too. The exact level is that XP read
		// through this build's DELIVERY curve, so it is checked only on a courier this build seeded (#4607: the
		// --pre-move ref seeds 500 XP for the old level 2, which the 30-level table reads as level 3).
		ctx.True(LF_CivilianJob.GetExperience(COURIER_UID) > 0, "e2e courier's delivery XP survives the save load");
		ctx.True(LF_CivilianJob.GetLevel(COURIER_UID) > 1, "e2e courier is above level 1 after the save load");
		if (LF_E2E.RequiresSeed("courier seeded on the 30-level DELIVERY curve", LF_Progression.HasFlag(COURIER_UID, LF_Test_E2E_SaveStateWrite.COURIER_CURVE_FLAG)))
		{
			ctx.Equal(LF_CivilianJob.RequiredLevel(LF_EJobType.FUEL_DELIVERY), LF_CivilianJob.GetLevel(COURIER_UID), "e2e courier keeps the fuel delivery level after the save load");
			ctx.True(LF_CivilianJob.CanSignUp(COURIER_UID, LF_EJobType.FUEL_DELIVERY), "e2e courier still opens fuel delivery after the save load");
		}
		ctx.Equal(LF_EJobType.PARCEL, LF_CivilianJob.GetSignedUpJob(COURIER_UID), "e2e courier is still signed up for parcels after the save load");
		LF_PlayerAccount officer = LF_PlayerAccountManager.GetInstance().GetFromCache(OFFICER_UID);
		ctx.NotNull(officer, "e2e officer account present after the save load");
		if (officer)
		{
			ctx.Equal(LF_PoliceRanks.SENIOR, officer.GetPoliceRank(), "e2e senior officer stays senior after the save load");
			ctx.Equal(LF_PoliceRanks.DUTY_SECONDS, officer.GetOnDutySeconds(), "e2e on-duty seconds survive the save load");
		}

		ctx.True(LF_Progression.HasTurnedIn(COURIER_UID, LF_TestProgressionKit.QUEST_ID), "e2e turned-in quest stays done after the save load");
#ifndef LF_E2E_PRE_MOVE
		// --pre-move: the ref build never wrote the quiz pass (#915 landed later).
		ctx.True(LF_Progression.HasFlag(COURIER_UID, LF_Quiz.PASS_FLAG), "e2e rules quiz pass is remembered after the restart (#915)");
#endif

		VerifyDutyInventories(ctx);
		VerifyMedicInventory(ctx);
#ifndef LF_E2E_LEGACY_SAVE
#ifndef LF_E2E_PRE_MOVE
		// The old saves hold no mid-shift officer with locker cash (#5148 came later).
		VerifyLockerCash(ctx);
#endif
#endif
		ctx.Equal(1, LF_WantedReports.CountFor(ACCOUNT_UID), "e2e wanted report present after the save load");
		ctx.True(LF_WantedReports.IsIdentified(ACCOUNT_UID), "e2e wanted report stays identified after the save load");
		array<ref LF_WantedReportRecord> robberyReports = LF_WantedReports.GetFor(ACCOUNT_UID);
		string robberyLook;
		if (robberyReports && !robberyReports.IsEmpty())
			robberyLook = robberyReports[0].m_sAppearance;
#ifdef LF_E2E_LEGACY_SAVE
		ctx.EqualStr("", robberyLook, "e2e the version 23 save has no look on the report");
#else
		ctx.EqualStr(LF_Test_E2E_SaveStateWrite.WANTED_LOOK, robberyLook, "e2e the robber's look survives the restart");
#endif
		LF_Debug.Info(LF_WantedPosters.FEATURE, "e2e restart: robbery report look '" + robberyLook + "'");
		int robberyReport;
		if (robberyReports && !robberyReports.IsEmpty())
			robberyReport = robberyReports[0].m_iSequence;
#ifdef LF_E2E_LEGACY_SAVE
		ctx.Equal(0, LF_CaseBoard.PinnedCount(robberyReport), "e2e the version 23 save has nothing pinned on the case board");
#else
		ctx.Equal(1, LF_CaseBoard.PinnedCount(robberyReport), "e2e the pinned card stays on the case board after the restart");
		ctx.EqualStr(LF_Test_E2E_SaveStateWrite.CASE_TIME, LF_CaseBoard.TimeOf(robberyReport), "e2e the case keeps the time of the crime after the restart");
#endif
		LF_Debug.Info(LF_CaseBoard.FEATURE, string.Format("e2e restart: case #%1 time '%2' pinned %3", robberyReport, LF_CaseBoard.TimeOf(robberyReport), LF_CaseBoard.PinnedCount(robberyReport)));
		// #980: the build stamp the restart loaded. --old-build writes it as an older game build.
#ifdef LF_E2E_LEGACY_SAVE
		ctx.EqualStr(LF_SaveStamp.UNKNOWN_BUILD, LF_SaveStamp.BootLoadedBuild(), "e2e the version 23 save has no build stamp");
#else
#ifdef LF_E2E_EXPECT_OLD_BUILD
		ctx.EqualStr(LF_SaveStamp.FAKE_OLD_BUILD, LF_SaveStamp.BootLoadedBuild(), "e2e the restart loaded the save the older game build wrote");
#else
		ctx.EqualStr(GetGame().GetBuildVersion(), LF_SaveStamp.BootLoadedBuild(), "e2e the save names the game build that wrote it");
#endif
#ifndef LF_E2E_PRE_MOVE
		// --pre-move: the ref build writes its own save version.
		ctx.Equal(LF_TestSaveVersion.CURRENT, LF_SaveStamp.BootSaveVersion(), "e2e the save names its save version");
#endif
#endif
		ctx.False(LF_PersistenceComponentSerializer.IsLoadDamaged(), "e2e the restart load is not damaged, autosave runs");
		LF_Debug.Info("Persistence", string.Format("e2e restart: loaded a save from game build %1 (save version %2), running %3", LF_SaveStamp.BootLoadedBuild(), LF_SaveStamp.BootSaveVersion(), GetGame().GetBuildVersion()));
		ctx.Equal(1, LF_EvidenceLocker.CountFor(77), "e2e evidence locker keeps its logged bag after the restart");
		// A save older than "lockers" (a --legacy-save, or the --pre-move ref build, whose pass 1 never wrote
		// a rental) holds no rental: the check skips, as VerifyJobDeposit does for "jobruns".
		if (LF_E2E.SaveHas("lockers"))
		{
			ctx.True(LF_LockerBank.IsRenting("e2e-locker-site", OFFICER_UID), "e2e locker rental survives the restart");
			ctx.Equal(1900000000, LF_LockerBank.PaidUntil("e2e-locker-site", OFFICER_UID), "e2e locker rental keeps its paid-until");
		}
		else
		{
			LF_Debug.Info("Lockers", string.Format("e2e restart: boot save version %1 predates lockers, no rental to check", LF_SaveStamp.BootSaveVersion()));
		}
		LF_ChainStationComponent chainBarrel = LF_ChainStations.Find(LF_TestAnnex.CHAINS_BARREL_3);
		ctx.NotNull(chainBarrel, "e2e chain barrel 3 is placed after the restart");
		if (chainBarrel)
		{
			ctx.Equal(3, chainBarrel.GetProgress().GetWork(), "e2e half-finished chain batch keeps its work after the restart");
			ctx.Equal(37, chainBarrel.GetPercent(), "e2e half-finished chain batch reads 37 percent after the restart");
		}
		// The store stock rides "storestock" (#202): two apples left, so two stand on the shelf, not a fresh four.
		LF_StoreComponent loadedStore = LF_Stores.Find("general_store");
		ctx.NotNull(loadedStore, "e2e general store is placed after the restart");
		if (loadedStore)
		{
			loadedStore.FirstFill();
			ResourceName e2eApple = "{C9D661E5B0714711}Prefabs/Items/Food/Apple.et";
			ctx.Equal(2, loadedStore.GetStock(e2eApple), "e2e store apple stock stays 2 after the restart");
			ctx.Equal(2, loadedStore.GetShelfCount(e2eApple), "e2e the shelf shows the two apples left, not a doubled or fresh shelf");
			// No ground copy: loose apples around the counter are exactly the shelf's two (the engine did not
			// bring back an apple the save no longer owns, and nothing was spawned twice).
			s_iLooseApples = 0;
			GetGame().GetWorld().QueryEntitiesBySphere(loadedStore.GetOwner().GetOrigin(), 4, CountLooseApple, null, EQueryEntitiesFlags.ALL);
			ctx.Equal(2, s_iLooseApples, "e2e exactly two loose apples stand around the store after the restart");

#ifndef LF_E2E_PRE_MOVE
			// --pre-move: the ref build (502ebf39) predates the folded piles (#1899), so its save has no pile to restore.
			// The folded pile: shelf copies are left out of the world save (#3127), so the engine brings
			// none back; the line refills its three slots from the stock it is given, and nothing doubles.
			s_aLoosePile = {};
			GetGame().GetWorld().QueryEntitiesBySphere(loadedStore.GetOwner().GetOrigin(), 4, CollectLoosePile, null, EQueryEntitiesFlags.ALL);
			ctx.Equal(0, s_aLoosePile.Count(), "e2e the engine restored no shelf trousers (shelf copies are not saved)");
			loadedStore.AddTestLine(LF_Test_StoreFoldedStack.TROUSERS, 4, 3, LF_Test_StoreFoldedStack.CounterPile(), 4);
			ctx.Equal(3, loadedStore.GetShelfCount(LF_Test_StoreFoldedStack.TROUSERS), "e2e the pile holds three after the restart");
			for (int p = 0; p < 3; p++)
			{
				IEntity piled = loadedStore.GetShelfItem(LF_Test_StoreFoldedStack.TROUSERS, p);
				ctx.True(piled && !LF_StoreShelfSave.IsSaved(piled), string.Format("e2e pile slot %1 holds a copy the world save leaves out", p));
			}

			s_aLoosePile = {};
			GetGame().GetWorld().QueryEntitiesBySphere(loadedStore.GetOwner().GetOrigin(), 4, CollectLoosePile, null, EQueryEntitiesFlags.ALL);
			ctx.Equal(3, s_aLoosePile.Count(), "e2e exactly three trousers lie around the store, none doubled");
			loadedStore.RemoveTestLine(LF_Test_StoreFoldedStack.TROUSERS);
#endif
		}

		// Farm plots ride "farmplots" (#614). Growth counts while a server runs, so plot 3 has grown at
		// least its saved 80 s; it may have ripened during the save boot's shutdown.
		LF_FarmPlotComponent loadedRipe = LF_FarmPlots.Find("farm_plot_2");
		LF_FarmPlotComponent loadedGrowing = LF_FarmPlots.Find("farm_plot_3");
		LF_FarmPlotComponent loadedEmpty = LF_FarmPlots.Find("farm_plot_1");
		ctx.NotNull(loadedRipe, "e2e farm plot 2 is placed after the restart");
		ctx.NotNull(loadedGrowing, "e2e farm plot 3 is placed after the restart");
		ctx.NotNull(loadedEmpty, "e2e farm plot 1 is placed after the restart");
		if (loadedRipe && loadedGrowing && loadedEmpty)
		{
			ctx.True(loadedRipe.IsRipe(), "e2e the ripe cabbages are still ripe after the restart");
			ctx.False(loadedGrowing.IsEmpty(), "e2e the half-grown plot is still planted after the restart");
			ctx.True(loadedGrowing.GetGrownSeconds() >= 80, string.Format("e2e the half-grown plot kept its growth after the restart (%1 s)", loadedGrowing.GetGrownSeconds()));
			ctx.True(loadedGrowing.GetStage() >= 1, "e2e the half-grown plot is at least half grown after the restart");
			ctx.True(loadedEmpty.IsEmpty(), "e2e the empty plot is still empty after the restart");
		}

		IEntity body = LF_TestCharacterFixture.Spawn(ctx);
		if (body)
		{
			LF_Progression.ApplyToCharacter(COURIER_UID, body);
			LF_QuestTrackerComponent tracker = LF_Component<LF_QuestTrackerComponent>.Find(body);
			ctx.True(tracker && tracker.HasTurnedIn(LF_TestProgressionKit.QUEST_ID), "e2e new body has the quest turned in");
			LF_TestCharacterFixture.Delete(body);
		}
		ctx.True(LF_Introductions.Knows(INTRO_KNOWER_UID, ACCOUNT_UID), "e2e introduction still known after the save load");
		ctx.False(LF_Introductions.Knows(ACCOUNT_UID, INTRO_KNOWER_UID), "e2e introduction stays one way after the save load");

		IEntity stash = LF_TestHideoutStashKit.FindStash();
		ctx.NotNull(stash, "e2e hideout stash is placed in the reload boot");
		ctx.NotNull(LF_StorageSnapshot.Get(LF_TestHideoutStashKit.STASH_KEY, LF_PersistentStorageComponent.SLOT_PLACED), "e2e stash snapshot present after the save load");
		if (stash)
		{
			ctx.Equal(3, LF_TestHideoutStashKit.ItemCount(stash), "e2e the stash holds its 3 items after the restart");
			ctx.Equal(LF_TestHideoutStashKit.SEEDED_CASH, LF_TestHideoutStashKit.Count(stash, LF_TestHideoutStashKit.MONEY_PREFAB), "e2e 151 cash in the stash after the restart");
			ctx.Equal(1, LF_TestHideoutStashKit.Count(stash, LF_TestHideoutStashKit.APPLE_PREFAB), "e2e the apple is in the stash after the restart");
			ctx.Equal(1, LF_TestHideoutStashKit.Count(stash, LF_TestHideoutStashKit.WATER_PREFAB), "e2e the water bottle is in the stash after the restart");
			ctx.Equal(0, LF_TestLooseStackCount.Count(LF_TestHideoutStashKit.MONEY_PREFAB, LF_TestHideoutStashKit.SEEDED_CASH), "no 151 cash stack came back loose in the world (no dupe)");
			ctx.Equal(0, LF_PersistentStorageComponent.RestoreAllPlaced(), "e2e restoring the stash again spawns nothing");
		}

		ctx.True(LF_VehicleOwnership.IsStored(GARAGED_ID), "e2e garaged car is still in the garage after the restart");
		ctx.False(LF_VehicleOwnership.IsImpounded(GARAGED_ID), "e2e garaged car is not impounded");
		ctx.True(LF_VehicleOwnership.IsImpounded(STREET_ID), "e2e street car is at the impound lot after the restart");
		LF_VehicleStateRow garagedState = LF_VehicleOwnership.StateOf(GARAGED_ID);
		ctx.NotNull(garagedState, "e2e garaged car has a state after the restart");
		if (garagedState)
		{
#ifdef LF_E2E_LEGACY_SAVE
			ctx.Equal(LF_EVehicleTowState.NONE, garagedState.m_iTowState, "e2e the version 23 save loads the car untowed");
			ctx.Equal(0, garagedState.m_iInspectedAt, "e2e the version 23 save loads the car uninspected");
			ctx.Equal(0, garagedState.m_iCompartment, "e2e the version 23 save loads the car with no compartment");
#else
			// --pre-move: a ref build from before #752a (its save version below the payload's) wrote no
			// state rows and set none; a later ref build wrote them, checked as on a plain restart.
			bool refBeforeState = false;
#ifdef LF_E2E_PRE_MOVE
			refBeforeState = !LF_E2E.SaveHas("vehiclestate");
#endif
			if (refBeforeState)
			{
				ctx.Equal(LF_EVehicleTowState.NONE, garagedState.m_iTowState, "e2e the ref build's save loads the car untowed");
				ctx.Equal(0, garagedState.m_iInspectedAt, "e2e the ref build's save loads the car uninspected");
				ctx.Equal(0, garagedState.m_iCompartment, "e2e the ref build's save loads the car with no compartment");
			}
			else
			{
				ctx.Equal(LF_EVehicleTowState.TOWED, garagedState.m_iTowState, "e2e the garaged car keeps its tow state after the restart");
				ctx.Equal(LF_Test_E2E_SaveStateWrite.VEHICLE_TOWED_AT, garagedState.m_iTowedAt, "e2e the garaged car keeps its towed-at after the restart");
				ctx.Equal(LF_Test_E2E_SaveStateWrite.VEHICLE_INSPECTED_AT, garagedState.m_iInspectedAt, "e2e the garaged car keeps its inspection after the restart");
				ctx.Equal(LF_Test_E2E_SaveStateWrite.VEHICLE_COMPARTMENT, garagedState.m_iCompartment, "e2e the garaged car keeps its compartment after the restart");
			}
#endif
			LF_Debug.Info("Vehicle", string.Format("e2e restart: %1 tow %2 towed-at %3 inspected-at %4 compartment %5", GARAGED_ID, garagedState.m_iTowState, garagedState.m_iTowedAt, garagedState.m_iInspectedAt, garagedState.m_iCompartment));
		}
		ctx.True(LF_VehicleOwnership.GetVehicle(STREET_ID) == null, "e2e street car was not spawned on the street");
		IEntity payer = LF_TestCharacterFixture.Spawn(ctx);
		if (payer)
		{
			int fee = LF_GarageConfig.ImpoundFee();
			LF_MoneyUtils.AddCash(payer, fee);
			string reasonKey;
			ctx.True(LF_VehicleOwnership.CollectFromImpound(STREET_ID, GARAGE_OWNER_UID, payer, fee, "roadmap-impound", reasonKey), "e2e street car collected from the impound for the fee");
			ctx.Equal(0, LF_MoneyUtils.GetCash(payer), "e2e impound fee taken from carried cash");
			ctx.False(LF_VehicleOwnership.CollectFromImpound(STREET_ID, GARAGE_OWNER_UID, payer, fee, "roadmap-impound", reasonKey), "e2e street car is collected only once");
			ctx.True(LF_VehicleOwnership.GetVehicle(STREET_ID) != null, "e2e collected car is in the impound yard");
			LF_VehicleOwnership.Store(STREET_ID, GARAGE_OWNER_UID);
			LF_Test_VehicleCargoPersist.VerifyE2E(ctx, payer);
			LF_TestCharacterFixture.Delete(payer);
		}

		VerifyCharacterSlots(ctx);
		VerifyPlaytime(ctx);
		VerifyJobLevels(ctx);
		if (LF_E2E.RequiresPayload("reputation"))
			LF_Test_ReputationPersist.VerifyE2E(ctx);
		if (LF_E2E.RequiresPayload("garageslots"))
			LF_Test_GarageSlotsPersist.VerifyE2E(ctx);
		if (LF_E2E.RequiresPayload("lockers"))
			LF_Test_LockerContentsPersist.VerifyE2E(ctx);
		LF_Test_FurnitureStoragePersist.VerifyE2E(ctx);
		LF_Test_BinEmptiesOnRestart.VerifyE2E(ctx);
		VerifyOrgLadder(ctx);
		VerifyHeldGround(ctx);
		if (LF_E2E.RequiresPayload("tenancy"))
			VerifyTenancy(ctx);

		SCR_BaseGameMode gameMode = SCR_BaseGameMode.Cast(GetGame().GetGameMode());
		ctx.NotNull(gameMode, "the DebugWorld game mode resolves in the reload boot");
		if (gameMode)
		{
			LF_PersistenceComponent persistence = LF_PersistenceComponent.Cast(gameMode.FindComponent(LF_PersistenceComponent));
			ctx.NotNull(persistence, "the game-mode entity carries LF_PersistenceComponent for survival checks");
		}
#else
		ctx.Pass("runs in the reload boot");
#endif
	}

	//------------------------------------------------------------------------------------------------
	//! The pocket card comes back with its number, and the restore prints it again from the registry:
	//! LF_SerialComponent.RestoreSerial looks the number up as the snapshot is applied (#902), so the
	//! card is never seen blank and RepairCarried finds nothing left to print (#909: this test still
	//! expected a blank card and a repair, from before RestoreSerial printed it). A version 23 save
	//! (--legacy-save) has the number (itemserials) but no registry: it stays blank until the holder's
	//! next spawn prints a new card.
	//! red-proof: Observed 2026-11-14 with `tools\cli wt e2e fix-909`: with RestoreSerial no longer printing
	//! (its EnsurePrinted call removed) pass 2 failed `- e2e the restore prints the card again from the registry`
	//! and `- e2e a printed card leaves the repair nothing to print (expected 0, got 1)`. Restored; green, and
	//! green with `--legacy-save`.
	protected void VerifyIdCard(LF_TestContext ctx, IEntity restored)
	{
		array<LF_IdCardComponent> cards = {};
		LF_IdCard.FindCarried(restored, cards);
		ctx.Equal(1, cards.Count(), "e2e the identity card is back in the pocket after the restart");
		if (cards.IsEmpty())
			return;

		LF_IdCardComponent card = cards[0];
		string number = LF_IdCard.NumberOf(card);
		ctx.False(number.IsEmpty(), "e2e the identity card keeps its number after the restart");
#ifdef LF_E2E_LEGACY_SAVE
		ctx.False(card.IsIssued(), "e2e a version 23 save has no registry: the restored card comes back blank");
		ctx.Equal(0, LF_IdCard.RepairCarried(restored), "e2e a version 23 save has no registry: the card stays blank");
#else
		ctx.True(card.IsIssued(), "e2e the restore prints the card again from the registry");
		ctx.Equal(0, LF_IdCard.RepairCarried(restored), "e2e a printed card leaves the repair nothing to print");
		ctx.EqualStr(LF_Test_E2E_SaveStateWrite.ID_HOLDER, card.GetHolderId(), "e2e the card is printed for its holder after the restart");
		ctx.EqualStr("Register", card.GetLastName(), "e2e the card's surname survives the restart");
		ctx.True(LF_IdCard.IsValid(card), "e2e the restored card is still the holder's valid card");
		LF_PhotoIdRow row = LF_PhotoIdCard.FindNumber(number);
		ctx.True(row != null && !row.m_sLook.IsEmpty() && !row.m_sIssued.IsEmpty(), "e2e the photo and the date of issue survive the restart");
#endif
		LF_Debug.Info(LF_PhotoIdCard.FEATURE, string.Format("e2e restart: identity card %1 printed %2", number, card.IsIssued()));
	}

	//------------------------------------------------------------------------------------------------
	//! #479 after the restart: the juice taken off the shelf before the save comes back in the carried
	//! inventory still unpaid. Its tag waited under the carried character id and goes back on the juice
	//! when the body is restored; the spawn point is not a walk out; the till takes the same price.
	protected void VerifyUnpaidJuice(LF_TestContext ctx, IEntity restored)
	{
		LF_StoreComponent store = LF_Stores.Find("general_store");
		ctx.NotNull(store, "e2e general store is placed for the unpaid tag after the restart");
		if (!store)
			return;

#ifdef LF_E2E_LEGACY_SAVE
		ctx.Equal(0, LF_Stores.ReattachUnpaid(CARRIED_CHARACTER_ID, restored), "e2e a version 23 save has no unpaid tags: the juice comes back untagged");
#else
		ctx.True(LF_Stores.ParkedCount() >= 1, "e2e the unpaid tag waits for its carrier after the save load");
		//! The tag keeps the price the item had when it was pocketed (#479), so the bill is the saved row's
		//! price, not today's shelf price: the pre-move gate's reference build saved the juice at $6 and this
		//! tree sells it at $20 (#4889). A save written by this tree has both equal.
		int savedPrice;
		foreach (LF_StoreUnpaidRow savedRow : LF_Stores.CopyParked())
		{
			if (savedRow.m_sCarrierKey == CARRIED_CHARACTER_ID && savedRow.m_sPrefab == LF_Test_E2E_SaveStateWrite.JUICE_PREFAB)
				savedPrice = savedRow.m_iPrice;
		}

		ctx.True(savedPrice > 0, "e2e the saved unpaid juice row carries a price");
		ctx.Equal(1, LF_Stores.ReattachUnpaid(CARRIED_CHARACTER_ID, restored), "e2e the unpaid tag goes back on the carried juice after the restart");
		array<IEntity> juices = LF_InventoryUtils.FindItemsByPrefab(LF_InventoryUtils.GetResponsibleStorageManager(restored), LF_Test_E2E_SaveStateWrite.JUICE_PREFAB);
		ctx.Equal(1, juices.Count(), "e2e the juice is carried after the restart");
		if (!juices.IsEmpty())
			ctx.True(LF_Stores.HoldsApart(juices[0]), "e2e the carried juice is still flagged unpaid after the restart");

		int price = savedPrice;
		ctx.Equal(price, LF_Stores.OwedBy(store.GetStoreKey(), restored), "e2e the carrier still owes for the juice after the restart");
		ctx.False(store.Contains(restored.GetOrigin()), "e2e the restored body spawned outside the store");
		ctx.Equal(0, LF_Stores.SweepExits(), "e2e spawning away from the store after the restart is not shoplifting");

		LF_MoneyUtils.AddCash(restored, price);
		int paid;
		ctx.Equal(LF_EStorePay.PAID, LF_Stores.Pay(store, restored, paid), "e2e the till takes the restored bill");
		ctx.Equal(price, paid, "e2e the till charges the saved price");
		ctx.Equal(0, LF_Stores.OwedBy(store.GetStoreKey(), restored), "e2e nothing is owed once paid");
		LF_Stores.DeleteLooseReceipt();
#endif
	}

	//------------------------------------------------------------------------------------------------
	//! #5148 after the restart: the officer saved mid-shift finds the locker cash in the locker,
	//! exactly once (not lost, not doubled into the carried gear), and clock-out hands it back once.
	protected void VerifyLockerCash(LF_TestContext ctx)
	{
		LF_PlayerAccount account = LF_PlayerAccountManager.GetInstance().GetFromCache(DUTY_CASH_UID);
		ctx.NotNull(account, "e2e mid-shift officer account present after the save load");
		if (!account || !account.GetActiveCharacter())
			return;

		string characterId = account.GetActiveCharacter().GetId();
		ctx.True(account.IsOnDuty(), "e2e the mid-shift officer is still on duty after the restart");
		ctx.Equal(DUTY_LOCKER_CASH, LF_DutyLocker.LockerCash(characterId), "e2e the locker cash survives the restart once");
		LF_StorageSnapshotRecord carried = LF_StorageSnapshot.Get(characterId, LF_StorageSnapshot.SLOT_CARRIED);
		ctx.NotNull(carried, "e2e the police gear is the carried snapshot after the restart");
		ctx.Equal(0, LF_DutyLocker.CashIn(carried), "e2e the carried police gear holds no copy of the locker cash");
		LF_Debug.Info(LF_DutyLocker.FEATURE, string.Format("e2e restart: locker cash %1, carried cash %2", LF_DutyLocker.LockerCash(characterId), LF_DutyLocker.CashIn(carried)));

		IEntity body = LF_TestCharacterFixture.Spawn(ctx);
		if (!body)
			return;

		if (carried)
			LF_StorageSnapshot.Apply(body, carried);
		account.SetFaction(LF_Faction.POLICE);
		ctx.EqualStr("", LF_DutyLocker.ClockOut(account, body), "e2e the mid-shift officer clocks out after the restart");
		int back = LF_MoneyUtils.GetCash(body);
		// Shift pay rides on top; at $350-450 an hour it stays far below a second copy of the cash.
		ctx.True(back >= DUTY_LOCKER_CASH, string.Format("e2e clock-out hands the locker cash back after the restart (got %1)", back));
		ctx.True(back < 2 * DUTY_LOCKER_CASH, string.Format("e2e clock-out hands the locker cash back once (got %1)", back));
		ctx.Equal(0, LF_DutyLocker.LockerCash(characterId), "e2e the locker is empty after clock-out");

		LF_TestPoliceKit.Release(DUTY_CASH_UID);
		LF_TestCharacterFixture.Delete(body);
	}

	//------------------------------------------------------------------------------------------------
	//! After the restart: the medic inventory waits in its own slot and clocking in brings it back.
	protected void VerifyMedicInventory(LF_TestContext ctx)
	{
		LF_PlayerAccount account = LF_PlayerAccountManager.GetInstance().GetFromCache(MEDIC_UID);
		ctx.NotNull(account, "e2e duty medic account present after the save load");
		if (!account || !account.GetActiveCharacter())
			return;

		ctx.False(account.IsOnDuty(), "e2e medic is off duty after the save load");
		string characterId = account.GetActiveCharacter().GetId();
		LF_StorageSnapshotRecord stored = LF_StorageSnapshot.Get(characterId, LF_DutyLocker.SLOT_MEDIC);
		ctx.NotNull(stored, "e2e medic inventory stored at the desk after the save load");
		if (stored)
			ctx.Equal(2, stored.CountPrefab(LF_TestCarriedInventoryKit.APPLE_PREFAB), "e2e stored medic inventory keeps the 2 apples");

		IEntity body = LF_TestCharacterFixture.Spawn(ctx);
		if (body)
		{
			ctx.EqualStr("", LF_DutyLocker.ClockIn(account, body, LF_Faction.MEDIC), "e2e medic clocks in after the restart");
			ctx.Equal(2, LF_InventoryUtils.GetAmount(body, LF_TestCarriedInventoryKit.APPLE_PREFAB), "e2e the medic 2 apples come back after the restart");
			LF_DutyLocker.ClockOut(account, body, LF_Faction.MEDIC);
		}

		LF_StorageSnapshot.Clear(characterId, LF_DutyLocker.SLOT_MEDIC);
		LF_TestPoliceKit.Release(MEDIC_UID);
		LF_TestCharacterFixture.Delete(body);
	}

	//------------------------------------------------------------------------------------------------
	//! After the restart: the civilian inventory is what the officer carries, the police one waits
	//! at the desk, and clocking in brings it back with the rounds left in the magazine.
	protected void VerifyDutyInventories(LF_TestContext ctx)
	{
		LF_PlayerAccount account = LF_PlayerAccountManager.GetInstance().GetFromCache(DUTY_UID);
		ctx.NotNull(account, "e2e duty officer account present after the save load");
		if (!account || !account.GetActiveCharacter())
			return;

		ctx.False(account.IsOnDuty(), "e2e officer is off duty after the save load");
		string characterId = account.GetActiveCharacter().GetId();
		LF_StorageSnapshotRecord carried = LF_StorageSnapshot.Get(characterId, LF_StorageSnapshot.SLOT_CARRIED);
		LF_StorageSnapshotRecord police = LF_StorageSnapshot.Get(characterId, LF_DutyLocker.SLOT_POLICE);
		ctx.NotNull(carried, "e2e civilian inventory carried after the save load");
		ctx.NotNull(police, "e2e police inventory stored at the desk after the save load");
		if (!carried || !police)
			return;

		ctx.Equal(2, police.CountPrefab(LF_TestCarriedInventoryKit.APPLE_PREFAB), "e2e stored police inventory keeps the 2 apples");
		IEntity body = LF_TestCharacterFixture.Spawn(ctx);
		if (!body)
			return;

		LF_StorageSnapshot.Apply(body, carried);
		ctx.Equal(3, LF_InventoryUtils.GetAmount(body, LF_TestCarriedInventoryKit.APPLE_PREFAB), "e2e officer carries the civilian 3 apples after the restart");
		LF_WhitelistManager.AddFactionWhitelist(DUTY_UID, LF_EFactionType.POLICE);
		ctx.EqualStr("", LF_DutyLocker.ClockIn(account, body), "e2e officer clocks in after the restart");
		ctx.True(LF_TestCharacterFixture.HasItem(body, LF_TestPoliceKit.M9_PREFAB), "e2e the M9 comes back after the restart");
		ctx.Equal(2, LF_InventoryUtils.GetAmount(body, LF_TestCarriedInventoryKit.APPLE_PREFAB), "e2e the police 2 apples come back after the restart");
		BaseMagazineComponent magazine = LF_TestPoliceKit.FindMagazine(body);
		ctx.NotNull(magazine, "e2e the magazine comes back after the restart");
		if (magazine)
			ctx.Equal(9, magazine.GetAmmoCount(), "e2e the magazine keeps 9 rounds across the restart");

		LF_StorageSnapshotRecord civilian = LF_StorageSnapshot.Get(characterId, LF_DutyLocker.SLOT_CIVILIAN);
		ctx.NotNull(civilian, "e2e the civilian inventory is stored at the desk again");
		if (civilian)
			ctx.Equal(3, civilian.CountPrefab(LF_TestCarriedInventoryKit.APPLE_PREFAB), "e2e the stored civilian inventory holds the 3 apples");

		LF_DutyLocker.ClockOut(account, body);
		LF_TestPoliceKit.Release(DUTY_UID);
		LF_TestCharacterFixture.Delete(body);
	}
}

//------------------------------------------------------------------------------------------------
//! Counts stacks of a prefab with an exact quantity anywhere in the world.
class LF_TestLooseStackCount
{
	protected static ResourceName s_Prefab;
	protected static int s_iQuantity;
	protected static int s_iFound;

	//------------------------------------------------------------------------------------------------
	static int Count(ResourceName prefab, int quantity)
	{
		s_Prefab = prefab;
		s_iQuantity = quantity;
		s_iFound = 0;
		vector mins, maxs;
		GetGame().GetWorld().GetBoundBox(mins, maxs);
		GetGame().GetWorld().QueryEntitiesByAABB(mins, maxs, Collect, null, EQueryEntitiesFlags.ALL);
		return s_iFound;
	}

	//------------------------------------------------------------------------------------------------
	protected static bool Collect(IEntity entity)
	{
		if (!entity || LF_Utils.GetPrefabName(entity) != s_Prefab)
			return true;

		LF_QuantityComponent quantity = LF_QuantityComponent.Cast(entity.FindComponent(LF_QuantityComponent));
		if (!quantity || quantity.GetQuantity() != s_iQuantity)
			return true;

		s_iFound++;
		IEntity root = entity.GetRootParent();
		LF_Debug.Info("CarriedInventory", string.Format("e2e found a %1 stack of %2 at %3, root %4", s_iQuantity, s_Prefab, entity.GetOrigin(), LF_Utils.GetPrefabName(root)));

		return true;
	}
}

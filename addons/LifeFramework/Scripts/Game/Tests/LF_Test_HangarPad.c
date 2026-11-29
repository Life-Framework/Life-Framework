// red-proof: RED-OK vehicles/hangar-pad, 2026-11-29 `tools/cli test --no-build --red LF_Test_HangarPad` (the hook skips granting the
// pilot licence): `a licensed buyer with the money buys the helicopter`, `the buy charges $14,000` and the take-out and put-away lines fail.
// Hook off: green (--only). Restart: `tools/cli wt e2e slice-5286`.
//! vehicles/hangar-pad (WW-12, #5286, decision D7): at the hangar a player without the pilot licence is
//! refused in words and charged nothing; with the licence and the money the buy charges the price once (a
//! second press at once charges nothing) and the helicopter is owned and stored at the hangar; "Take out"
//! puts it on the hangar pad, "Put away" removes it from the world and keeps it owned and stored there.
//! Across a restart (`tools\cli wt e2e`): the save boot leaves a helicopter stored at the hangar; the reload
//! boot finds it listed there and takes it out onto the pad.
//! The core sells no helicopter, so the test adds its own catalogue row for the hangar lot (a locked car
//! stands in for the airframe: the hangar never looks at what the vehicle is).
[LF_TestInfo(LF_TestTier.PERSISTENCE)]
class LF_Test_HangarPad : LF_Test
{
	protected static const string UID = "lf-test-hangar-pad";
	protected static const int PRICE = 14000;
	protected static const ResourceName CATALOG = "{70BAEEFC2D3FEE64}Prefabs/Vehicles/Helicopters/UH1H/UH1H.et";
	static const ResourceName PAD_PREFAB = "{5E8B2A9D4C71F036}Prefabs/Props/LF_HangarPad.et";
	static const string E2E_ID = "e2e-hangar-pad";
	static const string E2E_OWNER = "e2e-hangar-pad-owner";
	static const string E2E_PLATE = "EE HP 5286";

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "vehicles/hangar-pad";
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		AddRow();
#ifdef LF_E2E_LOAD_BOOT
		VerifyE2E(ctx);
		Finish();
		return;
#endif

		array<ref LF_VehicleRecord> before = LF_VehicleOwnership.ExportAll();
		IEntity padEntity = SpawnPad(ctx);
		LF_HangarPadComponent hangar = LF_Component<LF_HangarPadComponent>.Find(padEntity);
		ctx.NotNull(hangar, "the hangar prop carries LF_HangarPadComponent");
		IEntity buyer = LF_TestCharacterFixture.Spawn(ctx);
		LF_LicenseManagerComponent licences = LF_Component<LF_LicenseManagerComponent>.Find(buyer);
		LF_BankAccount account = LF_ATMManager.GetOrCreate(UID);
		ctx.NotNull(licences, "the test character has a licence manager");
		ctx.NotNull(account, "the buyer has a bank account");
		if (!hangar || !buyer || !licences || !account)
		{
			LF_TestCharacterFixture.Delete(buyer);
			LF_TestCharacterFixture.Delete(padEntity);
			Finish();
			return;
		}

		ctx.EqualStr(LF_HangarPad.DEFAULT_LOT_ID, hangar.GetLotId(), "the hangar prop sells the hangar lot");
		LF_VehicleOffer offer = LF_HangarPad.OfferFor(hangar.GetLotId());
		ctx.NotNull(offer, "the hangar finds its catalogue row by lot id");
		if (offer)
			ctx.Equal(PRICE, offer.GetPrice(), "the hangar row costs $14,000");

		account.Deposit(PRICE * 2);
		int bankStart = account.GetBalance();
		string vehicleId;
		int charged;
		string reasonKey;

		// No pilot licence: refused in words, nothing moves.
		LF_EHangarResult result = LF_HangarPad.Buy(hangar, buyer, UID, vehicleId, charged, reasonKey);
		ctx.Equal(LF_EHangarResult.REFUSED, result, "a buyer without the pilot licence is refused");
		ctx.EqualStr(LF_HangarPad.KEY_NEEDS_PILOT, reasonKey, "the refusal names the pilot licence");
		ctx.Equal(0, charged, "a refused buyer is charged nothing");
		ctx.Equal(bankStart, account.GetBalance(), "a refused buyer keeps every dollar in the bank");

		// With the licence: charged once, owned and stored at the hangar.
		if (!RedProof())
			licences.UnlockLicense(LF_ELicenseType.PILOT, true);

		result = LF_HangarPad.Buy(hangar, buyer, UID, vehicleId, charged, reasonKey);
		ctx.Equal(LF_EHangarResult.OK, result, "a licensed buyer with the money buys the helicopter");
		ctx.EqualStr(LF_HangarPad.KEY_BOUGHT, reasonKey, "the buyer is told it is in the hangar");
		ctx.Equal(PRICE, charged, "the buy charges $14,000");
		ctx.Equal(bankStart - PRICE, account.GetBalance(), "the bank is down by the price");
		string boughtId = vehicleId;

		string secondId;
		int secondCharged;
		result = LF_HangarPad.Buy(hangar, buyer, UID, secondId, secondCharged, reasonKey);
		ctx.Equal(LF_EHangarResult.BUSY, result, "a second press at once is the same request");
		ctx.Equal(0, secondCharged, "the second press charges nothing");
		ctx.Equal(bankStart - PRICE, account.GetBalance(), "the bank is charged once");

		ctx.EqualStr(UID, LF_VehicleOwnership.GetOwner(boughtId), "the buyer owns the helicopter");
		ctx.True(LF_VehicleOwnership.IsStored(boughtId), "the bought helicopter is stored");
		ctx.EqualStr(boughtId, LF_HangarPad.StoredHere(UID, hangar.GetLotId()), "the hangar lists it");
		ctx.True(LF_VehicleOwnership.GetVehicle(boughtId) == null, "a stored helicopter is not in the world");
		ctx.True(LF_VehicleOwnership.LatestStored(UID) != boughtId, "a town garage's retrieve never picks the hangar helicopter");
		ctx.Equal(0, LF_VehicleOwnership.StoredFor(UID).Count(), "the town garage neither lists nor counts it");

		// Take out: on the pad.
		result = LF_HangarPad.TakeOut(hangar, buyer, UID, vehicleId, reasonKey);
		ctx.Equal(LF_EHangarResult.OK, result, "take out works");
		IEntity heli = LF_VehicleOwnership.GetVehicle(boughtId);
		ctx.NotNull(heli, "take out spawns the helicopter");
		if (heli)
			ctx.True(vector.Distance(heli.GetOrigin(), padEntity.GetOrigin()) <= LF_HangarPad.PAD_REACH, "the helicopter stands on the hangar pad");
		ctx.False(LF_VehicleOwnership.IsStored(boughtId), "a helicopter taken out is no longer stored");
		ctx.EqualStr(boughtId, LF_HangarPad.OnPad(hangar, UID), "the hangar sees it on its pad");

		// Put away: gone from the world, still owned and stored.
		result = LF_HangarPad.PutAway(hangar, UID, vehicleId, reasonKey);
		ctx.Equal(LF_EHangarResult.OK, result, "put away works");
		ctx.EqualStr(LF_HangarPad.KEY_PUT_AWAY, reasonKey, "the owner is told it is in the hangar");
		ctx.True(LF_VehicleOwnership.GetVehicle(boughtId) == null, "put away despawns the helicopter");
		ctx.True(LF_VehicleOwnership.IsStored(boughtId), "the helicopter is stored again");
		ctx.EqualStr(UID, LF_VehicleOwnership.GetOwner(boughtId), "and still owned");

		// Nothing more to put away; a stranger has nothing here.
		result = LF_HangarPad.PutAway(hangar, UID, vehicleId, reasonKey);
		ctx.Equal(LF_EHangarResult.REFUSED, result, "put away with nothing on the pad is refused");
		ctx.EqualStr(LF_HangarPad.KEY_NONE_ON_PAD, reasonKey, "and says no helicopter is on the pad");
		ctx.Equal(LF_EHangarResult.REFUSED, LF_HangarPad.TakeOut(hangar, buyer, "lf-test-hangar-stranger", vehicleId, reasonKey), "a stranger takes nothing out");

		LF_TestCharacterFixture.Delete(LF_VehicleOwnership.GetKey(boughtId));
		LF_VehicleOwnership.Scrap(boughtId);
		LF_VehicleOwnership.ApplyAll(before);
		LF_TestCharacterFixture.Delete(buyer);
		LF_TestCharacterFixture.Delete(padEntity);

		// Every non-reload run (the e2e save boot among them) leaves one helicopter stored at the hangar.
		SeedE2E(ctx);
		Finish();
	}

	//------------------------------------------------------------------------------------------------
	//! The hangar catalogue row, first in the list so a pack row for the same lot does not answer instead.
	protected static void AddRow()
	{
		LF_VehiclePricesConfig config = LF_VehiclePricesConfig.Get();
		if (!config || !config.m_aVehicles)
			return;

		LF_VehiclePriceEntry entry = LF_VehiclePriceEntry.Make(CATALOG, LF_VehicleCatalog.S105_LOCKED, PRICE);
		entry.m_iBuyOverride = PRICE;
		entry.m_sLotId = LF_HangarPad.DEFAULT_LOT_ID;
		entry.m_sCapacityClass = "helicopter";
		entry.m_sNameKey = "#LF-Vehicle_UH1HCivil";
		config.m_aVehicles.InsertAt(entry, 0);
	}

	//------------------------------------------------------------------------------------------------
	protected static void Finish()
	{
		LF_VehiclePricesConfig.Reload();
		LF_HangarPad.ResetStatics();
	}

	//------------------------------------------------------------------------------------------------
	//! A hangar prop on open ground beside the annex garage (the pad is found by its component).
	static IEntity SpawnPad(LF_TestContext ctx)
	{
		IEntity garage = GetGame().GetWorld().FindEntityByName(LF_TestAnnex.GARAGE);
		ctx.NotNull(garage, "the world places the annex garage");
		if (!garage)
			return null;

		vector origin = garage.GetOrigin() + "40 0 0";
		origin[1] = GetGame().GetWorld().GetSurfaceY(origin[0], origin[2]);
		IEntity pad = LF_Utils.SpawnEntityPrefab(PAD_PREFAB, origin);
		ctx.NotNull(pad, "the hangar prop spawns");
		return pad;
	}

	//------------------------------------------------------------------------------------------------
	//! wt e2e save boot: a helicopter stored at the hangar when the shutdown save runs.
	static void SeedE2E(LF_TestContext ctx)
	{
		LF_VehicleOwnership.Register(E2E_ID, E2E_OWNER, E2E_ID, CATALOG, LF_VehicleCatalog.S105_LOCKED, LF_HangarPad.DEFAULT_LOT_ID, E2E_PLATE, "#LF-Vehicle_UH1HCivil", true);
		ctx.True(LF_VehicleOwnership.Store(E2E_ID, E2E_OWNER), "e2e hangar helicopter is stored before the save");
		ctx.EqualStr(E2E_ID, LF_HangarPad.StoredHere(E2E_OWNER, LF_HangarPad.DEFAULT_LOT_ID), "e2e the hangar lists the helicopter before the save");
	}

	//------------------------------------------------------------------------------------------------
	//! wt e2e reload boot: the helicopter is still listed at the hangar and takes out onto the pad.
	static void VerifyE2E(LF_TestContext ctx)
	{
		if (!LF_E2E.RequiresSeed("hangar helicopter (#5286)", !LF_VehicleOwnership.GetOwner(E2E_ID).IsEmpty()))
			return;

		ctx.True(LF_VehicleOwnership.IsStored(E2E_ID), "e2e the hangar helicopter is still stored after the restart");
		ctx.EqualStr(E2E_ID, LF_HangarPad.StoredHere(E2E_OWNER, LF_HangarPad.DEFAULT_LOT_ID), "e2e the hangar lists the helicopter after the restart");
		IEntity padEntity = SpawnPad(ctx);
		LF_HangarPadComponent hangar = LF_Component<LF_HangarPadComponent>.Find(padEntity);
		IEntity owner = LF_TestCharacterFixture.Spawn(ctx);
		if (!hangar || !owner)
		{
			LF_TestCharacterFixture.Delete(owner);
			LF_TestCharacterFixture.Delete(padEntity);
			return;
		}

		string vehicleId;
		string reasonKey;
		ctx.Equal(LF_EHangarResult.OK, LF_HangarPad.TakeOut(hangar, owner, E2E_OWNER, vehicleId, reasonKey), "e2e the helicopter takes out after the restart");
		IEntity heli = LF_VehicleOwnership.GetVehicle(E2E_ID);
		ctx.NotNull(heli, "e2e the helicopter stands on the pad after the restart");
		if (heli && vector.Distance(heli.GetOrigin(), padEntity.GetOrigin()) <= LF_HangarPad.PAD_REACH)
			LF_Debug.Info(LF_HangarPad.FEATURE, string.Format("e2e restart: %1 taken out on the pad", vehicleId));
		LF_TestCharacterFixture.Delete(LF_VehicleOwnership.GetVehicle(E2E_ID));
		LF_TestCharacterFixture.Delete(LF_VehicleOwnership.GetKey(E2E_ID));
		LF_VehicleOwnership.Scrap(E2E_ID);
		LF_TestCharacterFixture.Delete(owner);
		LF_TestCharacterFixture.Delete(padEntity);
	}
}

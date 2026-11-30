// red-proof: #5384, 2026-11-30 `tools/cli test --no-build --red LF_Test_HangarTownRefusal` (the hook registers the helicopter as an
// ordinary car, no hangar shop id): `a town garage's Store refuses the hangar helicopter in words` and the impound lines fail.
//! vehicles/hangar-town-refusal (#5384, follow-up of #5286): a hangar helicopter is kept at the hangar pad only.
//! A town garage's Store refuses it with its own line, the car impound neither lists it, picks it as the next
//! car out nor collects it (it says the hangar hands it out), and a helicopter left out at a restart (owned,
//! not stored, no entity) is taken out free at its hangar and can be put away again. A car stays handled as before.
[LF_TestInfo(LF_TestTier.WORLD)]
class LF_Test_HangarTownRefusal : LF_Test
{
	protected static const string OWNER = "lf-test-hangar-town-owner";
	protected static const string CAR = "lf-test-hangar-town-car";
	protected static const string HELI = "lf-test-hangar-town-heli";
	protected static const ResourceName CATALOG = "{70BAEEFC2D3FEE64}Prefabs/Vehicles/Helicopters/UH1H/UH1H.et";

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "vehicles/hangar-town-refusal";
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		array<ref LF_VehicleRecord> before = LF_VehicleOwnership.ExportAll();
		string heliShop = LF_HangarPad.DEFAULT_LOT_ID;
		if (RedProof())
			heliShop = "lf-test-not-the-hangar";

		// A car, then the helicopter: both owned, not stored, no entity (what a restart leaves on the street).
		LF_VehicleOwnership.Register(CAR, OWNER, CAR, CATALOG, LF_VehicleCatalog.S105_LOCKED, "lf-test-lot", "HT CR 5384", "#LF-Vehicle_UH1HCivil", true);
		LF_VehicleOwnership.Register(HELI, OWNER, HELI, CATALOG, LF_VehicleCatalog.S105_LOCKED, heliShop, "HT HE 5384", "#LF-Vehicle_UH1HCivil", true);

		// The town garage's Store.
		ctx.EqualStr("#LF-Garage_Aircraft", LF_Garage.TownStoreAircraftKey(HELI), "a town garage's Store refuses the hangar helicopter in words");
		ctx.EqualStr("", LF_Garage.TownStoreAircraftKey(CAR), "a car is not refused as an aircraft");
		ctx.EqualStr("", LF_Garage.TownStoreAircraftKey("lf-test-no-such-vehicle"), "an unknown vehicle is not an aircraft");

		// The car impound.
		ctx.EqualStr(CAR, LF_VehicleOwnership.LatestImpounded(OWNER), "the next car out of the impound is the car, never the helicopter");
		ctx.Equal(1, LF_VehicleOwnership.ImpoundedFor(OWNER).Count(), "the impound ledger lists the car only");
		ctx.Equal(2, LF_VehicleOwnership.ImpoundedFor(OWNER, true).Count(), "the hangar's view lists both");

		IEntity player = LF_TestCharacterFixture.Spawn(ctx);
		IEntity padEntity = LF_Test_HangarPad.SpawnPad(ctx);
		LF_HangarPadComponent hangar = LF_Component<LF_HangarPadComponent>.Find(padEntity);
		if (!player || !hangar)
		{
			ctx.NotNull(hangar, "the hangar prop carries LF_HangarPadComponent");
			Cleanup(before, player, padEntity);
			return;
		}

		string reasonKey;
		ctx.False(LF_VehicleOwnership.CollectFromImpound(HELI, OWNER, player, 0, LF_TestAnnex.IMPOUND_PAD_ID, reasonKey), "the impound desk does not collect the helicopter");
		ctx.EqualStr("#LF-Impound_Aircraft", reasonKey, "and says the hangar hands it out");
		ctx.True(LF_VehicleOwnership.IsImpounded(HELI), "the helicopter is still waiting for its hangar");
		ctx.True(LF_VehicleOwnership.GetVehicle(HELI) == null, "nothing spawned at the impound");

		// The hangar takes it out, free, onto its own pad.
		ctx.EqualStr(HELI, LF_HangarPad.StoredHere(OWNER, hangar.GetLotId()), "the hangar finds the helicopter left out at the restart");
		string vehicleId;
		LF_EHangarResult result = LF_HangarPad.TakeOut(hangar, player, OWNER, vehicleId, reasonKey);
		ctx.Equal(LF_EHangarResult.OK, result, "the hangar takes the helicopter out");
		IEntity heli = LF_VehicleOwnership.GetVehicle(HELI);
		ctx.NotNull(heli, "take out spawns the helicopter");
		if (heli)
			ctx.True(vector.Distance(heli.GetOrigin(), padEntity.GetOrigin()) <= LF_HangarPad.PAD_REACH, "it stands on the hangar pad");
		ctx.False(LF_VehicleOwnership.IsImpounded(HELI), "it is no longer at the impound");
		ctx.EqualStr(HELI, LF_HangarPad.OnPad(hangar, OWNER), "the hangar sees it on its pad");

		// And the hangar still keeps it.
		result = LF_HangarPad.PutAway(hangar, OWNER, vehicleId, reasonKey);
		ctx.Equal(LF_EHangarResult.OK, result, "the hangar puts it away");
		ctx.True(LF_VehicleOwnership.IsStored(HELI), "it is stored at the hangar");
		ctx.EqualStr(HELI, LF_HangarPad.StoredHere(OWNER, hangar.GetLotId()), "the hangar lists it");
		ctx.True(LF_VehicleOwnership.LatestStored(OWNER) != HELI, "a town garage's retrieve still never picks it");

		Cleanup(before, player, padEntity);
	}

	//------------------------------------------------------------------------------------------------
	protected static void Cleanup(array<ref LF_VehicleRecord> before, IEntity player, IEntity padEntity)
	{
		LF_TestCharacterFixture.Delete(LF_VehicleOwnership.GetVehicle(HELI));
		LF_TestCharacterFixture.Delete(LF_VehicleOwnership.GetKey(HELI));
		LF_VehicleOwnership.Scrap(HELI);
		LF_VehicleOwnership.Scrap(CAR);
		LF_VehicleOwnership.ApplyAll(before);
		LF_TestCharacterFixture.Delete(player);
		LF_TestCharacterFixture.Delete(padEntity);
		LF_HangarPad.ResetStatics();
	}
}

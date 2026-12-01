// red-proof: observed 2026-12-01 with `tools/cli test --no-build --red LF_Test_PoliceTowToLot` (the arrival check skipped): RED-OK, `the truck drops one car at the lot (expected 1, got 0)`, `the record reads TOWED on arrival`, `the owner pays the tow fee at the desk (expected 150, got 250)`. Green with the hook off.

//! The police tow truck (#5730, D15): an on-duty officer hooks an owned civilian car beside the
//! truck; when the truck reaches the impound yard the car reads TOWED and the desk asks the tow
//! fee. Off duty, too far, a police car, an occupied car and a second car on a loaded truck are
//! refused, and an unhooked car is untouched.
[LF_TestInfo(LF_TestTier.WORLD)]
class LF_Test_PoliceTowToLot : LF_Test
{
	protected static const string OWNER = "police-tow-owner";
	protected static const string HOOKED = "police-tow-hooked";
	protected static const string LOOSE = "police-tow-loose";
	protected static const string COP = "police-tow-cop";
	protected static const string HOOKED_PLATE = "PT HK 5730";
	protected static const string LOOSE_PLATE = "PT LS 5731";
	protected static const string COP_PLATE = "PT CP 5732";
	protected static const ResourceName POLICE_CAR = "{EFEB161F9BC2031D}Prefabs/Vehicles/Wheeled/UAZ469/LF_UAZ469_Police.et";
	protected static const int T0 = 1800000000;

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "police/tow-to-lot";
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		// The rule.
		ctx.EqualStr("", LF_PoliceTowRules.Refusal(true, 5, true, false, false, false, false, false), "an on-duty officer hooks an owned car beside the truck");
		ctx.EqualStr("#LF-PoliceTow_OnDutyOnly", LF_PoliceTowRules.Refusal(false, 5, true, false, false, false, false, false), "an officer off duty cannot hook");
		ctx.EqualStr("#LF-PoliceTow_NoCar", LF_PoliceTowRules.Refusal(true, LF_PoliceTow.HOOK_METRES + 1, true, false, false, false, false, false), "a car away from the truck cannot be hooked");
		ctx.EqualStr("#LF-PoliceTow_NoCar", LF_PoliceTowRules.Refusal(true, 5, false, false, false, false, false, false), "a car that is no owned record cannot be hooked");
		ctx.EqualStr("#LF-PoliceTow_PoliceCar", LF_PoliceTowRules.Refusal(true, 5, true, true, false, false, false, false), "a police car refuses");
		ctx.EqualStr("#LF-PoliceTow_Occupied", LF_PoliceTowRules.Refusal(true, 5, true, false, true, false, false, false), "an occupied car refuses");
		ctx.EqualStr("#LF-PoliceTow_Loaded", LF_PoliceTowRules.Refusal(true, 5, true, false, false, true, false, false), "a loaded truck takes no second car");

		ctx.EqualStr("#LF-PoliceTow_InYard", LF_PoliceTowRules.Refusal(true, 5, true, false, false, false, true, false), "a truck in the impound yard hooks nothing");
		ctx.EqualStr("#LF-PoliceTow_Stolen", LF_PoliceTowRules.Refusal(true, 5, true, false, false, false, false, true), "a stolen car is not towed");
		ctx.False(LF_PoliceTowRules.Eligible(true, true, false, false), "the hook looks past a police car");
		ctx.True(LF_PoliceTowRules.Eligible(true, false, false, false), "the hook takes an owned civilian car");

		IEntity desk = GetGame().GetWorld().FindEntityByName(LF_TestAnnex.IMPOUND_DESK);
		ctx.True(desk != null, "Annex_Impound_Desk is placed");
		if (ctx.FailureCount() > 0)
			return;

		IEntity owner = LF_TestCharacterFixture.Spawn(ctx);
		if (!owner)
			return;

		array<ref LF_VehicleRecord> before = LF_VehicleOwnership.ExportAll();
		LF_PoliceTow.ResetStatics();
		LF_VehicleOwnership.Register(HOOKED, OWNER, HOOKED, LF_VehicleCatalog.S105, LF_VehicleCatalog.S105_LOCKED, LF_TestAnnex.LOT_ID, HOOKED_PLATE, "#EL-Vehicle_S105", true);
		LF_VehicleOwnership.Register(LOOSE, OWNER, LOOSE, LF_VehicleCatalog.S105, LF_VehicleCatalog.S105_LOCKED, LF_TestAnnex.LOT_ID, LOOSE_PLATE, "#EL-Vehicle_S105", true);
		LF_VehicleOwnership.Register(COP, OWNER, COP, POLICE_CAR, POLICE_CAR, LF_TestAnnex.LOT_ID, COP_PLATE, "#EL-Vehicle_S105", true);

		// A street spot clear of the impound yard and the garages; the truck stands beside the car.
		vector spot = StreetSpot(ctx, desk.GetOrigin(), 120);
		IEntity hooked = Place(ctx, HOOKED, owner, spot);
		IEntity loose = Place(ctx, LOOSE, owner, spot + "0 0 40");
		IEntity cop = Place(ctx, COP, owner, spot + "7 0 -5");
		IEntity truck = LF_Utils.SpawnEntityPrefab(LF_VehicleCatalog.S105, Ground(spot + "7 0 0"));
		ctx.True(truck != null, "a stand-in tow truck stands beside the car");
		if (hooked && loose && cop && truck)
		{
			ctx.False(LF_PoliceTow.AtImpound(truck.GetOrigin()), "the truck starts away from the impound yard");
			ctx.EqualStr("#LF-PoliceTow_OnDutyOnly", LF_PoliceTow.Hook(false, truck, hooked), "off duty: no hook");
			ctx.EqualStr("#LF-PoliceTow_NoCar", LF_PoliceTow.Hook(true, truck, loose), "the car 40 m off is not beside the truck");
			ctx.EqualStr("#LF-PoliceTow_NoCar", LF_PoliceTow.Hook(true, truck, null), "no car: no hook");
			ctx.EqualStr("#LF-PoliceTow_PoliceCar", LF_PoliceTow.Hook(true, truck, cop), "the police car beside the truck refuses");
			ctx.EqualStr("", LF_PoliceTow.HookedOn(truck), "nothing is hooked after the refusals");
			ctx.True(LF_PoliceTow.NearestCar(truck) == hooked, "the hook looks past the closer police car to the civilian car");
			ctx.EqualStr("", LF_PoliceTow.Hook(true, truck, hooked), "an on-duty officer hooks the car beside the truck");
			ctx.EqualStr(HOOKED, LF_PoliceTow.Unhook(truck), "unhook lets go of the hooked car");
			ctx.EqualStr("", LF_PoliceTow.HookedOn(truck), "the truck is empty after the unhook");
			ctx.EqualStr("", LF_PoliceTow.Hook(true, truck, hooked), "the car is hooked again");
			ctx.EqualStr(HOOKED, LF_PoliceTow.HookedOn(truck), "the truck carries the hooked car");
			ctx.EqualStr("#LF-PoliceTow_Loaded", LF_PoliceTow.Hook(true, truck, hooked), "a loaded truck takes no second car");

			ctx.Equal(0, LF_PoliceTow.Check(T0), "away from the yard nothing is towed");
			ctx.True(LF_VehicleOwnership.GetVehicle(HOOKED) != null, "the hooked car waits until the truck reaches the lot");

			// The truck drives into the impound yard.
			truck.SetOrigin(Ground(desk.GetOrigin() + "0 0 8"));
			truck.Update();
			ctx.True(LF_PoliceTow.AtImpound(truck.GetOrigin()), "the truck is in the impound yard");

			// RedProof(): the arrival check is skipped, so the tow assertions fail.
			int towed = 0;
			if (!RedProof())
				towed = LF_PoliceTow.Check(T0 + 60);

			ctx.Equal(1, towed, "the truck drops one car at the lot");
			ctx.True(LF_VehicleOwnership.GetVehicle(HOOKED) == null, "the hooked car is off the street");
			ctx.True(LF_VehicleOwnership.IsImpounded(HOOKED), "the hooked car waits at the impound lot");
			LF_VehicleStateRow state = LF_VehicleOwnership.StateOf(HOOKED);
			ctx.True(state && state.m_iTowState == LF_EVehicleTowState.TOWED, "the record reads TOWED on arrival");
			if (state)
				ctx.Equal(T0 + 60, state.m_iTowedAt, "the record keeps when it was dropped");

			ctx.Equal(LF_GarageConfig.TowFee(), LF_VehicleTow.FeeOf(HOOKED), "the owner pays the tow fee at the desk");
			ctx.EqualStr("", LF_PoliceTow.HookedOn(truck), "the truck is empty after the drop");
			ctx.EqualStr("#LF-PoliceTow_InYard", LF_PoliceTow.Hook(true, truck, loose), "a truck in the yard hooks nothing (no second tow of a released car)");

			ctx.True(LF_VehicleOwnership.GetVehicle(LOOSE) != null, "the unhooked car is still on the street");
			LF_VehicleStateRow looseState = LF_VehicleOwnership.StateOf(LOOSE);
			ctx.True(!looseState || looseState.m_iTowState == LF_EVehicleTowState.NONE, "the unhooked car is not TOWED");
			ctx.True(LF_VehicleOwnership.GetVehicle(COP) != null, "the police car is untouched");
		}

		// Cleanup.
		RemoveCar(HOOKED);
		RemoveCar(LOOSE);
		RemoveCar(COP);
		if (truck)
			SCR_EntityHelper.DeleteEntityAndChildren(truck);

		LF_PoliceTow.ResetStatics();
		LF_TestCharacterFixture.Delete(owner);
		LF_VehicleOwnership.ApplyAll(before);
		LF_LicensePlateRegistry.Release(HOOKED_PLATE);
		LF_LicensePlateRegistry.Release(LOOSE_PLATE);
		LF_LicensePlateRegistry.Release(COP_PLATE);
	}

	//------------------------------------------------------------------------------------------------
	protected vector Ground(vector spot)
	{
		spot[1] = GetGame().GetWorld().GetSurfaceY(spot[0], spot[2]) + 0.5;
		return spot;
	}

	//------------------------------------------------------------------------------------------------
	//! A spot `metres` from `from` with 50 m clear of every garage and of the impound yard.
	protected vector StreetSpot(LF_TestContext ctx, vector from, float metres)
	{
		float radius = LF_GarageConfig.TowExemptNearGarage() + 50;
		array<vector> directions = {"1 0 0", "-1 0 0", "0 0 1", "0 0 -1"};
		foreach (vector direction : directions)
		{
			vector spot = from + direction * metres;
			if (!LF_VehicleTow.NearGarage(spot, radius))
				return Ground(spot);
		}

		ctx.Fail("no street spot clear of the garages");
		return Ground(from + "120 0 0");
	}

	//------------------------------------------------------------------------------------------------
	//! Releases the car on the impound pad (no fee) and moves it to `spot`.
	protected IEntity Place(LF_TestContext ctx, string vehicleId, IEntity owner, vector spot)
	{
		string reasonKey;
		ctx.True(LF_VehicleOwnership.CollectFromImpound(vehicleId, OWNER, owner, 0, LF_TestAnnex.IMPOUND_PAD_ID, reasonKey), vehicleId + " is put in the world");
		IEntity vehicle = LF_VehicleOwnership.GetVehicle(vehicleId);
		if (!vehicle)
			return null;

		vehicle.SetOrigin(Ground(spot));
		vehicle.Update();
		return vehicle;
	}

	//------------------------------------------------------------------------------------------------
	protected void RemoveCar(string vehicleId)
	{
		IEntity key = LF_VehicleOwnership.GetKey(vehicleId);
		if (key)
			SCR_EntityHelper.DeleteEntityAndChildren(key);

		IEntity vehicle = LF_VehicleOwnership.GetVehicle(vehicleId);
		if (vehicle)
			SCR_EntityHelper.DeleteEntityAndChildren(vehicle);
	}
}

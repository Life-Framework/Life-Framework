// red-proof: RedProof() skips the refused touchdown and the low-hover steps: the vehicle's replicated hold stays clear, so "the hold is a replicated flag on the vehicle", "the get-out check reads the vehicle's flag" and "a low, almost still hover off the pad holds" fail.
//! vehicles/landing-hold-replicated (#5411, follow-up to WW-13 #5290): the landing rule's hold is a replicated flag
//! on the vehicle (RplProp), so a rider who boards after the touchdown, a late joiner and a dedicated-server client
//! all read it, and nothing stale stays on a machine after its player leaves. A hover under 3 m that is almost still
//! counts as a touchdown, so a pilot cannot drop riders in town from a low hover; a fast low pass or a slow high
//! hover does not. A pad landing clears the flag, and so does hover-taxiing onto the pad; crawling off it holds again.
[LF_TestInfo(LF_TestTier.WORLD)]
class LF_Test_LandingRuleHold : LF_Test
{
	protected static const ResourceName VEHICLE_PREFAB = "{EFEB161F9BC2031D}Prefabs/Vehicles/Wheeled/UAZ469/LF_UAZ469_Police.et";
	protected static const string ZONE = "lf-test-landing-hold-town";

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "vehicles/landing-hold-replicated";
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		LF_LandingRule.ClearState();
		IEntity garage = GetGame().GetWorld().FindEntityByName(LF_TestAnnex.GARAGE);
		ctx.NotNull(garage, "the world places the annex garage");
		if (!garage)
			return;

		vector padAt = garage.GetOrigin() + "40 0 0";
		padAt[1] = GetGame().GetWorld().GetSurfaceY(padAt[0], padAt[2]);
		IEntity pad = LF_Utils.SpawnEntityPrefab(LF_Test_LandingRule.PAD_PREFAB, padAt);
		vector carAt = padAt + "0 0 30";
		carAt[1] = GetGame().GetWorld().GetSurfaceY(carAt[0], carAt[2]) + 0.5;
		Vehicle vehicle = Vehicle.Cast(LF_Utils.SpawnEntityPrefab(VEHICLE_PREFAB, carAt));
		ctx.NotNull(pad, "the landing pad prop spawns");
		ctx.NotNull(vehicle, "a vehicle spawns to carry the hold");
		if (!pad || !vehicle)
		{
			SCR_EntityHelper.DeleteEntityAndChildren(vehicle);
			SCR_EntityHelper.DeleteEntityAndChildren(pad);
			return;
		}

		LF_Zones.RegisterCircle(ZONE, LF_ZoneRule.SAFE, padAt, 200);
		vector onPad = padAt + "5 0 0";
		vector offPad = padAt + "40 0 0";
		EntityID id = vehicle.GetID();

		ctx.False(vehicle.LF_IsLandingHeld(), "a fresh vehicle is not held");
		ctx.True(LF_LandingRule.MayExitVehicle(vehicle), "a fresh vehicle lets riders out");

		// A refused touchdown writes the replicated flag on the vehicle itself.
		if (!RedProof())
			LF_LandingRule.Touchdown(id, 0, offPad);

		ctx.True(vehicle.LF_IsLandingHeld(), "the hold is a replicated flag on the vehicle");
		ctx.False(LF_LandingRule.MayExitVehicle(vehicle), "the get-out check reads the vehicle's flag");

		// A pad landing clears it.
		LF_LandingRule.Touchdown(id, 0, onPad);
		ctx.False(vehicle.LF_IsLandingHeld(), "a pad landing clears the replicated flag");
		ctx.True(LF_LandingRule.MayExitVehicle(vehicle), "riders may get out after the pad landing");

		// Low hover: under 3 m and almost still is a touchdown, even with no ground contact.
		ctx.True(LF_LandingRule.CountsAsGround(false, 1.5, 0.5), "a hover at 1.5 m, almost still, counts as a touchdown");
		ctx.False(LF_LandingRule.CountsAsGround(false, 1.5, 15), "a fast pass at 1.5 m is not a touchdown");
		ctx.False(LF_LandingRule.CountsAsGround(false, 8, 0.5), "a slow hover at 8 m is not a touchdown");
		ctx.True(LF_LandingRule.CountsAsGround(true, 0, 0), "ground contact is a touchdown");

		if (!RedProof())
		{
			LF_LandingRule.Step(id, 0, offPad, 20, LF_LandingRule.CountsAsGround(false, 20, 10));
			LF_LandingRule.Step(id, 0, offPad, 1.5, LF_LandingRule.CountsAsGround(false, 1.5, 0.5));
		}

		ctx.True(vehicle.LF_IsLandingHeld(), "a low, almost still hover off the pad holds the vehicle");
		ctx.False(LF_LandingRule.MayExitVehicle(vehicle), "nobody steps out of the low hover");

		// Still down, a hover-taxi of more than 5 m is judged again: onto the pad frees it, off the pad holds it.
		LF_LandingRule.Step(id, 0, onPad, 1.5, true);
		ctx.False(vehicle.LF_IsLandingHeld(), "hover-taxiing onto the pad without climbing frees the vehicle");
		LF_LandingRule.Step(id, 0, onPad + "2 0 0", 1.5, true);
		ctx.False(vehicle.LF_IsLandingHeld(), "a 2 m drift on the pad is not judged again");
		LF_LandingRule.Step(id, 0, offPad, 1.5, true);
		ctx.True(vehicle.LF_IsLandingHeld(), "crawling off the pad without climbing holds the vehicle");

		// ClearState (tests) also clears the flag it set.
		LF_LandingRule.ClearState();
		ctx.False(vehicle.LF_IsLandingHeld(), "clearing the rule's state clears the vehicle's flag");

		LF_Zones.Unregister(ZONE);
		SCR_EntityHelper.DeleteEntityAndChildren(vehicle);
		SCR_EntityHelper.DeleteEntityAndChildren(pad);
	}
}

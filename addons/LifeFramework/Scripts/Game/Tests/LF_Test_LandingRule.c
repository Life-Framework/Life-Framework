// red-proof: red before the rule (WW-13, #5290): the test names LF_LandingRule, which did not exist, so the first run failed to compile.
// RedProof() skips registering the town zone: the 40 m off-pad touchdown is then allowed and the refusal, the log count and the exit lines fail.
//! vehicles/landing-rule (WW-13, #5290, decision D7): inside a town safe zone a helicopter lands only within 20 m of a
//! marked landing pad. A touchdown on the pad is allowed; 40 m off it, inside the zone, is refused and logged
//! (`[LFDebug:LandingRule] refused`); a point outside every town zone is allowed; after the refused touchdown nobody can get
//! out, and the exit is allowed again once a pad landing frees the helicopter. The pad prop is found by its component
//! (`LF_LandingPadComponent` in LF_Places), never by coordinates. A character body stands in for the helicopter's id.
[LF_TestInfo(LF_TestTier.WORLD)]
class LF_Test_LandingRule : LF_Test
{
	static const ResourceName PAD_PREFAB = "{7C3A9E15D2B64F80}Prefabs/Props/LF_LandingPad.et";
	protected static const string ZONE = "lf-test-landing-town";

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "vehicles/landing-rule";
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
		IEntity pad = LF_Utils.SpawnEntityPrefab(PAD_PREFAB, padAt);
		ctx.NotNull(pad, "the landing pad prop spawns");
		LF_LandingPadComponent padComponent = LF_Component<LF_LandingPadComponent>.Find(pad);
		ctx.NotNull(padComponent, "the landing pad carries LF_LandingPadComponent");
		IEntity stand = LF_TestCharacterFixture.Spawn(ctx);
		if (!pad || !padComponent || !stand)
		{
			LF_TestCharacterFixture.Delete(stand);
			LF_TestCharacterFixture.Delete(pad);
			return;
		}

		array<IEntity> pads = {};
		LF_Places.FindAll(LF_LandingRule.KIND_PAD, pads);
		ctx.True(pads.Contains(pad), "the pad is found by kind through LF_Places");

		if (!RedProof())
			LF_Zones.RegisterCircle(ZONE, LF_ZoneRule.SAFE, padAt, 200);

		vector onPad = padAt + "5 0 0";
		vector offPad = padAt + "40 0 0";
		vector outside = padAt + "600 0 0";
		EntityID id = stand.GetID();

		// A pad inside the town zone: allowed.
		ctx.True(LF_LandingRule.Touchdown(id, 0, onPad), "a touchdown on the pad inside the town zone is allowed");
		ctx.True(LF_LandingRule.MayExit(id), "after a pad landing everyone may get out");

		// 40 m off the pad inside the zone: refused, counted, held.
		int refusedBefore = LF_LandingRule.RefusedCount();
		ctx.False(LF_LandingRule.Touchdown(id, 0, offPad), "a touchdown 40 m off the pad inside the town zone is refused");
		ctx.Equal(refusedBefore + 1, LF_LandingRule.RefusedCount(), "the refusal is counted (and logged as [LFDebug:LandingRule] refused)");
		ctx.False(LF_LandingRule.MayExit(id), "after a refused touchdown nobody can get out");
		ctx.False(LF_LandingRule.MayExitVehicle(stand), "the get-out check agrees for the vehicle entity");

		// Lifting off changes nothing; a landing outside every town zone frees it.
		LF_LandingRule.Step(id, 0, offPad, 20, false);
		ctx.False(LF_LandingRule.MayExit(id), "in the air the helicopter is still held");
		LF_LandingRule.Step(id, 0, outside, 0, true);
		ctx.True(LF_LandingRule.MayExit(id), "landing outside every town zone frees the helicopter");
		ctx.True(LF_LandingRule.Touchdown(id, 0, outside), "a point outside every town zone is allowed");

		// Held again, then freed by a pad landing through the tick's air-to-ground step.
		LF_LandingRule.Touchdown(id, 0, offPad);
		ctx.False(LF_LandingRule.MayExit(id), "held again after a second off-pad touchdown");
		LF_LandingRule.Step(id, 0, onPad, 12, false);
		LF_LandingRule.Step(id, 0, onPad, 0, true);
		ctx.True(LF_LandingRule.MayExit(id), "a pad landing after lift-off allows the exit again");

		// The pure rule and the warning band.
		ctx.True(LF_LandingRule.ShouldWarn(true, false, 20), "low over a town with no pad in reach warns the pilot");
		ctx.False(LF_LandingRule.ShouldWarn(true, true, 20), "a pad in reach: no warning");
		ctx.False(LF_LandingRule.ShouldWarn(true, false, 60), "above 30 m: no warning");
		ctx.False(LF_LandingRule.ShouldWarn(false, false, 20), "outside a town: no warning");

		LF_Zones.Unregister(ZONE);
		LF_LandingRule.ClearState();
		LF_TestCharacterFixture.Delete(stand);
		LF_TestCharacterFixture.Delete(pad);
	}
}

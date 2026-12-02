// red-proof: RedProof() skips the publish after the raise, so the placed pole still reads NONE (run `tools\cli test --no-build --red LF_Test_EveronTurfPoleFlag`).
//! The pack's turf pole prop flies the holder's flag (turf pole cloth, release-0.5.0 known issue). The
//! grid cell slice-tu-8 places the pole; it carries its plain cloth child (the cloth LF_SiteFlagCloth hides
//! while a gang's flag shows), publishes the holder's flag with its status, flies the new holder's flag on a
//! hand-over and the plain cloth again when the flag comes down. The replicated number is the state: the
//! cloth itself is local decoration (a dedicated server builds none), pictured by the turfdemo session.
[LF_TestInfo(LF_TestTier.WORLD, pack: true)]
class LF_Test_EveronTurfPoleFlag : LF_Test
{
	static const string POLE_ID = "turf-demo-neutral";
	static const string FOUNDER_A = "lf-test-turfflag-founder-a";
	static const string FOUNDER_B = "lf-test-turfflag-founder-b";
	static const string FOUNDER_C = "lf-test-turfflag-founder-c";

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "everon/turf-pole-flag";
	}

	//------------------------------------------------------------------------------------------------
	protected static void Hold(string orgId)
	{
		array<string> poles = {POLE_ID};
		array<string> holders = {orgId};
		array<int> seconds = {60};
		LF_TurfPoles.RestoreHolders(poles, holders, seconds);
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		LF_TestLegacySnapshot kept = LF_TestLegacySnapshot.Take();
		RunWiped(ctx);
		kept.Restore();
	}

	//------------------------------------------------------------------------------------------------
	protected void RunWiped(LF_TestContext ctx)
	{
		LF_OrganizationManager.Reset();
		LF_OrgFlags.ResetStatics();
		LF_TurfPoles.ClearState();

		IEntity placed = LF_Places.Find(LF_TurfPoles.PLACE_KIND, POLE_ID);
		ctx.NotNull(placed, "the grid cell places the neutral pole");
		LF_TurfPoleComponent pole = LF_Component<LF_TurfPoleComponent>.Find(placed);
		ctx.NotNull(pole, "the placed pole carries the turf pole component");
		if (!placed || !pole)
			return;

		ctx.NotNull(LF_SiteFlagCloth.PlainCloth(placed), "the pole hangs a plain cloth for the flag to cover");

		LF_Organization orgA = LF_OrganizationManager.Create(FOUNDER_A, "Turf Flag Crew A");
		LF_Organization orgB = LF_OrganizationManager.Create(FOUNDER_B, "Turf Flag Crew B");
		ctx.NotNull(orgA, "gang A exists");
		ctx.NotNull(orgB, "gang B exists");
		if (!orgA || !orgB)
			return;

		ctx.True(LF_OrgFlags.Set(orgA.GetId(), 4), "gang A flies flag 4");
		ctx.True(LF_OrgFlags.Set(orgB.GetId(), 9), "gang B flies flag 9");

		// Unheld: the plain cloth.
		pole.PublishState(LF_TurfPoles.StateOf(POLE_ID));
		ctx.Equal(LF_OrgFlags.NONE, pole.GetFlag(), "an unclaimed pole flies the plain cloth");

		// A raise: the pole shows the holder's flag with the holder's name.
		Hold(orgA.GetId());
		if (!RedProof())
			pole.PublishState(LF_TurfPoles.StateOf(POLE_ID));

		ctx.Equal(4, pole.GetFlag(), "a raised pole flies the holder's flag");
		ctx.EqualStr("Turf Flag Crew A", pole.GetHolderName(), "the status names the holder with the flag");

		// A hand-over to the rival.
		Hold(orgB.GetId());
		pole.PublishState(LF_TurfPoles.StateOf(POLE_ID));
		ctx.Equal(9, pole.GetFlag(), "a hand-over flies the new holder's flag");

		// A gang founded this session has no flag row yet: raising a pole gives it the first free flag.
		LF_Organization orgC = LF_OrganizationManager.Create(FOUNDER_C, "Turf Flag Crew C");
		ctx.NotNull(orgC, "gang C exists");
		if (orgC)
		{
			ctx.Equal(LF_OrgFlags.NONE, LF_OrgFlags.FlagOf(orgC.GetId()), "a new gang has no flag before it holds a pole");
			Hold(orgC.GetId());
			pole.PublishState(LF_TurfPoles.StateOf(POLE_ID));
			ctx.True(LF_OrgFlags.IsValid(pole.GetFlag()), "a new gang's pole flies a real flag, not the plain cloth");
			ctx.Equal(LF_OrgFlags.FlagOf(orgC.GetId()), pole.GetFlag(), "the pole flies the flag the gang was given");
		}

		// A take-down empties the holder.
		LF_TurfPoles.ClearState();
		pole.PublishState(LF_TurfPoles.StateOf(POLE_ID));
		ctx.Equal(LF_OrgFlags.NONE, pole.GetFlag(), "a pole taken down flies the plain cloth again");
		ctx.EqualStr("", pole.GetHolderName(), "a pole taken down reads unclaimed");

		LF_TurfPoles.ClearState();
		LF_OrgFlags.ResetStatics();
		LF_OrganizationManager.Reset();
	}
}

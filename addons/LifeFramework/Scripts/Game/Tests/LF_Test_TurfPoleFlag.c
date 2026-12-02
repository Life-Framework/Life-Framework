// red-proof: RedProof() skips the gang's flag pick, so gang A's pole reads NONE instead of flag 7 (run `tools\cli test --no-build --red LF_Test_TurfPoleFlag`).
//! Turf pole flag (turf pole cloth, release-0.5.0 known issue): the flag a pole flies is the holder's gang flag
//! (LF_OrgFlags), NONE (the plain white cloth) while the pole is unheld, and follows a hand-over, a take-down and
//! a flag picked at the registry wall. Pure over the hold state and the register; the pack leg
//! (everon/turf-pole-flag) checks the same on the placed pole prop.
[LF_TestInfo(LF_TestTier.LOGIC)]
class LF_Test_TurfPoleFlag : LF_Test
{
	override string GetName()
	{
		return "sites/turf-pole-flag";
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

		LF_Organization orgA = LF_OrganizationManager.Create("flag-pole-founder-a", "Flag Pole Crew A");
		LF_Organization orgB = LF_OrganizationManager.Create("flag-pole-founder-b", "Flag Pole Crew B");
		ctx.NotNull(orgA, "gang A exists");
		ctx.NotNull(orgB, "gang B exists");
		if (!orgA || !orgB)
			return;

		string idA = orgA.GetId();
		string idB = orgB.GetId();
		if (!RedProof())
			ctx.True(LF_OrgFlags.Set(idA, 7), "gang A flies flag 7");

		ctx.True(LF_OrgFlags.Set(idB, 12), "gang B flies flag 12");

		// Unheld: no state, an empty holder, a holder off the register all fly the plain cloth.
		ctx.Equal(LF_OrgFlags.NONE, LF_TurfPoleComponent.FlagOfState(null), "no state flies the plain cloth");
		LF_SiteHoldState state = new LF_SiteHoldState();
		ctx.Equal(LF_OrgFlags.NONE, LF_TurfPoleComponent.FlagOfState(state), "an unheld pole flies the plain cloth");
		state.m_sHolderOrgId = "flag-pole-ghost";
		ctx.Equal(LF_OrgFlags.NONE, LF_TurfPoleComponent.FlagOfState(state), "a holder off the register flies the plain cloth");

		// Held: the holder's flag; a hand-over flies the new holder's.
		state.m_sHolderOrgId = idA;
		ctx.Equal(7, LF_TurfPoleComponent.FlagOfState(state), "gang A's pole flies flag 7");
		state.m_sHolderOrgId = idB;
		ctx.Equal(12, LF_TurfPoleComponent.FlagOfState(state), "a hand-over flies gang B's flag 12");

		// A flag picked at the wall reaches the pole on the next publish.
		ctx.True(LF_OrgFlags.Set(idB, 3), "gang B picks flag 3 at the wall");
		ctx.Equal(3, LF_TurfPoleComponent.FlagOfState(state), "the pole follows the newly picked flag");

		// A take-down empties the holder: the plain cloth again.
		state.m_sHolderOrgId = "";
		ctx.Equal(LF_OrgFlags.NONE, LF_TurfPoleComponent.FlagOfState(state), "a pole taken down flies the plain cloth");

		LF_TurfPoles.ClearState();
		LF_OrgFlags.ResetStatics();
		LF_OrganizationManager.Reset();
	}
}

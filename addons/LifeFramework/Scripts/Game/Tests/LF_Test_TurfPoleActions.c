// red-proof: 2026-12-01 `tools\cli test --no-build --red LF_Test_TurfPoleActions` (skipping the out-of-range take-down)
// printed RED-OK: "an officer 31 m from a 30 m pole is refused (expected 4, got 0)"; green with the hook off.

//------------------------------------------------------------------------------------------------
//! The turf pole's action rows (#5682 follow-up): the take-down row is offered only to an officer on
//! duty at a held pole, the server refuses an officer outside the pole's radius (flag stays up, nothing
//! paid) and takes the flag down for $100 inside it; the status row reads unclaimed, held or raising
//! from the replicated status, and the raise progress steps in tenths.
[LF_TestInfo(LF_TestTier.LOGIC)]
class LF_Test_TurfPoleActions : LF_Test
{
	protected static const string POLE = "pole-actions-test";
	protected static const string GANG = "pole-actions-test-gang";

	override string GetName()
	{
		return "police/turf-pole-actions";
	}

	override void Run(LF_TestContext ctx)
	{
		LF_DutyBonus.ResetStatics();
		LF_TurfTakeDown.ResetStatics();
		LF_TurfPoles.ClearState();
		Hold();

		// Who sees the take-down row.
		ctx.True(LF_TurfTakeDownAction.Offered(true, "Ashen Crew"), "an officer on duty sees the row at a held pole");
		ctx.False(LF_TurfTakeDownAction.Offered(true, ""), "nobody sees the row at a neutral pole");
		ctx.False(LF_TurfTakeDownAction.Offered(false, "Ashen Crew"), "a civilian or off-duty officer never sees the row");

		// Outside the radius: refused, the flag stays up, nothing paid.
		LF_PlayerAccount officer = LF_PlayerAccountManager.GetOrCreate("pole-actions-test-officer");
		officer.SetFaction(LF_Faction.POLICE);
		officer.SetPoliceRank(0);
		officer.SetOnDuty(true);
		vector pole = "1000 50 1000";
		int paid = -1;
		LF_ETurfTakeDown result = LF_ETurfTakeDown.TAKEN;
		if (!RedProof())
			result = LF_TurfTakeDownAction.ServeAt(officer, POLE, pole, 30, "1031 50 1000", 60000, paid);

		ctx.Equal(LF_ETurfTakeDown.OUT_OF_RANGE, result, "an officer 31 m from a 30 m pole is refused");
		ctx.Equal(0, paid, "a refused take-down pays nothing");
		ctx.EqualStr(GANG, LF_TurfPoles.HolderOf(POLE), "the flag stays up when the officer is too far");
		ctx.Equal(0, LF_DutyBonus.Pending(officer), "no bonus waits after a refusal");

		// Inside the radius: the flag comes down for $100.
		result = LF_TurfTakeDownAction.ServeAt(officer, POLE, pole, 30, "1029 50 1000", 60000, paid);
		ctx.Equal(LF_ETurfTakeDown.TAKEN, result, "an officer 29 m from a 30 m pole takes the flag down");
		ctx.Equal(100, paid, "the take-down pays $100");
		ctx.EqualStr("", LF_TurfPoles.HolderOf(POLE), "the pole goes neutral");
		ctx.EqualStr("#LF-TurfTakeDown_OutOfRange", LF_TurfTakeDownAction.MessageKey(LF_ETurfTakeDown.OUT_OF_RANGE), "the too-far toast");
		ctx.EqualStr("#LF-TurfTakeDown_Done", LF_TurfTakeDownAction.MessageKey(LF_ETurfTakeDown.TAKEN), "the done toast");

		// The status row.
		string arg;
		ctx.EqualStr("#LF-TurfPole_StatusUnclaimed", LF_TurfPoleStatusAction.StatusKey("", 0, arg), "a neutral pole reads unclaimed");
		ctx.EqualStr("#LF-TurfPole_StatusHeld", LF_TurfPoleStatusAction.StatusKey("Ashen Crew", 0, arg), "a held pole reads held");
		ctx.EqualStr("Ashen Crew", arg, "the held row names the gang");
		ctx.EqualStr("#LF-TurfPole_StatusRaising", LF_TurfPoleStatusAction.StatusKey("Ashen Crew", 40, arg), "a raise under way wins over the holder");
		ctx.EqualStr("40%", arg, "the raising row shows the percent");

		// Raise progress in tenths.
		LF_SiteHoldState state = new LF_SiteHoldState();
		ctx.Equal(0, LF_TurfPoleComponent.RaisePctOf(state, 1800), "no raise reads 0");
		state.m_sCapturerOrgId = "rival";
		state.m_fCaptureProgress = 750;
		ctx.Equal(40, LF_TurfPoleComponent.RaisePctOf(state, 1800), "750 of 1800 s floors to 40%");
		state.m_fCaptureProgress = 1800;
		ctx.Equal(100, LF_TurfPoleComponent.RaisePctOf(state, 1800), "a finished raise reads 100%");
		state.m_sHolderOrgId = "rival";
		ctx.Equal(0, LF_TurfPoleComponent.RaisePctOf(state, 1800), "the holder's own presence is no raise");

		LF_TurfPoles.ClearState();
		LF_TurfTakeDown.ResetStatics();
		LF_DutyBonus.ResetStatics();
	}

	//------------------------------------------------------------------------------------------------
	protected static void Hold()
	{
		array<string> poles = {POLE};
		array<string> holders = {GANG};
		array<int> seconds = {60};
		LF_TurfPoles.RestoreHolders(poles, holders, seconds);
	}
}

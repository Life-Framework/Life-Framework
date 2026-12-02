// red-proof (2026-12-01, police cap trim): with PoliceCap still {100, 100, 100, 95, 70} this test failed on the lieutenant $25 cap rows; green with {100, 75, 50, 40, 25}.
// red-proof: 2026-12-01 `tools\cli test --no-build --red LF_Test_TurfTakeDownPay` (skipping the first take-down) printed
// RED PROOF OK: "the same raise never pays twice (expected 0, got 100)"; green with the hook off.

//------------------------------------------------------------------------------------------------
//! An officer on duty takes a held turf pole's flag down: the pole goes neutral and the officer earns
//! $100 inside the rank's hourly duty cap; off duty earns nothing and leaves the flag up; one raise
//! pays one take-down (#5682, D17).
[LF_TestInfo(LF_TestTier.LOGIC)]
class LF_Test_TurfTakeDownPay : LF_Test
{
	protected static const string POLE_A = "takedown-test-a";
	protected static const string POLE_B = "takedown-test-b";
	protected static const string GANG = "takedown-test-gang";

	override string GetName()
	{
		return "police/turf-takedown-pay";
	}

	override void Run(LF_TestContext ctx)
	{
		LF_DutyBonus.ResetStatics();
		LF_TurfTakeDown.ResetStatics();
		LF_TurfPoles.ClearState();
		Hold(POLE_A, POLE_B);
		int paid;

		// Off duty: refused, the flag stays up.
		LF_PlayerAccount offDuty = Officer("takedown-test-off", 0);
		offDuty.SetOnDuty(false);
		ctx.Equal(LF_ETurfTakeDown.NOT_OFFICER, LF_TurfTakeDown.TakeDownAt(offDuty, POLE_A, 50000, paid), "an officer off duty cannot take a flag down");
		ctx.Equal(0, paid, "an officer off duty earns nothing");
		ctx.EqualStr(GANG, LF_TurfPoles.HolderOf(POLE_A), "the flag stays up after a refused take-down");

		// A civilian: refused.
		LF_PlayerAccount civilian = LF_PlayerAccountManager.GetOrCreate("takedown-test-civ");
		civilian.SetFaction(LF_Faction.CIVILIAN);
		ctx.Equal(LF_ETurfTakeDown.NOT_OFFICER, LF_TurfTakeDown.TakeDownAt(civilian, POLE_A, 50000, paid), "a civilian cannot take a flag down");

		// On duty: the pole goes neutral and the cadet earns $100.
		LF_PlayerAccount cadet = Officer("takedown-test-cadet", 0);
		if (!RedProof())
			LF_TurfTakeDown.TakeDownAt(cadet, POLE_A, 50000, paid);

		ctx.Equal(100, paid, "the take-down pays the cadet $100");
		ctx.EqualStr("", LF_TurfPoles.HolderOf(POLE_A), "the village goes neutral");
		ctx.Equal(100, LF_DutyBonus.Pending(cadet), "the $100 waits for clock-out");

		// One payout per raise: a second take-down of the neutral pole pays nothing.
		ctx.Equal(LF_ETurfTakeDown.NOT_HELD, LF_TurfTakeDown.TakeDownAt(cadet, POLE_A, 50100, paid), "a neutral pole has no flag to take down");
		ctx.Equal(0, paid, "the same raise never pays twice");
		LF_PlayerAccount second = Officer("takedown-test-second", 0);
		ctx.Equal(LF_ETurfTakeDown.NOT_HELD, LF_TurfTakeDown.TakeDownAt(second, POLE_A, 50100, paid), "a second officer finds no flag either");
		ctx.Equal(0, LF_DutyBonus.Pending(second), "the second officer earns nothing");

		// Never past the cap: the cadet's hour is full, so pole B comes down for $0.
		ctx.Equal(LF_ETurfTakeDown.TAKEN, LF_TurfTakeDown.TakeDownAt(cadet, POLE_B, 50200, paid), "a capped officer still takes the flag down");
		ctx.Equal(0, paid, "a take-down past the hourly cap adds nothing");
		ctx.Equal(100, LF_DutyBonus.Pending(cadet), "the cadet stays at the $100 cap");
		ctx.EqualStr("", LF_TurfPoles.HolderOf(POLE_B), "pole B goes neutral");

		// A lieutenant's $25 cap cuts the $100 down.
		Hold(POLE_A, POLE_B);
		LF_PlayerAccount lieutenant = Officer("takedown-test-lieutenant", 4);
		LF_TurfTakeDown.TakeDownAt(lieutenant, POLE_A, 50300, paid);
		ctx.Equal(25, paid, "a lieutenant's take-down stops at the $25 cap");

		// A new raise in a new hour pays again.
		LF_TurfTakeDown.TakeDownAt(cadet, POLE_B, 50000 + LF_DutyBonus.WINDOW_SECONDS, paid);
		ctx.Equal(100, paid, "a new raise in the next hour pays again");
		ctx.Equal(200, LF_DutyBonus.Pending(cadet), "both hours wait for clock-out");
		ctx.Equal(4, LF_TurfTakeDown.TakeDowns(), "four flags came down");

		LF_TurfPoles.ClearState();
		LF_TurfTakeDown.ResetStatics();
		LF_DutyBonus.ResetStatics();
	}

	//------------------------------------------------------------------------------------------------
	//! The gang holds both poles (a fresh raise of each).
	protected static void Hold(string poleA, string poleB)
	{
		array<string> poles = {poleA, poleB};
		array<string> holders = {GANG, GANG};
		array<int> seconds = {60, 60};
		LF_TurfPoles.RestoreHolders(poles, holders, seconds);
	}

	//------------------------------------------------------------------------------------------------
	protected static LF_PlayerAccount Officer(string uid, int rank)
	{
		LF_PlayerAccount account = LF_PlayerAccountManager.GetOrCreate(uid);
		account.SetFaction(LF_Faction.POLICE);
		account.SetPoliceRank(rank);
		account.SetOnDuty(true);
		return account;
	}
}

// red-proof (2026-12-01, police cap trim): with PoliceCap still {100, 100, 100, 95, 70} this test failed on the lieutenant $25 cap rows; green with {100, 75, 50, 40, 25}.
// red-proof: 2026-12-01 `tools\cli test --no-build --red LF_Test_PoliceTowPay` (the first tow skipped): RED PROOF OK,
// "one tow is one $50 bonus waiting for clock-out (expected 50, got 0)"; green with the hook off.

//------------------------------------------------------------------------------------------------
//! The tow bonus (#5732, RF-4, D15): each completed tow pays the officer $50 once, inside the rank's
//! hourly duty cap and only at clock-out; a tow of the officer's own car pays nothing; the tow fee
//! lands in the town treasury and never in the officer's pay.
[LF_TestInfo(LF_TestTier.LOGIC)]
class LF_Test_PoliceTowPay : LF_Test
{
	protected static const string CADET = "police-tow-pay-cadet";
	protected static const string LIEUTENANT = "police-tow-pay-lieutenant";
	protected static const string OWNER = "police-tow-pay-owner";

	override string GetName()
	{
		return "police/tow-pay";
	}

	override void Run(LF_TestContext ctx)
	{
		LF_DutyBonus.ResetStatics();
		LF_PoliceTowPay.ResetStatics();

		ctx.Equal(50, LF_DutyBonus.AmountFor(LF_DutyBonusKind.POLICE_TOW), "a tow is $50");

		// One bonus per tow: a cadet ($100 cap) earns $50, then $50, then nothing inside the hour.
		LF_PlayerAccount cadet = OnDuty(CADET, 0);
		int first;
		if (!RedProof())
			first = LF_PoliceTowPay.OnTowedAt(cadet, OWNER, "tow-pay-car-1", 40000);

		ctx.Equal(50, first, "the first tow pays $50");
		ctx.Equal(50, LF_DutyBonus.Pending(cadet), "one tow is one $50 bonus waiting for clock-out");
		ctx.Equal(50, LF_PoliceTowPay.OnTowedAt(cadet, OWNER, "tow-pay-car-2", 40060), "the second tow pays $50");
		ctx.Equal(0, LF_PoliceTowPay.OnTowedAt(cadet, OWNER, "tow-pay-car-3", 40120), "a tow past the cap pays nothing");
		ctx.Equal(100, LF_DutyBonus.Pending(cadet), "the cadet stops at the $100 duty cap");
		ctx.Equal(50, LF_PoliceTowPay.OnTowedAt(cadet, OWNER, "tow-pay-car-4", 40000 + LF_DutyBonus.WINDOW_SECONDS), "the next hour pays again");

		// A lieutenant's $25 cap cuts the first tow to $25 and leaves nothing for the second.
		LF_PlayerAccount lieutenant = OnDuty(LIEUTENANT, 4);
		ctx.Equal(25, LF_PoliceTowPay.OnTowedAt(lieutenant, OWNER, "tow-pay-car-5", 41000), "a lieutenant's first tow is cut to the $25 cap");
		ctx.Equal(0, LF_PoliceTowPay.OnTowedAt(lieutenant, OWNER, "tow-pay-car-6", 41010), "the second pays nothing past the $25 cap");

		// An officer's own car, an officer off duty, or no officer: nothing.
		LF_PlayerAccount own = OnDuty("police-tow-pay-own", 0);
		ctx.Equal(0, LF_PoliceTowPay.OnTowedAt(own, own.GetPersistentId(), "tow-pay-car-7", 42000), "towing your own car pays nothing");
		own.SetOnDuty(false);
		ctx.Equal(0, LF_PoliceTowPay.OnTowedAt(own, OWNER, "tow-pay-car-8", 42010), "an officer off duty earns no tow bonus");
		ctx.Equal(0, LF_PoliceTowPay.OnTowed("", "tow-pay-car-9", 42020), "a tow with no officer pays nothing");

		// The fee goes to the treasury, never to the officer.
		int pendingBefore = LF_DutyBonus.Pending(cadet);
		LF_PoliceTowPay.FeeToTreasury("tow-pay-car-1", OWNER, 150);
		ctx.Equal(150, LF_PoliceTowPay.Treasury(), "the $150 tow fee lands in the treasury");
		ctx.Equal(pendingBefore, LF_DutyBonus.Pending(cadet), "the tow fee never reaches the officer");
		LF_PoliceTowPay.FeeToTreasury("tow-pay-car-2", OWNER, 0);
		ctx.Equal(150, LF_PoliceTowPay.Treasury(), "a free release adds nothing");

		LF_DutyBonus.ResetStatics();
		LF_PoliceTowPay.ResetStatics();
	}

	//------------------------------------------------------------------------------------------------
	protected LF_PlayerAccount OnDuty(string uid, int rank)
	{
		LF_PlayerAccount account = LF_PlayerAccountManager.GetOrCreate(uid);
		account.SetFaction(LF_Faction.POLICE);
		account.SetPoliceRank(rank);
		account.SetOnDuty(true);
		return account;
	}
}

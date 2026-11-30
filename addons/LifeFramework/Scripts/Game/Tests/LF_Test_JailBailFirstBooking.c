// red-proof: Observed 2026-11-30 with `tools/cli test --no-build --red LF_Test_JailBailFirstBooking`: RED-OK with the cap switched off: `the first booking's bail is capped (expected 1500, got 2250)`. On main the six-argument Quote and BailFirstBookingCap do not exist. The unhooked run passes.
//! Bail on a first booking (D13, #5238): with a first-booking cap a 15 min sentence at $150 a minute
//! costs $1,500 on the first booking and the full $2,250 on the second; a cap of 0 means no cap. The
//! live quote reads the booking count from LF_ConvictionRecord, which holds the current booking.
[LF_TestInfo(LF_TestTier.LOGIC)]
class LF_Test_JailBailFirstBooking : LF_Test
{
	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "police/jail-bail-first-booking";
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		// The rule: the Everon numbers, 15 minutes left.
		ctx.Equal(1500, LF_JailBailRules.Quote(900, 150, 500, 20000, 1500, 0), "a first booking pays the capped $1,500");
		ctx.Equal(2250, LF_JailBailRules.Quote(900, 150, 500, 20000, 1500, 1), "a second booking pays the full $2,250");
		ctx.Equal(2250, LF_JailBailRules.Quote(900, 150, 500, 20000, 0, 0), "a cap of 0 is no cap");
		ctx.Equal(600, LF_JailBailRules.Quote(240, 150, 500, 20000, 1500, 0), "a bail under the cap is untouched");

		ctx.Equal(0, LF_JailBreakConfig.CreateDefault().BailFirstBookingCap(), "the core default has no cap");

		// The live quote counts the bookings on the account.
		array<ref LF_ConvictionRow> saved = LF_ConvictionRecord.ExportAll();
		string prisonerUid = "jail-bail-first-booking";
		LF_JailBreakConfig config = LF_JailBreakConfig.CreateDefault();
		config.m_iBailPerMinute = 150;
		config.m_iBailMinimum = 500;
		config.m_iBailMaximum = 20000;
		config.m_iBailFirstBookingCap = 1500;
		LF_JailBreakConfig.UseForTest(config);
		LF_Jail.Configure(40, 200, 1, 4);
		LF_Jail.SetCellOrigin("56 0 74");

		LF_PlayerAccountManager.GetOrCreate(prisonerUid).SetWantedLevel(2);
		ctx.True(LF_Jail.Imprison(prisonerUid, 900, 2, null), "the prisoner serves 15 min");
		// The arrest event stamps the conviction when its subscriber runs; stamp it here when it did not.
		if (LF_ConvictionRecord.Count(prisonerUid) == 0)
			LF_ConvictionRecord.Record(prisonerUid);

		// RedProof(): the cap is switched off, so the first-booking quote is the full bail.
		if (RedProof())
			config.m_iBailFirstBookingCap = 0;

		ctx.Equal(1, LF_ConvictionRecord.Count(prisonerUid), "one booking on the account");
		ctx.Equal(1500, LF_JailBail.QuoteFor(prisonerUid), "the first booking's bail is capped");

		LF_ConvictionRecord.Record(prisonerUid);
		ctx.Equal(2250, LF_JailBail.QuoteFor(prisonerUid), "a repeat offender pays the full bail");

		// Clean up what this test made.
		LF_Jail.Advance(prisonerUid, 3600);
		LF_ConvictionRecord.ApplyAll(saved);
		LF_JailBreakConfig.Reload();
		LF_Jail.SyncPlacedCell();
	}
}

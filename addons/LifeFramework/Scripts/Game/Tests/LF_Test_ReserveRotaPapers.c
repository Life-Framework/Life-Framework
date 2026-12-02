// red-proof: observed 2026-12-01, tools/cli test --no-build --red LF_Test_ReserveRotaPapers: RED-OK
// crime/reserve-rota-papers (fails with the hook on, 43 assertions); RedProof() skips the tier 3 buy.

//! crime/reserve-rota-papers (RV-4, #5700, D14): the rota papers for the reserve depot. Tier 2 is refused and pays
//! nothing; tier 3 pays $1,500 once (asking again while valid shows the papers for nothing); the papers open the
//! reserve job's rota gate for that gang only; they expire on day 8 and can be bought again; the sheet's shift
//! lines come from the server's config through SheetData and are built from UI kit parts.
[LF_TestInfo(LF_TestTier.WORLD)]
class LF_Test_ReserveRotaPapers : LF_Test
{
	protected static const string BUYER_UID = "reserve-rota-buyer";
	protected static const string GANG = "reserve-rota-gang";
	protected static const string OTHER_GANG = "reserve-rota-other";
	protected static const int T0 = 1800000000;

	override string GetName()
	{
		return "crime/reserve-rota-papers";
	}

	override void Run(LF_TestContext ctx)
	{
		LF_ReserveRota.ResetStatics();
		LF_ReserveJob.ResetStatics();
		LF_ReserveJob.SetAuthorityForTests(1);
		LF_ReserveJob.SetDayForTests(19000101);

		LF_ReserveRotaConfig config = LF_ReserveRotaConfig.Defaults();
		config.m_aShifts.Insert(LF_ReserveRotaShift.Make(6, 14, 2));
		config.m_aShifts.Insert(LF_ReserveRotaShift.Make(22, 6, 3));
		LF_ReserveRota.SetConfigForTests(config);
		LF_ReserveRota.SetClockForTests(T0);

		ctx.Equal(1500, config.m_iPrice, "the rota costs $1,500 (D14)");
		ctx.Equal(3, config.m_iMinTier, "the rota sells at underworld tier 3 (D14)");
		ctx.Equal(7, config.m_iValidDays, "the rota is valid 7 days (D14)");
		ctx.EqualStr(LF_ReserveJob.REFUSE_ROTA, LF_ReserveJob.Refuse(GANG, 4, 3, T0), "before any sale the job refuses for want of a rota");

		IEntity buyer = LF_TestCharacterFixture.Spawn(ctx);
		if (!buyer)
		{
			Cleanup(null);
			return;
		}

		LF_MoneyUtils.SetUidForTests(buyer, BUYER_UID);
		LF_MoneyUtils.AddCash(buyer, 5000, "test", "", false);
		int start = LF_MoneyUtils.GetCash(buyer);
		vector far = buyer.GetOrigin() + "0 0 5000";
		int paid;

		// Tier 2: refused, nothing moves.
		LF_EReserveRotaBuy result = LF_ReserveRota.Buy(buyer, GANG, 2, far, T0, paid);
		ctx.Equal(LF_EReserveRotaBuy.NOT_KNOWN, result, "tier 2 is refused");
		ctx.Equal(0, paid, "tier 2 pays nothing");
		ctx.Equal(start, LF_MoneyUtils.GetCash(buyer), "tier 2 keeps its cash");
		ctx.False(LF_ReserveRota.IsValid(GANG, T0), "tier 2 holds no papers");

		// No gang: refused.
		result = LF_ReserveRota.Buy(buyer, "", 3, far, T0, paid);
		ctx.Equal(LF_EReserveRotaBuy.NO_GANG, result, "a buyer with no gang is refused");

		// Tier 3: pays $1,500.
		if (!RedProof())
			result = LF_ReserveRota.Buy(buyer, GANG, 3, far, T0, paid);

		ctx.Equal(LF_EReserveRotaBuy.OK, result, "tier 3 buys the rota");
		ctx.Equal(1500, paid, "tier 3 pays $1,500");
		ctx.Equal(start - 1500, LF_MoneyUtils.GetCash(buyer), "the server takes $1,500 from the buyer");
		ctx.True(LF_ReserveRota.IsValid(GANG, T0), "the gang holds valid papers");
		ctx.False(LF_ReserveRota.IsValid(OTHER_GANG, T0), "another gang holds none");

		// Once: asking again while valid shows the papers and takes nothing.
		result = LF_ReserveRota.Buy(buyer, GANG, 3, far, T0 + 3600, paid);
		ctx.Equal(LF_EReserveRotaBuy.HELD, result, "a second ask while valid is HELD");
		ctx.Equal(0, paid, "a second ask pays nothing");
		ctx.Equal(start - 1500, LF_MoneyUtils.GetCash(buyer), "the rota is paid once");

		// The job's rota gate opens for this gang only.
		ctx.False(LF_ReserveJob.Refuse(GANG, 4, 3, T0) == LF_ReserveJob.REFUSE_ROTA, "the job passes the rota gate for the gang with papers");
		ctx.EqualStr(LF_ReserveJob.REFUSE_ROTA, LF_ReserveJob.Refuse(OTHER_GANG, 4, 3, T0), "the job still refuses a gang without papers");

		// Day 7 valid, day 8 expired.
		int day8 = T0 + 7 * LF_ReserveRota.SECONDS_PER_DAY;
		ctx.True(LF_ReserveRota.IsValid(GANG, day8 - 1), "the papers are valid to the end of day 7");
		ctx.False(LF_ReserveRota.IsValid(GANG, day8), "the papers expire on day 8");
		LF_ReserveRota.SetClockForTests(day8);
		ctx.EqualStr(LF_ReserveJob.REFUSE_ROTA, LF_ReserveJob.Refuse(GANG, 4, 3, T0), "on day 8 the job refuses again (the papers keep their own unix clock)");
		LF_ReserveRota.SetClockForTests(T0);
		ctx.True(LF_ReserveRota.SheetData(GANG, day8) == null, "expired papers show no sheet");

		// The sheet reads the shift from the server.
		LF_ReserveRotaSheetData data = LF_ReserveRota.SheetData(GANG, T0);
		ctx.NotNull(data, "the server builds the sheet for valid papers");
		if (data)
		{
			ctx.EqualStr("6-14-2;22-6-3", data.m_sShifts, "the sheet carries the server's shifts");
			ctx.Equal(7, data.m_iDaysLeft, "the sheet says 7 days on the day of the sale");
			CheckSheet(ctx, data);
		}

		// Day 8: buy again, charged again.
		result = LF_ReserveRota.Buy(buyer, GANG, 3, far, day8, paid);
		ctx.Equal(LF_EReserveRotaBuy.OK, result, "on day 8 the rota can be bought again");
		ctx.Equal(start - 3000, LF_MoneyUtils.GetCash(buyer), "the new papers cost $1,500 again");

		Cleanup(buyer);
	}

	//------------------------------------------------------------------------------------------------
	protected void CheckSheet(LF_TestContext ctx, LF_ReserveRotaSheetData data)
	{
		array<ref LF_UIPart> parts = LF_ReserveRotaSheet.BuildParts(data);
		bool morning;
		bool night;
		bool close;
		foreach (LF_UIPart part : parts)
		{
			string text = part.GetText();
			if (part.GetKind() == LF_EUIPartKind.LINE && text.Contains("06:00") && text.Contains("14:00"))
				morning = true;

			if (part.GetKind() == LF_EUIPartKind.LINE && text.Contains("22:00") && text.Contains("06:00"))
				night = true;

			if (part.GetKind() == LF_EUIPartKind.CLOSE)
				close = true;
		}

		ctx.True(morning, "the sheet prints the 06:00 to 14:00 shift");
		ctx.True(night, "the sheet prints the 22:00 to 06:00 shift");
		ctx.True(close, "the sheet is kit parts with a close button");
	}

	//------------------------------------------------------------------------------------------------
	protected void Cleanup(IEntity buyer)
	{
		LF_MoneyUtils.SetUidForTests(null, "");
		if (buyer)
			LF_TestCharacterFixture.Delete(buyer);

		LF_ReserveRota.ResetStatics();
		LF_ReserveJob.ResetStatics();
	}
}

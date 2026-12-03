// red-proof: 2026-12-01 `tools/cli test --no-build --red LF_Test_WelcomeGuidePages`: RED-OK quests/welcome-guide-pages (fails with the hook on, 37 assertions): the prison cap reads one minute high ("at most 31 minutes online" is not on the page). Green with `--only`.
// red-proof: 2026-12-03 #6295 `test --no-build --red LF_Test_WelcomeGuidePages`: RED-OK quests/welcome-guide-pages (41 assertions); with the hook on `the guide sheet has a resting height under the tall default` and `reads larger than the kit default` fail.
//! The four 0.5.0 welcome guide pages (#5742: prison, turf, the reserve, towing) say what the rules say. Each
//! number on a page is read from the rule's own constant or config, so a changed rule fails here until the
//! page text follows. The pages sit between ON DUTY and MORE HELP, and every key is in the string table.
[LF_TestInfo(LF_TestTier.LOGIC)]
class LF_Test_WelcomeGuidePages : LF_Test
{
	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "quests/welcome-guide-pages";
	}

	//------------------------------------------------------------------------------------------------
	//! One page's paragraphs as the player reads them.
	protected string PageText(int page)
	{
		array<string> keys = LF_WelcomeGuideSheet.PageKeys(page);
		string text = LF_Terms.Text(keys[0]);
		for (int i = 1; i < keys.Count(); i++)
		{
			text = text + " " + LF_WelcomeGuideSheet.BodyText(keys[i]);
		}

		return text;
	}

	//------------------------------------------------------------------------------------------------
	protected void Says(LF_TestContext ctx, string text, string needle, string label)
	{
		ctx.True(text.Contains(needle), label + ": the page says \"" + needle + "\"");
	}

	//------------------------------------------------------------------------------------------------
	protected string Minutes(int seconds)
	{
		return (seconds / 60).ToString() + " minute";
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		int hook = Math.Round(LF_PoliceTow.HOOK_METRES);
		int arrive = Math.Round(LF_PoliceTow.ARRIVE_METRES);
		// #6295: the sheet has a resting height and larger type, not the kit's tall blank card at 10 px.
		LF_UISkin skin = LF_WelcomeGuideSheet.Skin();
		if (RedProof())
			skin = LF_UISkin.Paper();

		ctx.True(skin.m_fHeight > 0 && skin.m_fHeight < 900, "the guide sheet has a resting height under the tall default");
		ctx.True(skin.m_fTypeScale > 1, "the guide sheet reads larger than the kit default");
		ctx.Equal(9, LF_WelcomeGuideSheet.PageCount(), "five old pages and four new ones");
		ctx.EqualStr("#LF-WelcomeGuide_Head4", LF_WelcomeGuideSheet.PageKeys(3)[0], "ON DUTY stays page 4");
		ctx.EqualStr("#LF-WelcomeGuide_Head5", LF_WelcomeGuideSheet.PageKeys(8)[0], "MORE HELP is still the last page");
		for (int page = 4; page <= 7; page++)
		{
			string text = PageText(page);
			ctx.False(text.Contains("#LF-"), "page " + (page + 1).ToString() + " has every key in the string table");
			ctx.False(text.Contains("{"), "page " + (page + 1).ToString() + " has every term filled in");
		}

		// Prison (D10, P4, DT-7): the cell rule, the compound term and the work shift.
		int prisonCap = LF_CustodyRules.PRISON_CAP_SECONDS;
		if (RedProof())
			prisonCap = prisonCap + 60;

		string prison = PageText(4);
		Says(ctx, prison, "over " + Minutes(LF_CustodyRules.CELL_MAX_SECONDS), "prison");
		Says(ctx, prison, "within " + Minutes(LF_CustodyRules.TRANSFER_WAIT_SECONDS) + "s", "prison");
		Says(ctx, prison, Minutes(LF_CustodyRules.CELL_FALLBACK_CAP_SECONDS) + " cap", "prison");
		Says(ctx, prison, "at most " + Minutes(prisonCap) + "s online", "prison");
		Says(ctx, prison, "takes " + Minutes(LF_PrisonWorkRules.SHIFT_SECONDS_OFF) + " off", "prison");
		Says(ctx, prison, "up to " + LF_CustodyRules.WORK_OFF_MAX_PERCENT.ToString() + " percent", "prison");
		Says(ctx, prison, "$" + LF_DutyBonus.PRISON_TRANSFER_AMOUNT.ToString() + " bonus", "prison");
		Says(ctx, prison, "Transfer log", "prison");

		// Turf (D17): the raise, the street tax, the lapse.
		string turf = PageText(5);
		Says(ctx, turf, "for " + Minutes(LF_TurfPoles.RAISE_SECONDS) + "s", "turf");
		Says(ctx, turf, LF_StreetTax.STREET_TAX_PCT.ToString() + " percent", "turf");
		Says(ctx, turf, LF_MoneyFormat.FormatMoney(LF_StreetTax.DAILY_CAP), "turf");
		Says(ctx, turf, (100 - LF_StreetTax.STREET_TAX_PCT).ToString() + " percent", "turf");
		Says(ctx, turf, "$" + LF_DutyBonus.TURF_TAKEDOWN_AMOUNT.ToString() + " bonus", "turf");
		Says(ctx, turf, "7 days", "turf");

		// The reserve (D14): the crew, the weight, the papers, the boxes and the alarm.
		LF_ReserveJobConfig job = LF_ReserveJobSettings.Get();
		LF_ReserveRotaConfig rota = LF_ReserveRota.Config();
		string reserve = PageText(6);
		Says(ctx, reserve, "a crew of " + job.m_iMinCrew.ToString(), "reserve");
		Says(ctx, reserve, "weight of " + job.m_iMinPoliceWeight.ToString(), "reserve");
		Says(ctx, reserve, LF_MoneyFormat.FormatMoney(rota.m_iPrice), "reserve");
		Says(ctx, reserve, "good for " + rota.m_iValidDays.ToString() + " days", "reserve");
		Says(ctx, reserve, job.m_iBoxCount.ToString() + " armored cash boxes", "reserve");
		Says(ctx, reserve, LF_MoneyFormat.FormatMoney(job.m_iBoxCash), "reserve");
		Says(ctx, reserve, "by " + LF_ReserveSubstation.DELAY_SECONDS.ToString() + " seconds", "reserve");
		Says(ctx, reserve, Minutes(job.m_iAlarmWindowSeconds) + " alarm timer", "reserve");

		// Towing (D15): the reach, the lot and the bonus.
		string tow = PageText(7);
		Says(ctx, tow, "within " + hook.ToString() + " m", "towing");
		Says(ctx, tow, "Within " + arrive.ToString() + " m", "towing");
		Says(ctx, tow, "$" + LF_DutyBonus.POLICE_TOW_AMOUNT.ToString() + " bonus", "towing");
	}
}

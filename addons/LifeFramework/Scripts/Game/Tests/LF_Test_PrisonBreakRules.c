// red-proof: `tools\cli test --no-build --red LF_Test_PrisonBreakRules` (2026-11-19) skipped every TryStart
// through RedProof(): RED PROOF OK. Moved to the D3 numbers (#5308): the RedProof() hook now skips
// NoteFinished and OpenWindow. Observed 2026-11-29: RED PROOF OK, e.g. "the cooldown refuses (expected
// 'cooldown', got '')" and "the cooldown that is left (expected 5340, got 0)".

//! Prison break rules (#3420, D3 in #5308): no member inside refuses; too little police weight
//! refuses (a Sergeant counts double); a member with less than the minimum left or barred does not
//! count; the cooldown runs from the finish; the escape window has the configured length. Breaks
//! ship off, and the whole run fits under the big-job lock's expiry.
[LF_TestInfo(LF_TestTier.LOGIC)]
class LF_Test_PrisonBreakRules : LF_Test
{
	protected static const int T0 = 1800000000;

	override string GetName()
	{
		return "police/prison-break-rules";
	}

	override void Run(LF_TestContext ctx)
	{
		LF_PrisonBreakRules.ResetStatics();

		// The core file ships off, with the D3 numbers.
		LF_PrisonBreakConfig shipped = LF_PrisonBreakConfig.Get();
		ctx.True(shipped != null, "the shipped config resolves");
		if (shipped)
		{
			ctx.False(shipped.m_bEnabled, "breaks ship off");
			ctx.Equal(2, shipped.MinOfficers(), "shipped police weight");
			ctx.EqualStr("sergeant", shipped.m_sDoubleRankId, "a Sergeant counts double");
			ctx.Equal(300, shipped.MinSecondsLeft(), "shipped minimum left to serve");
			ctx.Equal(5400, shipped.CooldownSeconds(), "shipped cooldown");
			ctx.Equal(90, shipped.WindowSeconds(), "shipped window");
			ctx.Equal(600, shipped.EscapeTermSeconds(), "shipped escape term");
			ctx.Equal(86400, shipped.BarSeconds(), "shipped bar");
			int run = shipped.PrepSeconds() + shipped.WindowSeconds() + shipped.ExtractionSeconds() + shipped.OutcomeSeconds();
			ctx.True(run < LF_BigJobLock.MAX_RUN_SECONDS, string.Format("the shipped run fits under the lock expiry (%1 s)", run));
		}

		int longest = LF_PrisonBreakConfig.PREP_MAX + LF_PrisonBreakConfig.WINDOW_MAX + LF_PrisonBreakConfig.EXTRACTION_MAX + LF_PrisonBreakConfig.OUTCOME_MAX;
		ctx.True(longest < LF_BigJobLock.MAX_RUN_SECONDS, string.Format("the longest allowed run fits under the lock expiry (%1 s)", longest));

		LF_PrisonBreakConfig config = LF_PrisonBreakConfig.CreateDefault();
		config.m_bEnabled = true;
		config.m_iWindowSeconds = 45;
		LF_PrisonBreakConfig.UseForTest(config);

		ctx.EqualStr(LF_PrisonBreakRules.REFUSE_OFF, LF_PrisonBreakRules.Refuse(null, true, true, 1, 5, T0), "a missing config refuses");
		LF_PrisonBreakConfig off = LF_PrisonBreakConfig.CreateDefault();
		ctx.EqualStr(LF_PrisonBreakRules.REFUSE_OFF, LF_PrisonBreakRules.Refuse(off, true, true, 1, 5, T0), "a config that is off refuses");
		ctx.EqualStr(LF_PrisonBreakRules.REFUSE_NOT_FREE, LF_PrisonBreakRules.Refuse(config, false, true, 1, 5, T0), "a starter who is not free refuses");
		ctx.EqualStr(LF_PrisonBreakRules.REFUSE_NOT_MEMBER, LF_PrisonBreakRules.Refuse(config, true, false, 1, 5, T0), "a starter with no organisation refuses");
		ctx.EqualStr(LF_PrisonBreakRules.REFUSE_NO_MEMBER_INSIDE, LF_PrisonBreakRules.Refuse(config, true, true, 0, 5, T0), "no member inside refuses");
		ctx.EqualStr(LF_PrisonBreakRules.REFUSE_TOO_FEW_OFFICERS, LF_PrisonBreakRules.Refuse(config, true, true, 1, 1, T0), "too little police weight refuses");
		ctx.EqualStr("", LF_PrisonBreakRules.Refuse(config, true, true, 1, 2, T0), "exactly the police weight is enough");

		// Who counts inside.
		ctx.False(LF_PrisonBreakRules.MemberCounts(config, 299, false), "299 s left does not count");
		ctx.True(LF_PrisonBreakRules.MemberCounts(config, 300, false), "300 s left counts");
		ctx.False(LF_PrisonBreakRules.MemberCounts(config, 3600, true), "a barred member does not count");

		// The police weight: one each, double from the given rank.
		array<int> oneConstable = {0};
		array<int> twoConstables = {0, 0};
		array<int> oneSergeant = {3};
		ctx.Equal(1, LF_PrisonBreakRules.PoliceWeight(oneConstable, 3), "a constable counts one");
		ctx.Equal(2, LF_PrisonBreakRules.PoliceWeight(twoConstables, 3), "two constables count two");
		ctx.Equal(2, LF_PrisonBreakRules.PoliceWeight(oneSergeant, 3), "a Sergeant counts double");
		ctx.Equal(1, LF_PrisonBreakRules.PoliceWeight(oneSergeant, -1), "with no double rank nobody counts double");

		// The window opens at the escape phase, for the configured length.
		if (!RedProof())
			LF_PrisonBreakRules.OpenWindow(config, T0);
		ctx.True(LF_PrisonBreakRules.IsWindowOpen(T0 + 1), "the window is open just after the start");
		ctx.Equal(45, LF_PrisonBreakRules.WindowSecondsLeft(T0), "the window is the configured length");
		ctx.True(LF_PrisonBreakRules.IsWindowOpen(T0 + 44), "still open one second before the end");
		ctx.False(LF_PrisonBreakRules.IsWindowOpen(T0 + 45), "shut at the configured length");
		LF_PrisonBreakRules.CloseWindow();
		ctx.False(LF_PrisonBreakRules.IsWindowOpen(T0 + 5), "a closed window is shut");
		ctx.Equal(0, LF_PrisonBreakRules.CooldownSecondsLeft(config, T0), "no cooldown before a finish");

		// The island cooldown runs from the finish.
		if (!RedProof())
			LF_PrisonBreakRules.NoteFinished(T0);
		ctx.EqualStr(LF_PrisonBreakRules.REFUSE_COOLDOWN, LF_PrisonBreakRules.Refuse(config, true, true, 2, 4, T0 + 60), "the cooldown refuses");
		ctx.Equal(5340, LF_PrisonBreakRules.CooldownSecondsLeft(config, T0 + 60), "the cooldown that is left");
		ctx.EqualStr(LF_PrisonBreakRules.REFUSE_COOLDOWN, LF_PrisonBreakRules.Refuse(config, true, true, 2, 4, T0 + 5399), "one second before the cooldown ends still refuses");
		ctx.EqualStr("", LF_PrisonBreakRules.Refuse(config, true, true, 2, 4, T0 + 5400), "a spent cooldown allows the next break");

		// Out-of-range config values are clamped.
		config.m_iWindowSeconds = 0;
		config.m_iMinOfficersOnDuty = 999;
		config.m_iExtractionSeconds = 99999;
		ctx.Equal(LF_PrisonBreakConfig.WINDOW_MIN, config.WindowSeconds(), "a window below the minimum is clamped up");
		ctx.Equal(LF_PrisonBreakConfig.OFFICERS_MAX, config.MinOfficers(), "an officer floor above the maximum is clamped down");
		ctx.Equal(LF_PrisonBreakConfig.EXTRACTION_MAX, config.ExtractionSeconds(), "an extraction above the maximum is clamped down");

		LF_PrisonBreakRules.ResetStatics();
	}
}

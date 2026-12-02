// red-proof: `tools/cli test --no-build --red LF_Test_GangRadioTurfNotice` (RedProof() skips LF_GangRadioTurf.Watch(), so the raise listener is not on the bus and no raised or lost line goes out, as before this card).
//! comms/gang-radio-turf-notice (#5681, TU-4): each turf event sends one line to the right gang only. A rival
//! begins raising at gang A's held pole: A hears RAISING once, B nothing. B's raise completes: B hears RAISED,
//! A hears LOST, nobody else a line. A raise of an unheld pole tells only the raiser. The day's street tax
//! reaches the gang that earned it and nobody else, and a zero tax says nothing.
[LF_TestInfo(LF_TestTier.LOGIC)]
class LF_Test_GangRadioTurfNotice : LF_Test
{
	protected static const string POLE = "radioturf-test-pole";
	protected static const string POLE_FREE = "radioturf-test-free";
	protected static const string ORG_A = "radioturf-test-a";
	protected static const string ORG_B = "radioturf-test-b";
	protected static const string ORG_C = "radioturf-test-c";

	override string GetName()
	{
		return "comms/gang-radio-turf-notice";
	}

	//------------------------------------------------------------------------------------------------
	protected static array<ref LF_SiteSighting> Seen(string orgId, int members)
	{
		array<ref LF_SiteSighting> rows = {};
		for (int i = 0; i < members; i++)
			rows.Insert(LF_SiteSighting.Create(string.Format("%1-member-%2", orgId, i), orgId, "0 0 0", 1));

		return rows;
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		LF_GangRadioTurf.ResetStatics();
		LF_TurfPoles.ClearState();
		// RedProof(): without the listener a raise tells nobody.
		if (!RedProof())
			LF_GangRadioTurf.Watch();

		int crew = LF_Utils.MaxInt(LF_TurfPoles.Rules().m_iMinMembersPresent, 1) + 1;
		int raise = LF_TurfPoles.RAISE_SECONDS;
		array<string> poles = {POLE};
		array<string> holders = {ORG_A};
		array<int> seconds = {0};
		LF_TurfPoles.RestoreHolders(poles, holders, seconds);

		// A rival begins raising at A's pole.
		ctx.False(LF_GangRadioTurf.CheckPole(POLE), "a held pole with no rival says nothing");
		ctx.Equal(LF_ESiteHoldOutcome.GAIN, LF_TurfPoles.SweepPole(POLE, Seen(ORG_B, crew), 60), "gang B starts raising A's pole");
		ctx.True(LF_GangRadioTurf.CheckPole(POLE), "the holder is told a rival is raising");
		ctx.Equal(1, LF_GangRadioTurf.SentTo(ORG_A, LF_GangRadioTurf.KIND_RAISING), "gang A hears the rival raising once");
		ctx.Equal(0, LF_GangRadioTurf.SentTo(ORG_B), "the raiser hears nothing of its own raise start");
		ctx.False(LF_GangRadioTurf.CheckPole(POLE), "the same rival is announced once, not every poll");
		ctx.Equal(1, LF_GangRadioTurf.SentTotal(), "one line so far");

		// B finishes the raise: B hears RAISED, A hears LOST.
		LF_ESiteHoldOutcome flip = LF_TurfPoles.SweepPole(POLE, Seen(ORG_B, crew), raise);
		if (flip != LF_ESiteHoldOutcome.CAPTURED)
			flip = LF_TurfPoles.SweepPole(POLE, Seen(ORG_B, crew), raise + LF_TurfPoles.Rules().m_fFlipCooldownSeconds);

		ctx.Equal(LF_ESiteHoldOutcome.CAPTURED, flip, "gang B raises the pole");
		ctx.Equal(1, LF_GangRadioTurf.SentTo(ORG_B, LF_GangRadioTurf.KIND_RAISED), "the new holder hears the raise");
		ctx.Equal(1, LF_GangRadioTurf.SentTo(ORG_A, LF_GangRadioTurf.KIND_LOST), "the old holder hears the loss");
		ctx.Equal(0, LF_GangRadioTurf.SentTo(ORG_A, LF_GangRadioTurf.KIND_RAISED), "the old holder is not told it raised");
		ctx.Equal(0, LF_GangRadioTurf.SentTo(ORG_B, LF_GangRadioTurf.KIND_LOST), "the new holder is not told it lost");
		ctx.Equal(0, LF_GangRadioTurf.SentTo(ORG_C), "a gang with no stake hears nothing");
		ctx.Equal(3, LF_GangRadioTurf.SentTotal(), "raise start, raised and lost: three lines");

		// An unheld pole: only the raiser hears.
		LF_ESiteHoldOutcome free = LF_TurfPoles.SweepPole(POLE_FREE, Seen(ORG_A, crew), raise);
		ctx.Equal(LF_ESiteHoldOutcome.CAPTURED, free, "gang A raises a free pole");
		ctx.Equal(1, LF_GangRadioTurf.SentTo(ORG_A, LF_GangRadioTurf.KIND_RAISED), "the raiser of a free pole hears it");
		ctx.Equal(1, LF_GangRadioTurf.SentTo(ORG_A, LF_GangRadioTurf.KIND_LOST), "no loss line for a pole nobody held");
		ctx.Equal(4, LF_GangRadioTurf.SentTotal(), "one more line");

		// The day's tax.
		ctx.True(LF_GangRadioTurf.NoticeTax(ORG_B, POLE, 40), "the tax reaches the holder");
		ctx.False(LF_GangRadioTurf.NoticeTax(ORG_A, POLE, 0), "no tax, no line");
		ctx.Equal(1, LF_GangRadioTurf.SentTo(ORG_B, LF_GangRadioTurf.KIND_TAX), "gang B hears its tax once");
		ctx.Equal(0, LF_GangRadioTurf.SentTo(ORG_A, LF_GangRadioTurf.KIND_TAX), "gang A hears none of B's tax");
		ctx.Equal(5, LF_GangRadioTurf.SentTotal(), "five lines in all");

		ctx.False(LF_GangRadioTurf.Notice("", LF_GangRadioTurf.KIND_TAX, POLE), "a line with no gang is refused");
		ctx.False(LF_GangRadioTurf.Notice(ORG_A, "bogus", POLE), "an unknown kind is refused");
		ctx.Equal(5, LF_GangRadioTurf.SentTotal(), "a refused line is not counted");

		LF_GangRadioTurf.ResetStatics();
		LF_TurfPoles.ClearState();
	}
}

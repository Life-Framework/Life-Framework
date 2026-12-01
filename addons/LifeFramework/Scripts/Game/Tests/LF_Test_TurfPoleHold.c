// red-proof: observed 2026-12-01 `tools/cli test --no-build --red LF_Test_TurfPoleHold,LF_Test_TurfSaveSection`: RED PROOF OK with the last 10 minutes of the raise skipped (the holder assertions fail). Green with `--only`: PASS sites/turf-pole-hold (25 assertions).
//! Turf pole hold (#5678, D17): a gang raises a pole in 30 minutes of presence whatever its head count, holds
//! it, a rival at the held pole contests it (frozen, one contest event), the holder alone wipes the rival's
//! progress, and the rival alone raises it after the flip cooldown: a change of holder. All on the
//! contested-site scoring (LF_SiteHold.Step) through the sweep seam LF_TurfPoles.SweepPole.
[LF_TestInfo(LF_TestTier.LOGIC)]
class LF_Test_TurfPoleHold : LF_Test
{
	protected static const string POLE = "turfhold-test-pole";
	protected static const string ORG_A = "turfhold-test-a";
	protected static const string ORG_B = "turfhold-test-b";

	override string GetName()
	{
		return "sites/turf-pole-hold";
	}

	//------------------------------------------------------------------------------------------------
	protected static void Add(notnull array<ref LF_SiteSighting> into, string orgId, int members)
	{
		for (int i = 0; i < members; i++)
			into.Insert(LF_SiteSighting.Create(string.Format("%1-member-%2", orgId, i), orgId, "0 0 0", 1));
	}

	//------------------------------------------------------------------------------------------------
	protected static array<ref LF_SiteSighting> Seen(string orgA, int membersA, string orgB = "", int membersB = 0)
	{
		array<ref LF_SiteSighting> rows = {};
		Add(rows, orgA, membersA);
		if (!orgB.IsEmpty())
			Add(rows, orgB, membersB);

		return rows;
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		LF_TurfPoles.ClearState();
		LF_SiteRules rules = LF_TurfPoles.Rules();
		int crew = LF_Utils.MaxInt(rules.m_iMinMembersPresent, 1) + 1;
		int raise = LF_TurfPoles.RAISE_SECONDS;
		ctx.Equal(1800, raise, "a pole takes a 30-minute raise (D17)");
		ctx.True(rules.m_fCaptureSeconds == raise, "the pole rules raise in RAISE_SECONDS");

		// Raise: gang A alone on an unheld pole; a bigger crew does not raise faster.
		ctx.Equal(LF_ESiteHoldOutcome.GAIN, LF_TurfPoles.SweepPole(POLE, Seen(ORG_A, crew + 2), raise - 600), "gang A starts raising the pole");
		ctx.True(LF_TurfPoles.RaiseProgressOf(POLE) == raise - 600, "raise progress is seconds of presence, not head count");
		ctx.True(LF_TurfPoles.HolderOf(POLE).IsEmpty(), "the pole is unheld before the raise completes");
		// RedProof(): the last 10 minutes of the raise are skipped, so every holder assertion fails (`--red`).
		if (!RedProof())
			ctx.Equal(LF_ESiteHoldOutcome.CAPTURED, LF_TurfPoles.SweepPole(POLE, Seen(ORG_A, crew), 600), "30 minutes of presence raise the pole");

		ctx.EqualStr(ORG_A, LF_TurfPoles.HolderOf(POLE), "gang A holds the pole");
		ctx.Equal(1, LF_TurfPoles.Raises(), "one raise counted");

		// Hold: the holder alone banks hold seconds.
		ctx.Equal(LF_ESiteHoldOutcome.GAIN, LF_TurfPoles.SweepPole(POLE, Seen(ORG_A, crew), 300), "gang A holds its pole");
		LF_SiteHoldState state = LF_TurfPoles.StateOf(POLE);
		if (state)
			ctx.Equal(300, state.HoldSeconds(), "the hold banks its seconds");

		// Contest: gang B raising at A's pole while A stands there freezes it, one contest start.
		ctx.Equal(LF_ESiteHoldOutcome.CONTESTED, LF_TurfPoles.SweepPole(POLE, Seen(ORG_A, crew, ORG_B, crew), 60), "a rival at the held pole contests it");
		ctx.Equal(LF_ESiteHoldOutcome.CONTESTED, LF_TurfPoles.SweepPole(POLE, Seen(ORG_A, 1, ORG_B, crew), 60), "a lone holder still contests");
		ctx.Equal(1, LF_TurfPoles.ContestStarts(), "a contest is announced once, not every sweep");
		ctx.True(LF_TurfPoles.RaiseProgressOf(POLE) == 0, "a contested pole builds no raise progress");
		ctx.EqualStr(ORG_A, LF_TurfPoles.HolderOf(POLE), "a contest keeps the holder");

		// Gang B alone builds progress; gang A coming back alone wipes it.
		ctx.Equal(LF_ESiteHoldOutcome.GAIN, LF_TurfPoles.SweepPole(POLE, Seen(ORG_B, crew), 600), "gang B alone starts raising A's pole");
		ctx.True(LF_TurfPoles.RaiseProgressOf(POLE) == 600, "gang B's raise progress builds");
		ctx.Equal(LF_ESiteHoldOutcome.DEFENDED, LF_TurfPoles.SweepPole(POLE, Seen(ORG_A, crew), 5), "gang A back alone defends the pole");
		ctx.True(LF_TurfPoles.RaiseProgressOf(POLE) == 0, "the defence wipes gang B's progress");

		// Change of holder: gang B alone for the full raise, past the flip cooldown.
		float wait = raise + rules.m_fFlipCooldownSeconds;
		LF_ESiteHoldOutcome flip = LF_TurfPoles.SweepPole(POLE, Seen(ORG_B, crew), raise);
		if (flip != LF_ESiteHoldOutcome.CAPTURED)
			flip = LF_TurfPoles.SweepPole(POLE, Seen(ORG_B, crew), wait);

		ctx.Equal(LF_ESiteHoldOutcome.CAPTURED, flip, "gang B raises its own pole over A's");
		ctx.EqualStr(ORG_B, LF_TurfPoles.HolderOf(POLE), "gang B holds the pole");
		ctx.Equal(2, LF_TurfPoles.Raises(), "two raises counted");
		state = LF_TurfPoles.StateOf(POLE);
		if (state)
			ctx.Equal(0, state.HoldSeconds(), "the new holder starts its hold at zero");

		// Under the minimum: a single member of a new gang raises nothing.
		if (rules.m_iMinMembersPresent > 1)
			ctx.Equal(LF_ESiteHoldOutcome.NONE, LF_TurfPoles.SweepPole("turfhold-test-other", Seen(ORG_A, 1), raise), "one member alone raises nothing");

		ctx.True(LF_TurfPoles.HolderOf("turfhold-test-other").IsEmpty(), "an unraised pole stays unheld");
		LF_TurfPoles.ClearState();
	}
}

// red-proof: observed 2026-12-01 `tools/cli test --no-build --only LF_Test_TurfPoleLoneRaiser` on the unfixed code: FAIL (minimum 2, a lone rival GAIN expected got NONE, no RAISING line); green after LF_TurfPoles.Rules() sets the minimum to one.
//! sites/turf-pole-lone-raiser (#5907, D17): one member is enough to raise a pole (player manual "Turf":
//! "One member is enough"). A lone rival at a held pole builds raise progress and the holder hears RAISING
//! on its band; a lone member at an unheld pole raises it in 30 minutes. Before the fix the pole kept the
//! contested-site minimum of two members, so a lone raiser did nothing (found by proof `turf-pole`).
[LF_TestInfo(LF_TestTier.LOGIC)]
class LF_Test_TurfPoleLoneRaiser : LF_Test
{
	protected static const string POLE = "turflone-test-pole";
	protected static const string POLE_FREE = "turflone-test-free";
	protected static const string ORG_A = "turflone-test-a";
	protected static const string ORG_B = "turflone-test-b";

	override string GetName()
	{
		return "sites/turf-pole-lone-raiser";
	}

	//------------------------------------------------------------------------------------------------
	protected static array<ref LF_SiteSighting> One(string orgId)
	{
		array<ref LF_SiteSighting> rows = {};
		rows.Insert(LF_SiteSighting.Create(orgId + "-member-0", orgId, "0 0 0", 1));
		return rows;
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		LF_GangRadioTurf.ResetStatics();
		LF_TurfPoles.ClearState();
		ctx.Equal(1, LF_TurfPoles.Rules().m_iMinMembersPresent, "a pole needs one member on the square (D17)");

		array<string> poles = {POLE};
		array<string> holders = {ORG_A};
		array<int> seconds = {60};
		LF_TurfPoles.RestoreHolders(poles, holders, seconds);

		ctx.Equal(LF_ESiteHoldOutcome.GAIN, LF_TurfPoles.SweepPole(POLE, One(ORG_B), LF_TurfPoles.SWEEP_SECONDS), "a lone rival starts raising A's pole");
		ctx.True(LF_TurfPoles.RaiseProgressOf(POLE) == LF_TurfPoles.SWEEP_SECONDS, "one sweep of a lone rival builds progress");
		ctx.True(LF_GangRadioTurf.CheckPole(POLE), "the holder hears a lone rival raising");
		ctx.Equal(1, LF_GangRadioTurf.SentTo(ORG_A, LF_GangRadioTurf.KIND_RAISING), "gang A hears RAISING once");

		ctx.Equal(LF_ESiteHoldOutcome.CAPTURED, LF_TurfPoles.SweepPole(POLE_FREE, One(ORG_B), LF_TurfPoles.RAISE_SECONDS), "a lone member raises an unheld pole in 30 minutes");
		ctx.EqualStr(ORG_B, LF_TurfPoles.HolderOf(POLE_FREE), "the lone raiser's gang holds the pole");

		LF_GangRadioTurf.ResetStatics();
		LF_TurfPoles.ClearState();
	}
}

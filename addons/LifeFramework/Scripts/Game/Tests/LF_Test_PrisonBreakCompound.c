// red-proof: observed 2026-12-01 `tools/cli test --no-build --red LF_Test_PrisonBreakCompound`: RED PROOF OK; with nobody transferred the break runs at the cell: `the break runs at the compound`, `the escape phase opens the compound gate`, `the extraction picks the compound's own point` fail. Green with `--only`.
//! The compound break (#5677): the 0.4.0 break event runs at the Correctional Center when the crew's
//! members serve there. The event shell takes the compound as its site, the escape phase opens the
//! compound gate and holds the window on it, a member who leaves the zone walks out, the extraction
//! picks the compound's own point, and the outcomes match the cell's: one gets away (free), one is
//! retaken (still serving, still on the PRISON tier, barred a day), one summary notice, the gate locks
//! again and the site is forgotten when the break finishes.
[LF_TestInfo(LF_TestTier.WORLD)]
class LF_Test_PrisonBreakCompound : LF_Test
{
	protected static const string STARTER = "test-pbc-starter";
	protected static const string AWAY = "test-pbc-away";
	protected static const string BACK = "test-pbc-back";
	protected static const string OFFICER = "test-pbc-officer";
	protected static const string GATE = "test-pbc-gate";
	protected static const string ZONE = "test-pbc-zone";
	protected static const string YARD_POINT = "test-pbc-yard-point";

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "prisonbreak/compound";
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		LF_PrisonBreak.ResetStatics();
		LF_PrisonBreakRules.ResetStatics();
		LF_PrisonBreakCompound.ResetStatics();
		IEntity islandPoint = LF_TestPrisonBreakFixture.Point(ctx);
		if (!islandPoint)
			return;

		LF_TestPrisonBreakFixture.Cell();
		IEntity yardPoint = LF_Utils.SpawnEntityPrefab(LF_Bank.DOOR_PREFAB, "640 0 600", "0 0 0", false);
		ctx.True(yardPoint && LF_Places.Register(LF_PrisonBreakExtract.PLACE_KIND, YARD_POINT, yardPoint), "the compound's own extraction point is placed");
		ctx.True(LF_PrisonZone.AddZone(ZONE, "600 0 600", 30), "a prison zone is placed");
		LF_Breach.Configure(GATE, 0, "");
		LF_Breach.Reset(GATE);

		LF_PrisonBreakConfig config = LF_PrisonBreakConfig.CreateDefault();
		config.m_bEnabled = true;
		config.m_sDoubleRankId = "senior";
		config.m_sCompoundGateTargetId = GATE;
		config.m_aCompoundExtractPointIds = {YARD_POINT};
		LF_PrisonBreakConfig.UseForTest(config);
		LF_PrisonBreakExtract.SetSeedForTests(0);

		LF_Organization org = LF_OrganizationManager.Create(STARTER, "Compound Break Crew");
		ctx.NotNull(org, "the starter founds an organisation");
		if (org)
		{
			LF_OrganizationManager.JoinDirect(org.GetId(), AWAY, LF_OrganizationConfig.RANK_MEMBER);
			LF_OrganizationManager.JoinDirect(org.GetId(), BACK, LF_OrganizationConfig.RANK_MEMBER);
			Scenario(ctx, config, yardPoint);
		}

		LF_Jail.Advance(AWAY, 100000);
		LF_Jail.Advance(BACK, 100000);
		LF_Custody.Drop(AWAY);
		LF_Custody.Drop(BACK);
		LF_PrisonBreak.ClearEscaped(AWAY);
		LF_PrisonBreak.ClearEscaped(BACK);
		LF_OrganizationManager.LeaveDirect(AWAY);
		LF_OrganizationManager.LeaveDirect(BACK);
		LF_OrganizationManager.LeaveDirect(STARTER);
		LF_PrisonBreakOutcome.SetOfficersForTests(null);
		LF_PrisonBreakExtract.SetSeedForTests(-1);
		LF_Breach.Reset(GATE);
		LF_PrisonZone.RemoveZone(ZONE);
		LF_Places.Unregister(LF_PrisonBreakExtract.PLACE_KIND, YARD_POINT);
		if (yardPoint)
			SCR_EntityHelper.DeleteEntityAndChildren(yardPoint);

		LF_TestPrisonBreakFixture.Release(islandPoint);
		LF_PrisonBreakCompound.ResetStatics();
		LF_PrisonBreakRules.ResetStatics();
		LF_PrisonBreakConfig.Reload();
	}

	//------------------------------------------------------------------------------------------------
	protected void Scenario(LF_TestContext ctx, LF_PrisonBreakConfig config, IEntity yardPoint)
	{
		ctx.True(LF_Jail.Imprison(AWAY, 7200, 1, null), "the first member serves two hours");
		ctx.True(LF_Jail.Imprison(BACK, 7200, 1, null), "the second member serves two hours");
		LF_Custody.OnBooked(AWAY, 7200);
		LF_Custody.OnBooked(BACK, 7200);
		// RedProof(): nobody is transferred, so both serve in the station cell and the break runs there.
		if (!RedProof())
		{
			ctx.True(LF_Custody.StartTransfer(AWAY), "the first member is transferred to the compound");
			ctx.True(LF_Custody.StartTransfer(BACK), "the second member is transferred to the compound");
		}

		int t0 = System.GetUnixTime();
		LF_PrisonBreakEvent.SetClockForTests(t0);
		array<int> oneSergeant = {config.DoubleRankIndex()};
		LF_PrisonBreakEvent.SetOfficersForTests(oneSergeant);
		array<string> officers = {OFFICER};
		LF_PrisonBreakOutcome.SetOfficersForTests(officers);

		int notices = LF_PrisonBreakOutcome.NoticeCount();
		// The event shell takes the compound as its site.
		ctx.EqualStr("", LF_PrisonBreakEvent.BeginPrep(STARTER), "the break starts");
		ctx.Equal(2, LF_PrisonBreakEvent.Prisoners().Count(), "two members count inside");
		ctx.EqualStr(LF_PrisonBreakCompound.SITE_COMPOUND, LF_PrisonBreakCompound.Site(), "the break runs at the compound");
		ctx.True(LF_Breach.IsLocked(GATE), "in prep the compound gate is still locked");

		// The escape phase opens the gate and holds the window on it.
		int prepEnds = LF_PrisonBreakEvent.PhaseEndsAt();
		LF_PrisonBreakEvent.SetClockForTests(prepEnds);
		ctx.Equal(LF_EPrisonBreakPhase.ESCAPE, LF_PrisonBreakEvent.Tick(prepEnds), "prep -> escape");
		ctx.True(LF_Breach.IsOpen(GATE), "the escape phase opens the compound gate");
		ctx.True(LF_PrisonBreak.IsWindowOpen(prepEnds), "the break window is open");
		ctx.True(yardPoint && LF_PrisonBreakExtract.PickedEntity() == yardPoint, "the extraction picks the compound's own point");

		// Inside the zone a member is still a prisoner; outside it they walked out.
		ctx.False(LF_Jail.NoteEscape(BACK, "605 0 600", null), "a member inside the zone has not walked out");
		ctx.True(LF_Jail.NoteEscape(AWAY, "700 0 700", null), "a member outside the zone walked out");
		ctx.True(LF_Jail.NoteEscape(BACK, "700 0 710", null), "the second member walks out too");
		ctx.True(LF_PrisonBreak.IsEscaped(AWAY), "the first member is escaped custody");
		ctx.True(LF_PrisonBreak.IsEscaped(BACK), "the second member is escaped custody");
		ctx.Equal(2, LF_PrisonBreakEvent.WalkedOut().Count(), "the event lists both walk-outs");

		// The end of the escape phase locks the gate again.
		int escapeEnds = LF_PrisonBreakEvent.PhaseEndsAt();
		LF_PrisonBreakEvent.SetClockForTests(escapeEnds);
		ctx.Equal(LF_EPrisonBreakPhase.EXTRACTION, LF_PrisonBreakEvent.Tick(escapeEnds), "escape -> extraction");
		ctx.True(LF_Breach.IsLocked(GATE), "the gate locks again after the escape phase");
		ctx.False(LF_PrisonBreak.IsWindowOpen(escapeEnds), "the window is shut");

		// The outcomes match the cell's: one gets away at the yard point, one is retaken.
		int late = LF_PrisonBreakExtract.DriverDueAt();
		if (late < escapeEnds + 1)
			late = escapeEnds + 1;

		LF_PrisonBreakEvent.SetClockForTests(late);
		ctx.EqualStr("", LF_PrisonBreakExtract.TryEscape(AWAY, yardPoint, true, late), "the first member gets away at the yard point");
		ctx.EqualStr("", LF_PrisonBreakTrack.TakeBack(OFFICER, true, BACK, true), "an officer takes the second member back");
		ctx.True(LF_PrisonBreakOutcome.EndIfAllSettled(late), "everyone settled: the outcome");
		ctx.Equal(LF_EPrisonBreakPhase.OUTCOME, LF_PrisonBreakEvent.Phase(), "the break is in its outcome");
		ctx.False(LF_Jail.IsServing(AWAY), "the member who got away is free");
		ctx.True(LF_Jail.IsServing(BACK), "the retaken member serves on");
		ctx.Equal(LF_ECustodyTier.PRISON, LF_Custody.GetTier(BACK), "the retaken member serves at the compound");
		ctx.True(LF_PrisonBreakEvent.IsBarred(BACK, late + 86399), "the retaken member is barred for a day");
		ctx.Equal(notices + 1, LF_PrisonBreakOutcome.NoticeCount(), "one summary notice");
		ctx.EqualStr("1 / 1", LF_PrisonBreakOutcome.LastNoticeArg(), "the notice says one out, one back inside");

		int outcomeEnds = LF_PrisonBreakEvent.PhaseEndsAt();
		LF_PrisonBreakEvent.SetClockForTests(outcomeEnds);
		ctx.Equal(LF_EPrisonBreakPhase.NONE, LF_PrisonBreakEvent.Tick(outcomeEnds), "the outcome finishes the break");
		ctx.EqualStr("", LF_PrisonBreakCompound.Site(), "the site is forgotten");
		ctx.True(LF_Breach.IsLocked(GATE), "the gate stays locked");
	}
}

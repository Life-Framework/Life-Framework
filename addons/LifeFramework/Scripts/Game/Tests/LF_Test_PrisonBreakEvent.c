// red-proof: `tools\cli test --no-build --red LF_Test_PrisonBreakEvent,LF_Test_PrisonBreakRules` (2026-11-29):
// RED PROOF OK, the hook skips the good BeginPrep, e.g. "one Sergeant is enough: the break starts
// (expected '', got 'red')" and "prep lasts its configured length (expected 1800000600, got 0)".
// Before LF_PrisonBreakEvent.c the test does not compile. The unhooked run passes. Run in a batch with no extraction
// point (2026-11-29, before LF_TestPrisonBreakFixture): "prep -> escape (expected 2, got 0)"; it passes with the fixture's
// point and cell.

//------------------------------------------------------------------------------------------------
//! Counts LF_OnPrisonBreakPhase and keeps the last phase it saw.
class LF_PrisonBreakPhaseProbe : LF_EventSubscriber
{
	int m_iCount;
	int m_iLastPhase = -1;

	override bool Handle(notnull LF_Event busEvent)
	{
		LF_OnPrisonBreakPhase phase = LF_OnPrisonBreakPhase.Cast(busEvent);
		if (phase)
		{
			m_iCount++;
			m_iLastPhase = phase.m_iPhase;
		}

		return true;
	}
}

//------------------------------------------------------------------------------------------------
//! The prison break event (#5308, BB-1): with an injected clock and police list, BeginPrep refuses
//! each D3 rule with its code (299 s left, one constable, a barred member, 5399 s after the last
//! finish, a running bank job) and accepts 300 s, two constables or one Sergeant, 5400 s. A good
//! start holds the big-job lock; the clock walks prep, escape, extraction, outcome with one phase
//! event per change; Finish releases the lock and starts the cooldown.
[LF_TestInfo(LF_TestTier.WORLD)]
class LF_Test_PrisonBreakEvent : LF_Test
{
	protected static const int T0 = 1800000000;

	override string GetName()
	{
		return "police/prison-break-event";
	}

	override void Run(LF_TestContext ctx)
	{
		LF_PrisonBreak.ResetStatics();
		LF_PrisonBreakRules.ResetStatics();
		LF_PrisonBreakEvent.ResetStatics();

		// Own fixtures: an extraction point (the escape phase picks one; with none the break ends at once)
		// and a jail cell (Imprison refuses with no cell), released at the end.
		IEntity extractPoint = LF_TestPrisonBreakFixture.Point(ctx);
		if (!extractPoint)
			return;

		LF_TestPrisonBreakFixture.Cell();

		string starterUid = "pb-event-starter";
		string shortUid = "pb-event-short";
		string barredUid = "pb-event-barred";
		string inmateUid = "pb-event-inmate";

		LF_PrisonBreakConfig config = LF_PrisonBreakConfig.CreateDefault();
		config.m_bEnabled = true;
		// The core police config has no Sergeant; its second rung stands in for the pack's.
		config.m_sDoubleRankId = "senior";
		LF_PrisonBreakConfig.UseForTest(config);
		int constable = LF_PoliceRanks.PATROL;
		int sergeant = config.DoubleRankIndex();
		ctx.True(sergeant > constable, string.Format("the double rank resolves from the police config (%1)", sergeant));

		LF_PlayerAccountManager.GetOrCreate(starterUid).SetWantedLevel(0);
		LF_PlayerAccountManager.GetOrCreate(shortUid);
		LF_PlayerAccountManager.GetOrCreate(barredUid);
		LF_PlayerAccountManager.GetOrCreate(inmateUid);

		LF_Organization org = LF_OrganizationManager.Create(starterUid, "Break Event Crew");
		ctx.NotNull(org, "the starter founds an organisation");
		if (!org)
		{
			LF_TestPrisonBreakFixture.Release(extractPoint);
			return;
		}

		LF_OrganizationManager.JoinDirect(org.GetId(), shortUid, LF_OrganizationConfig.RANK_MEMBER);
		LF_OrganizationManager.JoinDirect(org.GetId(), barredUid, LF_OrganizationConfig.RANK_MEMBER);
		LF_OrganizationManager.JoinDirect(org.GetId(), inmateUid, LF_OrganizationConfig.RANK_MEMBER);

		LF_PrisonBreakEvent.SetClockForTests(T0);
		array<int> oneConstable = {constable};
		array<int> twoConstables = {constable, constable};
		array<int> oneSergeant = {sergeant};
		LF_PrisonBreakEvent.SetOfficersForTests(twoConstables);

		// Who counts inside: 299 s left does not, a barred member does not.
		ctx.True(LF_Jail.Imprison(shortUid, 299, 1, null), "a member serves 299 s");
		ctx.EqualStr(LF_PrisonBreakRules.REFUSE_NO_MEMBER_INSIDE, LF_PrisonBreakEvent.BeginPrep(starterUid), "a member with 299 s left does not count");
		ctx.True(LF_Jail.Imprison(barredUid, 3600, 1, null), "a barred member serves an hour");
		LF_PrisonBreakEvent.Bar(barredUid, T0 + 86400);
		ctx.True(LF_PrisonBreakEvent.IsBarred(barredUid, T0), "the bar holds");
		ctx.EqualStr(LF_PrisonBreakRules.REFUSE_NO_MEMBER_INSIDE, LF_PrisonBreakEvent.BeginPrep(starterUid), "a barred member does not count");
		ctx.True(LF_Jail.Imprison(inmateUid, 300, 1, null), "a member serves 300 s");

		// Police on duty: one constable is too few; one Sergeant is enough.
		LF_PrisonBreakEvent.SetOfficersForTests(oneConstable);
		ctx.EqualStr(LF_PrisonBreakRules.REFUSE_TOO_FEW_OFFICERS, LF_PrisonBreakEvent.BeginPrep(starterUid), "one constable is refused");
		ctx.Equal(LF_EPrisonBreakPhase.NONE, LF_PrisonBreakEvent.Phase(), "a refusal starts nothing");

		LF_PrisonBreakPhaseProbe probe = new LF_PrisonBreakPhaseProbe();
		LF_EventBus.Subscribe(LF_OnPrisonBreakPhase, probe);
		LF_PrisonBreakEvent.SetOfficersForTests(oneSergeant);
		string started = "red";
		if (!RedProof())
			started = LF_PrisonBreakEvent.BeginPrep(starterUid);
		ctx.EqualStr("", started, "one Sergeant is enough: the break starts");
		ctx.Equal(LF_EPrisonBreakPhase.PREP, LF_PrisonBreakEvent.Phase(), "the break is in prep");
		ctx.EqualStr(LF_PrisonBreakEvent.JOB_KEY, LF_BigJobLock.RunningJob(LF_BigJobLock.Now()), "the break holds the big-job lock");
		array<string> prisoners = LF_PrisonBreakEvent.Prisoners();
		ctx.Equal(1, prisoners.Count(), "one member counts inside");
		ctx.True(prisoners.Contains(inmateUid), "the 300 s member is inside");
		ctx.EqualStr(LF_PrisonBreakEvent.REFUSE_RUNNING, LF_PrisonBreakEvent.BeginPrep(starterUid), "a second break is refused while one runs");
		ctx.Equal(1, probe.m_iCount, "prep raised one phase event");

		// The clock walks the phases.
		int prepEnds = LF_PrisonBreakEvent.PhaseEndsAt();
		ctx.Equal(T0 + config.PrepSeconds(), prepEnds, "prep lasts its configured length");
		ctx.Equal(LF_EPrisonBreakPhase.PREP, LF_PrisonBreakEvent.Tick(prepEnds - 1), "prep holds until its end");
		LF_PrisonBreakEvent.SetClockForTests(prepEnds);
		ctx.Equal(LF_EPrisonBreakPhase.ESCAPE, LF_PrisonBreakEvent.Tick(prepEnds), "prep -> escape");
		ctx.True(LF_PrisonBreakRules.IsWindowOpen(prepEnds), "the escape phase opens the window");
		int escapeEnds = LF_PrisonBreakEvent.PhaseEndsAt();
		ctx.Equal(prepEnds + config.WindowSeconds(), escapeEnds, "escape lasts the window");
		LF_PrisonBreakEvent.SetClockForTests(escapeEnds);
		ctx.Equal(LF_EPrisonBreakPhase.EXTRACTION, LF_PrisonBreakEvent.Tick(escapeEnds), "escape -> extraction");
		ctx.False(LF_PrisonBreakRules.IsWindowOpen(escapeEnds), "leaving the escape phase shuts the window");
		int extractionEnds = LF_PrisonBreakEvent.PhaseEndsAt();
		LF_PrisonBreakEvent.SetClockForTests(extractionEnds);
		ctx.Equal(LF_EPrisonBreakPhase.OUTCOME, LF_PrisonBreakEvent.Tick(extractionEnds), "extraction -> outcome");
		ctx.Equal(4, probe.m_iCount, "one phase event per change");
		ctx.Equal(LF_EPrisonBreakPhase.OUTCOME, probe.m_iLastPhase, "the last event is the outcome");
		ctx.True(LF_PrisonBreakEvent.Advance(LF_EPrisonBreakPhase.OUTCOME) == false, "a phase never moves back or repeats");
		ctx.Equal(4, probe.m_iCount, "a refused advance raises nothing");

		// Finish frees the lock and starts the island cooldown.
		int finishedAt = extractionEnds + 5;
		LF_PrisonBreakEvent.SetClockForTests(finishedAt);
		ctx.True(LF_PrisonBreakEvent.Finish("test"), "the break finishes");
		ctx.Equal(LF_EPrisonBreakPhase.NONE, LF_PrisonBreakEvent.Phase(), "no break runs after the finish");
		ctx.Equal(5, probe.m_iCount, "the finish raises its own phase event");
		ctx.Equal(LF_EPrisonBreakPhase.NONE, probe.m_iLastPhase, "the finish event is NONE");
		ctx.True(LF_BigJobLock.RunningJob(LF_BigJobLock.Now()).IsEmpty(), "the finish releases the big-job lock");
		ctx.Equal(0, LF_PrisonBreakEvent.Prisoners().Count(), "the finish clears the prisoners");

		// The cooldown: 5399 s refused, 5400 s accepted (two constables are enough too).
		LF_PrisonBreakEvent.SetOfficersForTests(twoConstables);
		LF_PrisonBreakEvent.SetClockForTests(finishedAt + 5399);
		ctx.EqualStr(LF_PrisonBreakRules.REFUSE_COOLDOWN, LF_PrisonBreakEvent.BeginPrep(starterUid), "5399 s after the finish is refused");

		// A running bank job holds the lock: the break waits.
		LF_BigJobLock.SetClockForTests(1000);
		ctx.True(LF_BigJobLock.TryBegin("bank", "pb-event-robber", 0, 1000) == LF_EBigJobLock.OK, "a bank job takes the lock");
		LF_PrisonBreakEvent.SetClockForTests(finishedAt + 5400);
		ctx.EqualStr(LF_PrisonBreakEvent.REFUSE_BIG_JOB_BUSY, LF_PrisonBreakEvent.BeginPrep(starterUid), "a running bank job refuses");
		LF_BigJobLock.Finish("bank", 1000);
		LF_BigJobLock.SetClockForTests(-1);

		ctx.EqualStr("", LF_PrisonBreakEvent.BeginPrep(starterUid), "5400 s after the finish, two constables: the break starts");
		ctx.True(LF_PrisonBreakEvent.Finish("test"), "the second break finishes");

		// Clean up what this test made.
		LF_EventBus.Unsubscribe(LF_OnPrisonBreakPhase, probe);
		LF_Jail.Advance(shortUid, 100000);
		LF_Jail.Advance(barredUid, 100000);
		LF_Jail.Advance(inmateUid, 100000);
		LF_OrganizationManager.LeaveDirect(shortUid);
		LF_OrganizationManager.LeaveDirect(barredUid);
		LF_OrganizationManager.LeaveDirect(inmateUid);
		LF_OrganizationManager.LeaveDirect(starterUid);
		LF_PrisonBreak.ResetStatics();
		LF_PrisonBreakRules.ResetStatics();
		LF_TestPrisonBreakFixture.Release(extractPoint);
	}
}

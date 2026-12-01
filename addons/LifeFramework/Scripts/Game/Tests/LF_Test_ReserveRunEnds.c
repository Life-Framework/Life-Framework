// red-proof: 2026-12-01 `tools/cli test --no-build --red LF_Test_ReserveRunLifecycle,LF_Test_ReserveRunEnds` printed `RED-OK crime/reserve-run-ends (fails with the hook on, 27 assertions)`; RedProof() skips the step at the timeout, so the run stays live and holds the lock.
//! #5900: a reserve run that cannot finish ends on its own. The run times out FAILED; a crew all out (dead,
//! downed, restrained, in custody, offline) ends it FAILED, or ABANDONED when every member logged off; one
//! member still in keeps it going. Each end frees the big-job lock. Pure logic: fixed clock and day.
[LF_TestInfo(LF_TestTier.LOGIC)]
class LF_Test_ReserveRunEnds : LF_Test
{
	protected static const string GANG = "reserve-ends-gang";
	protected static const string HOLDER = "reserve-ends-holder";
	protected static const int DAY = 20261203;

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "crime/reserve-run-ends";
	}

	//------------------------------------------------------------------------------------------------
	protected void Cleanup()
	{
		LF_ReserveRun.ResetStatics();
		LF_ReserveJob.ResetStatics();
		LF_ReserveJobSettings.ResetStatics();
		LF_BigJobLock.ResetStatics();
		LF_ReserveSavePayload.ResetStatics();
	}

	//------------------------------------------------------------------------------------------------
	protected bool Start(int now)
	{
		Cleanup();
		LF_BigJobLock.SetClockForTests(now);
		LF_ReserveJob.SetDayForTests(DAY);
		LF_ReserveJob.SetAuthorityForTests(1);
		LF_ReserveJob.SetRotaCheck(new LF_ReserveJobRotaFixed(true));
		LF_ReserveJobSettings.SetConfigForTests(LF_ReserveJobConfig.Defaults());
		string code;
		return LF_ReserveJob.TryStart(HOLDER, GANG, 4, 3, now, code);
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		// The pure rules.
		ctx.True(LF_ReserveRunRules.MemberOut(false, false, false, false), "offline is out");
		ctx.True(LF_ReserveRunRules.MemberOut(true, false, false, false), "dead or downed is out");
		ctx.True(LF_ReserveRunRules.MemberOut(true, true, true, false), "restrained is out");
		ctx.True(LF_ReserveRunRules.MemberOut(true, true, false, true), "in custody is out");
		ctx.False(LF_ReserveRunRules.MemberOut(true, true, false, false), "online, alive and free is in");
		ctx.Equal(-1, LF_ReserveRunRules.CrewEnd(0, 0, 0), "an unknown crew never ends a run");
		ctx.Equal(-1, LF_ReserveRunRules.CrewEnd(4, 3, 3), "one member still in");
		ctx.Equal(LF_EReserveOutcome.FAILED, LF_ReserveRunRules.CrewEnd(4, 4, 1), "all out, some caught: FAILED");
		ctx.Equal(LF_EReserveOutcome.ABANDONED, LF_ReserveRunRules.CrewEnd(4, 4, 4), "all logged off: ABANDONED");
		ctx.True(LF_ReserveRunRules.Escaped(0, 4), "every box past the radius");
		ctx.False(LF_ReserveRunRules.Escaped(1, 3), "a box still inside");

		// The timeout must stay under the big-job lock's own net, so the run fails before the lock drops it.
		LF_ReserveJobConfig bad = LF_ReserveJobConfig.Defaults();
		bad.m_iRunTimeoutSeconds = LF_BigJobLock.MAX_RUN_SECONDS;
		ctx.False(bad.Problem().IsEmpty(), "a timeout at the lock's limit is refused");
		ctx.EqualStr("", LF_ReserveJobConfig.Defaults().Problem(), "the defaults are usable");

		// Timeout: FAILED.
		int now = 7000;
		int timeout = LF_ReserveJobConfig.Defaults().m_iRunTimeoutSeconds;
		ctx.True(Start(now), "a run starts");
		ctx.False(LF_ReserveRun.Step(now + timeout - 1, 4, 0, 0, 0, 0), "a second before the timeout: still running");
		if (!RedProof())
			LF_ReserveRun.Step(now + timeout, 4, 0, 0, 0, 0);

		ctx.Equal(LF_EReservePhase.NONE, LF_ReserveJob.Phase(now + timeout), "timed out: the run is over");
		ctx.EqualStr("", LF_BigJobLock.RunningJob(now + timeout), "timed out: the lock is released");
		ctx.True(LF_ReserveSavePayload.IsCutRun(DAY), "timed out: the run's boxes go back to the vault");

		// The crew all out: FAILED.
		ctx.True(Start(now), "a second run starts (a fresh day and lock)");
		ctx.False(LF_ReserveRun.Step(now + 10, 4, 3, 1, 0, 0), "three of four out: still running");
		ctx.True(LF_ReserveRun.Step(now + 20, 4, 4, 1, 0, 0), "all four out");
		ctx.Equal(LF_EReservePhase.NONE, LF_ReserveJob.Phase(now + 20), "crew out: the run is over");
		ctx.EqualStr("", LF_BigJobLock.RunningJob(now + 20), "crew out: the lock is released");

		// The crew all logged off: ABANDONED (ends all the same).
		ctx.True(Start(now), "a third run starts");
		ctx.True(LF_ReserveRun.Step(now + 5, 4, 4, 4, 0, 0), "all four logged off");
		ctx.Equal(LF_EReservePhase.NONE, LF_ReserveJob.Phase(now + 5), "abandoned: the run is over");
		ctx.True(LF_ReserveSavePayload.IsCutRun(DAY), "abandoned: the boxes go back");

		Cleanup();
	}
}

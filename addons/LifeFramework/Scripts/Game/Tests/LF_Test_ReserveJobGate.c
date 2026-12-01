// red-proof: 2026-12-01 `tools/cli test --no-build --red LF_Test_ReserveJobGate` printed `RED-OK crime/reserve-job-gate (fails with the hook on, 74 assertions)`; RedProof() skips the first start, so the run never takes the big-job lock or enters PREP.
//! #5699 (RV-3, D14): the reserve job shell. Each precondition (server, gang, crew of four, rota,
//! police weight 3 with a sergeant counting double, one run per real day, the big-job lock) refuses
//! with its own reason; the phases PREP, BREACH, CARRY, ESCAPE advance only on the server and only
//! on their own event; every outcome (escaped, failed, abandoned, the lock expiring) releases the
//! big-job lock. Pure logic: fixed clock, fixed day, a fixed rota check, fixed police ranks.
[LF_TestInfo(LF_TestTier.LOGIC)]
class LF_Test_ReserveJobGate : LF_Test
{
	protected static const string GANG = "reserve-test-gang";
	protected static const string HOLDER = "reserve-test-holder";
	protected static const int DAY = 20261201;

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "crime/reserve-job-gate";
	}

	//------------------------------------------------------------------------------------------------
	protected void Fresh(int now)
	{
		LF_ReserveJob.ResetStatics();
		LF_BigJobLock.ResetStatics();
		LF_BigJobLock.SetClockForTests(now);
		LF_ReserveJob.SetDayForTests(DAY);
		LF_ReserveJob.SetAuthorityForTests(1);
		LF_ReserveJob.SetRotaCheck(new LF_ReserveJobRotaFixed(true));
	}

	//------------------------------------------------------------------------------------------------
	protected void Cleanup()
	{
		LF_ReserveJob.ResetStatics();
		LF_BigJobLock.ResetStatics();
	}

	//------------------------------------------------------------------------------------------------
	//! Starts a run with every precondition met.
	protected bool StartOk(int now)
	{
		string code;
		return LF_ReserveJob.TryStart(HOLDER, GANG, 4, 3, now, code);
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		int now = 1000;
		Fresh(now);

		// Police weight: an officer counts 1, the double rank or above 2.
		array<int> three = {0, 0, 0};
		array<int> mixed = {0, 2};
		array<int> two = {0, 0};
		array<int> above = {3};
		ctx.Equal(3, LF_ReserveJob.PoliceWeight(three, 2), "three constables weigh 3");
		ctx.Equal(3, LF_ReserveJob.PoliceWeight(mixed, 2), "a constable and a sergeant weigh 3");
		ctx.Equal(2, LF_ReserveJob.PoliceWeight(two, 2), "two constables weigh 2");
		ctx.Equal(2, LF_ReserveJob.PoliceWeight(above, 2), "one officer above sergeant weighs 2");
		ctx.Equal(1, LF_ReserveJob.PoliceWeight(above, -1), "no double rank configured: each officer is 1");
		LF_ReserveJob.SetRanksOnDutyForTests(three);
		ctx.Equal(3, LF_ReserveJob.PoliceWeightNow(), "the on-duty count reads the server's officers");

		// Each precondition refuses with its own reason.
		ctx.EqualStr(LF_ReserveJob.REFUSE_NO_GANG, LF_ReserveJob.Refuse("", 4, 3, now), "no gang");
		ctx.EqualStr(LF_ReserveJob.REFUSE_CREW, LF_ReserveJob.Refuse(GANG, 3, 3, now), "a crew of three");
		ctx.EqualStr(LF_ReserveJob.REFUSE_POLICE, LF_ReserveJob.Refuse(GANG, 4, 2, now), "police weight 2");
		LF_ReserveJob.SetRotaCheck(new LF_ReserveJobRotaFixed(false));
		ctx.EqualStr(LF_ReserveJob.REFUSE_ROTA, LF_ReserveJob.Refuse(GANG, 4, 3, now), "no valid rota");
		LF_ReserveJob.SetRotaCheck(null);
		ctx.EqualStr(LF_ReserveJob.REFUSE_ROTA, LF_ReserveJob.Refuse(GANG, 4, 3, now), "the shell's own rota check refuses every gang");
		LF_ReserveJob.SetRotaCheck(new LF_ReserveJobRotaFixed(true));
		LF_ReserveJob.SetAuthorityForTests(0);
		ctx.EqualStr(LF_ReserveJob.REFUSE_NOT_SERVER, LF_ReserveJob.Refuse(GANG, 4, 3, now), "a client may not start a run");
		LF_ReserveJob.SetAuthorityForTests(1);
		ctx.EqualStr("", LF_ReserveJob.Refuse(GANG, 5, 4, now), "every precondition met");

		// Another big job holds the lock.
		LF_BigJobLock.TryBegin("bank", "someone", 60, now);
		ctx.EqualStr(LF_ReserveJob.REFUSE_LOCK_BUSY, LF_ReserveJob.Refuse(GANG, 4, 3, now), "the bank is running");
		string code;
		ctx.False(LF_ReserveJob.TryStart(HOLDER, GANG, 4, 3, now, code), "no start under another job's lock");
		ctx.Equal(0, LF_ReserveJob.LastRunDay(), "a refused start does not use the day");
		LF_BigJobLock.Finish("bank", now);

		// Each refusal has player words.
		array<string> codes = {LF_ReserveJob.REFUSE_NO_GANG, LF_ReserveJob.REFUSE_NOT_CIVILIAN, LF_ReserveJob.REFUSE_CREW, LF_ReserveJob.REFUSE_ROTA, LF_ReserveJob.REFUSE_POLICE, LF_ReserveJob.REFUSE_DAY, LF_ReserveJob.REFUSE_LOCK_BUSY, LF_ReserveJob.REFUSE_LOCK_COOLDOWN};
		foreach (string c : codes)
		{
			ctx.False(LF_ReserveJob.RefusalKey(c).IsEmpty(), "refusal " + c + " has a string key");
		}

		// A run starts, takes the lock, and walks the phases on its own events only.
		if (!RedProof())
			ctx.True(StartOk(now), "a crew of four with police weight 3 and a rota starts");

		ctx.EqualStr(LF_ReserveJob.JOB_KEY, LF_BigJobLock.RunningJob(now), "the run holds the big-job lock");
		ctx.Equal(LF_EReservePhase.PREP, LF_ReserveJob.Phase(now), "the run opens in PREP");
		ctx.Equal(DAY, LF_ReserveJob.LastRunDay(), "the start uses the day");
		ctx.EqualStr(LF_ReserveJob.REFUSE_DAY, LF_ReserveJob.Refuse("another-gang", 4, 3, now), "a second crew is refused while it runs: the day is used");

		ctx.False(LF_ReserveJob.Advance(LF_EReserveEvent.VAULT_OPEN, now), "the vault cannot open in PREP");
		ctx.Equal(LF_EReservePhase.PREP, LF_ReserveJob.Phase(now), "an out-of-order event changes nothing");
		LF_ReserveJob.SetAuthorityForTests(0);
		ctx.False(LF_ReserveJob.Advance(LF_EReserveEvent.AT_DOOR, now), "a client event does not move the run");
		ctx.False(LF_ReserveJob.End(LF_EReserveOutcome.FAILED, now), "a client cannot end the run");
		LF_ReserveJob.SetAuthorityForTests(1);
		ctx.Equal(LF_EReservePhase.PREP, LF_ReserveJob.Phase(now), "still PREP after the client tries");
		ctx.True(LF_ReserveJob.Advance(LF_EReserveEvent.AT_DOOR, now), "at the door");
		ctx.Equal(LF_EReservePhase.BREACH, LF_ReserveJob.Phase(now), "BREACH");
		ctx.True(LF_ReserveJob.Advance(LF_EReserveEvent.VAULT_OPEN, now), "the vault opens");
		ctx.Equal(LF_EReservePhase.CARRY, LF_ReserveJob.Phase(now), "CARRY");
		ctx.False(LF_ReserveJob.Advance(LF_EReserveEvent.ESCAPED, now), "no escape before the boxes are loaded");
		ctx.True(LF_ReserveJob.Advance(LF_EReserveEvent.BOXES_LOADED, now), "the boxes are loaded");
		ctx.Equal(LF_EReservePhase.ESCAPE, LF_ReserveJob.Phase(now), "ESCAPE");
		ctx.True(LF_ReserveJob.Advance(LF_EReserveEvent.ESCAPED, now), "the crew escapes");
		ctx.Equal(LF_EReservePhase.NONE, LF_ReserveJob.Phase(now), "the run is over");
		ctx.EqualStr("", LF_BigJobLock.RunningJob(now), "escaped: the lock is released");
		ctx.True(LF_BigJobLock.CooldownLeft(LF_ReserveJob.JOB_KEY, now) > 0, "the reserve cooldown runs");
		ctx.False(LF_ReserveJob.Advance(LF_EReserveEvent.AT_DOOR, now), "no event moves a finished run");

		// One run per real day, server-wide, even after the cooldown.
		int later = now + LF_BigJobLock.COOLDOWN_RESERVE + 1;
		ctx.EqualStr(LF_ReserveJob.REFUSE_DAY, LF_ReserveJob.Refuse("another-gang", 4, 3, later), "the day is used for every gang");
		LF_ReserveJob.SetDayForTests(DAY + 1);
		ctx.EqualStr("", LF_ReserveJob.Refuse(GANG, 4, 3, later), "the next day may run again");
		ctx.EqualStr(LF_ReserveJob.REFUSE_LOCK_COOLDOWN, LF_ReserveJob.Refuse(GANG, 4, 3, now + 60), "a new day inside the cooldown is still refused by the lock");
		LF_ReserveJob.SetDayForTests(DAY);

		// Every other outcome releases the lock too.
		array<int> outcomes = {LF_EReserveOutcome.FAILED, LF_EReserveOutcome.ABANDONED};
		foreach (int outcome : outcomes)
		{
			Fresh(now);
			StartOk(now);
			LF_ReserveJob.Advance(LF_EReserveEvent.AT_DOOR, now);
			ctx.True(LF_ReserveJob.End(outcome, now), "the run ends " + typename.EnumToString(LF_EReserveOutcome, outcome));
			ctx.EqualStr("", LF_BigJobLock.RunningJob(now), typename.EnumToString(LF_EReserveOutcome, outcome) + ": the lock is released");
			ctx.Equal(LF_EReservePhase.NONE, LF_ReserveJob.Phase(now), typename.EnumToString(LF_EReserveOutcome, outcome) + ": no run is left");
			ctx.False(LF_ReserveJob.End(outcome, now), "a second end changes nothing");
		}

		// A lock that expires under the run drops the run.
		Fresh(now);
		StartOk(now);
		int expired = now + LF_BigJobLock.MAX_RUN_SECONDS;
		ctx.Equal(LF_EReservePhase.NONE, LF_ReserveJob.Phase(expired), "an expired lock drops the run");
		ctx.EqualStr("", LF_BigJobLock.RunningJob(expired), "expired: the lock is free");
		ctx.False(LF_ReserveJob.Advance(LF_EReserveEvent.AT_DOOR, expired), "no event moves a dropped run");

		Cleanup();
	}
}

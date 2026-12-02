// red-proof: 2026-12-01 `tools\cli test --no-build --red LF_Test_ReserveSubstationCut` printed `RED PROOF OK (all 1 listed test(s) fail with the hook on)`; RedProof() skips the cut (`red: the cut sets the alarm delay (expected 60, got 0)`).
//! #5704 (RV-8, D14): the substation cut. It works only in prep (not with no run, not at the door),
//! once per run, sets the one-minute alarm delay and the dark flag, holds the officers' call back
//! until the delay is up, and resets with the run.
[LF_TestInfo(LF_TestTier.LOGIC)]
class LF_Test_ReserveSubstationCut : LF_Test
{
	protected static const string GANG = "reserve-cut-gang";
	protected static const string HOLDER = "reserve-cut-holder";
	protected static const string OFFICER = "reserve-cut-officer";
	protected static const int DAY = 20261202;

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "crime/reserve-substation-cut";
	}

	//------------------------------------------------------------------------------------------------
	protected LF_PlayerAccount Person(string uid, LF_Faction faction, bool onDuty)
	{
		LF_PlayerAccount account = LF_PlayerAccountManager.GetOrCreate(uid);
		if (!account)
			return null;

		if (!account.GetActiveCharacter())
			account.AddCharacter(LF_PlayerCharacter.Create(LF_TestCharacterFixture.CHARACTER_PREFAB, "Res", "Cut", 30), true);

		account.SetFaction(faction);
		account.SetOnDuty(onDuty);
		account.SetWantedLevel(0);
		return account;
	}

	//------------------------------------------------------------------------------------------------
	protected void Cleanup()
	{
		LF_ReserveSubstation.ResetStatics();
		LF_ReserveAlarm.ResetStatics();
		LF_ReserveJob.ResetStatics();
		LF_BigJobLock.ResetStatics();
		LF_Dispatch.ResetStatics();
		LF_WantedReports.ResetStatics();
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		int now = 7000;
		Cleanup();
		LF_BigJobLock.SetClockForTests(now);
		LF_ReserveJob.SetDayForTests(DAY);
		LF_ReserveJob.SetAuthorityForTests(1);
		LF_ReserveJob.SetRotaCheck(new LF_ReserveJobRotaFixed(true));

		Person(HOLDER, LF_Faction.CIVILIAN, false);
		Person(OFFICER, LF_Faction.POLICE, true);
		array<string> roster = {HOLDER, OFFICER};
		LF_ReserveAlarm.SetRosterForTests(roster);

		// No run: nothing to cut, no delay.
		ctx.EqualStr(LF_ReserveSubstation.REFUSE_NOT_PREP, LF_ReserveSubstation.Refuse(now), "no run, no cut");
		ctx.False(LF_ReserveSubstation.Cut(now), "the cut is refused with no run");
		ctx.False(LF_ReserveSubstation.IsCut(), "nothing is cut");
		ctx.Equal(0, LF_ReserveSubstation.AlarmDelay(), "no delay with no cut");

		// Off the server: refused.
		string code;
		ctx.True(LF_ReserveJob.TryStart(HOLDER, GANG, 4, 3, now, code), "the run starts in prep");
		LF_ReserveJob.SetAuthorityForTests(0);
		ctx.EqualStr(LF_ReserveSubstation.REFUSE_NOT_SERVER, LF_ReserveSubstation.Refuse(now), "a client cannot cut it");
		LF_ReserveJob.SetAuthorityForTests(1);

		// In prep: the cut works, once.
		bool cut = false;
		if (!RedProof())
			cut = LF_ReserveSubstation.Cut(now + 5);

		ctx.True(cut, "the cut works in prep");
		ctx.True(LF_ReserveSubstation.IsCut(), "the substation is cut");
		ctx.Equal(LF_ReserveSubstation.DELAY_SECONDS, LF_ReserveSubstation.AlarmDelay(), "the cut sets the alarm delay");
		ctx.Equal(60, LF_ReserveSubstation.AlarmDelay(), "the delay is a minute");
		ctx.False(LF_ReserveSubstation.Cut(now + 6), "a second cut in the run changes nothing");

		// The door goes: the alarm is raised but the officers hear a minute later.
		ctx.True(LF_ReserveJob.Advance(LF_EReserveEvent.AT_DOOR, now + 30), "the crew is at the door");
		ctx.EqualStr(LF_ReserveSubstation.REFUSE_NOT_PREP, LF_ReserveSubstation.Refuse(now + 30), "no cut once the crew is at the door");
		int before = LF_Dispatch.CallCount();
		ctx.True(LF_ReserveAlarm.Raise(LF_ReserveAlarm.SOURCE_DOOR, vector.Zero, now + 40), "the door raises the alarm");
		ctx.True(LF_ReserveAlarm.IsRaised(), "the alarm is raised");
		ctx.Equal(before, LF_Dispatch.CallCount(), "no call goes out while the cut holds it back");
		ctx.Equal(0, LF_ReserveAlarm.EndsAtServerClock(), "the timer has not started");

		LF_BigJobLock.SetClockForTests(now + 40 + 59);
		ctx.False(LF_ReserveAlarm.DeliverDue(), "the call is not due a second early");
		ctx.Equal(before, LF_Dispatch.CallCount(), "still no call");

		LF_BigJobLock.SetClockForTests(now + 40 + 60);
		ctx.True(LF_ReserveAlarm.DeliverDue(), "the call goes out after the minute");
		ctx.Equal(before + 1, LF_Dispatch.CallCount(), "one call is filed");
		ctx.Equal(now + 40 + 60 + LF_ReserveAlarm.WindowSeconds(), LF_ReserveAlarm.EndsAt(), "the timer runs its window from the call");
		ctx.Equal(1, LF_ReserveAlarm.OfficersCalled(), "the officer on duty is called");

		// The cut ends with the run.
		ctx.True(LF_ReserveJob.End(LF_EReserveOutcome.FAILED, now + 200), "the run ends");
		ctx.False(LF_ReserveSubstation.IsCut(), "the cut is gone after the run");
		ctx.Equal(0, LF_ReserveSubstation.AlarmDelay(), "the delay is gone after the run");

		// A new run with no cut: the alarm is immediate.
		LF_BigJobLock.ResetStatics();
		LF_BigJobLock.SetClockForTests(now + 300);
		LF_ReserveJob.SetDayForTests(DAY + 1);
		ctx.True(LF_ReserveJob.TryStart(HOLDER, GANG, 4, 3, now + 300, code), "a second run starts");
		ctx.True(LF_ReserveJob.Advance(LF_EReserveEvent.AT_DOOR, now + 301), "at the door");
		int beforeB = LF_Dispatch.CallCount();
		ctx.True(LF_ReserveAlarm.Raise(LF_ReserveAlarm.SOURCE_DOOR, vector.Zero, now + 302), "the door raises the alarm");
		ctx.Equal(beforeB + 1, LF_Dispatch.CallCount(), "with no cut the call goes out at once");

		Cleanup();
	}
}

// red-proof: 2026-12-01 `tools\cli test --no-build --red LF_Test_ReserveAlarmDispatch` printed `RED PROOF OK (all 1 listed test(s) fail with the hook on)`; RedProof() skips the door's Raise, so the alarm, the call and the timer never start (`red: no second call is filed (expected 0, got 1)`, `red: the HUD line counts the time left`).
//! #5706 (RV-10, D14): the reserve depot's alarm. When the outer door goes, ONE dispatch call goes to
//! every officer on duty and to nobody off duty (a medic, a civilian and an off-duty officer are not
//! called), the call reads as the depot alarm and names no transport route, and the event timer starts:
//! the replicated end is set, the HUD line composes for an officer and a crew member and not for a
//! bystander. A second trigger in the same run changes nothing, and the alarm ends with the run.
[LF_TestInfo(LF_TestTier.LOGIC)]
class LF_Test_ReserveAlarmDispatch : LF_Test
{
	protected static const string GANG = "reserve-alarm-gang";
	protected static const string HOLDER = "reserve-alarm-holder";
	protected static const string OFFICER_A = "reserve-alarm-officer-a";
	protected static const string OFFICER_B = "reserve-alarm-officer-b";
	protected static const string OFFICER_OFF = "reserve-alarm-officer-off";
	protected static const string MEDIC = "reserve-alarm-medic";
	protected static const string CIVILIAN = "reserve-alarm-civilian";
	protected static const int DAY = 20261201;

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "crime/reserve-alarm-dispatch";
	}

	//------------------------------------------------------------------------------------------------
	protected LF_PlayerAccount Person(string uid, LF_Faction faction, bool onDuty)
	{
		LF_PlayerAccount account = LF_PlayerAccountManager.GetOrCreate(uid);
		if (!account)
			return null;

		if (!account.GetActiveCharacter())
			account.AddCharacter(LF_PlayerCharacter.Create(LF_TestCharacterFixture.CHARACTER_PREFAB, "Res", "Alarm", 30), true);

		account.SetFaction(faction);
		account.SetOnDuty(onDuty);
		account.SetWantedLevel(0);
		return account;
	}

	//------------------------------------------------------------------------------------------------
	protected void Cleanup()
	{
		LF_ReserveAlarm.ResetStatics();
		LF_ReserveJob.ResetStatics();
		LF_BigJobLock.ResetStatics();
		LF_Dispatch.ResetStatics();
		LF_WantedReports.ResetStatics();
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		int now = 5000;
		Cleanup();
		LF_BigJobLock.SetClockForTests(now);
		LF_ReserveJob.SetDayForTests(DAY);
		LF_ReserveJob.SetAuthorityForTests(1);
		LF_ReserveJob.SetRotaCheck(new LF_ReserveJobRotaFixed(true));

		Person(HOLDER, LF_Faction.CIVILIAN, false);
		Person(OFFICER_A, LF_Faction.POLICE, true);
		Person(OFFICER_B, LF_Faction.POLICE, true);
		Person(OFFICER_OFF, LF_Faction.POLICE, false);
		Person(MEDIC, LF_Faction.MEDIC, true);
		Person(CIVILIAN, LF_Faction.CIVILIAN, false);

		array<string> roster = {HOLDER, OFFICER_A, OFFICER_B, OFFICER_OFF, MEDIC, CIVILIAN};
		LF_ReserveAlarm.SetRosterForTests(roster);

		// Who is called: the two officers on duty, never the off-duty officer, the medic or a civilian.
		array<string> called = {};
		LF_ReserveAlarm.OfficersOnDuty(roster, called);
		ctx.Equal(2, called.Count(), "two officers are on duty");
		ctx.True(called.Find(OFFICER_A) != -1 && called.Find(OFFICER_B) != -1, "both officers on duty are in the call list");
		ctx.True(called.Find(OFFICER_OFF) == -1, "the off-duty officer is not called");
		ctx.True(called.Find(MEDIC) == -1 && called.Find(CIVILIAN) == -1, "a medic and a civilian are not called");

		// No run: nothing to alarm.
		ctx.EqualStr(LF_ReserveAlarm.REFUSE_NO_RUN, LF_ReserveAlarm.Refuse(now), "no run under way refuses the alarm");
		ctx.False(LF_ReserveAlarm.Raise(LF_ReserveAlarm.SOURCE_DOOR, vector.Zero, now), "no run, no alarm");
		ctx.Equal(0, LF_Dispatch.CallCount(), "no call is filed with no run");

		// A run in its breach phase: the outer door goes.
		string code;
		ctx.True(LF_ReserveJob.TryStart(HOLDER, GANG, 4, 3, now, code), "the run starts");
		ctx.True(LF_ReserveJob.Advance(LF_EReserveEvent.AT_DOOR, now), "the crew is at the door");
		ctx.False(LF_ReserveAlarm.IsRaised(), "the alarm waits for the door");

		int before = LF_Dispatch.CallCount();
		bool raised = false;
		if (!RedProof())
			raised = LF_ReserveAlarm.Raise(LF_ReserveAlarm.SOURCE_DOOR, vector.Zero, now + 20);

		ctx.True(raised, "the door going raises the alarm");
		ctx.Equal(before + 1, LF_Dispatch.CallCount(), "one dispatch call is filed");
		LF_DispatchRecord record = LF_Dispatch.Last();
		ctx.NotNull(record, "the call is on the dispatch log");
		if (record)
		{
			ctx.EqualStr(LF_ReserveAlarm.CALL_KEY, record.m_sOffence, "the call reads as the depot alarm");
			ctx.Equal(2, record.m_iOfficers, "the call counts the two officers on duty");
			string line = WidgetManager.Translate(record.m_sOffence);
			line.ToLower();
			ctx.False(line.Contains("route"), "the call names no transport route: " + line);
		}

		ctx.Equal(2, LF_ReserveAlarm.OfficersCalled(), "two officers were called, none off duty");
		ctx.EqualStr(LF_ReserveAlarm.SOURCE_DOOR, LF_ReserveAlarm.Source(), "the door raised it");

		// The timer starts: a replicated end, a line for the officer and the crew, none for a bystander.
		int endsAt = LF_ReserveAlarm.EndsAtServerClock();
		ctx.True(endsAt > 0, "the event timer has an end");
		ctx.Equal(now + 20 + LF_ReserveAlarm.WindowSeconds(), LF_ReserveAlarm.EndsAt(), "the alarm runs its window from the door");
		string timer = LF_EventTimerLine.Compose(LF_EventTimerLine.KEY_RESERVE, endsAt, endsAt - 90);
		ctx.True(timer.Contains("Reserve alarm"), "the HUD line names the alarm: " + timer);
		ctx.True(timer.Contains("1:30"), "the HUD line counts the time left: " + timer);
		ctx.True(LF_EventTimerLine.ShouldShow(false, false, true), "an officer on duty sees the line");
		ctx.True(LF_EventTimerLine.ShouldShow(false, true, false), "a crew member sees the line");
		ctx.False(LF_EventTimerLine.ShouldShow(false, false, false), "a bystander does not see the line");

		// A second trigger (a stunned guard) in the same run files no second call.
		int afterFirst = LF_Dispatch.CallCount();
		ctx.False(LF_ReserveAlarm.Raise(LF_ReserveAlarm.SOURCE_GUARD, vector.Zero, now + 50), "a second trigger is refused");
		ctx.Equal(afterFirst, LF_Dispatch.CallCount(), "no second call is filed");

		// The alarm ends with the run.
		ctx.True(LF_ReserveJob.End(LF_EReserveOutcome.FAILED, now + 60), "the run ends");
		ctx.False(LF_ReserveAlarm.IsRaised(), "the alarm ended with the run");
		ctx.Equal(0, LF_ReserveAlarm.EndsAtServerClock(), "the timer is gone with the run");

		// A guard stunned past the alarm delay raises the same alarm through the bus (RV-9's event).
		LF_BigJobLock.ResetStatics();
		LF_BigJobLock.SetClockForTests(now + 100);
		LF_ReserveJob.SetDayForTests(DAY + 1);
		ctx.True(LF_ReserveJob.TryStart(HOLDER, GANG, 4, 3, now + 100, code), "a second run starts the next day");
		LF_EventBus.ResetStatics();
		LF_ReserveAlarmGuards.EnsureSubscribed();
		int beforeGuard = LF_Dispatch.CallCount();
		LF_EventBus.Publish(LF_OnReserveGuardAlarm.Create("guard-1", GANG, 30));
		ctx.True(LF_ReserveAlarm.IsRaised(), "a guard alarm raises the depot alarm");
		ctx.EqualStr(LF_ReserveAlarm.SOURCE_GUARD, LF_ReserveAlarm.Source(), "the guard raised it");
		ctx.Equal(beforeGuard + 1, LF_Dispatch.CallCount(), "one call goes out for the guard alarm");
		ctx.Equal(2, LF_ReserveAlarm.OfficersCalled(), "the same two officers are called");

		LF_EventBus.ResetStatics();
		LF_ReserveAlarmGuards.ResetStatics();
		Cleanup();
	}
}

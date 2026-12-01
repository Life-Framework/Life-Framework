// red-proof: 2026-12-01 `tools/cli test --no-build --red LF_Test_ReserveGuardShift` printed `RED PROOF OK (all 1 listed test(s) fail with the hook on)`; RedProof() skips the Observe call that raises the alarm, so the alarm, its guard key and its seconds assertions fail.
//! #5705 (RV-9, D14): the depot's guards follow the shift table. The guard count follows the hour
//! (a shift that runs past midnight, a gap with no shift, the handover window at the start of a
//! shift), and a guard who lies stunned past the alarm delay raises the alarm once; one who is up
//! before the delay raises nothing. Pure logic: a fixed minute of the day and fixed seconds.
[LF_TestInfo(LF_TestTier.LOGIC)]
class LF_Test_ReserveGuardShift : LF_Test
{
	protected static const string GUARD = "reserve-test-guard";

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "crime/reserve-guard-shift";
	}

	//------------------------------------------------------------------------------------------------
	protected LF_ReserveGuardsConfig Table()
	{
		LF_ReserveGuardsConfig config = new LF_ReserveGuardsConfig();
		config.m_aShifts = {};
		config.m_aShifts.Insert(LF_ReserveGuardShift.Make(6, 14, 2));
		config.m_aShifts.Insert(LF_ReserveGuardShift.Make(14, 22, 3));
		config.m_aShifts.Insert(LF_ReserveGuardShift.Make(22, 6, 1));
		config.m_iHandoverMinutes = 15;
		config.m_iHandoverGuards = 1;
		config.m_iAlarmDelaySeconds = 30;
		return config;
	}

	//------------------------------------------------------------------------------------------------
	protected int At(LF_ReserveGuardsConfig config, int hour, int minute)
	{
		return LF_ReserveGuards.GuardsAt(config.m_aShifts, config.m_iHandoverMinutes, config.m_iHandoverGuards, hour * 60 + minute);
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		LF_ReserveGuards.ResetStatics();
		LF_ReserveGuardsConfig config = Table();
		LF_ReserveGuards.SetConfigForTests(config);

		// The guard count follows the shift table.
		ctx.Equal(2, At(config, 9, 0), "mid morning: the day shift's two stand");
		ctx.Equal(3, At(config, 18, 30), "evening: the second shift's three stand");
		ctx.Equal(1, At(config, 23, 30), "late night: the night shift's one stands");
		ctx.Equal(1, At(config, 3, 0), "after midnight the night shift still stands");
		ctx.Equal(2, At(config, 6, 15), "the handover ends 15 minutes into the shift");
		ctx.Equal(2, At(config, 13, 59), "the last minute of the day shift");

		// The change of shift is the window: only the handover guards stand.
		ctx.Equal(1, At(config, 6, 0), "the morning change: one guard on the posts");
		ctx.Equal(1, At(config, 14, 10), "the afternoon change: three become one");
		ctx.Equal(1, At(config, 22, 14), "the night change");

		// No shift covers the hour: nobody stands.
		LF_ReserveGuardsConfig gaps = new LF_ReserveGuardsConfig();
		gaps.m_aShifts = {};
		gaps.m_aShifts.Insert(LF_ReserveGuardShift.Make(8, 12, 2));
		gaps.m_iHandoverMinutes = 0;
		gaps.m_iHandoverGuards = 0;
		ctx.Equal(0, At(gaps, 13, 0), "an hour no shift covers has no guard");
		ctx.Equal(2, At(gaps, 8, 0), "with no handover the shift's guards stand from its first minute");
		ctx.Equal(0, LF_ReserveGuards.GuardsAt(null, 15, 1, 600), "no table, no guard");

		// A bad shift is skipped by Problem and never counted.
		ctx.True(!LF_ReserveGuardShift.Make(5, 5, 2).Problem().IsEmpty(), "a shift that starts and ends at one hour is unusable");
		ctx.True(!LF_ReserveGuardShift.Make(25, 6, 2).Problem().IsEmpty(), "an hour past 23 is unusable");

		// The world clock path reads the test minute.
		LF_ReserveGuards.SetMinuteForTests(9 * 60);
		ctx.Equal(2, LF_ReserveGuards.GuardsNow(), "GuardsNow reads the table at the clock's minute");
		LF_ReserveGuards.SetMinuteForTests(22 * 60 + 5);
		ctx.Equal(1, LF_ReserveGuards.GuardsNow(), "GuardsNow in a handover window");

		// A stunned guard raises the alarm after the delay, once.
		LF_ReserveGuardAlarmCounter counter = new LF_ReserveGuardAlarmCounter();
		LF_EventBus.Subscribe(LF_OnReserveGuardAlarm, counter);
		int t = 5000;
		ctx.False(LF_ReserveGuards.Observe(GUARD, false, t), "a guard on his feet raises nothing");
		ctx.False(LF_ReserveGuards.Observe(GUARD, true, t), "the first look at a stunned guard only stamps him");
		ctx.False(LF_ReserveGuards.Observe(GUARD, true, t + 29), "29 s into the stun: still before the delay");
		ctx.Equal(0, counter.m_iCount, "no alarm before the delay");
		bool raised;
		if (!RedProof())
			raised = LF_ReserveGuards.Observe(GUARD, true, t + 30);

		ctx.True(raised, "30 s into the stun: the alarm is raised");
		ctx.Equal(1, counter.m_iCount, "the alarm reached the bus");
		ctx.EqualStr(GUARD, counter.m_sLastGuard, "the alarm names the guard");
		ctx.Equal(30, counter.m_iLastSeconds, "the alarm carries how long he lay");
		ctx.False(LF_ReserveGuards.Observe(GUARD, true, t + 45), "a second look at the same stun raises nothing more");
		ctx.Equal(1, counter.m_iCount, "one alarm per stun");

		// Up again, then down again: a new stun is a new alarm; a short stun raises none.
		LF_ReserveGuards.Observe(GUARD, false, t + 60);
		LF_ReserveGuards.Observe(GUARD, true, t + 100);
		LF_ReserveGuards.Observe(GUARD, false, t + 120);
		LF_ReserveGuards.Observe(GUARD, true, t + 125);
		ctx.False(LF_ReserveGuards.Observe(GUARD, true, t + 154), "a guard up before the delay answered the radio check");
		ctx.True(LF_ReserveGuards.Observe(GUARD, true, t + 155), "a fresh stun raises its own alarm after the delay");
		ctx.Equal(2, counter.m_iCount, "two stuns, two alarms");

		LF_EventBus.Unsubscribe(LF_OnReserveGuardAlarm, counter);
		LF_ReserveGuards.ResetStatics();
	}
}

//------------------------------------------------------------------------------------------------
//! Tests only: counts the guard alarms on the bus.
class LF_ReserveGuardAlarmCounter : LF_EventSubscriber
{
	int m_iCount;
	string m_sLastGuard;
	int m_iLastSeconds;

	//------------------------------------------------------------------------------------------------
	override bool Handle(notnull LF_Event busEvent)
	{
		LF_OnReserveGuardAlarm alarm = LF_OnReserveGuardAlarm.Cast(busEvent);
		if (!alarm)
			return true;

		m_iCount++;
		m_sLastGuard = alarm.m_sGuardKey;
		m_iLastSeconds = alarm.m_iStunnedSeconds;
		return true;
	}
}

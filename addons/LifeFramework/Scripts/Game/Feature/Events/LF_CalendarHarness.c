//------------------------------------------------------------------------------------------------
//! Harness verb `weekday <1-7>` (#4565): moves the world clock's DATE to the next day that is that
//! island weekday (1 Monday to 7 Sunday), keeping the hour, so a proof can reach the Sunday 09:00
//! peal (`time` sets the hour only). Server only, behind the dev gate like `time`. Use it after
//! `time`: the island weekday follows the solar hour (LF_IslandCalendarRules.LocalDayNumber).
//------------------------------------------------------------------------------------------------
class LF_CalendarHarness
{
	static const string FEATURE = "AgentHarness";
	static const string VERB = "weekday";

	//------------------------------------------------------------------------------------------------
	//! Days from today's island day to the next one that is `weekday` (0 when today already is).
	static int DaysUntil(int currentWeekday, int weekday)
	{
		return (weekday - currentWeekday + 7) % 7;
	}

	//------------------------------------------------------------------------------------------------
	//! The calendar date of a day number (the inverse of LF_IslandCalendarRules.DayNumber).
	//! \return year, month (1 to 12) and day (1 to 31).
	static void DateOf(int dayNumber, out int year, out int month, out int day)
	{
		int z = dayNumber + 719468;
		int era = z / 146097;
		if (z < 0)
			era = (z - 146096) / 146097;

		int dayOfEra = z - era * 146097;
		int yearOfEra = (dayOfEra - dayOfEra / 1460 + dayOfEra / 36524 - dayOfEra / 146096) / 365;
		int dayOfYear = dayOfEra - (365 * yearOfEra + yearOfEra / 4 - yearOfEra / 100);
		int monthFromMarch = (5 * dayOfYear + 2) / 153;
		day = dayOfYear - (153 * monthFromMarch + 2) / 5 + 1;
		month = monthFromMarch + 3;
		if (monthFromMarch >= 10)
			month = monthFromMarch - 9;

		year = yearOfEra + era * 400;
		if (month <= 2)
			year++;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: sets the clock's date so the island weekday is `weekday`.
	//! \return "ok <text>" or "error <reason>".
	static string Apply(int weekday)
	{
		if (weekday < 1 || weekday > 7)
		{
			LF_Debug.Error(FEATURE, string.Format("weekday refused: %1 is not 1 (Monday) to 7 (Sunday)", weekday));
			return "error bad_weekday";
		}

		ChimeraWorld world = ChimeraWorld.CastFrom(GetGame().GetWorld());
		TimeAndWeatherManagerEntity clock;
		if (world)
			clock = world.GetTimeAndWeatherManager();

		if (!clock)
		{
			LF_Debug.Error(FEATURE, "weekday: the world has no time and weather manager");
			return "error no_clock";
		}

		int clockDay = LF_IslandCalendarRules.DayNumber(clock.GetYear(), clock.GetMonth(), clock.GetDay());
		int islandDay = LF_IslandCalendarRules.LocalDayNumber(clockDay, clock.GetTimeOfTheDay(), LF_Atmosphere.HourNow());
		int ahead = DaysUntil(LF_IslandCalendarRules.Weekday(islandDay), weekday);
		int year;
		int month;
		int day;
		DateOf(clockDay + ahead, year, month, day);
		if (ahead > 0 && !clock.SetDate(year, month, day, true))
		{
			LF_Debug.Error(FEATURE, string.Format("weekday: the clock refused the date %1-%2-%3", year, month, day));
			return "error date_refused";
		}

		string text = string.Format("date=%1-%2-%3 weekday=%4 (moved %5 day(s))", year, month, day, weekday, ahead);
		LF_Debug.Info(FEATURE, "clock date set: " + text);
		return "ok " + text;
	}
}

//------------------------------------------------------------------------------------------------
modded class LF_AgentHarnessVerbs
{
	override bool Handle(LF_AgentCommand cmd)
	{
		if (cmd.Verb != LF_CalendarHarness.VERB)
			return super.Handle(cmd);

		SCR_ChimeraCharacter local = LF_Utils.GetLocalCharacter();
		if (!local)
		{
			LF_AgentHarness.Answer(cmd.Id, "error", "no_character");
			return true;
		}

		local.LF_AskHarnessWeekday(cmd.Id, cmd.Arg1.ToInt());
		return true;
	}
}

//------------------------------------------------------------------------------------------------
modded class SCR_ChimeraCharacter
{
	//------------------------------------------------------------------------------------------------
	//! Harness `weekday`: this character asks the server to move the clock's date, behind the dev gate.
	void LF_AskHarnessWeekday(int commandId, int weekday)
	{
		if (Replication.IsServer())
		{
			LF_ApplyHarnessWeekday(commandId, weekday, true);
			return;
		}

		Rpc(RpcAsk_LF_HarnessWeekday, commandId, weekday);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_LF_HarnessWeekday(int commandId, int weekday)
	{
		bool gateOpen = LF_DevGate.CheckHarnessRequest(this, "weekday");
		LF_ApplyHarnessWeekday(commandId, weekday, gateOpen);
	}

	//------------------------------------------------------------------------------------------------
	protected void LF_ApplyHarnessWeekday(int commandId, int weekday, bool gateOpen)
	{
		if (!gateOpen)
		{
			LF_HarnessReply(commandId, "error", LF_AgentHarness.REFUSED_DEV_GATE);
			return;
		}

		string result = LF_CalendarHarness.Apply(weekday);
		if (result.StartsWith("ok "))
			LF_HarnessReply(commandId, "ok", result.Substring(3, result.Length() - 3));
		else
			LF_HarnessReply(commandId, "error", result.Substring(6, result.Length() - 6));
	}
}

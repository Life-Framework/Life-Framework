// red-proof: the weekday maths is pure; `RedProof()` skips the round-trip act, so every date check fails (to be recorded with `--red LF_Test_CalendarHarnessWeekday`).
//! events/calendar-harness-weekday (#4565): the dev `weekday` verb picks the next island day that is
//! a given weekday and writes it as a calendar date. Pure maths, no world: `DateOf` inverts
//! `LF_IslandCalendarRules.DayNumber`, and `DaysUntil` counts forward (0 when it already is that day).
[LF_TestInfo(LF_TestTier.LOGIC)]
class LF_Test_CalendarHarnessWeekday : LF_Test
{
	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "events/calendar-harness-weekday";
	}

	//------------------------------------------------------------------------------------------------
	protected void ExpectDate(LF_TestContext ctx, int year, int month, int day)
	{
		int dayNumber = LF_IslandCalendarRules.DayNumber(year, month, day);
		int y;
		int m;
		int d;
		if (!RedProof())
			LF_CalendarHarness.DateOf(dayNumber, y, m, d);

		string label = string.Format("%1-%2-%3", year, month, day);
		ctx.Equal(year, y, label + " round trips: year");
		ctx.Equal(month, m, label + " round trips: month");
		ctx.Equal(day, d, label + " round trips: day");
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		ExpectDate(ctx, 1970, 1, 1);
		ExpectDate(ctx, 1989, 6, 3);
		ExpectDate(ctx, 1989, 12, 31);
		ExpectDate(ctx, 2024, 2, 29);
		ExpectDate(ctx, 2026, 12, 1);

		// 1989-06-03 was a Saturday (6): Sunday (7) is one day on, Saturday itself none, Monday (1) two.
		ctx.Equal(1, LF_CalendarHarness.DaysUntil(6, 7), "Saturday to Sunday is one day");
		ctx.Equal(0, LF_CalendarHarness.DaysUntil(6, 6), "already that weekday: no move");
		ctx.Equal(2, LF_CalendarHarness.DaysUntil(6, 1), "Saturday to Monday wraps the week");
		ctx.Equal(6, LF_CalendarHarness.DaysUntil(7, 6), "Sunday to Saturday is six days");

		// Sunday 09:00: the Sunday peal wins over the hour bell; every other hour and day the bell rings.
		bool sunday9;
		if (!RedProof())
			sunday9 = LF_CalendarSound.BellYieldsToPeal(7, 9.01);

		ctx.True(sunday9, "the hour bell yields at Sunday 09:00");
		ctx.False(LF_CalendarSound.BellYieldsToPeal(7, 10.01), "the hour bell rings at Sunday 10:00");
		ctx.False(LF_CalendarSound.BellYieldsToPeal(6, 9.01), "the hour bell rings at Saturday 09:00");

		// The date picked really is that weekday.
		int today = LF_IslandCalendarRules.DayNumber(2026, 12, 1);
		int target = today + LF_CalendarHarness.DaysUntil(LF_IslandCalendarRules.Weekday(today), 7);
		ctx.Equal(7, LF_IslandCalendarRules.Weekday(target), "the picked day is a Sunday");
	}
}

// red-proof: 2026-11-30 `tools/cli test --no-build --red` (both pirate-radio tests, one run): RED-OK comms/pirate-radio (the hook skips installing the rows: the tuned radio hears nothing).
//------------------------------------------------------------------------------------------------
//! comms/pirate-radio (#5288, IN-14): a radio tuned to the station's frequency hears the coded line of
//! the current boat week; the week changes on the pack's start weekday and only then; the rows take
//! turns; another frequency hears nothing; an empty row list leaves the band silent (and logs
//! `[LFDebug:Comms]`). The shipped rows are checked in the pack leg.
[LF_TestInfo(LF_TestTier.LOGIC)]
class LF_Test_PirateRadio : LF_Test
{
	protected static const int STATION_KHZ = 43000;
	//! A Sunday 00:00 UTC: 1970-01-04 plus 2000 whole weeks, the first second of boat week 2001.
	protected static const int SUNDAY = 1209859200;
	protected static const int DAY_S = 86400;

	override string GetName()
	{
		return "comms/pirate-radio";
	}

	override void Run(LF_TestContext ctx)
	{
		array<ref LF_PirateRadioRow> rows = {};
		rows.Insert(LF_PirateRadioRow.Make("a", "KEY_A"));
		rows.Insert(LF_PirateRadioRow.Make("b", "KEY_B"));
		rows.Insert(LF_PirateRadioRow.Make("c", "KEY_C"));
		rows.Insert(LF_PirateRadioRow.Make("d", "KEY_D"));

		if (!RedProof())
			LF_PirateRadio.UseForTest(STATION_KHZ, rows, 7);

		// Week 2001 of four rows: 2001 % 4 = 1, row "b". Same line all week, from Sunday 00:00 to Saturday 23:59.
		ctx.EqualStr("KEY_B", LF_PirateRadio.Hear(STATION_KHZ, SUNDAY), "tuned to the pirate band at the start of the boat week, a radio hears that week's line");
		ctx.EqualStr("KEY_B", LF_PirateRadio.Hear(STATION_KHZ, SUNDAY + 6 * DAY_S + 19 * 3600), "the Saturday-evening boat hour is still the same boat week");
		ctx.EqualStr("KEY_B", LF_PirateRadio.Hear(STATION_KHZ, SUNDAY + 7 * DAY_S - 1), "the last second before the next Sunday is still the same week");

		// The next boat week: the next row.
		ctx.EqualStr("KEY_C", LF_PirateRadio.Hear(STATION_KHZ, SUNDAY + 7 * DAY_S), "the next Sunday starts the next boat week and its line");
		ctx.EqualStr("KEY_D", LF_PirateRadio.Hear(STATION_KHZ, SUNDAY + 14 * DAY_S), "the rows are read in turn");
		ctx.EqualStr("KEY_A", LF_PirateRadio.Hear(STATION_KHZ, SUNDAY + 21 * DAY_S), "after the last row the first speaks again");
		ctx.EqualStr("KEY_A", LF_PirateRadio.Hear(STATION_KHZ, SUNDAY - 1), "the second before the week began is the previous week's line");

		ctx.Equal(2001, LF_PirateRadioRules.WeekIndex(SUNDAY, 7), "week index of a Sunday for weeks that start on Sunday");
		ctx.Equal(2000, LF_PirateRadioRules.WeekIndex(SUNDAY - 1, 7), "the second before it is the week before");
		ctx.Equal(LF_PirateRadioRules.WeekIndex(SUNDAY, 1) + 1, LF_PirateRadioRules.WeekIndex(SUNDAY + DAY_S, 1), "weeks that start on Monday: Monday begins a new week");
		ctx.Equal(LF_PirateRadioRules.WeekIndex(SUNDAY + DAY_S, 1), LF_PirateRadioRules.WeekIndex(SUNDAY + 7 * DAY_S, 1), "weeks that start on Monday: the following Sunday is still that week");
		ctx.Equal(LF_PirateRadioRules.WeekIndex(SUNDAY + DAY_S, 1) + 1, LF_PirateRadioRules.WeekIndex(SUNDAY + 8 * DAY_S, 1), "weeks that start on Monday: the next Monday is the next week");

		// Another frequency hears nothing.
		ctx.EqualStr("", LF_PirateRadio.Hear(STATION_KHZ + 200, SUNDAY), "a radio on a neighbouring channel hears no station");
		ctx.EqualStr("", LF_PirateRadio.Hear(0, SUNDAY), "an untuned radio hears no station");

		// An empty pack row list: silent (and a [LFDebug:Comms] warning).
		LF_PirateRadio.UseForTest(STATION_KHZ, new array<ref LF_PirateRadioRow>(), 7);
		ctx.EqualStr("", LF_PirateRadio.Hear(STATION_KHZ, SUNDAY), "with no pack rows the pirate band stays silent");

		// A row with no key is unusable.
		ctx.True(!LF_PirateRadioRow.Make("x", "").Problem().IsEmpty(), "a row with no line key is refused");
		ctx.True(!LF_PirateRadioRow.Make("", "KEY").Problem().IsEmpty(), "a row with no id is refused");

		LF_PirateRadio.ResetStatics();
	}
}

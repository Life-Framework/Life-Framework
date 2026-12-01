// red-proof: RED-OK 2026-12-01 `tools\cli test --no-build --red LF_Test_BoatContactWeeklyContents` (batched with the pack's cargo test): with RedProof() (the cargo lookup skipped, every week reads empty) it FAILS "week n gives a cargo from the table" and "week n and week n+1 differ"; green without the hook.

//! crime/boat-contact-weekly-contents (#5725, D19): the weekly crate draws its cargo from the pack table by
//! week number. Two consecutive weeks give different cargo, the same week gives the same cargo on every
//! ask (nothing is saved, so a restart gives it again), the week turns over on Monday UK time, and an empty
//! table gives no cargo and no crash. Pure script: it sets its own table and clears the statics after.
[LF_TestInfo(LF_TestTier.LOGIC)]
class LF_Test_BoatContactWeeklyContents : LF_Test
{
	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "crime/boat-contact-weekly-contents";
	}

	//------------------------------------------------------------------------------------------------
	protected static int Unix(int year, int month, int day, int hour, int minute)
	{
		return LF_IslandCalendarRules.DayNumber(year, month, day) * 86400 + hour * 3600 + minute * 60;
	}

	//------------------------------------------------------------------------------------------------
	protected string CargoAt(int unix)
	{
		if (RedProof())
			return "";

		return LF_BoatContact.ContentsIdForWeek(LF_BoatContactRules.WeekNumber(unix));
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		array<ref LF_BoatContactContentsRow> table = {};
		table.Insert(LF_BoatContactContentsRow.Make("alpha"));
		table.Insert(LF_BoatContactContentsRow.Make("bravo"));
		table.Insert(LF_BoatContactContentsRow.Make("charlie"));
		LF_BoatContact.UseContentsForTest(table);

		// Saturday 2026-12-05 19:00 and the Saturdays after it: the weekly session.
		int week0 = Unix(2026, 12, 5, 19, 0);
		int week1 = Unix(2026, 12, 12, 19, 0);
		int week2 = Unix(2026, 12, 19, 19, 0);
		int week3 = Unix(2026, 12, 26, 19, 0);

		string first = CargoAt(week0);
		string second = CargoAt(week1);
		ctx.True(!first.IsEmpty(), "week n gives a cargo from the table");
		ctx.True(!second.IsEmpty(), "week n+1 gives a cargo from the table");
		ctx.True(first != second, "week n and week n+1 differ");
		ctx.True(CargoAt(week2) != second, "week n+2 differs from week n+1");
		ctx.True(CargoAt(week3) != CargoAt(week2), "week n+3 differs from week n+2");
		ctx.EqualStr(first, CargoAt(week3), "a table of three comes round again after three weeks");

		// The same week is stable: any second of it, and again after the statics are rebuilt (a restart).
		ctx.EqualStr(first, CargoAt(week0 + 3600), "the same week gives the same cargo an hour later");
		ctx.EqualStr(first, CargoAt(Unix(2026, 12, 7, 0, 0) - 1), "the week runs to Sunday midnight");
		LF_BoatContact.ResetStatics();
		LF_BoatContact.UseContentsForTest(table);
		ctx.EqualStr(first, CargoAt(week0), "after a restart the same week gives the same cargo");

		// The week turns over on Monday: Sunday night and Monday morning are different weeks, Mon to Sun are one.
		int sunday = Unix(2026, 12, 6, 23, 59);
		int monday = Unix(2026, 12, 7, 0, 1);
		ctx.Equal(LF_BoatContactRules.WeekNumber(week0), LF_BoatContactRules.WeekNumber(sunday), "Saturday and Sunday are one week");
		ctx.Equal(LF_BoatContactRules.WeekNumber(sunday) + 1, LF_BoatContactRules.WeekNumber(monday), "Monday starts the next week");
		ctx.Equal(LF_BoatContactRules.WeekNumber(week1), LF_BoatContactRules.WeekNumber(Unix(2026, 12, 8, 12, 0)), "Tuesday and the Saturday after are one week");

		// Index rules: an empty table gives none, a table of one repeats, never out of range.
		ctx.Equal(-1, LF_BoatContactRules.ContentsIndex(5, 0), "an empty table gives no index");
		ctx.Equal(0, LF_BoatContactRules.ContentsIndex(2961, 1), "a table of one always gives row 0");
		ctx.True(LF_BoatContactRules.ContentsIndex(2961, 3) >= 0 && LF_BoatContactRules.ContentsIndex(2961, 3) < 3, "the index stays inside the table");

		LF_BoatContact.ResetStatics();
		LF_BoatContact.UseContentsForTest(new array<ref LF_BoatContactContentsRow>());
		ctx.EqualStr("", LF_BoatContact.ContentsIdForWeek(2961), "an empty table gives no cargo");

		LF_BoatContact.ResetStatics();
	}
}

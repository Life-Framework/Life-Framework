// red-proof: RED-OK 2026-12-01 `tools\cli test --no-build --red LF_Test_BoatContactWeeklyContents,LF_Test_EveronBoatContactCargo`: with RedProof() (the table read skipped) it FAILS "the pack gives week 2967 a cargo" and "week 2967 differs from the week before"; green without the hook (pack leg).

//! The pack's weekly boat cargo table (#5725, D19): under the Everon 1989 header the table has more than
//! one row, every row has an id, and each of the next eight weeks gives a different cargo from the week before.
[LF_TestInfo(LF_TestTier.LOGIC, pack: true)]
class LF_Test_EveronBoatContactCargo : LF_Test
{
	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "everon/boat-contact-cargo";
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		LF_BoatContact.ResetStatics();
		string previous;
		for (int week = 2960; week < 2968; week++)
		{
			string cargo;
			if (!RedProof())
				cargo = LF_BoatContact.ContentsIdForWeek(week);

			ctx.True(!cargo.IsEmpty(), string.Format("the pack gives week %1 a cargo", week));
			if (week > 2960)
				ctx.True(cargo != previous, string.Format("week %1 differs from the week before", week));

			previous = cargo;
		}

		LF_BoatContact.ResetStatics();
	}
}

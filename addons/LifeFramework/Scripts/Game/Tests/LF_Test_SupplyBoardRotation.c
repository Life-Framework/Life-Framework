// red-proof: new test, red first: with no LF_SupplyBoard the file does not compile (every assert fails); the RedProof() hook draws the next day with the same seed, so "the next day differs" fails, and skips the served list, so the greyed row fails.
//! jobs/supply-board-rotation (#5719, SC-5, D19): the worker's supply board offers three runs a day drawn from the
//! configured sites, the same for everyone that day. A day seed gives three distinct sites, the next day differs, and a
//! run the reader already did that day is greyed with its reason. The board is a sign face, never a pop-up: the rows
//! come from the answer the server builds per read.
[LF_TestInfo(LF_TestTier.LOGIC)]
class LF_Test_SupplyBoardRotation : LF_Test
{
	protected static const int DAY = 20401;

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "jobs/supply-board-rotation";
	}

	//------------------------------------------------------------------------------------------------
	protected static LF_SupplyRunConfig MakeConfig()
	{
		LF_SupplyRunConfig config = LF_SupplyRunConfig.CreateDefault();
		array<string> ids = {"test_a", "test_b", "test_c", "test_d", "test_e"};
		foreach (int i, string id : ids)
		{
			LF_SupplyRunSite site = new LF_SupplyRunSite();
			site.m_sId = id;
			site.m_sName = "Site " + id;
			site.m_iPay = 300 + i * 10;
			site.m_iRunMinutes = 30;
			config.m_aSites.Insert(site);
		}
		return config;
	}

	//------------------------------------------------------------------------------------------------
	protected static array<string> IdsOf(notnull LF_SupplyRunConfig config)
	{
		array<string> ids = {};
		foreach (LF_SupplyRunSite site : config.m_aSites)
		{
			ids.Insert(site.m_sId);
		}
		return ids;
	}

	//------------------------------------------------------------------------------------------------
	protected static bool Distinct(notnull array<string> ids)
	{
		foreach (int i, string id : ids)
		{
			for (int j = i + 1; j < ids.Count(); j++)
			{
				if (ids[j] == id)
					return false;
			}
		}
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected static bool SameSet(notnull array<string> a, notnull array<string> b)
	{
		if (a.Count() != b.Count())
			return false;

		foreach (string id : a)
		{
			if (b.Find(id) < 0)
				return false;
		}
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		LF_SupplyRunConfig config = MakeConfig();
		array<string> pool = IdsOf(config);

		// A day seed gives three distinct sites, every one from the pool.
		array<string> today = LF_SupplyBoard.PickIds(pool, DAY);
		ctx.Equal(LF_SupplyBoard.RUNS_PER_DAY, today.Count(), "the board posts three runs");
		ctx.True(Distinct(today), "the three runs are three distinct sites");
		foreach (string id : today)
		{
			ctx.True(pool.Find(id) >= 0, "a posted run is a site of the pool: " + id);
		}

		// The same day is the same board, for anyone, in any call.
		ctx.True(SameSet(today, LF_SupplyBoard.PickIds(pool, DAY)), "the same day posts the same three runs");

		// The next day differs, for a week of days.
		for (int d = 0; d < 7; d++)
		{
			int nextDay = DAY + d + 1;
			if (RedProof())
				nextDay = DAY + d;

			array<string> a = LF_SupplyBoard.PickIds(pool, DAY + d);
			array<string> b = LF_SupplyBoard.PickIds(pool, nextDay);
			ctx.False(SameSet(a, b), "day " + (DAY + d) + " and the day after post different runs");
			ctx.True(Distinct(b), "the next day's runs are distinct too");
		}

		// Fewer sites than runs: the board posts every one there is.
		array<string> two = {"test_a", "test_b"};
		ctx.Equal(2, LF_SupplyBoard.PickIds(two, DAY).Count(), "two sites make a two-run board");
		array<string> none = {};
		ctx.Equal(0, LF_SupplyBoard.PickIds(none, DAY).Count(), "no sites make an empty board");

		// A run already done that day is greyed with its reason; the others stay open.
		array<string> done = {today[1]};
		if (RedProof())
			done = {};

		array<ref LF_SupplyBoardEntry> entries = LF_SupplyBoard.EntriesFrom(config, today, done);
		ctx.Equal(3, entries.Count(), "one entry per posted run");
		if (entries.Count() != 3)
			return;

		ctx.False(entries[0].m_bDone, "an untouched run is open");
		ctx.True(entries[1].m_bDone, "the run done today is greyed");
		ctx.EqualStr(LF_SupplyBoard.REASON_DONE, entries[1].m_sReason, "the greyed run says why");
		ctx.EqualStr("", entries[0].m_sReason, "an open run gives no reason");

		// The rows a sign prints: the pay on an open run, the reason on a greyed one, never a pay beside it.
		LF_BoardAnswer answer = LF_SupplyBoard.BuildAnswerFrom(entries);
		array<ref LF_SignRow> rows = LF_SupplyBoard.RowsFromAnswer(answer);
		ctx.Equal(3, rows.Count(), "three rows on the face");
		if (rows.Count() != 3)
			return;

		ctx.True(rows[0].m_sValue.Contains("$"), "an open row shows the pay: " + rows[0].m_sValue);
		ctx.EqualStr(WidgetManager.Translate(LF_SupplyBoard.REASON_DONE), rows[1].m_sValue, "the greyed row shows its reason");
		ctx.False(rows[1].m_sValue.Contains("$"), "the greyed row shows no pay");

		// An empty answer prints one "nothing posted" row, never an empty face.
		array<ref LF_SignRow> empty = LF_SupplyBoard.RowsFromAnswer(new LF_BoardAnswer());
		ctx.Equal(1, empty.Count(), "an empty board prints one row");
	}
}

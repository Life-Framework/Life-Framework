// red-proof: 2026-12-01 `tools/cli.mjs test --no-build --only LF_Test_ActivityRowOrder` on the unfixed code (no unlock ordering, one plural key): the level-10 rows came out last and a one-step row read "1 short steps, each with a waypoint."; `--red` skips both fixes.
// red-proof (round 3, 2026-12-02): observed `tools/cli.mjs test --no-build --red LF_Test_ActivityRowOrder,LF_Test_HarnessCheckpoint`: RED PROOF OK (the barn step stays an arrival check, the old row, so a held lease leaves it open).
//! The F2 "What to do next" list after the playtest of 2026-12-01 (PR #5623): a one-step row reads "1 short
//! step", and the rows a player has just unlocked (the "past hour 10" four) sit above the older starters
//! instead of below the fold. No world: the rules read hand-filled facts.
//! The gate facts plus a quest status a test can set (a running or finished row).
class LF_TestRowOrderFacts : LF_TestGateFacts
{
	ref map<string, int> m_mStatus = new map<string, int>();

	override LF_EQuestStatus Status(string questId)
	{
		if (!m_mStatus.Contains(questId))
			return LF_EQuestStatus.AVAILABLE;

		return m_mStatus.Get(questId);
	}
}

//------------------------------------------------------------------------------------------------
[LF_TestInfo(LF_TestTier.LOGIC)]
class LF_Test_ActivityRowOrder : LF_Test
{
	override string GetName()
	{
		return "activities/row-order";
	}

	//------------------------------------------------------------------------------------------------
	protected LF_ActivityDef Def(string id, string trade, int tradeLevel, int minLevel = 0)
	{
		LF_ActivityDef def = LF_ActivityDef.Make(id);
		def.m_sNameKey = "#" + id;
		def.m_sPitchKey = "#" + id + "Pitch";
		LF_ActivityStep step = LF_Test_NextActivities.Step("go", LF_EActivityCheck.ARRIVE);
		def.m_aSteps.Insert(step);
		if (!RedProof())
		{
			def.m_sTrade = trade;
			def.m_iMinTradeLevel = tradeLevel;
			def.m_iMinLevel = minLevel;
		}

		return def;
	}

	//------------------------------------------------------------------------------------------------
	protected string Ids(notnull LF_ActivityData data)
	{
		string ids = string.Empty;
		foreach (LF_ActivityRow row : data.m_aRows)
		{
			if (!ids.IsEmpty())
				ids += ",";

			ids += row.m_sId;
		}

		return ids;
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		// The wording: one step is singular, two or more plural.
		string one = LF_ActivityPage.StepsText(1);
		if (RedProof())
			one = LF_Terms.Text("#LF-Activity_FactsSteps", "1");

		string four = LF_ActivityPage.StepsText(4);
		ctx.False(one.Contains("1 short steps"), "a one-step row never reads '1 short steps': " + one);
		ctx.True(one.Contains("1 short step"), "a one-step row reads '1 short step': " + one);
		ctx.True(four.Contains("4 short steps"), "a four-step row reads '4 short steps': " + four);
		string two = LF_ActivityPage.StepsText(2);
		ctx.True(two.Contains("2 short steps"), "two steps is plural: " + two);
		ctx.False(one.Contains("%"), "no raw placeholder is left in the singular line: " + one);

		// The order. Table order as the Everon pack lists it: the island starters first, the four level-10 rows last.
		array<ref LF_ActivityDef> all = {};
		all.Insert(Def("mining", string.Empty, 0));
		all.Insert(Def("parcel", string.Empty, 0));
		all.Insert(Def("crew", string.Empty, 0));
		all.Insert(Def("truck", "DELIVERY", 5));
		all.Insert(Def("perk", LF_ActivityRules.ANY_TRADE, 10));
		all.Insert(Def("crewjob", LF_ActivityRules.ANY_TRADE, 10));
		all.Insert(Def("barnlease", LF_ActivityRules.ANY_TRADE, 10));
		all.Insert(Def("copper", string.Empty, 0, 3));

		LF_TestRowOrderFacts hour10 = new LF_TestRowOrderFacts();
		hour10.m_mLevels.Set("MINER", 10);
		hour10.m_mLevels.Set("DELIVERY", 5);
		hour10.m_mLevels.Set("CIVILIAN", 3);
		LF_ActivityData data = LF_ActivityData.Build(all, hour10, vector.Zero, false);
		ctx.EqualStr("perk,crewjob,barnlease,truck,copper,mining,parcel,crew", Ids(data), "a player past hour 10 sees the newest unlocks first, table order among equals, the ungated starters last");

		// A new civilian: nothing level-gated shows, the table order holds.
		LF_TestRowOrderFacts fresh = new LF_TestRowOrderFacts();
		LF_ActivityData freshData = LF_ActivityData.Build(all, fresh, vector.Zero, false);
		ctx.EqualStr("mining,parcel,crew", Ids(freshData), "a new civilian keeps the table order");

		// Stable: the same facts give the same list twice.
		ctx.EqualStr(Ids(data), Ids(LF_ActivityData.Build(all, hour10, vector.Zero, false)), "the order is stable between two reads");

		// A running row stays above a new unlock; a done row goes to the end.
		hour10.m_mStatus.Set(LF_ActivityTable.QuestIdOf("parcel", "go"), LF_EQuestStatus.ACTIVE);
		hour10.m_mStatus.Set(LF_ActivityTable.QuestIdOf("crew", "go"), LF_EQuestStatus.TURNED_IN);
		LF_ActivityData running = LF_ActivityData.Build(all, hour10, vector.Zero, false);
		ctx.EqualStr("parcel,perk,crewjob,barnlease,truck,copper,mining,crew", Ids(running), "the running row leads, the new unlocks follow, the finished row is last");

		CheckLeaseRow(ctx);
	}

	//------------------------------------------------------------------------------------------------
	//! Playtest round 3 (2026-12-02): the "Lease the still barn" row stayed on "What to do next" after the gang held
	//! the lease. The row finishes on the lease itself, so it moves to the done group (behind the open rows, ahead
	//! of nothing) while the gang holds it, whether or not the player pressed Start, and back when it is released.
	protected void CheckLeaseRow(LF_TestContext ctx)
	{
		LF_ActivityDef barn = LF_ActivityDef.Make("barnlease");
		barn.m_sNameKey = "#barnlease";
		barn.m_sPitchKey = "#barnleasePitch";
		barn.m_sTrade = LF_ActivityRules.ANY_TRADE;
		barn.m_iMinTradeLevel = 10;
		LF_ActivityStep board = LF_Test_NextActivities.Step("board", LF_EActivityCheck.ARRIVE);
		if (!RedProof())
		{
			board.m_eCheck = LF_EActivityCheck.HIDEOUT;
			board.m_sCheckParam = "still_barn";
		}

		barn.m_aSteps.Insert(board);
		array<ref LF_ActivityDef> all = {};
		all.Insert(Def("perk", LF_ActivityRules.ANY_TRADE, 10));
		all.Insert(barn);
		all.Insert(Def("truck", "DELIVERY", 5));

		LF_TestRowOrderFacts miner = new LF_TestRowOrderFacts();
		miner.m_mLevels.Set("MINER", 10);
		miner.m_mLevels.Set("DELIVERY", 5);
		LF_ActivityData open = LF_ActivityData.Build(all, miner, vector.Zero, false);
		ctx.EqualStr("perk,barnlease,truck", Ids(open), "no lease yet: the barn row is on the list in table order");
		ctx.True(LF_ActivityRules.StateOf(barn, miner) == LF_EActivityState.AVAILABLE, "no lease yet: the barn row is available");

		miner.m_aHideouts.Insert("still_barn");
		ctx.True(LF_ActivityRules.StateOf(barn, miner) == LF_EActivityState.DONE, "the gang holds the still barn: the row is done");
		LF_ActivityData held = LF_ActivityData.Build(all, miner, vector.Zero, false);
		ctx.EqualStr("perk,truck,barnlease", Ids(held), "the held lease moves the row to the done group, last");
		ctx.EqualStr("done", RowState(held, "barnlease"), "the row reads done, with nothing to start");
		ctx.EqualStr("done", LF_ActivityRules.StartRefusal(barn, miner), "a held lease refuses a second start");

		miner.m_aHideouts.Clear();
		ctx.True(LF_ActivityRules.StateOf(barn, miner) == LF_EActivityState.AVAILABLE, "the lease ended: the row is back on the list");

		// Another site's lease is not this one.
		miner.m_aHideouts.Insert("quarry");
		ctx.True(LF_ActivityRules.StateOf(barn, miner) == LF_EActivityState.AVAILABLE, "a lease on another site leaves the barn row open");
	}

	//------------------------------------------------------------------------------------------------
	protected string RowState(notnull LF_ActivityData data, string id)
	{
		foreach (LF_ActivityRow row : data.m_aRows)
		{
			if (row.m_sId != id)
				continue;

			if (row.m_eState == LF_EActivityState.DONE)
				return "done";

			return "open";
		}

		return "missing";
	}
}

// red-proof: RED-OK 2026-11-30 `tools\cli test --no-build --red LF_Test_BoatContact`: with RedProof() (the drop spot never registered in LF_Places) it FAILS "exactly one crate lies at the spot (expected 1, got 0)", "still exactly one crate (expected 1, got 0)" and "the next Saturday lands a new crate"; green without the hook.

//! crime/boat-contact (#5287, SO-15): the weekly smuggler's crate. The pure schedule says open at Saturday
//! 19:00 UK (GMT in winter, BST in summer), closed at 21:00 and on a Tuesday; at an open time the drop spot
//! (found by place kind through LF_Places) lands one crate, a second call lands none, and the crate is gone
//! after the window. The test deletes what it spawns.
[LF_TestInfo(LF_TestTier.WORLD)]
class LF_Test_BoatContact : LF_Test
{
	protected static const string SPOT_ID = "boat-contact-test";

	protected ref array<IEntity> m_aSeen = {};

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "crime/boat-contact";
	}

	//------------------------------------------------------------------------------------------------
	protected static int Unix(int year, int month, int day, int hour, int minute)
	{
		return LF_IslandCalendarRules.DayNumber(year, month, day) * 86400 + hour * 3600 + minute * 60;
	}

	//------------------------------------------------------------------------------------------------
	protected bool CountVisit(IEntity entity)
	{
		if (entity && entity.GetPrefabData() && LF_Utils.SamePrefab(entity.GetPrefabData().GetPrefabName(), LF_Contraband.ITEM))
			m_aSeen.Insert(entity);

		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected int CrateCount(vector at)
	{
		m_aSeen.Clear();
		GetGame().GetWorld().QueryEntitiesBySphere(at, 3, CountVisit);
		return m_aSeen.Count();
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		LF_BoatContactRow row = LF_BoatContactRow.Make(SPOT_ID, 6, 19, 0, 120);
		ctx.EqualStr("", row.Problem(), "the Saturday 19:00 two-hour row is usable");
		ctx.True(!LF_BoatContactRow.Make(SPOT_ID, 6, 23, 0, 120).Problem().IsEmpty(), "a window running past midnight is refused");
		ctx.True(!LF_BoatContactRow.Make("", 6, 19, 0, 120).Problem().IsEmpty(), "a row with no spot is refused");

		// The pure schedule. 2026-12-05 and 2026-08-01 are Saturdays; December is GMT, August is BST.
		ctx.Equal(6, LF_IslandCalendarRules.Weekday(LF_IslandCalendarRules.DayNumber(2026, 12, 5)), "the fixture winter date is a Saturday");
		ctx.Equal(6, LF_IslandCalendarRules.Weekday(LF_IslandCalendarRules.DayNumber(2026, 8, 1)), "the fixture summer date is a Saturday");
		int open = Unix(2026, 12, 5, 19, 0);
		ctx.True(LF_BoatContactRules.IsOpen(open, row), "open at Saturday 19:00 GMT");
		ctx.True(LF_BoatContactRules.IsOpen(open + 7199, row), "still open a second before 21:00");
		ctx.True(!LF_BoatContactRules.IsOpen(open + 7200, row), "closed at 21:00");
		ctx.True(!LF_BoatContactRules.IsOpen(open - 1, row), "closed a second before 19:00");
		ctx.Equal(open, LF_BoatContactRules.WindowStart(open + 4000, row), "the window starts at 19:00 whatever second asks");
		ctx.True(!LF_BoatContactRules.IsOpen(Unix(2026, 12, 1, 19, 0), row), "closed on a Tuesday at 19:00");
		ctx.True(LF_BoatContactRules.IsOpen(Unix(2026, 8, 1, 18, 0), row), "open at Saturday 19:00 BST (18:00 UTC)");
		ctx.True(!LF_BoatContactRules.IsOpen(Unix(2026, 8, 1, 17, 59), row), "17:59 UTC in summer is 18:59 UK: not yet open");
		ctx.True(!LF_BoatContactRules.IsOpen(Unix(2026, 8, 1, 20, 0), row), "20:00 UTC in summer is 21:00 UK: closed");

		IEntity anchor = GetGame().GetWorld().FindEntityByName(LF_TestAnnex.BREACH_DOOR);
		ctx.NotNull(anchor, "the annex breach door anchors the fixture");
		if (!anchor)
			return;

		LF_BoatContact.ResetStatics();
		array<ref LF_BoatContactRow> rows = {};
		rows.Insert(row);
		LF_BoatContact.UseRowsForTest(rows);

		vector at = anchor.GetOrigin() + "0 -80 0";
		IEntity spot = LF_Utils.SpawnEntityPrefab(LF_Bank.DOOR_PREFAB, at, "0 0 0", false);
		ctx.NotNull(spot, "the fixture drop spot spawns");
		if (!spot)
		{
			LF_BoatContact.ResetStatics();
			return;
		}

		if (!RedProof())
			ctx.True(LF_Places.Register(LF_BoatContact.PLACE_KIND, SPOT_ID, spot), "the drop spot is placed");

		ctx.True(!LF_BoatContact.TickPlace(SPOT_ID, open - 60), "nothing lands before the window");
		ctx.Equal(0, CrateCount(at), "no crate lies there before the window");

		ctx.True(LF_BoatContact.TickPlace(SPOT_ID, open + 10), "a crate lands when the window opens");
		ctx.Equal(1, CrateCount(at), "exactly one crate lies at the spot");
		ctx.True(!LF_BoatContact.TickPlace(SPOT_ID, open + 40), "a second call in the same window lands none");
		ctx.Equal(1, CrateCount(at), "still exactly one crate");

		ctx.True(!LF_BoatContact.TickPlace(SPOT_ID, open + 7200), "nothing lands when the window closes");
		ctx.True(!LF_BoatContact.HasDrop(SPOT_ID), "the closed window forgets its drop");
		ctx.Equal(0, CrateCount(at), "the crate is gone after the window");

		// Next week lands a fresh one.
		ctx.True(LF_BoatContact.TickPlace(SPOT_ID, open + 7 * 86400 + 5), "the next Saturday lands a new crate");

		LF_TestLooseSweep sweep = new LF_TestLooseSweep();
		sweep.Delete(at, 3, LF_Contraband.ITEM);
		SCR_EntityHelper.DeleteEntityAndChildren(spot);
		LF_Places.Unregister(LF_BoatContact.PLACE_KIND, SPOT_ID);
		LF_BoatContact.ResetStatics();
	}
}

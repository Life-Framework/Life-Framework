//------------------------------------------------------------------------------------------------
//! Shared fixture for the tests that start the prison break (a forced jail door or BeginPrep). A break
//! that reaches its escape phase picks an extraction point (LF_PrisonBreakExtract.PickPoint); with none
//! placed it ends at once as "everyone back in the cell", so a test that expects the escape window to stay
//! open has to place a point of its own. The jail cell is process-global state too: a test that jails
//! somebody sets its own cell instead of relying on whichever test ran before it (#5308 follow-up,
//! docs/testing/flake-audit-2026-11-27.md).
//!
//! Each test starts with `Point()` and `Cell()` and ends with `Release()`, which deletes the point,
//! drops its place, ends a break still running and puts the placed cell back. It never calls
//! LF_StaticReset.ResetAll.
class LF_TestPrisonBreakFixture
{
	protected static const string POINT_ID = "pb-fixture-extract";

	//------------------------------------------------------------------------------------------------
	//! Places one extraction point of kind LF_PrisonBreakExtract.PLACE_KIND, away from the cell.
	//! \return The point, or null after a FAIL on ctx.
	static IEntity Point(LF_TestContext ctx)
	{
		IEntity point = LF_Utils.SpawnEntityPrefab(LF_Bank.DOOR_PREFAB, "10 0 10", "0 0 0", false);
		if (!point)
		{
			ctx.Fail("fixture: the extraction point does not spawn");
			return null;
		}

		if (!LF_Places.Register(LF_PrisonBreakExtract.PLACE_KIND, POINT_ID, point))
		{
			ctx.Fail("fixture: the extraction point does not register");
			SCR_EntityHelper.DeleteEntityAndChildren(point);
			return null;
		}

		return point;
	}

	//------------------------------------------------------------------------------------------------
	//! The jail has a cell at 48 0 64 (the spot the other jail tests use) and the usual test sentence config.
	static void Cell()
	{
		LF_Jail.Configure(40, 200, 1, 4);
		LF_Jail.SetCellOrigin("48 0 64");
	}

	//------------------------------------------------------------------------------------------------
	//! Ends the test: a break still running finishes (its lock and clock go), the point is deleted and
	//! its place dropped, the jail points back at the world's placed cell.
	static void Release(IEntity point)
	{
		LF_PrisonBreakEvent.ResetStatics();
		LF_PrisonBreakExtract.ResetStatics();
		LF_Places.Unregister(LF_PrisonBreakExtract.PLACE_KIND, POINT_ID);
		if (point)
			SCR_EntityHelper.DeleteEntityAndChildren(point);

		LF_Jail.SyncPlacedCell();
	}
}

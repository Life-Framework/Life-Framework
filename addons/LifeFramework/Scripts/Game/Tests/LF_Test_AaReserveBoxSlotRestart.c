// red-proof: observed 2026-12-01 `tools/cli wt e2e reserve-box-restock`: with the StampRun release removed pass 2 failed "e2e the box an earlier run took came back once (expected 1, got 0)"; with the release but the cash box config still losing to the LF_QuantityComponent rule (priority 35000) it failed "e2e the earlier run's box keeps its run" and "e2e the box of the run the restart cut went back (expected 0, got 1)"; green with both fixes.
//! persist/reserve-box-slot-restart (#5712): after a real save, restart and load (`wt e2e`), the reserve vault holds
//! exactly the configured boxes. LF_Test_ZzReserveBoxSlotRestart left, for the shutdown save, the rack's boxes laid by
//! slot markers, a box an earlier run took on the ground and a box of the run live at the save on the ground. The
//! reload boot finds none of the rack's boxes came back as a copy, the earlier run's box came back once with its run,
//! the cut run's box went back (the `reserve` section, #5845), and the markers lay exactly the box count again, with
//! a slot above it empty. The class name sorts it first on purpose: it reads the world as the load left it.
[LF_TestInfo(LF_TestTier.PERSISTENCE)]
class LF_Test_AaReserveBoxSlotRestart : LF_Test
{
	//! How far around a spot a box still counts as lying there.
	protected static const float NEAR_M = 3;

	override string GetName()
	{
		return "persist/reserve-box-slot-restart";
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
#ifdef LF_E2E_LOAD_BOOT
		Verify(ctx);
		return;
#endif

		ctx.True(true, "the save boot checks nothing here; LF_Test_ZzReserveBoxSlotRestart seeds the restart");
	}

	//------------------------------------------------------------------------------------------------
	//! The reserve cash boxes within \p radius of \p center.
	static array<IEntity> BoxesNear(vector center, float radius)
	{
		array<IEntity> found = {};
		LF_TestReserveBoxCollector collector = new LF_TestReserveBoxCollector(found);
		GetGame().GetWorld().QueryEntitiesBySphere(center, radius, collector.Insert, collector.Filter);
		return found;
	}

	//------------------------------------------------------------------------------------------------
	protected void Verify(LF_TestContext ctx)
	{
		int count = LF_ReserveJobSettings.Get().m_iBoxCount;
		float rackHalf = (count + 1) * LF_Test_ZzReserveBoxSlotRestart.RACK_STEP * 0.5;
		vector rackCenter = LF_Test_ZzReserveBoxSlotRestart.Spot(Vector(rackHalf + LF_Test_ZzReserveBoxSlotRestart.RACK_STEP * 0.5, 0, 0));
		float rackRadius = rackHalf + 1.5;
		array<IEntity> earlier = BoxesNear(LF_Test_ZzReserveBoxSlotRestart.Spot(LF_Test_ZzReserveBoxSlotRestart.EARLIER_AT), NEAR_M);
		array<IEntity> cut = BoxesNear(LF_Test_ZzReserveBoxSlotRestart.Spot(LF_Test_ZzReserveBoxSlotRestart.CUT_AT), NEAR_M);
		array<IEntity> rack = BoxesNear(rackCenter, rackRadius);
		LF_Debug.Info(LF_ReserveJob.FEATURE, string.Format("e2e restart: %1 box(es) on the rack, %2 at the earlier run's spot, %3 at the cut run's spot", rack.Count(), earlier.Count(), cut.Count()));

		// A save boot on an older build (--pre-move) seeded nothing: the seed's run, cut by the restart, is its mark.
		bool seeded = LF_ReserveSavePayload.RestartFailedGang() == LF_Test_ZzReserveBoxSlotRestart.GANG;
		if (!LF_E2E.RequiresSeed("reserve box slot restart boxes (#5712)", seeded))
			return;

		ctx.Equal(0, rack.Count(), "e2e no box laid on the rack came back from the world save as a copy");
		ctx.Equal(1, earlier.Count(), "e2e the box an earlier run took came back once");
		if (earlier.Count() == 1)
		{
			ctx.True(LF_ReserveCashBox.RunOf(earlier[0]) != 0, "e2e the earlier run's box keeps its run");
			vector home;
			LF_ReserveCashBoxComponent kept = LF_ReserveCashBox.BoxOf(earlier[0]);
			ctx.True(kept && !kept.GetHome(home), "e2e the earlier run's box has no vault home where the restart left it, so the crew can open it there");
		}

		ctx.Equal(0, cut.Count(), "e2e the box of the run the restart cut went back");

		// The boot lays the rack again: exactly the box count, the slot above it empty.
		array<IEntity> markers = {};
		int laid;
		for (int slot = 1; slot <= count + 1; slot++)
		{
			LF_ReserveCashBoxSlotComponent marker = LF_Test_ZzReserveBoxSlotRestart.Marker(slot);
			if (!marker)
				continue;

			markers.Insert(marker.GetOwner());
			if (marker.Fill())
				laid++;
		}

		ctx.Equal(count, laid, "e2e the markers lay the configured boxes after the restart");
		ctx.Equal(count, BoxesNear(rackCenter, rackRadius).Count(), "e2e exactly the configured boxes lie on the rack");
		ctx.Equal(0, LF_ReserveCashBoxStock.Restock(LF_ReserveJob.Today(), false), "e2e the rack laid at the boot is stocked for today");
		// The harness's proof line (tools/test/e2e-shutdown.mjs RESTART_PROOFS): printed only when the check ran.
		LF_Debug.Info(LF_ReserveJob.FEATURE, string.Format("e2e restart: the reserve rack holds %1 box(es) of %2, the earlier run's box came back %3 time(s), the cut run's box %4 time(s)", BoxesNear(rackCenter, rackRadius).Count(), count, earlier.Count(), cut.Count()));

		array<IEntity> relaid = BoxesNear(rackCenter, rackRadius);
		foreach (IEntity box : relaid)
		{
			SCR_EntityHelper.DeleteEntityAndChildren(box);
		}

		foreach (IEntity box : earlier)
		{
			if (box && !box.IsDeleted())
				SCR_EntityHelper.DeleteEntityAndChildren(box);
		}

		foreach (IEntity box : cut)
		{
			if (box && !box.IsDeleted())
				SCR_EntityHelper.DeleteEntityAndChildren(box);
		}

		foreach (IEntity marker : markers)
		{
			SCR_EntityHelper.DeleteEntityAndChildren(marker);
		}
	}
}

//------------------------------------------------------------------------------------------------
//! Collects reserve cash boxes from a sphere query (LF_Test_AaReserveBoxSlotRestart).
class LF_TestReserveBoxCollector : Managed
{
	protected ref array<IEntity> m_aFound;

	//------------------------------------------------------------------------------------------------
	void LF_TestReserveBoxCollector(array<IEntity> found)
	{
		m_aFound = found;
	}

	//------------------------------------------------------------------------------------------------
	bool Filter(IEntity entity)
	{
		return LF_ReserveCashBox.IsBox(entity);
	}

	//------------------------------------------------------------------------------------------------
	bool Insert(IEntity entity)
	{
		if (entity && !entity.IsDeleted() && m_aFound.Find(entity) < 0)
			m_aFound.Insert(entity);

		return true;
	}
}

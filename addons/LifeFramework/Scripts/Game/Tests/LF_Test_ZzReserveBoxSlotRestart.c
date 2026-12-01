// red-proof: the writer half of the #5712 restart proof; its red is LF_Test_AaReserveBoxSlotRestart failing in the reload boot.
//! persist/reserve-box-slot-restart-write (#5712): the save boot of `wt e2e` leaves, for the shutdown save, the
//! reserve vault as a real day leaves it: the rack's boxes laid by slot markers (held out of the world save), a box
//! an earlier run (ESCAPED) took lying on the ground, and a box of the run still live at the save on the ground (a
//! cut run). LF_Test_AaReserveBoxSlotRestart checks the reload boot. The class name sorts it last on purpose: the
//! live run it leaves must not meet another test's reserve run, and nothing after it may reset the reserve.
[LF_TestInfo(LF_TestTier.PERSISTENCE)]
class LF_Test_ZzReserveBoxSlotRestart : LF_Test
{
	static const ResourceName SLOT = "{4E20578608E8F0CC}Prefabs/Items/Haul/LF_ReserveCashBoxSlot.et";
	static const string GANG = "e2e-reserve-slot-gang";
	//! The rack: marker n stands at RACK + n * RACK_STEP metres along x.
	static const vector RACK = "210 0 150";
	static const float RACK_STEP = 1.5;
	//! Where the earlier run's box lies (RACK + this), and the cut run's.
	static const vector EARLIER_AT = "0 0 10";
	static const vector CUT_AT = "0 0 20";

	override string GetName()
	{
		return "persist/reserve-box-slot-restart-write";
	}

	//------------------------------------------------------------------------------------------------
	//! A spot \p offset from the rack, on the ground.
	static vector Spot(vector offset)
	{
		vector at = RACK + offset;
		at[1] = GetGame().GetWorld().GetSurfaceY(at[0], at[2]) + 0.3;
		return at;
	}

	//------------------------------------------------------------------------------------------------
	//! Spawns the marker of \p slot on the rack.
	static LF_ReserveCashBoxSlotComponent Marker(int slot)
	{
		IEntity marker = LF_Utils.SpawnEntityPrefab(SLOT, Spot(Vector(slot * RACK_STEP, 0, 0)));
		LF_ReserveCashBoxSlotComponent component = LF_Component<LF_ReserveCashBoxSlotComponent>.Find(marker);
		if (component)
			component.SetSlotForTests(slot);

		return component;
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
#ifdef LF_E2E_LOAD_BOOT
		ctx.True(true, "the reload boot writes nothing; LF_Test_AaReserveBoxSlotRestart checked the restart");
		return;
#endif

#ifdef LF_E2E_HOST_STOP
		Seed(ctx);
		return;
#endif

		ctx.True(true, "only the save boot of `wt e2e` seeds the vault");
	}

	//------------------------------------------------------------------------------------------------
	protected void Seed(LF_TestContext ctx)
	{
		int count = LF_ReserveJobSettings.Get().m_iBoxCount;
		ctx.True(count >= 2, "the vault holds at least two boxes");
		array<IEntity> boxes = {};
		for (int slot = 1; slot <= count + 1; slot++)
		{
			LF_ReserveCashBoxSlotComponent marker = Marker(slot);
			ctx.NotNull(marker, "fixture: slot marker spawns");
			if (!marker)
				continue;

			IEntity box = marker.Fill();
			if (slot <= count)
				ctx.NotNull(box, string.Format("e2e slot %1 lays its box", slot));

			if (box)
				boxes.Insert(box);

			// Markers are layer entities in a real world; this boot's go with it.
			SCR_EntityHelper.DeleteEntityAndChildren(marker.GetOwner());
		}

		if (boxes.Count() < 2)
			return;

		LF_ReserveJob.SetRotaCheck(new LF_ReserveJobRotaFixed(true));
		int today = LF_ReserveJob.Today();
		int yesterday = today - 1;

		// An earlier run (yesterday) took box 1 and got away.
		int liveNow = LF_BigJobLock.Now();
		array<ref LF_BigJobCooldownRow> liveLocks = LF_BigJobLock.ExportAll(liveNow);
		LF_ReserveJob.SetDayForTests(yesterday);
		ctx.True(TakeInRun(ctx, boxes[0], Spot(EARLIER_AT)), "e2e the earlier run takes box 1");
		ctx.True(LF_ReserveJob.End(LF_EReserveOutcome.ESCAPED, LF_BigJobLock.Now()), "e2e the earlier run gets away");
		// Its cooldown would refuse today's run: today's run is what this seed needs.
		LF_BigJobLock.ResetStatics();
		LF_BigJobLock.ApplyAll(liveLocks, liveNow);
		LF_ReserveJob.SetDayForTests(-1);

		// Today's run takes box 2 and is still live when the server stops: the restart cuts it.
		ctx.True(TakeInRun(ctx, boxes[1], Spot(CUT_AT)), "e2e today's run takes box 2");
		for (int i = 0; i < boxes.Count(); i++)
		{
			LF_TestDebrisProbe.Keep(boxes[i]);
		}

		LF_Debug.Info(LF_ReserveJob.FEATURE, string.Format("e2e reserve box slots seeded: %1 box(es) on the rack held, day %2 run's box at %3, live day %4 run's box at %5", boxes.Count() - 2, yesterday, Spot(EARLIER_AT), today, Spot(CUT_AT)));
	}

	//------------------------------------------------------------------------------------------------
	//! Starts a reserve run, ties \p box to it as a crew lifting it off the rack does and sets it down at \p to.
	protected bool TakeInRun(LF_TestContext ctx, IEntity box, vector to)
	{
		string code;
		if (!LF_ReserveJob.TryStart("e2e-reserve-slot-holder", GANG, LF_ReserveJob.MinCrew(), LF_ReserveJob.MinPoliceWeight(), LF_BigJobLock.Now(), code))
		{
			ctx.True(false, "e2e the reserve run starts: " + code);
			return false;
		}

		LF_ReserveCashBoxComponent component = LF_ReserveCashBox.BoxOf(box);
		if (!component)
			return false;

		component.SetHome(box.GetOrigin());
		component.StampRun();
		box.SetOrigin(to);
		box.Update();
		// Logged, not asserted: the reload boot is the judge (LF_Test_ReserveBoxRestock asserts it in one boot).
		LF_Debug.Info(LF_ReserveJob.FEATURE, string.Format("e2e box taken in the run of day %1 is in the world save: %2", component.GetRunDay(), LF_WorldSaveHold.IsSaved(box)));
		return component.GetRunDay() == LF_ReserveJob.LastRunDay();
	}
}

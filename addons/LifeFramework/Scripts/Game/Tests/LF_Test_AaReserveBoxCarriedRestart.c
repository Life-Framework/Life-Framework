// red-proof: observed 2026-12-01 `tools\cli wt e2e reserve-proof-tail` with LF_ReserveSavePayload.ResolveCutRun's StripCashBoxes skipped in the reload boot only: pass 2 failed "e2e the box of the cut run is gone from the hands' snapshot (expected 0, got 1)", "e2e one box is back in the trunk after the restart (expected 1, got 2)", "e2e no box of the cut run is anywhere in the world (expected 0, got 2)"; green with the strip.
//! persist/reserve-box-carried-restart (#5900): after a real save, restart and load (`wt e2e`), a reserve cash box a
//! crew held at the restart comes back exactly once, with its run, and a box of the run the restart cut is taken back.
//! LF_Test_ZzzReserveBoxCarriedRestart left one box of an earlier run and one of the live run in two people's hands
//! (their carried snapshots) and in an owned truck's trunk (its cargo snapshot). The reload boot finds:
//! - before anything is applied, no box of either run in the world (the world save kept no copy of a box in
//!   a hand or a trunk; for the hands this holds for test bodies, a player's body is a manual step);
//! The trunk goes through the shutdown save's own cargo capture. The hands' snapshots are taken by the writer, as the
//! shutdown save takes a connected player's (it skips test bodies), so for the hands this proves the save section,
//! the strip and the apply, not the capture.
//! - the hands: the kept box comes back in the hands once with its run, the cut box does not come back;
//! - the trunk: the truck is at the impound, and collecting it brings back the kept box once with its run and not
//!   the cut one; applying the cargo again adds nothing.
//! The class name sorts it first on purpose: later persistence tests load older saves onto the live snapshot store.
[LF_TestInfo(LF_TestTier.PERSISTENCE)]
class LF_Test_AaReserveBoxCarriedRestart : LF_Test
{
	override string GetName()
	{
		return "persist/reserve-box-carried-restart";
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
#ifdef LF_E2E_LOAD_BOOT
		Verify(ctx);
		return;
#endif

		ctx.True(true, "the save boot checks nothing here; LF_Test_ZzzReserveBoxCarriedRestart seeds the restart");
	}

	//------------------------------------------------------------------------------------------------
	//! The run of the one cash box in \p record (0 for none), and how many boxes it holds.
	static int BoxRun(LF_StorageSnapshotRecord record, out int boxes)
	{
		boxes = 0;
		int run;
		if (!record || !record.m_aItems)
			return 0;

		foreach (LF_StorageItemRecord item : record.m_aItems)
		{
			if (!item || !LF_ReserveSavePayload.IsCashBoxPrefab(item.m_sPrefab))
				continue;

			boxes++;
			run = item.m_iReserveRun;
		}

		return run;
	}

	//------------------------------------------------------------------------------------------------
	//! Every live cash box in the world (on the ground, in a hand, in a trunk) of the run of \p day.
	static int InWorld(int day)
	{
		array<IEntity> boxes = {};
		LF_ReserveCashBox.LiveBoxesOfRun(day, boxes);
		return boxes.Count();
	}

	//------------------------------------------------------------------------------------------------
	//! The cash boxes in \p vehicle's storage.
	static array<IEntity> BoxesIn(IEntity vehicle)
	{
		array<IEntity> found = {};
		InventoryStorageManagerComponent trunk = LF_FeedFromVehicle.StorageOf(vehicle);
		if (!trunk)
			return found;

		array<IEntity> items = {};
		trunk.GetItems(items);
		foreach (IEntity item : items)
		{
			if (LF_ReserveCashBox.IsBox(item))
				found.Insert(item);
		}

		return found;
	}

	//------------------------------------------------------------------------------------------------
	protected void Verify(LF_TestContext ctx)
	{
		LF_StorageSnapshotRecord keptHands = LF_StorageSnapshot.Get(LF_Test_ZzzReserveBoxCarriedRestart.HANDS_KEPT, LF_StorageSnapshot.SLOT_CARRIED);
		if (!LF_E2E.RequiresSeed("reserve boxes in hands and a trunk (#5900)", keptHands != null))
			return;

		LF_StorageSnapshotRecord cutHands = LF_StorageSnapshot.Get(LF_Test_ZzzReserveBoxCarriedRestart.HANDS_CUT, LF_StorageSnapshot.SLOT_CARRIED);
		// The truck the save boot bought: after the restart it is its owner's car at the impound.
		string truckId = LF_VehicleOwnership.LatestImpounded(LF_Test_ZzzReserveBoxCarriedRestart.TRUCK_OWNER);
		ctx.False(truckId.IsEmpty(), "e2e the reserve truck is at the impound after the restart");
		LF_StorageSnapshotRecord cargo = LF_StorageSnapshot.Get(truckId, LF_VehicleOwnership.SLOT_CARGO);
		int keptBoxes;
		int cutBoxes;
		int cargoBoxes;
		int handsDay = BoxRun(keptHands, keptBoxes);
		BoxRun(cutHands, cutBoxes);
		int truckDay = BoxRun(cargo, cargoBoxes);
		ctx.Equal(1, keptBoxes, "e2e the kept hands' snapshot holds its box after the restart");
		ctx.True(handsDay != 0 && !LF_ReserveSavePayload.IsCutRun(handsDay), "e2e the kept hands' box keeps its earlier run");
		ctx.NotNull(cutHands, "e2e the cut hands' snapshot is back");
		ctx.Equal(0, cutBoxes, "e2e the box of the cut run is gone from the hands' snapshot");
		ctx.NotNull(cargo, "e2e the truck's cargo snapshot is back");
		ctx.Equal(1, cargoBoxes, "e2e only the earlier run's box is left in the truck's cargo snapshot");
		ctx.True(truckDay != 0 && truckDay != handsDay && !LF_ReserveSavePayload.IsCutRun(truckDay), "e2e the truck's box keeps its earlier run");

		// Nothing applied yet: a box in a hand or a trunk at the save is in no world save copy.
		ctx.Equal(0, InWorld(handsDay), "e2e no copy of the hands' box is in the world before the hands are restored");
		ctx.Equal(0, InWorld(truckDay), "e2e no copy of the trunk's box is in the world before the truck is collected");

		// The hands: the people come back and their snapshots are applied, as a rejoin does.
		IEntity kept = LF_TestCharacterFixture.Spawn(ctx);
		IEntity cut = LF_TestCharacterFixture.Spawn(ctx);
		if (kept && keptHands)
			LF_StorageSnapshot.Apply(kept, keptHands);

		if (cut && cutHands)
			LF_StorageSnapshot.Apply(cut, cutHands);

		IEntity keptBox = LF_ShoulderCarry.Carried(kept);
		ctx.NotNull(keptBox, "e2e the kept box is back in the hands after the restart");
		ctx.Equal(handsDay, LF_ReserveCashBox.RunOf(keptBox), "e2e the box in the hands keeps its run");
		ctx.True(LF_ShoulderCarry.Carried(cut) == null, "e2e the cut run's box is not back in the hands");
		ctx.Equal(1, InWorld(handsDay), "e2e the hands' box is in the world exactly once");

		// The trunk: the truck is at the impound; collecting it puts the cargo back.
		int truckBoxes = -1;
		IEntity payer = LF_TestCarriedInventoryKit.SpawnLoaded(ctx);
		string pad = LF_Test_ZzzReserveBoxCarriedRestart.Pad();
		ctx.False(pad.IsEmpty(), "e2e the world has an impound pad to collect the truck on");
		if (!truckId.IsEmpty() && payer && !pad.IsEmpty())
		{
			int fee = LF_GarageConfig.ImpoundFee();
			LF_MoneyUtils.AddCash(payer, fee);
			string reasonKey;
			ctx.True(LF_VehicleOwnership.CollectFromImpound(truckId, LF_Test_ZzzReserveBoxCarriedRestart.TRUCK_OWNER, payer, fee, pad, reasonKey), "e2e the reserve truck is collected after the restart: " + reasonKey);
			LF_VehicleOwnership.ApplyCargo(truckId);
			ctx.Equal(0, LF_VehicleOwnership.ApplyCargo(truckId), "e2e applying the cargo again adds nothing");
			array<IEntity> inTrunk = BoxesIn(LF_VehicleOwnership.GetVehicle(truckId));
			truckBoxes = inTrunk.Count();
			ctx.Equal(1, truckBoxes, "e2e one box is back in the trunk after the restart");
			if (truckBoxes == 1)
				ctx.Equal(truckDay, LF_ReserveCashBox.RunOf(inTrunk[0]), "e2e the box in the trunk keeps its run");

			ctx.Equal(1, InWorld(truckDay), "e2e the trunk's box is in the world exactly once");
		}

		// The cut run's boxes are nowhere: not in a hand, not in the trunk, not on the ground.
		int cutDay = LF_ReserveJob.LastRunDay();
		ctx.True(LF_ReserveSavePayload.IsCutRun(cutDay), "e2e the run live at the save was cut by the restart");
		ctx.Equal(0, InWorld(cutDay), "e2e no box of the cut run is anywhere in the world");

		// The harness's proof line (tools/test/e2e-shutdown.mjs RESTART_PROOFS): printed only when the check ran.
		LF_Debug.Info(LF_ReserveJob.FEATURE, string.Format("e2e restart: the reserve box in the hands came back %1 time(s), in the trunk %2 time(s), the cut run's boxes %3 time(s)", InWorld(handsDay), truckBoxes, InWorld(cutDay)));

		if (keptBox)
			SCR_EntityHelper.DeleteEntityAndChildren(keptBox);

		LF_TestCharacterFixture.Delete(kept);
		LF_TestCharacterFixture.Delete(cut);
		LF_TestCharacterFixture.Delete(payer);
		if (LF_VehicleOwnership.GetVehicle(truckId))
			LF_VehicleOwnership.Store(truckId, LF_Test_ZzzReserveBoxCarriedRestart.TRUCK_OWNER);
	}
}

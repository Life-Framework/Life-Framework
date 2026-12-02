// red-proof: the writer half of the #5900 carried-box restart proof; its red is LF_Test_AaReserveBoxCarriedRestart failing in the reload boot.
//! persist/reserve-box-carried-restart-write (#5900): the save boot of `wt e2e` leaves, for the shutdown save, reserve
//! cash boxes where a crew holds them at a restart: one in each of two people's hands (their carried snapshots) and
//! two in an owned truck's trunk on the street (its cargo snapshot). In each place one box was taken in an earlier
//! run (kept across the restart) and one in the run still live at the save (cut by the restart). Every box is laid
//! by a slot marker, as the vault lays it (held out of the world save until a run takes it), so the world save
//! behaves as it does for a real rack. LF_Test_AaReserveBoxCarriedRestart checks the reload boot.
//! The class name sorts it after LF_Test_ZzReserveBoxSlotRestart on purpose: that writer leaves today's run live,
//! and this one takes its cut boxes in that run (it starts one itself only when none is live).
[LF_TestInfo(LF_TestTier.PERSISTENCE)]
class LF_Test_ZzzReserveBoxCarriedRestart : LF_Test
{
	//! The carried snapshot keys (stand-ins for two players' character ids).
	static const string HANDS_KEPT = "e2e-reserve-hands-kept";
	static const string HANDS_CUT = "e2e-reserve-hands-cut";
	//! The owned truck's owner (the truck's id is the one its purchase gave it; the reader finds it by owner).
	static const string TRUCK_OWNER = "e2e-reserve-trunk-owner";
	static const string GANG = "e2e-reserve-carried-gang";
	//! How many days before the live run the earlier runs of the hands box and the trunk box were. Not the
	//! day LF_Test_ZzReserveBoxSlotRestart uses (one day back), so each place's box is counted alone.
	static const int HANDS_DAYS_BACK = 2;
	static const int TRUCK_DAYS_BACK = 3;
	//! Where the truck is bought, from the fixture spawn point (clear of the gate and the other e2e seeds).
	protected static const vector PARK_OFFSET = "15 0 -25";

	override string GetName()
	{
		return "persist/reserve-box-carried-restart-write";
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
#ifdef LF_E2E_LOAD_BOOT
		ctx.True(true, "the reload boot writes nothing; LF_Test_AaReserveBoxCarriedRestart checked the restart");
		return;
#endif

#ifdef LF_E2E_HOST_STOP
		Seed(ctx);
		return;
#endif

		ctx.True(true, "only the save boot of `wt e2e` seeds the carried boxes");
	}

	//------------------------------------------------------------------------------------------------
	//! A vault box laid by a slot marker standing at \p at (held out of the world save, its home at \p at).
	protected static IEntity LayBox(LF_TestContext ctx, vector at)
	{
		at[1] = GetGame().GetWorld().GetSurfaceY(at[0], at[2]) + 0.3;
		IEntity marker = LF_Utils.SpawnEntityPrefab(LF_Test_ZzReserveBoxSlotRestart.SLOT, at);
		LF_ReserveCashBoxSlotComponent slot = LF_Component<LF_ReserveCashBoxSlotComponent>.Find(marker);
		ctx.NotNull(slot, "fixture: the slot marker spawns");
		if (!slot)
		{
			SCR_EntityHelper.DeleteEntityAndChildren(marker);
			return null;
		}

		slot.SetSlotForTests(1);
		IEntity box = slot.Fill();
		SCR_EntityHelper.DeleteEntityAndChildren(marker);
		LF_ReserveCashBoxComponent component = LF_ReserveCashBox.BoxOf(box);
		ctx.NotNull(component, "fixture: the marker lays a cash box");
		if (!component)
			return null;

		component.SetHome(box.GetOrigin());
		LF_TestDebrisProbe.Keep(box);
		return box;
	}

	//------------------------------------------------------------------------------------------------
	//! Ties \p box to the earlier run of \p day as a crew taking it that day did: the run, and out of the hold.
	protected static void TakenEarlier(IEntity box, int day)
	{
		LF_ReserveCashBoxComponent component = LF_ReserveCashBox.BoxOf(box);
		if (!component)
			return;

		component.RestoreRunDay(day);
		if (LF_WorldSaveHold.IsHeld(box))
			LF_WorldSaveHold.Release(box);
	}

	//------------------------------------------------------------------------------------------------
	//! The live run's day: today's run LF_Test_ZzReserveBoxSlotRestart left live, else one started here.
	protected static int LiveRun(LF_TestContext ctx)
	{
		int day = LF_ReserveCashBox.LiveRunDay();
		if (day != 0)
			return day;

		LF_ReserveJob.SetRotaCheck(new LF_ReserveJobRotaFixed(true));
		string code;
		if (!LF_ReserveJob.TryStart("e2e-reserve-carried-holder", GANG, LF_ReserveJob.MinCrew(), LF_ReserveJob.MinPoliceWeight(), LF_BigJobLock.Now(), code))
		{
			ctx.True(false, "e2e the reserve run starts: " + code);
			return 0;
		}

		return LF_ReserveCashBox.LiveRunDay();
	}

	//------------------------------------------------------------------------------------------------
	//! A character beside a box laid at its feet, carrying the box on the shoulder. \p earlierDay 0: the box is
	//! taken in the live run by the hoist; else it was taken in that earlier run.
	protected static IEntity Carrier(LF_TestContext ctx, string key, int earlierDay)
	{
		IEntity body = LF_TestCharacterFixture.Spawn(ctx);
		if (!body)
			return null;

		LF_TestDebrisProbe.Keep(body);
		IEntity box = LayBox(ctx, body.GetOrigin() + "1 0 0");
		if (!box)
			return body;

		if (earlierDay != 0)
			TakenEarlier(box, earlierDay);

		ctx.True(LF_ShoulderCarry.Hoist(body, box), "e2e " + key + ": the box goes on the shoulder");
		ctx.True(LF_ShoulderCarry.Carried(body) == box, "e2e " + key + ": the box is in the hands");
		ctx.True(LF_StorageSnapshot.CaptureCarried(key, body), "e2e " + key + ": the carried snapshot is taken");
		LF_StorageSnapshotRecord record = LF_StorageSnapshot.Get(key, LF_StorageSnapshot.SLOT_CARRIED);
		int run;
		if (record)
		{
			foreach (LF_StorageItemRecord item : record.m_aItems)
			{
				if (item && LF_ReserveSavePayload.IsCashBoxPrefab(item.m_sPrefab))
					run = item.m_iReserveRun;
			}
		}

		ctx.True(run != 0 && run == LF_ReserveCashBox.RunOf(box), "e2e " + key + ": the snapshot holds the box with its run");
		LF_Debug.Info(LF_ReserveJob.FEATURE, string.Format("e2e %1 holds a cash box of the run of day %2 (in the world save: %3)", key, run, LF_WorldSaveHold.IsSaved(box)));
		return body;
	}

	//------------------------------------------------------------------------------------------------
	//! The impound pad the e2e truck is collected on: the annex one the grid leg has, else the town's, "" when none.
	static string Pad()
	{
		if (LF_VehicleSpawnPointComponent.CountForShop(LF_TestAnnex.IMPOUND_PAD_ID) > 0)
			return LF_TestAnnex.IMPOUND_PAD_ID;

		if (LF_VehicleSpawnPointComponent.CountForShop("roadmap-impound") > 0)
			return "roadmap-impound";

		return "";
	}

	//------------------------------------------------------------------------------------------------
	//! An owned truck on the street with a box of the earlier run of \p earlierDay and a box of the live run in its
	//! trunk (both laid beside it from the vault rack, so the live run's box takes that run as it goes in).
	protected static void Truck(LF_TestContext ctx, int earlierDay)
	{
		IEntity payer = LF_TestCarriedInventoryKit.SpawnLoaded(ctx);
		if (!payer)
			return;

		// Bought where it stands, as at a dealer: the impound pads are full of the other e2e seeds by now.
		vector at = payer.GetOrigin() + PARK_OFFSET;
		at[1] = GetGame().GetWorld().GetSurfaceY(at[0], at[2]) + 0.5;
		LF_MoneyUtils.AddCash(payer, 1);
		string vehicleId;
		int charged;
		string reasonKey;
		ctx.True(LF_VehicleOwnership.Buy(TRUCK_OWNER, LF_VehicleCatalog.M923, LF_VehicleCatalog.M923_LOCKED, 1, 1, "grid-lot", "#EL-Vehicle_M923", at, payer, vehicleId, charged, reasonKey), "e2e the reserve truck is bought onto the street: " + reasonKey);
		LF_TestCharacterFixture.Delete(payer);
		IEntity truck = LF_VehicleOwnership.GetVehicle(vehicleId);
		InventoryStorageManagerComponent trunk = LF_FeedFromVehicle.StorageOf(truck);
		ctx.NotNull(trunk, "e2e the reserve truck has a trunk");
		if (!trunk)
			return;

		LF_VehicleLockComponent vehicleLock = LF_Component<LF_VehicleLockComponent>.Find(truck);
		if (vehicleLock)
			vehicleLock.SetLocked(false);

		IEntity earlier = LayBox(ctx, truck.GetOrigin() + "4 0 0");
		IEntity cut = LayBox(ctx, truck.GetOrigin() + "4 0 2");
		TakenEarlier(earlier, earlierDay);
		ctx.True(earlier && trunk.TryInsertItem(earlier), "e2e the earlier run's box goes in the trunk");
		ctx.True(cut && trunk.TryInsertItem(cut), "e2e the live run's box goes in the trunk");
		if (vehicleLock)
			vehicleLock.SetLocked(true);

		ctx.Equal(earlierDay, LF_ReserveCashBox.RunOf(earlier), "e2e the trunk's earlier box keeps its run");
		ctx.Equal(LF_ReserveCashBox.LiveRunDay(), LF_ReserveCashBox.RunOf(cut), "e2e the trunk's other box is tied to the live run");
		LF_Debug.Info(LF_ReserveJob.FEATURE, string.Format("e2e reserve truck %1 holds boxes of the runs of day %2 and %3 (in the world save: %4, %5)", vehicleId, earlierDay, LF_ReserveCashBox.RunOf(cut), LF_WorldSaveHold.IsSaved(earlier), LF_WorldSaveHold.IsSaved(cut)));
	}

	//------------------------------------------------------------------------------------------------
	protected void Seed(LF_TestContext ctx)
	{
		int live = LiveRun(ctx);
		if (live == 0)
			return;

		// The people stay standing with their boxes until the shutdown save, as players online at a restart do.
		Carrier(ctx, HANDS_KEPT, live - HANDS_DAYS_BACK);
		Carrier(ctx, HANDS_CUT, 0);
		Truck(ctx, live - TRUCK_DAYS_BACK);
		LF_Debug.Info(LF_ReserveJob.FEATURE, string.Format("e2e reserve carried boxes seeded: the live run of day %1 is cut by the restart", live));
	}
}

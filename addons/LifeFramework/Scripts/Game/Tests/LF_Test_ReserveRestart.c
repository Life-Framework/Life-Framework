// red-proof: observed 2026-12-01 `tools\cli test --no-build --red LF_Test_ReserveRestart`: RED PROOF OK with the reserve section read skipped ("restart: the cut run is recorded as failed", "restart: only the plain item stays in the snapshot (expected 1, got 2)", "restart: the cash box went back to the vault"). Green with `--only`.
// red-proof (box runs, #5708 follow-up): observed 2026-12-01 `--red LF_Test_ReserveRestart`: RED PROOF OK ("the plain item and the earlier run's box stay in the snapshot (expected 2, got 3)", "the cut run's box is gone from the hidden compartment", "the cut run's box the world save kept goes back").
//! persist/reserve-restart (RV-12, #5708): the "reserve" save section. A gang buys rota papers, starts a
//! run and carries a cash box; the store is saved mid-run, the session forgets the reserve, and
//! the section is read back: the papers keep their expiry, the day stays used, the run is over (FAILED,
//! no phase, the big-job lock free), the cash box is gone from the carrier's saved snapshot and a plain item
//! beside it stays. Loading twice ends the same; a save from before the section keeps the boot state.
[LF_TestInfo(LF_TestTier.PERSISTENCE)]
class LF_Test_ReserveRestart : LF_Test
{
	static const string GANG = "reserve-restart-gang";
	static const string CAR_KEY = "reserve-restart-carrier";
	static const int DAY = 20261201;
	static const int CLOCK = 1800000000;
	static const int EARLIER_DAY = 20261130;
	static const string COMPARTMENT_CAR = "reserve-restart-compartment-car";
	static const string LEGACY_KEY = "reserve-restart-legacy";
	protected static const vector SPOT = "160 0 96";

	protected EntityID m_LooseCut = EntityID.INVALID;
	protected EntityID m_LooseEarlier = EntityID.INVALID;

	override string GetName()
	{
		return "persist/reserve-restart";
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		SCR_BaseGameMode gameMode = SCR_BaseGameMode.Cast(GetGame().GetGameMode());
		LF_PersistenceComponent persistence;
		if (gameMode)
			persistence = LF_PersistenceComponent.Cast(gameMode.FindComponent(LF_PersistenceComponent));

		ctx.NotNull(persistence, "the game mode carries LF_PersistenceComponent");
		if (!persistence)
			return;

#ifdef LF_E2E_LOAD_BOOT
		ctx.True(true, "the reload boot checks nothing here; the round trip runs in the save boot");
		return;
#endif

		ctx.NotNull(LF_SaveSections.Get(LF_ReserveSavePayload.NAME), "reserve is a registered save section");
		ctx.Equal(0, LF_PersistenceComponentSerializer.PayloadSinceVersion(LF_ReserveSavePayload.NAME), "reserve is not a legacy positional payload");
		ctx.True(LF_ReserveSavePayload.IsCashBoxPrefab(LF_ReserveSavePayload.CASH_BOX_PREFAB), "the core cash box is a cash box");
		ctx.False(LF_ReserveSavePayload.IsCashBoxPrefab(LF_Contraband.ITEM), "a crate is not a cash box");

		// Other features' big-job cooldowns (the bigjob e2e writer's among them) go back at the end.
		int liveNow = LF_BigJobLock.Now();
		array<ref LF_BigJobCooldownRow> liveLocks = LF_BigJobLock.ExportAll(liveNow);
		Setup();
		int now = LF_BigJobLock.Now();
		int expiry = CLOCK + 7 * LF_ReserveRota.SECONDS_PER_DAY;
		LF_ReserveRota.Apply(GANG, expiry);
		LF_ReserveRota.Install();
		string code;
		ctx.True(LF_ReserveJob.TryStart("reserve-restart-holder", GANG, LF_ReserveJob.MinCrew(), LF_ReserveJob.MinPoliceWeight(), now, code), "the run starts: " + code);
		ctx.True(LF_ReserveJob.Advance(LF_EReserveEvent.AT_DOOR, now), "the crew reaches the door (BREACH)");

		// A box of this run, a plain item and a box an earlier run took, in a carried snapshot.
		LF_StorageSnapshotRecord cargo = LF_StorageSnapshotRecord.Create(CAR_KEY, LF_StorageSnapshot.SLOT_CARRIED);
		cargo.m_aItems.Insert(BoxRecord(DAY));
		cargo.m_aItems.Insert(LF_StorageItemRecord.Create(LF_Contraband.ITEM, 1, -1, 0, -1));
		cargo.m_aItems.Insert(BoxRecord(EARLIER_DAY));
		LF_StorageSnapshot.Set(cargo);

		// A box of this run in an owned car's hidden compartment, beside a plain item.
		LF_StorageSnapshotRecord compartment = LF_StorageSnapshotRecord.Create(COMPARTMENT_CAR, LF_VehicleCache.SLOT_COMPARTMENT);
		compartment.m_aItems.Insert(LF_StorageItemRecord.Create(LF_Contraband.ITEM, 1, -1, 0, -1));
		compartment.m_aItems.Insert(BoxRecord(DAY));
		LF_VehicleCache.SetGoodsForTests(compartment);

		// Boxes the engine world save keeps: one moved during this run (in a stolen map car, on the
		// ground), one an earlier run took.
		float y = GetGame().GetWorld().GetSurfaceY(SPOT[0], SPOT[2]);
		IEntity looseCut = LF_Utils.SpawnEntityPrefab(LF_ReserveSavePayload.CASH_BOX_PREFAB, Vector(SPOT[0], y + 0.3, SPOT[2]));
		IEntity looseEarlier = LF_Utils.SpawnEntityPrefab(LF_ReserveSavePayload.CASH_BOX_PREFAB, Vector(SPOT[0] + 2, y + 0.3, SPOT[2]));
		LF_ReserveCashBoxComponent cutBox = LF_ReserveCashBox.BoxOf(looseCut);
		LF_ReserveCashBoxComponent earlierBox = LF_ReserveCashBox.BoxOf(looseEarlier);
		ctx.NotNull(cutBox, "the cash box spawns with its component");
		ctx.NotNull(earlierBox, "the earlier cash box spawns with its component");
		if (cutBox)
		{
			// The box lay at its vault spot; it is taken from there during the run.
			cutBox.SetHome(looseCut.GetOrigin());
			cutBox.StampRun();
			ctx.Equal(DAY, cutBox.GetRunDay(), "a box moved during the run is tied to it");
		}

		if (earlierBox)
		{
			earlierBox.RestoreRunDay(EARLIER_DAY);
			earlierBox.StampRun();
			ctx.Equal(EARLIER_DAY, earlierBox.GetRunDay(), "a box an earlier run took keeps that run");
		}

		if (looseCut)
			m_LooseCut = looseCut.GetID();

		if (looseEarlier)
			m_LooseEarlier = looseEarlier.GetID();

		JsonSaveContext saveContext = new JsonSaveContext(false);
		ctx.True(LF_PersistenceComponentSerializer.SerializeStore(persistence, saveContext) == ESerializeResult.OK, "the store serializes mid-run");
		string saved = saveContext.SaveToString();
		ctx.True(saved.Contains(LF_SaveSections.OBJECT_PREFIX + LF_ReserveSavePayload.NAME), "the save carries the reserve section");

		// Restart: the reserve, the rota and the lock start from the boot state; the carried payload
		// (which holds the car's cargo) and the bigjob section come back first, as on a real load. The
		// compartment's rows carry no run (as LF_VehicleCacheItemRow.ToItem builds them).
		foreach (LF_StorageItemRecord loaded : compartment.m_aItems)
		{
			loaded.m_iReserveRun = 0;
		}

		Forget();
		LF_BigJobLock.SetClockForTests(CLOCK);
		JsonLoadContext loadContext = new JsonLoadContext(false);
		ctx.True(loadContext.LoadFromString(saved), "the save parses");
		LF_PersistenceComponentSerializer.ReadPersistencePayload(persistence, loadContext, "carried");
		ReadSection(loadContext, LF_BigJobLockSavePayload.NAME, ctx);
		// RedProof(): the reserve section read is skipped, as before RV-12 (`--red`).
		if (!RedProof())
			ReadSection(loadContext, LF_ReserveSavePayload.NAME, ctx);

		Check(ctx, expiry, "restart");

		// Loading the section twice ends the same.
		JsonLoadContext again = new JsonLoadContext(false);
		again.LoadFromString(saved);
		LF_PersistenceComponentSerializer.ReadPersistencePayload(persistence, again, "carried");
		ReadSection(again, LF_ReserveSavePayload.NAME, ctx);
		Check(ctx, expiry, "twice");

		// A box the engine world save loads after the section goes back when it takes its run.
		IEntity late = LF_Utils.SpawnEntityPrefab(LF_ReserveSavePayload.CASH_BOX_PREFAB, Vector(SPOT[0] + 4, y + 0.3, SPOT[2]));
		LF_ReserveCashBoxComponent lateBox = LF_ReserveCashBox.BoxOf(late);
		if (lateBox)
			lateBox.RestoreRunDay(DAY);

		ctx.True(LF_ReserveCashBox.VanishIfCut(late), "a cut-run box the world save loads late goes back too");
		if (late && !late.IsDeleted())
			SCR_EntityHelper.DeleteEntityAndChildren(late);

		ctx.False(LF_ReserveCashBox.VanishIfCut(GetGame().GetWorld().FindEntityByID(m_LooseEarlier)), "an earlier run's box is not taken back");

		// An earlier load step shortened a list (a job refund): every box there takes the latest listed
		// run, so the cut run's box cannot slip through.
		LF_StorageSnapshotRecord shifted = LF_StorageSnapshotRecord.Create(LEGACY_KEY, LF_StorageSnapshot.SLOT_CARRIED);
		shifted.m_aItems.Insert(BoxRecord(0));
		LF_StorageSnapshot.Set(shifted);
		array<ref LF_ReserveBoxRunRow> shiftedRows = {};
		LF_ReserveBoxRunRow shiftedRow = new LF_ReserveBoxRunRow();
		shiftedRow.m_sOwnerKey = LEGACY_KEY;
		shiftedRow.m_sSlot = LF_StorageSnapshot.SLOT_CARRIED;
		shiftedRow.m_iItemCount = 2;
		shiftedRow.m_aIndexes.Insert(1);
		shiftedRow.m_aRunDays.Insert(DAY);
		shiftedRows.Insert(shiftedRow);
		LF_ReserveSavePayload.ApplyBoxRuns(shiftedRows);
		LF_StorageSnapshotRecord shiftedAfter = LF_StorageSnapshot.Get(LEGACY_KEY, LF_StorageSnapshot.SLOT_CARRIED);
		ctx.True(shiftedAfter && shiftedAfter.m_aItems.Count() == 1 && shiftedAfter.m_aItems[0].m_iReserveRun == DAY, "a box in a changed list takes the cut run (fail closed)");
		LF_StorageSnapshot.Clear(LEGACY_KEY, LF_StorageSnapshot.SLOT_CARRIED);

		// A version 1 save recorded no runs: every stored box goes, as before.
		LF_StorageSnapshotRecord legacy = LF_StorageSnapshotRecord.Create(LEGACY_KEY, LF_StorageSnapshot.SLOT_CARRIED);
		legacy.m_aItems.Insert(BoxRecord(EARLIER_DAY));
		LF_StorageSnapshot.Set(legacy);
		LF_ReserveSavePayload.StripCashBoxes(DAY, false);
		LF_StorageSnapshotRecord legacyAfter = LF_StorageSnapshot.Get(LEGACY_KEY, LF_StorageSnapshot.SLOT_CARRIED);
		ctx.True(legacyAfter && legacyAfter.m_aItems.IsEmpty(), "a version 1 save strips every stored box");
		LF_StorageSnapshot.Clear(LEGACY_KEY, LF_StorageSnapshot.SLOT_CARRIED);

		// A save from before the section: no papers, the day free.
		JsonSaveContext oldContext = new JsonSaveContext(false);
		array<string> omit = {LF_ReserveSavePayload.NAME};
		LF_PersistenceComponentSerializer.SerializeStoreOmitting(persistence, oldContext, omit);
		ctx.False(oldContext.SaveToString().Contains(LF_SaveSections.OBJECT_PREFIX + LF_ReserveSavePayload.NAME), "the older save has no reserve section");
		Forget();
		LF_ReserveSavePayload absent = new LF_ReserveSavePayload();
		absent.OnAbsent();
		ctx.Equal(0, LF_ReserveRota.ExpiresAt(GANG), "an older save holds no rota papers");
		ctx.Equal(0, LF_ReserveJob.LastRunDay(), "an older save leaves the day free");

		LF_StorageSnapshot.Clear(CAR_KEY, LF_StorageSnapshot.SLOT_CARRIED);
		LF_VehicleCache.Forget(COMPARTMENT_CAR, "test done");
		IEntity leftCut = GetGame().GetWorld().FindEntityByID(m_LooseCut);
		if (leftCut && !leftCut.IsDeleted())
			SCR_EntityHelper.DeleteEntityAndChildren(leftCut);

		IEntity leftEarlier = GetGame().GetWorld().FindEntityByID(m_LooseEarlier);
		if (leftEarlier)
			SCR_EntityHelper.DeleteEntityAndChildren(leftEarlier);

		Restore();
		LF_BigJobLock.ApplyAll(liveLocks, liveNow);
	}

	//------------------------------------------------------------------------------------------------
	protected void Check(LF_TestContext ctx, int expiry, string label)
	{
		int now = LF_BigJobLock.Now();
		ctx.Equal(expiry, LF_ReserveRota.ExpiresAt(GANG), label + ": the rota papers keep their expiry");
		ctx.Equal(DAY, LF_ReserveJob.LastRunDay(), label + ": the day stays used");
		string refusal = LF_ReserveJob.Refuse(GANG, LF_ReserveJob.MinCrew(), LF_ReserveJob.MinPoliceWeight(), now);
		ctx.True(refusal == LF_ReserveJob.REFUSE_DAY, label + ": a second run today is refused for the day, got '" + refusal + "'");
		ctx.True(LF_ReserveJob.Phase(now) == LF_EReservePhase.NONE, label + ": no run survives the restart");
		ctx.True(LF_BigJobLock.RunningJob(now).IsEmpty(), label + ": the big-job lock is free");
		ctx.True(LF_ReserveSavePayload.RestartFailedGang() == GANG, label + ": the cut run is recorded as failed");
		LF_StorageSnapshotRecord cargo = LF_StorageSnapshot.Get(CAR_KEY, LF_StorageSnapshot.SLOT_CARRIED);
		ctx.NotNull(cargo, label + ": the carrier's snapshot is back");
		if (!cargo)
			return;

		ctx.Equal(2, cargo.m_aItems.Count(), label + ": the plain item and the earlier run's box stay in the snapshot");
		if (cargo.m_aItems.Count() == 2)
		{
			ctx.False(LF_ReserveSavePayload.IsCashBoxPrefab(cargo.m_aItems[0].m_sPrefab), label + ": the cash box of the cut run went back to the vault");
			ctx.True(LF_ReserveSavePayload.IsCashBoxPrefab(cargo.m_aItems[1].m_sPrefab), label + ": the earlier run's box stays");
			ctx.Equal(EARLIER_DAY, cargo.m_aItems[1].m_iReserveRun, label + ": the earlier box keeps its run through the save");
		}

		LF_StorageSnapshotRecord compartment = LF_VehicleCache.GetGoods(COMPARTMENT_CAR);
		ctx.True(compartment && compartment.m_aItems.Count() == 1, label + ": the cut run's box is gone from the hidden compartment");
		if (compartment && compartment.m_aItems.Count() == 1)
			ctx.False(LF_ReserveSavePayload.IsCashBoxPrefab(compartment.m_aItems[0].m_sPrefab), label + ": the compartment keeps its plain item");

		IEntity cutLeft = GetGame().GetWorld().FindEntityByID(m_LooseCut);
		ctx.True(!cutLeft || cutLeft.IsDeleted(), label + ": the cut run's box the world save kept goes back");
		IEntity earlierLeft = GetGame().GetWorld().FindEntityByID(m_LooseEarlier);
		ctx.True(earlierLeft && !earlierLeft.IsDeleted(), label + ": the earlier run's box in the world stays");
	}

	//------------------------------------------------------------------------------------------------
	protected static LF_StorageItemRecord BoxRecord(int runDay)
	{
		LF_StorageItemRecord box = LF_StorageItemRecord.Create(LF_ReserveSavePayload.CASH_BOX_PREFAB, 1, -1, 0, -1);
		box.m_iReserveRun = runDay;
		return box;
	}

	//------------------------------------------------------------------------------------------------
	protected static void Setup()
	{
		Forget();
		LF_BigJobLock.SetClockForTests(CLOCK);
		LF_ReserveRota.SetClockForTests(CLOCK);
		LF_ReserveJob.SetDayForTests(DAY);
		LF_ReserveJob.SetAuthorityForTests(1);
	}

	//------------------------------------------------------------------------------------------------
	//! The session forgets the reserve: what a boot starts from. The test hooks stay set.
	protected static void Forget()
	{
		LF_ReserveJob.ResetStatics();
		LF_ReserveRota.ResetStatics();
		LF_BigJobLock.ResetStatics();
		LF_ReserveSavePayload.ResetStatics();
		LF_BigJobLock.SetClockForTests(CLOCK);
		LF_ReserveRota.SetClockForTests(CLOCK);
		LF_ReserveJob.SetDayForTests(DAY);
		LF_ReserveJob.SetAuthorityForTests(1);
		LF_ReserveRota.Install();
	}

	//------------------------------------------------------------------------------------------------
	//! Leaves the reserve as a boot would, with no test hooks.
	protected static void Restore()
	{
		LF_ReserveJob.ResetStatics();
		LF_ReserveRota.ResetStatics();
		LF_BigJobLock.ResetStatics();
		LF_ReserveSavePayload.ResetStatics();
	}

	//------------------------------------------------------------------------------------------------
	protected static void ReadSection(notnull JsonLoadContext context, string name, LF_TestContext ctx)
	{
		LF_SavePayload section = LF_SaveSections.Get(name);
		if (!section)
			return;

		ctx.True(context.StartObject(LF_SaveSections.OBJECT_PREFIX + name), "the " + name + " section opens");
		int savedVersion;
		context.ReadValue(LF_SaveSections.VERSION_KEY, savedVersion);
		ctx.True(section.ReadSection(context, savedVersion), "the " + name + " section reads");
		context.EndObject();
	}
}

// red-proof: observed 2026-12-01 `tools\cli test --no-build --red LF_Test_ReserveRestart`: RED PROOF OK with the reserve section read skipped ("restart: the cut run is recorded as failed", "restart: only the plain item stays in the snapshot (expected 1, got 2)", "restart: the cash box went back to the vault"). Green with `--only`.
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
		ctx.True(LF_ReserveJob.TryStart("reserve-restart-holder", GANG, LF_ReserveJob.MIN_CREW, LF_ReserveJob.MIN_POLICE_WEIGHT, now, code), "the run starts: " + code);
		ctx.True(LF_ReserveJob.Advance(LF_EReserveEvent.AT_DOOR, now), "the crew reaches the door (BREACH)");

		LF_StorageSnapshotRecord cargo = LF_StorageSnapshotRecord.Create(CAR_KEY, LF_StorageSnapshot.SLOT_CARRIED);
		cargo.m_aItems.Insert(LF_StorageItemRecord.Create(LF_ReserveSavePayload.CASH_BOX_PREFAB, 1, -1, 0, -1));
		cargo.m_aItems.Insert(LF_StorageItemRecord.Create(LF_Contraband.ITEM, 1, -1, 0, -1));
		LF_StorageSnapshot.Set(cargo);

		JsonSaveContext saveContext = new JsonSaveContext(false);
		ctx.True(LF_PersistenceComponentSerializer.SerializeStore(persistence, saveContext) == ESerializeResult.OK, "the store serializes mid-run");
		string saved = saveContext.SaveToString();
		ctx.True(saved.Contains(LF_SaveSections.OBJECT_PREFIX + LF_ReserveSavePayload.NAME), "the save carries the reserve section");

		// Restart: the reserve, the rota and the lock start from the boot state; the carried payload
		// (which holds the car's cargo) and the bigjob section come back first, as on a real load.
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
		ReadSection(again, LF_ReserveSavePayload.NAME, ctx);
		Check(ctx, expiry, "twice");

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
		Restore();
		LF_BigJobLock.ApplyAll(liveLocks, liveNow);
	}

	//------------------------------------------------------------------------------------------------
	protected void Check(LF_TestContext ctx, int expiry, string label)
	{
		int now = LF_BigJobLock.Now();
		ctx.Equal(expiry, LF_ReserveRota.ExpiresAt(GANG), label + ": the rota papers keep their expiry");
		ctx.Equal(DAY, LF_ReserveJob.LastRunDay(), label + ": the day stays used");
		string refusal = LF_ReserveJob.Refuse(GANG, LF_ReserveJob.MIN_CREW, LF_ReserveJob.MIN_POLICE_WEIGHT, now);
		ctx.True(refusal == LF_ReserveJob.REFUSE_DAY, label + ": a second run today is refused for the day, got '" + refusal + "'");
		ctx.True(LF_ReserveJob.Phase(now) == LF_EReservePhase.NONE, label + ": no run survives the restart");
		ctx.True(LF_BigJobLock.RunningJob(now).IsEmpty(), label + ": the big-job lock is free");
		ctx.True(LF_ReserveSavePayload.RestartFailedGang() == GANG, label + ": the cut run is recorded as failed");
		LF_StorageSnapshotRecord cargo = LF_StorageSnapshot.Get(CAR_KEY, LF_StorageSnapshot.SLOT_CARRIED);
		ctx.NotNull(cargo, label + ": the carrier's snapshot is back");
		if (!cargo)
			return;

		ctx.Equal(1, cargo.m_aItems.Count(), label + ": only the plain item stays in the snapshot");
		if (cargo.m_aItems.Count() > 0)
			ctx.False(LF_ReserveSavePayload.IsCashBoxPrefab(cargo.m_aItems[0].m_sPrefab), label + ": the cash box went back to the vault");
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
		LF_ReserveRota.Install();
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

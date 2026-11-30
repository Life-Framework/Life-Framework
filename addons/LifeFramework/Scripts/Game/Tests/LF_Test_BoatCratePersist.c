// red-proof: observed 2026-11-30 `tools\cli test --red LF_Test_BoatCratePersist`: RED-OK persist/boat-crate, "relog: exactly one restored crate is a boat crate (expected 1, got 0)" and "restart: exactly one restored crate is a boat crate (expected 1, got 0)" with the mark dropped and the section read skipped; and with SetBoatCrate's unmark branch disabled, "copy: a plain record claiming the live crate takes its mark off" failed (interrogate finding, 2026-11-30). Green with `--only`.
//! persist/boat-crate (#5581): a boat crate (LF_BoatContact) carried by a hauler keeps its mark when it comes
//! back as a new entity. Relog: the carried snapshot in memory is applied onto a fresh body and the restored
//! crate is a boat crate again. Restart: the store is saved, the snapshots forgotten, the "carried" payload and
//! the "boatcrate" section read back, and the crate restored onto a fresh body is a boat crate; loading twice
//! ends the same; a stale row is skipped; a save from before the section loads the crate plain. The real
//! restart check is LF_Test_AaBoatCrateRestart. The test deletes what it spawns.
[LF_TestInfo(LF_TestTier.PERSISTENCE)]
class LF_Test_BoatCratePersist : LF_Test
{
	static const string CHARACTER_ID = "boat-crate-persist";

	override string GetName()
	{
		return "persist/boat-crate";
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
		return; // the restart check is LF_Test_AaBoatCrateRestart
#endif

		ctx.NotNull(LF_SaveSections.Get(LF_BoatCrateSavePayload.NAME), "boatcrate is a registered save section");
		ctx.Equal(0, LF_PersistenceComponentSerializer.PayloadSinceVersion(LF_BoatCrateSavePayload.NAME), "boatcrate is not a legacy positional payload");

		array<ref LF_StorageSnapshotRecord> before = LF_StorageSnapshot.ExportAll();
		LF_BoatContact.ResetStatics();
		IEntity source = LF_TestCharacterFixture.Spawn(ctx);
		if (!source)
			return;

		// The hauler carries one boat crate and one plain crate.
		IEntity boatCrate = LF_Utils.SpawnEntityPrefab(LF_Contraband.ITEM, source.GetOrigin() + "2 0.5 0");
		IEntity plainCrate = LF_Utils.SpawnEntityPrefab(LF_Contraband.ITEM, source.GetOrigin() + "2 0.5 1");
		InventoryStorageManagerComponent manager = LF_InventoryUtils.GetResponsibleStorageManager(source);
		ctx.True(boatCrate && manager && manager.TryInsertItem(boatCrate), "the hauler lifts the boat crate");
		ctx.True(plainCrate && manager && manager.TryInsertItem(plainCrate), "the hauler lifts a plain crate");
		LF_BoatContact.MarkBoatCrate(boatCrate);
		ctx.True(LF_BoatContact.CarriedBoatCrate(source) == boatCrate, "the hauler carries the marked boat crate");
		ctx.True(LF_StorageSnapshot.CaptureCarried(CHARACTER_ID, source), "the hauler is captured");
		LF_InventoryUtils.RemoveAmount(source, LF_Contraband.ITEM, LF_Contraband.CountCarried(source));
		LF_TestCharacterFixture.Delete(source);
		if (boatCrate && !boatCrate.GetParent())
			SCR_EntityHelper.DeleteEntityAndChildren(boatCrate);
		if (plainCrate && !plainCrate.GetParent())
			SCR_EntityHelper.DeleteEntityAndChildren(plainCrate);

		LF_StorageSnapshotRecord captured = LF_StorageSnapshot.Get(CHARACTER_ID, LF_StorageSnapshot.SLOT_CARRIED);
		ctx.NotNull(captured, "the carried snapshot is stored");
		if (!captured)
		{
			Finish(before);
			return;
		}

		ctx.Equal(1, CountMarked(captured), "the snapshot marks exactly one crate");

		// Relog: the snapshot in memory goes back onto a new body as new entities.
		// RedProof(): the mark is dropped from the snapshot, as before #5581 (`--red`).
		if (RedProof())
			ClearMarks(captured);

		ctx.True(CheckRestore(ctx, captured, "relog"), "relog: the restored hauler carries a boat crate");
		CheckNoCopy(ctx);

		JsonSaveContext saveContext = new JsonSaveContext(false);
		ctx.True(LF_PersistenceComponentSerializer.SerializeStore(persistence, saveContext) == ESerializeResult.OK, "the store serializes");
		string saved = saveContext.SaveToString();
		ctx.True(saved.Contains(LF_SaveSections.OBJECT_PREFIX + LF_BoatCrateSavePayload.NAME), "the save carries the boatcrate section");

		// Restart: the session forgets the snapshots and the live marks; the carried payload brings the
		// snapshot back without the mark, the section puts it back.
		LF_StorageSnapshot.ApplyAll(before);
		LF_BoatContact.ResetStatics();
		JsonLoadContext loadContext = new JsonLoadContext(false);
		ctx.True(loadContext.LoadFromString(saved), "the save parses");
		LF_PersistenceComponentSerializer.ReadPersistencePayload(persistence, loadContext, "carried");
		// RedProof(): the section read is skipped, so the crate comes back plain (`--red`).
		if (!RedProof())
			ReadSection(loadContext, ctx);

		LF_StorageSnapshotRecord loaded = LF_StorageSnapshot.Get(CHARACTER_ID, LF_StorageSnapshot.SLOT_CARRIED);
		ctx.NotNull(loaded, "the snapshot is back after the restart");
		if (loaded)
		{
			ctx.Equal(1, CountMarked(loaded), "the restart keeps exactly one boat crate in the snapshot");
			ctx.True(CheckRestore(ctx, loaded, "restart"), "restart: the restored hauler carries a boat crate");

			// Loading the section twice ends the same.
			JsonLoadContext again = new JsonLoadContext(false);
			again.LoadFromString(saved);
			ReadSection(again, ctx);
			ctx.Equal(1, CountMarked(loaded), "loading twice keeps one boat crate");
		}

		// A row for a snapshot whose item list changed is skipped.
		array<ref LF_StorageBoatCrateRecord> stale = {};
		LF_StorageBoatCrateRecord row = new LF_StorageBoatCrateRecord();
		row.m_sOwnerKey = CHARACTER_ID;
		row.m_sSlot = LF_StorageSnapshot.SLOT_CARRIED;
		row.m_iItemCount = 999;
		row.m_aBoatCrates = {0};
		stale.Insert(row);
		ctx.Equal(0, LF_BoatCrateSavePayload.ApplyRows(stale), "a stale row matches nothing");

		// A save from before the section: the crate loads plain.
		JsonSaveContext oldContext = new JsonSaveContext(false);
		array<string> omit = {LF_BoatCrateSavePayload.NAME};
		LF_PersistenceComponentSerializer.SerializeStoreOmitting(persistence, oldContext, omit);
		string oldSave = oldContext.SaveToString();
		ctx.False(oldSave.Contains(LF_SaveSections.OBJECT_PREFIX + LF_BoatCrateSavePayload.NAME), "the older save has no boatcrate section");
		LF_StorageSnapshot.ApplyAll(before);
		JsonLoadContext oldLoad = new JsonLoadContext(false);
		oldLoad.LoadFromString(oldSave);
		LF_PersistenceComponentSerializer.ReadPersistencePayload(persistence, oldLoad, "carried");
		LF_BoatCrateSavePayload absent = new LF_BoatCrateSavePayload();
		absent.OnAbsent();
		LF_StorageSnapshotRecord old = LF_StorageSnapshot.Get(CHARACTER_ID, LF_StorageSnapshot.SLOT_CARRIED);
		if (old)
			ctx.Equal(0, CountMarked(old), "an older save names no boat crate");

		Finish(before);
	}

	//------------------------------------------------------------------------------------------------
	//! Applies the snapshot onto a fresh body: one boat crate and one plain crate come back.
	protected bool CheckRestore(LF_TestContext ctx, LF_StorageSnapshotRecord record, string label)
	{
		IEntity body = LF_TestCharacterFixture.Spawn(ctx);
		if (!body)
			return false;

		LF_StorageSnapshot.Apply(body, record);
		ctx.Equal(2, LF_Contraband.CountCarried(body), label + ": both crates come back");
		// Read before the cleanup below deletes the crate (a deleted entity reads null).
		bool found = LF_BoatContact.CarriedBoatCrate(body) != null;
		int marked;
		InventoryStorageManagerComponent manager = LF_InventoryUtils.GetResponsibleStorageManager(body);
		if (manager)
		{
			foreach (IEntity carried : LF_InventoryUtils.FindItemsByPrefab(manager, LF_Contraband.ITEM))
			{
				if (LF_BoatContact.IsBoatCrate(carried))
					marked++;
			}
		}

		ctx.Equal(1, marked, label + ": exactly one restored crate is a boat crate");
		LF_InventoryUtils.RemoveAmount(body, LF_Contraband.ITEM, LF_Contraband.CountCarried(body));
		LF_TestCharacterFixture.Delete(body);
		return found;
	}

	//------------------------------------------------------------------------------------------------
	//! A snapshot that lists a plain crate, applied onto a body whose live crate is marked (the duty
	//! locker's kit swap), takes the mark off: the record decides, so no mark is copied onto a second crate.
	protected void CheckNoCopy(LF_TestContext ctx)
	{
		IEntity body = LF_TestCharacterFixture.Spawn(ctx);
		if (!body)
			return;

		IEntity crate = LF_Utils.SpawnEntityPrefab(LF_Contraband.ITEM, body.GetOrigin() + "2 0.5 0");
		InventoryStorageManagerComponent manager = LF_InventoryUtils.GetResponsibleStorageManager(body);
		ctx.True(crate && manager && manager.TryInsertItem(crate), "copy: the body lifts a crate");
		LF_StorageSnapshotRecord plain = LF_StorageSnapshot.Capture("boat-crate-persist-plain", "probe", body);
		LF_BoatContact.MarkBoatCrate(crate);
		ctx.True(LF_BoatContact.IsBoatCrate(crate), "copy: the live crate is marked");
		if (plain)
			LF_StorageSnapshot.Apply(body, plain);

		ctx.False(LF_BoatContact.IsBoatCrate(crate), "copy: a plain record claiming the live crate takes its mark off");
		LF_InventoryUtils.RemoveAmount(body, LF_Contraband.ITEM, LF_Contraband.CountCarried(body));
		if (crate && !crate.GetParent())
			SCR_EntityHelper.DeleteEntityAndChildren(crate);
		LF_TestCharacterFixture.Delete(body);
	}

	//------------------------------------------------------------------------------------------------
	protected static int CountMarked(LF_StorageSnapshotRecord record)
	{
		int marked;
		foreach (LF_StorageItemRecord item : record.m_aItems)
		{
			if (item && item.m_bBoatCrate)
				marked++;
		}

		return marked;
	}

	//------------------------------------------------------------------------------------------------
	protected static void ClearMarks(LF_StorageSnapshotRecord record)
	{
		foreach (LF_StorageItemRecord item : record.m_aItems)
		{
			if (item)
				item.m_bBoatCrate = false;
		}
	}

	//------------------------------------------------------------------------------------------------
	protected static void Finish(array<ref LF_StorageSnapshotRecord> before)
	{
		LF_StorageSnapshot.ApplyAll(before);
		LF_BoatContact.ResetStatics();
	}

	//------------------------------------------------------------------------------------------------
	protected static void ReadSection(notnull JsonLoadContext context, LF_TestContext ctx)
	{
		LF_SavePayload section = LF_SaveSections.Get(LF_BoatCrateSavePayload.NAME);
		if (!section)
			return;

		ctx.True(context.StartObject(LF_SaveSections.OBJECT_PREFIX + LF_BoatCrateSavePayload.NAME), "the boatcrate section opens");
		int savedVersion;
		context.ReadValue(LF_SaveSections.VERSION_KEY, savedVersion);
		ctx.Equal(section.Version(), savedVersion, "the section carries its own version");
		ctx.True(section.ReadSection(context, savedVersion), "the boatcrate section reads");
		context.EndObject();
	}
}

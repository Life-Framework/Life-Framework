// red-proof: 2026-11-30 `tools\cli test --no-build --red LF_Test_HouseLockChangeRestart` printed RED PROOF OK: with "Change the locks" skipped, `the loaded section holds lock 1 (expected 1, got 0)` and `after the load the old plain key is still refused` fail. Restart: `tools\cli wt e2e house-keys-followups` passed both boots with this test in leg 1, whose pass 2 must print the restart line (tools/test/e2e-shutdown.mjs RESTART_PROOFS).
//! houses/lock-change-restart (#5316 follow-up): a lock change survives a restart. In session: the owner changes
//! the locks, the "housekeys" section is written, the book is emptied, and reading the section back refuses the
//! old plain key and opens the fresh one. Across a restart (`tools\cli wt e2e`): the save boot changes the locks on
//! a marker house and removes it; the reload boot finds the new lock from the real save, still refuses the old key,
//! and a marker that binds the same identifier replicates the new lock.
[LF_TestInfo(LF_TestTier.PERSISTENCE)]
class LF_Test_HouseLockChangeRestart : LF_Test
{
	protected static const ResourceName MARKER = "{4D1B7E92A6C03F58}Prefabs/Systems/Houses/LF_HouseMarker.et";
	protected static const string HOUSE = "lock-change-restart-house";
	protected static const string OWNER = "lock-change-restart-owner";
	protected static const string E2E_HOUSE = "houses-e2e-rekeyed-house";
	protected static const string E2E_OWNER = "houses-e2e-rekeyed-owner";

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "houses/lock-change-restart";
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
#ifdef LF_E2E_LOAD_BOOT
		VerifyRestart(ctx);
		return;
#endif

		RunInSession(ctx);
#ifdef LF_E2E_HOST_STOP
		SeedRestart(ctx);
#endif
	}

	//------------------------------------------------------------------------------------------------
	//! Spawns a marker house bound to `houseId`, owned by a fresh character, and has that owner change the locks.
	//! \return The new lock generation, -1 when the setup failed.
	protected int Rekey(LF_TestContext ctx, string houseId, string ownerUid)
	{
		IEntity owner = LF_TestCharacterFixture.Spawn(ctx);
		IEntity marker;
		if (owner)
			marker = LF_Utils.SpawnEntityPrefab(MARKER, owner.GetOrigin() + "4 0 4");

		LF_HouseManagerComponent house;
		if (marker)
			house = LF_Component<LF_HouseManagerComponent>.Find(marker);

		ctx.True(owner && house, "an owner and a marker house spawn");
		int generation = -1;
		if (owner && house && house.BindIdentifier(houseId))
		{
			LF_Houses.BindCharacter(owner, ownerUid);
			house.SetOwner(ownerUid);
			if (!RedProof())
				ctx.EqualStr("", LF_HouseSpareKeys.ChangeLocks(house, owner), "the owner changes the locks");

			generation = LF_HouseSpareKeys.GenerationOf(houseId);
		}

		SCR_InventoryStorageManagerComponent inventory;
		if (owner)
			inventory = LF_Component<SCR_InventoryStorageManagerComponent>.Find(owner);

		if (inventory)
		{
			array<IEntity> items = {};
			inventory.GetItems(items);
			foreach (IEntity item : items)
			{
				if (LF_Component<LF_KeyComponent>.Find(item))
					SCR_EntityHelper.DeleteEntityAndChildren(item);
			}
		}

		LF_TestCharacterFixture.Delete(owner);
		LF_TestCharacterFixture.Delete(marker);
		return generation;
	}

	//------------------------------------------------------------------------------------------------
	protected void RunInSession(LF_TestContext ctx)
	{
		LF_HouseSpareKeyTestRows.Forget(HOUSE);
		int generation = Rekey(ctx, HOUSE, OWNER);
		ctx.Equal(1, generation, "the lock change moved the house to lock 1");
		ctx.False(LF_LockComponent.KeyOpens(HOUSE, HOUSE), "the old plain key is refused before the save");

		LF_HouseSpareKeySavePayload section = new LF_HouseSpareKeySavePayload();
		JsonSaveContext saveContext = new JsonSaveContext(false);
		section.WriteSection(saveContext);
		string saved = saveContext.SaveToString();

		LF_HouseSpareKeyTestRows.Forget(HOUSE);
		ctx.True(LF_LockComponent.KeyOpens(HOUSE, HOUSE), "with the row gone the old key matches again (what the save must prevent)");

		JsonLoadContext loadContext = new JsonLoadContext(false);
		ctx.True(loadContext.LoadFromString(saved), "the section parses");
		ctx.True(section.ReadSection(loadContext, section.Version()), "the section reads back");
		ctx.Equal(1, LF_HouseSpareKeys.GenerationOf(HOUSE), "the loaded section holds lock 1");
		ctx.False(LF_LockComponent.KeyOpens(HOUSE, HOUSE), "after the load the old plain key is still refused");
		ctx.True(LF_LockComponent.KeyOpens(LF_LockComponent.KeyIdFor(HOUSE, 1), HOUSE), "after the load the fresh key opens");

		LF_HouseSpareKeyTestRows.Forget(HOUSE);
		LF_Test_HouseUnlockPersist.ForgetRow(HOUSE);
	}

	//------------------------------------------------------------------------------------------------
	//! The save boot: a re-keyed marker house, then gone from the world. Its row waits for the shutdown save.
	protected void SeedRestart(LF_TestContext ctx)
	{
		LF_HouseSpareKeyTestRows.Forget(E2E_HOUSE);
		int generation = Rekey(ctx, E2E_HOUSE, E2E_OWNER);
		ctx.True(generation > 0 && !LF_LockComponent.KeyOpens(E2E_HOUSE, E2E_HOUSE), "the save boot re-keyed the e2e house and refuses its old key");
	}

	//------------------------------------------------------------------------------------------------
	//! The reload boot: the lock came back from the real save; the old key is refused and a marker binding the
	//! identifier replicates the lock.
	protected void VerifyRestart(LF_TestContext ctx)
	{
		if (!LF_E2E.RequiresSection(LF_HouseSpareKeySavePayload.NAME))
			return;

		int generation = LF_HouseSpareKeys.GenerationOf(E2E_HOUSE);
		if (!LF_E2E.RequiresSeed("re-keyed house (#5316)", generation > 0))
			return;

		bool oldRefused = !LF_LockComponent.KeyOpens(E2E_HOUSE, E2E_HOUSE);
		bool freshOpens = LF_LockComponent.KeyOpens(LF_LockComponent.KeyIdFor(E2E_HOUSE, generation), E2E_HOUSE);
		ctx.True(oldRefused, "the old key is still refused after the restart");
		ctx.True(freshOpens, "the key for the new lock opens after the restart");

		IEntity marker = LF_Utils.SpawnEntityPrefab(MARKER, "74 0 84");
		LF_HouseManagerComponent house;
		if (marker)
			house = LF_Component<LF_HouseManagerComponent>.Find(marker);

		bool replicated = false;
		if (house && house.BindIdentifier(E2E_HOUSE))
		{
			replicated = house.LF_GetKeyGeneration() == generation;
			ctx.True(replicated, "the marker house replicates the new lock after the restart");
		}

		if (oldRefused && freshOpens && replicated)
			LF_Debug.Info(LF_Houses.FEATURE, string.Format("e2e restart: %1 still refuses its old key at lock %2", E2E_HOUSE, generation));

		LF_TestCharacterFixture.Delete(marker);
		LF_HouseSpareKeyTestRows.Forget(E2E_HOUSE);
		LF_Test_HouseUnlockPersist.ForgetRow(E2E_HOUSE);
	}
}

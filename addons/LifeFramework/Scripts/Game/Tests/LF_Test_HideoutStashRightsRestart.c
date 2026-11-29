// red-proof: observed 2026-11-29 with `tools\cli test --no-build --red LF_Test_HideoutStashRights,LF_Test_HideoutStashRightsRestart`:
// RedProof() skips the captures, so `RED-OK hideout/stash-rights-restart` with `- e2e the second stash's snapshot
// lists its items`. The reload half is proved by `tools\cli wt e2e slice-5296`. Green on the real step.
//! hideout/stash-rights-restart (#5296, HO-3): two hideout stashes keep their own counts through a real
//! restart (`wt e2e`). The save boot leaves one apple in one hideout's stash and two water bottles in
//! another's; the reload boot (`LF_E2E_LOAD_BOOT`) spawns both stashes again under the same keys and finds
//! each count back in its own stash, nothing swapped. The stashes belong to test-only hideout ids, so no
//! other test's lease release empties them between the seed and the save.
[LF_TestInfo(LF_TestTier.PERSISTENCE)]
class LF_Test_HideoutStashRightsRestart : LF_Test
{
	protected static const int SECOND_WATER = 2;

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "hideout/stash-rights-restart";
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		IEntity annex = LF_TestHideoutStashKit.FindStash();
		ctx.NotNull(annex, "the annex hideout stash is placed (the spawn anchor)");
		if (!annex)
			return;

#ifdef LF_E2E_LOAD_BOOT
		Verify(ctx, annex);
#else
		Seed(ctx, annex);
#endif
	}

	//------------------------------------------------------------------------------------------------
	//! Save boot: both stashes stand through the shutdown save, each holding its own items.
	protected void Seed(LF_TestContext ctx, IEntity annex)
	{
		IEntity first = LF_TestHideoutStashRightsKit.Spawn(ctx, annex, LF_TestHideoutStashRightsKit.THIRD_HIDEOUT, -3);
		IEntity second = LF_TestHideoutStashRightsKit.SpawnSecond(ctx, annex);
		if (!first || !second)
			return;

		LF_TestDebrisProbe.Keep(first);
		LF_TestDebrisProbe.Keep(second);
		LF_TestHideoutStashKit.Empty(first);
		LF_TestHideoutStashKit.Empty(second);
		ctx.Equal(1, LF_InventoryUtils.AddAmount(first, LF_TestHideoutStashKit.APPLE_PREFAB, 1), "e2e an apple goes into the first stash");
		ctx.Equal(SECOND_WATER, LF_InventoryUtils.AddAmount(second, LF_TestHideoutStashKit.WATER_PREFAB, SECOND_WATER), "e2e two water bottles go into the second stash");
		CaptureChecked(ctx, first, "hideout:" + LF_TestHideoutStashRightsKit.THIRD_HIDEOUT, "first");
		CaptureChecked(ctx, second, LF_TestHideoutStashRightsKit.SECOND_KEY, "second");
	}

	//------------------------------------------------------------------------------------------------
	protected void CaptureChecked(LF_TestContext ctx, IEntity stash, string key, string label)
	{
		LF_PersistentStorageComponent persistent = LF_Component<LF_PersistentStorageComponent>.Find(stash);
		ctx.NotNull(persistent, "e2e the " + label + " stash has persistent storage");
		if (persistent && !RedProof())
			persistent.Capture();

		LF_StorageSnapshotRecord record = LF_StorageSnapshot.Get(key, LF_PersistentStorageComponent.SLOT_PLACED);
		int held = LF_TestHideoutStashKit.ItemCount(stash);
		ctx.True(held > 0 && record && record.m_aItems.Count() == held, "e2e the " + label + " stash's snapshot lists its items");
	}

	//------------------------------------------------------------------------------------------------
	//! Reload boot: both stashes hold their own items again, nothing swapped.
	protected void Verify(LF_TestContext ctx, IEntity annex)
	{
		if (!LF_E2E.RequiresSeed("second hideout stash", LF_StorageSnapshot.Get(LF_TestHideoutStashRightsKit.SECOND_KEY, LF_PersistentStorageComponent.SLOT_PLACED) != null))
			return;

		IEntity first = LF_TestHideoutStashRightsKit.Spawn(ctx, annex, LF_TestHideoutStashRightsKit.THIRD_HIDEOUT, -3);
		IEntity second = LF_TestHideoutStashRightsKit.SpawnSecond(ctx, annex);
		if (first && second)
		{
			Restore(first);
			Restore(second);
			ctx.Equal(1, LF_TestHideoutStashKit.Count(first, LF_TestHideoutStashKit.APPLE_PREFAB), "e2e the first stash holds its apple after the restart");
			ctx.Equal(0, LF_TestHideoutStashKit.Count(first, LF_TestHideoutStashKit.WATER_PREFAB), "e2e no water bottle came into the first stash");
			ctx.Equal(SECOND_WATER, LF_TestHideoutStashKit.Count(second, LF_TestHideoutStashKit.WATER_PREFAB), "e2e the second stash holds its two water bottles after the restart");
			ctx.Equal(0, LF_TestHideoutStashKit.Count(second, LF_TestHideoutStashKit.APPLE_PREFAB), "e2e no apple came into the second stash");
		}

		LF_TestCharacterFixture.Delete(first);
		LF_TestCharacterFixture.Delete(second);
	}

	//------------------------------------------------------------------------------------------------
	protected void Restore(IEntity stash)
	{
		LF_PersistentStorageComponent persistent = LF_Component<LF_PersistentStorageComponent>.Find(stash);
		if (persistent)
			persistent.Restore();
	}
}

// red-proof: `tools/cli test --no-build --only LF_Test_HideoutStashSizeRestore` on the PR head before the restore exemption (8c53509f4) failed "a restore past the cap brings back every saved item" (40 of 120 back, 80 deleted); with LF_StorageSnapshot.IsApplying it passes. See tmp/review-slice-5298.md.
//! hideouts/stash-size-restore (#5298 review): the stash count cap refuses only new items. A saved stash
//! that holds more than its hideout's perk now allows (the perk taken off the door, a door that marks the
//! site later, a save from before the cap) comes back whole on restore; the next new item is refused.
//! A refused restore insert is deleted and the next capture saves the cut, so a cap on restore loses items.
[LF_TestInfo(LF_TestTier.WORLD)]
class LF_Test_HideoutStashSizeRestore : LF_Test
{
	//! A vanilla item that never stacks, so each one counts.
	protected static const ResourceName ITEM = "{9C05543A503DB80E}Prefabs/Weapons/Magazines/Magazine_9x19_M9_15rnd_Ball.et";

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "hideouts/stash-size-restore";
	}

	//------------------------------------------------------------------------------------------------
	protected IEntity Anchor(vector at)
	{
		EntitySpawnParams params = new EntitySpawnParams();
		params.TransformMode = ETransformMode.WORLD;
		params.Transform[3] = at;
		return GetGame().SpawnEntity(GenericEntity, GetGame().GetWorld(), params);
	}

	//------------------------------------------------------------------------------------------------
	protected void SetPerk(IEntity anchor, LF_EHideoutPerk perk)
	{
		LF_Places.Unregister(LF_Hideout.PLACE_KIND_BASE_DOOR, LF_TestAnnex.HIDEOUT_ID);
		LF_Hideout.MarkBaseDoor(LF_TestAnnex.HIDEOUT_ID, anchor, perk);
	}

	//------------------------------------------------------------------------------------------------
	protected int Fill(IEntity stash, int count)
	{
		int taken;
		for (int i = 0; i < count; i++)
			taken += LF_InventoryUtils.AddAmount(stash, ITEM, 1);

		return taken;
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		IEntity stash = LF_TestHideoutStashKit.FindStash();
		ctx.NotNull(stash, "Annex_Hideout_Stash is placed");
		if (!stash)
			return;

		LF_TestLegacySnapshot kept = LF_TestLegacySnapshot.Take();
		IEntity annexDoor = LF_Places.Find(LF_Hideout.PLACE_KIND_BASE_DOOR, LF_TestAnnex.HIDEOUT_ID);
		LF_EHideoutPerk annexPerk = LF_Hideout.PerkOf(LF_TestAnnex.HIDEOUT_ID);
		bool hadPrimary = LF_Places.Find(LF_Hideout.PLACE_KIND_ORG_HIDEOUT, LF_Hideout.PLACE_ID_ORG_HIDEOUT) != null;
		LF_StorageSnapshotRecord before = LF_StorageSnapshot.Capture("stash-size-restore-test", "before", stash);
		IEntity anchor = Anchor("3300 0 3210");
		ctx.NotNull(anchor, "the test door spawns");
		if (anchor)
			RunRestore(ctx, stash, anchor);

		LF_Places.Unregister(LF_Hideout.PLACE_KIND_BASE_DOOR, LF_TestAnnex.HIDEOUT_ID);
		if (annexDoor)
			LF_Hideout.MarkBaseDoor(LF_TestAnnex.HIDEOUT_ID, annexDoor, annexPerk);

		if (!hadPrimary)
			LF_Places.Unregister(LF_Hideout.PLACE_KIND_ORG_HIDEOUT, LF_Hideout.PLACE_ID_ORG_HIDEOUT);

		if (anchor)
			SCR_EntityHelper.DeleteEntityAndChildren(anchor);

		if (before)
			LF_StorageSnapshot.Apply(stash, before);

		kept.Restore();
	}

	//------------------------------------------------------------------------------------------------
	protected void RunRestore(LF_TestContext ctx, IEntity stash, IEntity anchor)
	{
		int baseCount = LF_HideoutStashSize.BASE_ITEMS;
		int big = baseCount * LF_HideoutStashSize.BIG_FACTOR;

		// A full big stash is saved.
		SetPerk(anchor, LF_EHideoutPerk.BIG_STASH);
		LF_TestHideoutStashKit.Empty(stash);
		ctx.Equal(big, Fill(stash, big), "the big stash fills to three times the base");
		LF_StorageSnapshotRecord full = LF_StorageSnapshot.Capture("stash-size-restore-test", "full", stash);
		ctx.NotNull(full, "the full stash is captured");
		if (!full)
			return;

		// The restart: the stash comes back empty and the site no longer offers the big stash.
		SetPerk(anchor, LF_EHideoutPerk.PRESS);
		LF_TestHideoutStashKit.Empty(stash);
		ctx.Equal(0, LF_TestHideoutStashKit.ItemCount(stash), "the stash starts the restore empty");
		LF_StorageSnapshot.Apply(stash, full);
		ctx.Equal(big, LF_TestHideoutStashKit.ItemCount(stash), "a restore past the cap brings back every saved item");

		// The cap still refuses what comes next.
		ctx.Equal(0, Fill(stash, 1), "a stash over its cap after a restore refuses a new item");
		ctx.Equal(big, LF_TestHideoutStashKit.ItemCount(stash), "the refused item is not in the stash");
		LF_TestHideoutStashKit.Empty(stash);
	}
}

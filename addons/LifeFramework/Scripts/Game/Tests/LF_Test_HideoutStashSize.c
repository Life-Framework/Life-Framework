// red-proof: `tools/cli test --no-build --red LF_Test_HideoutStashSize` (RedProof() offers the stash a PRESS perk where the bunker has BIG_STASH, the same as a stash with no size rule: it stops at the base count). The run prints the RED-OK line; see the PR body.
//! hideouts/stash-size (#5298, HO-4, D4): the stash of a hideout whose perk is BIG_STASH holds three times
//! the base count of an item and refuses the next one; a PRESS hideout's stash (any other perk) refuses at
//! the base count. The stash reads the perk from LF_HideoutRegistry.PerkOf, so the test only changes the
//! perk on the hideout's door. Uses the placed annex stash; its door and contents are put back at the end.
[LF_TestInfo(LF_TestTier.WORLD)]
class LF_Test_HideoutStashSize : LF_Test
{
	//! A vanilla item that never stacks: LF items merge into one stack, which counts once.
	protected static const ResourceName ITEM = "{9C05543A503DB80E}Prefabs/Weapons/Magazines/Magazine_9x19_M9_15rnd_Ball.et";

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "hideouts/stash-size";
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
	//! The hideout's door offers this perk: the annex door steps aside for an anchor that carries it.
	protected void SetPerk(IEntity anchor, LF_EHideoutPerk perk)
	{
		LF_Places.Unregister(LF_Hideout.PLACE_KIND_BASE_DOOR, LF_TestAnnex.HIDEOUT_ID);
		LF_Hideout.MarkBaseDoor(LF_TestAnnex.HIDEOUT_ID, anchor, perk);
	}

	//------------------------------------------------------------------------------------------------
	//! \return How many of `count` magazines the stash took, one at a time.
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
		LF_StorageSnapshotRecord before = LF_StorageSnapshot.Capture("stash-size-test", "before", stash);
		IEntity anchor = Anchor("3300 0 3200");
		ctx.NotNull(anchor, "the test door spawns");
		if (anchor)
			RunSized(ctx, stash, anchor);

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
	protected void RunSized(LF_TestContext ctx, IEntity stash, IEntity anchor)
	{
		int baseCount = LF_HideoutStashSize.BASE_ITEMS;
		int big = baseCount * LF_HideoutStashSize.BIG_FACTOR;
		ctx.Equal(3, LF_HideoutStashSize.BIG_FACTOR, "the big stash is three times the base");
		ctx.True(baseCount > 0, "the base stash holds something");

		// The bunker: BIG_STASH takes three times the base count and refuses one more.
		LF_EHideoutPerk bunkerPerk = LF_EHideoutPerk.BIG_STASH;
		if (RedProof())
			bunkerPerk = LF_EHideoutPerk.PRESS;

		SetPerk(anchor, bunkerPerk);
		ctx.Equal(LF_EHideoutPerk.BIG_STASH, LF_HideoutRegistry.PerkOf(LF_TestAnnex.HIDEOUT_ID), "the hideout's door offers the big stash");
		LF_TestHideoutStashKit.Empty(stash);
		ctx.Equal(big, Fill(stash, big), "the big stash takes three times the base count");
		ctx.Equal(big, LF_TestHideoutStashKit.ItemCount(stash), "the big stash holds three times the base count");
		ctx.Equal(0, Fill(stash, 1), "the big stash refuses one more");
		ctx.Equal(big, LF_TestHideoutStashKit.ItemCount(stash), "a refused item is not in the big stash");

		// The press hideout, or any other: the base count.
		SetPerk(anchor, LF_EHideoutPerk.PRESS);
		LF_TestHideoutStashKit.Empty(stash);
		ctx.Equal(baseCount, Fill(stash, baseCount), "a press hideout's stash takes the base count");
		ctx.Equal(0, Fill(stash, 1), "a press hideout's stash refuses at the base count");
		ctx.Equal(baseCount, LF_TestHideoutStashKit.ItemCount(stash), "a refused item is not in the press stash");

		SetPerk(anchor, LF_EHideoutPerk.GARAGE);
		ctx.Equal(baseCount, LF_HideoutStashSize.CapacityOf(LF_TestAnnex.HIDEOUT_ID), "a garage hideout's stash keeps the base");
		ctx.Equal(baseCount, LF_HideoutStashSize.CapacityOf("test.stashsize.unplaced"), "a site no door marks keeps the base");
		LF_TestHideoutStashKit.Empty(stash);
	}
}

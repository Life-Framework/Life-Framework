// red-proof: observed 2026-11-29 with `tools\cli test --no-build --red LF_Test_HideoutStashRights,LF_Test_HideoutStashRightsRestart`:
// RedProof() unsubscribes the release listener before the release, so `RED-OK hideout/stash-rights` with
// `- the released hideout's stash is empty`, `- the new holder's stash starts empty (expected 0, got 1)`. Green on the real step.
//! hideout/stash-rights (#5296, HO-3): two hideouts leased by one organization each keep their own items;
//! a member opens both, a prospect of the same gang and a stranger are refused (the prospect hears the
//! prospect words); releasing one hideout empties only its stash and logs the count lost; the next holder
//! starts empty.

//------------------------------------------------------------------------------------------------
//! Shared helpers for the per-hideout stash tests: a second stash spawned beside the placed one.
class LF_TestHideoutStashRightsKit
{
	static const string SECOND_HIDEOUT = "slice5296-second-hideout";
	static const string SECOND_KEY = "hideout:slice5296-second-hideout";

	static const string THIRD_HIDEOUT = "slice5296-third-hideout";

	//------------------------------------------------------------------------------------------------
	//! Spawns a stash 3 m from the placed annex stash, tied to SECOND_HIDEOUT and saved under SECOND_KEY.
	static IEntity SpawnSecond(LF_TestContext ctx, IEntity placed)
	{
		return Spawn(ctx, placed, SECOND_HIDEOUT, 3);
	}

	//------------------------------------------------------------------------------------------------
	//! Spawns a stash `dx` m from the placed annex stash, tied to the hideout and saved under hideout:<id>.
	static IEntity Spawn(LF_TestContext ctx, IEntity placed, string hideoutId, float dx)
	{
		if (!placed)
			return null;

		vector at = placed.GetOrigin();
		at[0] = at[0] + dx;
		at[1] = GetGame().GetWorld().GetSurfaceY(at[0], at[2]);
		IEntity stash = LF_Utils.SpawnEntityPrefab("{FD1CCD705B12BBCB}Prefabs/Props/Hideouts/LF_HideoutStash.et", at);
		ctx.NotNull(stash, "a second hideout stash spawns");
		if (!stash)
			return null;

		LF_HideoutStashStorageManagerComponent manager = LF_Component<LF_HideoutStashStorageManagerComponent>.Find(stash);
		LF_PersistentStorageComponent persistent = LF_Component<LF_PersistentStorageComponent>.Find(stash);
		ctx.NotNull(manager, "the second stash has the stash manager");
		ctx.NotNull(persistent, "the second stash has persistent storage");
		if (!manager || !persistent)
			return stash;

		manager.SetHideoutId(hideoutId);
		ctx.True(persistent.AssignKey("hideout:" + hideoutId), "the stash registers under its own hideout key");
		return stash;
	}
}

//------------------------------------------------------------------------------------------------
[LF_TestInfo(LF_TestTier.WORLD)]
class LF_Test_HideoutStashRights : LF_Test
{
	protected static const string FOUNDER = "stash-rights-founder";
	protected static const string MEMBER = "stash-rights-member";
	protected static const string PROSPECT = "stash-rights-prospect";
	protected static const string STRANGER = "stash-rights-stranger";
	protected static const string RIVAL = "stash-rights-rival";
	protected static const string NOT_MEMBER_KEY = "#LF-HideoutStash_NotMember";

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "hideout/stash-rights";
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		IEntity annex = LF_TestHideoutStashKit.FindStash();
		ctx.NotNull(annex, "the annex hideout stash is placed");
		if (!annex)
			return;

		LF_TestLegacySnapshot kept = LF_TestLegacySnapshot.Take();
		LF_StorageSnapshotRecord annexBefore = LF_StorageSnapshot.Capture("stash-rights-test", "before", annex);
		array<ref LF_StorageSnapshotRecord> storeBefore = LF_StorageSnapshot.ExportAll();
		LF_OrganizationManager.Reset();
		LF_OrgInvites.Reset();
		LF_OrgProspect.ResetStatics();
		LF_Hideout.Reset();
		LF_OrgProspect.SetClock(System.GetUnixTime());
		ctx.True(LF_HideoutStashRights.Install(), "the stash release listener is installed");

		IEntity second = LF_TestHideoutStashRightsKit.SpawnSecond(ctx, annex);
		if (second)
			Check(ctx, annex, second);

		LF_TestCharacterFixture.Delete(second);
		LF_StorageSnapshot.ApplyAll(storeBefore);
		if (annexBefore)
			LF_StorageSnapshot.Apply(annex, annexBefore);

		LF_PersistentStorageComponent annexPersistent = LF_Component<LF_PersistentStorageComponent>.Find(annex);
		if (annexPersistent)
			annexPersistent.Capture();

		LF_OrganizationManager.Reset();
		LF_OrgInvites.Reset();
		LF_OrgProspect.ResetStatics();
		LF_OrgProspect.SetClock(0);
		LF_Hideout.Reset();
		LF_HideoutStashRights.Install();
		if (kept)
			kept.Restore();
	}

	//------------------------------------------------------------------------------------------------
	protected void Check(LF_TestContext ctx, IEntity annex, IEntity second)
	{
		string annexId = LF_TestAnnex.HIDEOUT_ID;
		string secondId = LF_TestHideoutStashRightsKit.SECOND_HIDEOUT;
		LF_PersistentStorageComponent annexPersistent = LF_Component<LF_PersistentStorageComponent>.Find(annex);
		LF_PersistentStorageComponent secondPersistent = LF_Component<LF_PersistentStorageComponent>.Find(second);
		ctx.True(annexPersistent && secondPersistent && annexPersistent.GetStorageKey() != secondPersistent.GetStorageKey(), "the two stashes save under different keys");

		LF_Organization org = LF_OrganizationManager.Create(FOUNDER, "Stash Rights Crew");
		LF_Organization rival = LF_OrganizationManager.Create(RIVAL, "Stash Rights Rivals");
		ctx.NotNull(org, "the crew is founded");
		ctx.NotNull(rival, "the rivals are founded");
		if (!org || !rival)
			return;

		ctx.True(LF_OrganizationManager.Invite(org.GetId(), FOUNDER, MEMBER), "the founder adds a full member");
		ctx.True(LF_OrganizationManager.Invite(org.GetId(), FOUNDER, PROSPECT), "the founder adds a recruit");
		LF_OrgProspect.Mark(PROSPECT, org.GetId());
		ctx.True(LF_Hideout.Assign(annexId, org.GetId()), "the crew leases the annex hideout as its base");
		ctx.True(LF_Hideout.HandOver(secondId, org.GetId(), "stash-rights test"), "the crew holds a second hideout");

		// Each stash keeps its own items: one apple in the annex, two water bottles in the second.
		LF_TestHideoutStashKit.Empty(annex);
		LF_TestHideoutStashKit.Empty(second);
		ctx.Equal(1, LF_InventoryUtils.AddAmount(annex, LF_TestHideoutStashKit.APPLE_PREFAB, 1), "an apple goes into the annex stash");
		ctx.Equal(2, LF_InventoryUtils.AddAmount(second, LF_TestHideoutStashKit.WATER_PREFAB, 2), "two water bottles go into the second stash");
		ctx.Equal(1, LF_TestHideoutStashKit.Count(annex, LF_TestHideoutStashKit.APPLE_PREFAB), "the annex stash holds the apple");
		ctx.Equal(0, LF_TestHideoutStashKit.Count(annex, LF_TestHideoutStashKit.WATER_PREFAB), "no water bottle in the annex stash");
		ctx.Equal(2, LF_TestHideoutStashKit.Count(second, LF_TestHideoutStashKit.WATER_PREFAB), "the second stash holds the two water bottles");
		ctx.Equal(0, LF_TestHideoutStashKit.Count(second, LF_TestHideoutStashKit.APPLE_PREFAB), "no apple in the second stash");

		// Rights per hideout: the member opens both; the prospect and a stranger open neither.
		ctx.True(LF_HideoutStashRights.Opens(MEMBER, annexId), "the member opens the annex stash");
		ctx.True(LF_HideoutStashRights.Opens(MEMBER, secondId), "the member opens the second stash");
		ctx.False(LF_HideoutStashRights.Opens(PROSPECT, annexId), "the prospect is refused at the annex stash");
		ctx.False(LF_HideoutStashRights.Opens(PROSPECT, secondId), "the prospect is refused at the second stash");
		ctx.EqualStr(LF_OrgProspect.REFUSED_KEY, LF_Hideout.StashRefusalKey(PROSPECT, annexId), "the prospect hears the prospect words at the annex stash");
		ctx.EqualStr(LF_OrgProspect.REFUSED_KEY, LF_Hideout.StashRefusalKey(PROSPECT, secondId), "the prospect hears the prospect words at the second stash");
		ctx.False(LF_HideoutStashRights.Opens(STRANGER, annexId), "a stranger is refused at the annex stash");
		ctx.False(LF_HideoutStashRights.Opens(STRANGER, secondId), "a stranger is refused at the second stash");
		ctx.EqualStr(NOT_MEMBER_KEY, LF_Hideout.StashRefusalKey(STRANGER, secondId), "a stranger hears 'not a member'");
		ctx.False(LF_HideoutStashRights.Opens(RIVAL, secondId), "another gang's founder is refused");

		// Releasing the second hideout empties only its stash, and the count lost is logged.
		int itemsInSecond = LF_TestHideoutStashKit.ItemCount(second);
		if (RedProof())
			LF_HideoutStashRights.ResetStatics();

		ctx.True(LF_Hideout.Release(secondId, "stash-rights test"), "the crew gives up the second hideout");
		ctx.Equal(0, LF_TestHideoutStashKit.ItemCount(second), "the released hideout's stash is empty");
		ctx.Equal(itemsInSecond, LF_HideoutStashRights.LastLost(), "the lost item count is the stash's contents");
		LF_StorageSnapshotRecord saved = LF_StorageSnapshot.Get(LF_TestHideoutStashRightsKit.SECOND_KEY, LF_PersistentStorageComponent.SLOT_PLACED);
		ctx.True(saved && saved.m_aItems.Count() == 0, "the saved contents of the released stash are empty too");
		ctx.Equal(1, LF_TestHideoutStashKit.Count(annex, LF_TestHideoutStashKit.APPLE_PREFAB), "the annex stash still holds its apple");
		ctx.True(LF_HideoutStashRights.Opens(MEMBER, annexId), "the member still opens the annex stash");
		ctx.False(LF_HideoutStashRights.Opens(MEMBER, secondId), "nobody opens the released stash");

		// A new holder starts empty.
		ctx.True(LF_Hideout.HandOver(secondId, rival.GetId(), "stash-rights test"), "the rivals take the second hideout");
		ctx.Equal(0, LF_TestHideoutStashKit.ItemCount(second), "the new holder's stash starts empty");
		ctx.True(LF_HideoutStashRights.Opens(RIVAL, secondId), "the rivals' founder opens their new stash");
		ctx.False(LF_HideoutStashRights.Opens(MEMBER, secondId), "the old crew's member no longer opens it");
	}
}

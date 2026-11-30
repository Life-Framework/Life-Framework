// red-proof: 2026-11-30 `tools/cli test --no-build --red LF_Test_HideoutStashBindsDoor,LF_Test_ChainStationNameKey`: RED-OK; with no base doors to bind to (the old fallback) `the stash with no id belongs to the door beside it (A) (expected 'test.stashbind.a', got 'grid-org-hideout')`. Green on --only.
//! hideouts/stash-binds-door (#5528): a stash placed with no hideout id belongs to the base door
//! nearest to it, not to the map's first hideout. Two base sites stand apart; a stash in each binds
//! to its own site, a member of the gang leasing one site uses that stash and is refused the other,
//! and the harness lookup (FindOwnedStash with a character) returns each gang's own stash.
[LF_TestInfo(LF_TestTier.WORLD)]
class LF_Test_HideoutStashBindsDoor : LF_Test
{
	protected static const ResourceName STASH = "{FD1CCD705B12BBCB}Prefabs/Props/Hideouts/LF_HideoutStash.et";
	static const string SITE_A = "test.stashbind.a";
	static const string SITE_B = "test.stashbind.b";

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "hideouts/stash-binds-door";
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
	//! A stash with no hideout id, 3 m from the door, saved under its own test key.
	protected IEntity SpawnStash(LF_TestContext ctx, IEntity door, string key)
	{
		IEntity stash = LF_Utils.SpawnEntityPrefab(STASH, door.GetOrigin() + "3 0 0");
		ctx.NotNull(stash, "a stash spawns beside the door");
		if (!stash)
			return null;

		LF_PersistentStorageComponent persistent = LF_Component<LF_PersistentStorageComponent>.Find(stash);
		if (persistent)
			persistent.AssignKey(key);

		return stash;
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		LF_TestLegacySnapshot kept = LF_TestLegacySnapshot.Take();
		bool hadPrimary = LF_Places.Find(LF_Hideout.PLACE_KIND_ORG_HIDEOUT, LF_Hideout.PLACE_ID_ORG_HIDEOUT) != null;
		IEntity doorA = Anchor("3500 0 3200");
		IEntity doorB = Anchor("3700 0 3200");
		IEntity stashA;
		IEntity stashB;
		if (doorA && doorB)
		{
			LF_OrganizationManager.Reset();
			LF_Hideout.Reset();
			// Red proof: with no base doors registered a stash has nothing to bind to, as before #5528.
			if (!RedProof())
			{
				ctx.True(LF_Hideout.MarkBaseDoor(SITE_A, doorA), "door A is a base site");
				ctx.True(LF_Hideout.MarkBaseDoor(SITE_B, doorB), "door B is a base site");
			}
			stashA = SpawnStash(ctx, doorA, "hideout:test.stashbind.a");
			stashB = SpawnStash(ctx, doorB, "hideout:test.stashbind.b");
		}

		if (stashA && stashB)
			RunBound(ctx, stashA, stashB);

		LF_Places.Unregister(LF_Hideout.PLACE_KIND_BASE_DOOR, SITE_A);
		LF_Places.Unregister(LF_Hideout.PLACE_KIND_BASE_DOOR, SITE_B);
		if (!hadPrimary)
			LF_Places.Unregister(LF_Hideout.PLACE_KIND_ORG_HIDEOUT, LF_Hideout.PLACE_ID_ORG_HIDEOUT);

		if (stashA)
			SCR_EntityHelper.DeleteEntityAndChildren(stashA);
		if (stashB)
			SCR_EntityHelper.DeleteEntityAndChildren(stashB);

		SCR_EntityHelper.DeleteEntityAndChildren(doorA);
		SCR_EntityHelper.DeleteEntityAndChildren(doorB);
		kept.Restore();
	}

	//------------------------------------------------------------------------------------------------
	protected void RunBound(LF_TestContext ctx, IEntity stashA, IEntity stashB)
	{
		LF_HideoutStashStorageManagerComponent managerA = LF_Component<LF_HideoutStashStorageManagerComponent>.Find(stashA);
		LF_HideoutStashStorageManagerComponent managerB = LF_Component<LF_HideoutStashStorageManagerComponent>.Find(stashB);
		ctx.NotNull(managerA, "stash A has the stash manager");
		ctx.NotNull(managerB, "stash B has the stash manager");
		if (!managerA || !managerB)
			return;

		ctx.EqualStr(SITE_A, managerA.GetHideoutId(), "the stash with no id belongs to the door beside it (A)");
		ctx.EqualStr(SITE_B, managerB.GetHideoutId(), "the stash with no id belongs to the door beside it (B)");

		string founderA = "stashbind-founder-a";
		string founderB = "stashbind-founder-b";
		LF_Organization crewA = LF_OrganizationManager.Create(founderA, "Stash Crew A");
		LF_Organization crewB = LF_OrganizationManager.Create(founderB, "Stash Crew B");
		ctx.NotNull(crewA, "gang A exists");
		ctx.NotNull(crewB, "gang B exists");
		if (!crewA || !crewB)
			return;

		ctx.True(LF_Hideout.Assign(SITE_A, crewA.GetId()), "gang A leases site A");
		ctx.True(LF_Hideout.Assign(SITE_B, crewB.GetId()), "gang B leases site B");

		ctx.True(LF_Hideout.AllowsStash(founderA, managerA.GetHideoutId(), false), "gang A uses the stash at its own site");
		ctx.False(LF_Hideout.AllowsStash(founderA, managerB.GetHideoutId(), false), "gang A is refused the stash at gang B's site");
		ctx.True(LF_Hideout.AllowsStash(founderB, managerB.GetHideoutId(), false), "gang B uses the stash at its own site");
		ctx.False(LF_Hideout.AllowsStash(founderB, managerA.GetHideoutId(), false), "gang B is refused the stash at gang A's site");

		ctx.True(LF_HideoutStashStorageManagerComponent.FindOwnedStash(founderA) == stashA, "the stash lookup gives gang A its own stash");
		ctx.True(LF_HideoutStashStorageManagerComponent.FindOwnedStash(founderB) == stashB, "the stash lookup gives gang B its own stash");
	}
}

// red-proof: 2026-12-02 (#5261 round 5b) `tools/cli test --no-build --red LF_Test_HideoutRegistryTwoPerGang`: RED PROOF OK
// (with the hook on the second lease is skipped, so the cap assertions and the release steps fail).
// red-proof: 2026-11-29 `tools/cli test --no-build --only LF_Test_HideoutRegistryTwoPerGang` with the registry, perks and
// events in but the old one-base rule in LF_Hideout.AssignAs: FAIL "the organization leases a second hideout", "SitesOf
// lists two sites (expected 2, got 1)", "the refusal names the cap: assign refused: organization already owns a hideout".
// Green with MAX_BASE_LEASES = 2.
//------------------------------------------------------------------------------------------------
//! hideouts/registry-two-per-gang (#5291, D4): three base sites with the perks PRESS, GARAGE and
//! BIG_STASH register through LF_Places and LF_HideoutRegistry lists them with their perks. One
//! organization leases two (both accepted, SitesOf lists both), the third is refused at the cap, a
//! release fires LF_OnHideoutReleased once and frees a slot, and the two holders survive a save round
//! trip (the real restart is `wt e2e`). Real LF_Places entries on spawned anchors, deleted at the end.
[LF_TestInfo(LF_TestTier.WORLD)]
class LF_Test_HideoutRegistryTwoPerGang : LF_Test
{
	static const string SITE_PRESS = "test.registry.press";
	static const string SITE_GARAGE = "test.registry.garage";
	static const string SITE_STASH = "test.registry.stash";
	//! The e2e organization's second base lease beside LF_Test_E2E_SaveStateWrite.HELD_SITE (D4 restart proof).
	static const string E2E_SECOND_BASE = "e2e-second-base-site";

	//------------------------------------------------------------------------------------------------
	//! e2e pass 1: the organization that leased HELD_SITE leases a second base before the save.
	static void SeedE2E(LF_TestContext ctx, string orgId)
	{
		ctx.True(LF_Hideout.Assign(E2E_SECOND_BASE, orgId), "e2e the organization leases a second base before the save (D4)");
	}

	//------------------------------------------------------------------------------------------------
	//! e2e pass 2: both base leases name the organization after the restart. A save from a build before
	//! D4 could never hold a second base, so it skips.
	static void VerifyE2E(LF_TestContext ctx, string orgId, string firstBase)
	{
		if (!LF_E2E.RequiresSeed("second base lease (D4, #5291)", LF_Hideout.GetOwner(E2E_SECOND_BASE) != ""))
			return;

		ctx.EqualStr(orgId, LF_HideoutRegistry.HolderOf(firstBase), "e2e the first base keeps its holder after the restart");
		ctx.EqualStr(orgId, LF_HideoutRegistry.HolderOf(E2E_SECOND_BASE), "e2e the second base keeps its holder after the restart");
		ctx.False(LF_Hideout.IsCaptured(E2E_SECOND_BASE), "e2e the second base is still a base lease after the restart");
		LF_Debug.Info("Hideout", string.Format("e2e restart: org %1 holds base leases %2 and %3", orgId, firstBase, E2E_SECOND_BASE));
	}

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "hideouts/registry-two-per-gang";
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
	override void Run(LF_TestContext ctx)
	{
		// The e2e save boot seeds an organization and a lease earlier in this tier; put them back at the end.
		LF_TestLegacySnapshot kept = LF_TestLegacySnapshot.Take();
		bool hadPrimary = LF_Places.Find(LF_Hideout.PLACE_KIND_ORG_HIDEOUT, LF_Hideout.PLACE_ID_ORG_HIDEOUT) != null;
		IEntity press = Anchor("3200 0 3200");
		IEntity garage = Anchor("3210 0 3200");
		IEntity stash = Anchor("3220 0 3200");
		LF_TestHideoutRegistryRecorder recorder = new LF_TestHideoutRegistryRecorder();
		LF_EventBus.Subscribe(LF_OnHideoutLeased, recorder);
		LF_EventBus.Subscribe(LF_OnHideoutReleased, recorder);

		if (press && garage && stash)
			RunWiped(ctx, recorder, press, garage, stash);
		else
			ctx.True(false, "the three anchors spawn");

		LF_EventBus.Unsubscribe(LF_OnHideoutLeased, recorder);
		LF_EventBus.Unsubscribe(LF_OnHideoutReleased, recorder);
		LF_Places.Unregister(LF_Hideout.PLACE_KIND_BASE_DOOR, SITE_PRESS);
		LF_Places.Unregister(LF_Hideout.PLACE_KIND_BASE_DOOR, SITE_GARAGE);
		LF_Places.Unregister(LF_Hideout.PLACE_KIND_BASE_DOOR, SITE_STASH);
		if (!hadPrimary)
			LF_Places.Unregister(LF_Hideout.PLACE_KIND_ORG_HIDEOUT, LF_Hideout.PLACE_ID_ORG_HIDEOUT);

		SCR_EntityHelper.DeleteEntityAndChildren(press);
		SCR_EntityHelper.DeleteEntityAndChildren(garage);
		SCR_EntityHelper.DeleteEntityAndChildren(stash);
		kept.Restore();
	}

	//------------------------------------------------------------------------------------------------
	protected void RunWiped(LF_TestContext ctx, LF_TestHideoutRegistryRecorder recorder, IEntity press, IEntity garage, IEntity stash)
	{
		LF_OrganizationManager.Reset();
		LF_Hideout.Reset();

		// 1. Three doors register through LF_Places with their perks.
		ctx.True(LF_Hideout.MarkBaseDoor(SITE_PRESS, press, LF_EHideoutPerk.PRESS), "the press door is a base site");
		ctx.True(LF_Hideout.MarkBaseDoor(SITE_GARAGE, garage, LF_EHideoutPerk.GARAGE), "the garage door is a base site");
		ctx.True(LF_Hideout.MarkBaseDoor(SITE_STASH, stash, LF_EHideoutPerk.BIG_STASH), "the stash door is a base site");
		array<string> all = LF_HideoutRegistry.All();
		ctx.True(all.Find(SITE_PRESS) != -1 && all.Find(SITE_GARAGE) != -1 && all.Find(SITE_STASH) != -1, "All() lists the three sites");
		ctx.Equal(LF_EHideoutPerk.PRESS, LF_HideoutRegistry.PerkOf(SITE_PRESS), "the press site offers PRESS");
		ctx.Equal(LF_EHideoutPerk.GARAGE, LF_HideoutRegistry.PerkOf(SITE_GARAGE), "the garage site offers GARAGE");
		ctx.Equal(LF_EHideoutPerk.BIG_STASH, LF_HideoutRegistry.PerkOf(SITE_STASH), "the stash site offers BIG_STASH");
		ctx.Equal(LF_EHideoutPerk.NONE, LF_HideoutRegistry.PerkOf("test.registry.unplaced"), "a site no door marks offers nothing");

		LF_Organization org = LF_OrganizationManager.Create("registry-two-founder", "Two Site Crew");
		ctx.NotNull(org, "the organization exists");
		if (!org)
			return;

		string orgId = org.GetId();
		int leasedBefore = recorder.m_iLeased;

		// 2. Two leases at once (D4).
		ctx.True(LF_Hideout.Assign(SITE_PRESS, orgId), "the organization leases its first hideout");
		ctx.False(LF_Hideout.AtBaseLeaseCap(orgId, SITE_STASH), "with one lease held the cap is not reached (the lease board toast says so)");
		if (!RedProof())
			ctx.True(LF_Hideout.Assign(SITE_GARAGE, orgId), "the organization leases a second hideout");
		array<string> sites = LF_HideoutRegistry.SitesOf(orgId);
		ctx.Equal(2, sites.Count(), "SitesOf lists two sites");
		ctx.True(sites.Find(SITE_PRESS) != -1 && sites.Find(SITE_GARAGE) != -1, "SitesOf lists both leases");
		ctx.EqualStr(orgId, LF_HideoutRegistry.HolderOf(SITE_PRESS), "HolderOf names the press holder");
		ctx.EqualStr(orgId, LF_HideoutRegistry.HolderOf(SITE_GARAGE), "HolderOf names the garage holder");
		ctx.True(LF_HideoutRegistry.HasPerk(orgId, LF_EHideoutPerk.PRESS), "the organization has the press");
		ctx.False(LF_HideoutRegistry.HasPerk(orgId, LF_EHideoutPerk.BIG_STASH), "the organization has no big stash");
		ctx.Equal(leasedBefore + 2, recorder.m_iLeased, "each new lease fires OnHideoutLeased once");
		ctx.True(LF_Hideout.Assign(SITE_PRESS, orgId), "leasing a held site again is kept");
		ctx.Equal(leasedBefore + 2, recorder.m_iLeased, "a lease already held fires no OnHideoutLeased");

		// 3. The third is refused at the cap.
		ctx.False(LF_Hideout.Assign(SITE_STASH, orgId), "a third hideout is refused");
		ctx.True(LF_HideoutRegistry.GetLastRefusal().IndexOf("cap") != -1, "the refusal names the cap: " + LF_HideoutRegistry.GetLastRefusal());
		ctx.EqualStr("", LF_HideoutRegistry.HolderOf(SITE_STASH), "the third site stays free");
		// The lease board tells the cap from a missing rank or a short fund (round 5b: the toast named neither the cap nor a fix).
		ctx.True(LF_Hideout.AtBaseLeaseCap(orgId, SITE_STASH), "the third site is at the cap for the lease board");
		ctx.False(LF_Hideout.AtBaseLeaseCap(orgId, SITE_PRESS), "a site the organization holds is never the cap");

		// 4. The two holders survive a save round trip.
		array<ref LF_HideoutRecord> records = LF_Hideout.ExportAll();
		array<ref LF_HideoutTenancyRow> tenancy = LF_Hideout.ExportTenancy();
		LF_Hideout.Reset();
		ctx.EqualStr("", LF_HideoutRegistry.HolderOf(SITE_PRESS), "the wipe frees the press site");
		LF_Hideout.ApplyAll(records);
		LF_Hideout.ApplyTenancy(tenancy);
		ctx.EqualStr(orgId, LF_HideoutRegistry.HolderOf(SITE_PRESS), "after load the organization holds the press site");
		ctx.EqualStr(orgId, LF_HideoutRegistry.HolderOf(SITE_GARAGE), "after load the organization holds the garage site");
		ctx.False(LF_Hideout.Assign(SITE_STASH, orgId), "after load the third is still refused");

		// 5. A release fires OnHideoutReleased once and frees a slot.
		int releasedBefore = recorder.m_iReleased;
		ctx.True(LF_Hideout.Release(SITE_GARAGE, "registry test"), "the organization gives the garage up");
		ctx.Equal(releasedBefore + 1, recorder.m_iReleased, "the release fires OnHideoutReleased once");
		ctx.EqualStr(SITE_GARAGE, recorder.m_sLastReleasedId, "the event names the released site");
		ctx.EqualStr(orgId, recorder.m_sLastReleasedOrg, "the event names the organization");
		ctx.EqualStr("registry test", recorder.m_sLastReason, "the event carries the reason");
		ctx.True(LF_Hideout.Assign(SITE_STASH, orgId), "with a slot free the third site is leased");
		ctx.True(LF_HideoutRegistry.HasPerk(orgId, LF_EHideoutPerk.BIG_STASH), "the organization now has the big stash");

		LF_Hideout.Reset();
		LF_OrganizationManager.Reset();
	}
}

//------------------------------------------------------------------------------------------------
//! Counts the hideout lease events the registry test sees.
class LF_TestHideoutRegistryRecorder : LF_EventSubscriber
{
	int m_iLeased;
	int m_iReleased;
	string m_sLastReleasedId;
	string m_sLastReleasedOrg;
	string m_sLastReason;

	override bool Handle(notnull LF_Event busEvent)
	{
		if (LF_OnHideoutLeased.Cast(busEvent))
		{
			m_iLeased++;
			return true;
		}

		LF_OnHideoutReleased released = LF_OnHideoutReleased.Cast(busEvent);
		if (!released)
			return false;

		m_iReleased++;
		m_sLastReleasedId = released.m_sHideoutId;
		m_sLastReleasedOrg = released.m_sOrgId;
		m_sLastReason = released.m_sReason;
		return true;
	}
}

// red-proof: `tools/cli test --no-build --red LF_Test_SiteCaptureRelay` (RedProof() leaves the contested door unmarked, as the door component did before #5322 with "perk ignored: not an organization hideout", so the capturer has no relay and "the capturing gang's radio range is doubled" fails). 2026-11-30: RED PROOF OK (all 1 listed test(s) fail with the hook on): "expected 2600, got 1300" twice and "the new holder has the relay".
//! sites/capture-relay (#5322, HO-18): a contested site whose door carries RADIO_RELAY but is no base
//! site (the hilltop mast) is won only by capture. It is never on the desk's base list; the gang that
//! captures it in the real sweep (LF_ContestedSites.SweepSite) holds the relay and its gang radio range
//! doubles; a rival's capture moves the relay to the rival and the first gang's radio falls back to its
//! own range. The lease and release events the relay listens to fire on each capture.
[LF_TestInfo(LF_TestTier.WORLD)]
class LF_Test_SiteCaptureRelay : LF_Test
{
	protected static const ResourceName RADIO = "{E1A5D4B878AA8980}Prefabs/Items/Equipment/Radios/Radio_R148.et";
	protected static const string SITE = "capture-relay-site";
	protected static const string FOUNDER_A = "capture-relay-founder-a";
	protected static const string FOUNDER_B = "capture-relay-founder-b";

	protected ref array<IEntity> m_aSpawned = {};

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "sites/capture-relay";
	}

	//------------------------------------------------------------------------------------------------
	protected BaseRadioComponent SpawnRadio(int index)
	{
		IEntity entity = LF_Utils.SpawnEntityPrefab(RADIO, Vector(440 + index, 2, 124));
		if (!entity)
			return null;

		m_aSpawned.Insert(entity);
		return BaseRadioComponent.Cast(entity.FindComponent(BaseRadioComponent));
	}

	//------------------------------------------------------------------------------------------------
	protected IEntity Anchor(vector at)
	{
		EntitySpawnParams params = new EntitySpawnParams();
		params.TransformMode = ETransformMode.WORLD;
		params.Transform[3] = at;
		IEntity anchor = GetGame().SpawnEntity(GenericEntity, GetGame().GetWorld(), params);
		if (anchor)
			m_aSpawned.Insert(anchor);

		return anchor;
	}

	//------------------------------------------------------------------------------------------------
	//! Three members of one gang stand on the site, in the inner ring.
	protected array<ref LF_SiteSighting> Crew(string orgId, string tag)
	{
		array<ref LF_SiteSighting> rows = {};
		for (int i = 0; i < 3; i++)
		{
			rows.Insert(LF_SiteSighting.Create(string.Format("capture-relay-%1-%2", tag, i), orgId, Vector(3310 + i, 0, 3310), 1));
		}

		return rows;
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		LF_GangRadio.ResetStatics();
		LF_GangRadioTune.ResetStatics();
		LF_GangRadioRelay.ResetStatics();
		LF_TestLegacySnapshot kept = LF_TestLegacySnapshot.Take();

		LF_TestSiteCaptureRelayProbe probe = new LF_TestSiteCaptureRelayProbe();
		probe.m_sSite = SITE;
		LF_EventBus.Subscribe(LF_OnHideoutLeased, probe);
		LF_EventBus.Subscribe(LF_OnHideoutReleased, probe);

		IEntity door = Anchor("3310 0 3310");
		ctx.NotNull(door, "the contested door spawns");
		if (door)
			RunCaptures(ctx, door, probe);

		LF_EventBus.Unsubscribe(LF_OnHideoutLeased, probe);
		LF_EventBus.Unsubscribe(LF_OnHideoutReleased, probe);
		if (!LF_Hideout.GetOwner(SITE).IsEmpty())
			LF_Hideout.Release(SITE, "test over");

		LF_Places.Unregister(LF_Hideout.PLACE_KIND_PERK_DOOR, SITE);
		LF_OrganizationManager.LeaveDirect(FOUNDER_B);
		LF_OrganizationManager.LeaveDirect(FOUNDER_A);

		foreach (IEntity entity : m_aSpawned)
		{
			if (entity)
				SCR_EntityHelper.DeleteEntityAndChildren(entity);
		}

		m_aSpawned.Clear();
		LF_GangRadioRelay.ResetStatics();
		LF_GangRadioTune.ResetStatics();
		LF_GangRadio.ResetStatics();
		kept.Restore();
	}

	//------------------------------------------------------------------------------------------------
	protected void RunCaptures(LF_TestContext ctx, IEntity door, LF_TestSiteCaptureRelayProbe probe)
	{
		string tag = Math.RandomInt(1000, 9999).ToString();
		LF_Organization orgA = LF_OrganizationManager.Create(FOUNDER_A, "Mast Crew A " + tag);
		LF_Organization orgB = LF_OrganizationManager.Create(FOUNDER_B, "Mast Crew B " + tag);
		ctx.True(orgA && orgB, "two gangs are founded");
		if (!orgA || !orgB)
			return;

		string idA = orgA.GetId();
		string idB = orgB.GetId();

		// The hilltop mast's door: a perk, no base flag (the layer sets m_ePerk 4 alone).
		if (!RedProof())
			ctx.True(LF_Hideout.MarkPerkDoor(SITE, door, LF_EHideoutPerk.RADIO_RELAY), "the contested door carries the relay perk");

		array<string> bases = {};
		LF_Hideout.BaseSiteIds(bases);
		ctx.True(bases.Find(SITE) < 0, "the relay site is not on the desk's base list");
		ctx.False(LF_Hideout.BaseSiteFor(idA) == SITE, "the desk never offers the relay site");

		BaseRadioComponent radioA = SpawnRadio(0);
		BaseRadioComponent radioB = SpawnRadio(1);
		ctx.True(radioA && radioB, "two R148 radios spawn with a radio component");
		if (!radioA || !radioB)
			return;

		LF_GangRadioBand bandA = LF_GangRadio.BandFor(idA);
		LF_GangRadioBand bandB = LF_GangRadio.BandFor(idB);
		ctx.True(bandA && bandB, "both gangs get a band");
		if (!bandA || !bandB)
			return;

		float baseRange = radioA.GetTransceiver(0).GetRange();
		ctx.True(baseRange > 0, "the radio has a range of its own");
		ctx.True(LF_GangRadioTune.TuneTo(radioA, bandA), "A's radio tunes to A's band");
		ctx.True(LF_GangRadioTune.TuneTo(radioB, bandB), "B's radio tunes to B's band");
		ctx.Equal(baseRange, radioA.GetTransceiver(0).GetRange(), "before any capture A's range is the base");

		// A takes the free site in the real sweep.
		int now = System.GetUnixTime();
		LF_ESiteHoldOutcome first = LF_ContestedSites.SweepSite(SITE, Crew(idA, "a"), now, 100000);
		ctx.Equal(LF_ESiteHoldOutcome.CAPTURED, first, "A's crew captures the site");
		ctx.EqualStr(idA, LF_Hideout.GetOwner(SITE), "A holds the site");
		ctx.True(LF_Hideout.IsCaptured(SITE), "A holds it as captured ground");
		ctx.Equal(1, probe.m_iLeasedTo.Get(idA), "the capture fires the lease event the relay refreshes on");
		ctx.True(LF_GangRadioRelay.HasRelay(idA), "the capturing gang has the relay");

		array<BaseRadioComponent> radios = {radioA, radioB};
		LF_GangRadioRelay.Refresh(idA, radios);
		ctx.Equal(baseRange * 2, radioA.GetTransceiver(0).GetRange(), "the capturing gang's radio range is doubled");
		ctx.Equal(baseRange, radioB.GetTransceiver(0).GetRange(), "the other gang's range is the base");

		// B takes it from A: the relay moves.
		LF_ESiteHoldOutcome second = LF_ContestedSites.SweepSite(SITE, Crew(idB, "b"), now + 1, 100000);
		ctx.Equal(LF_ESiteHoldOutcome.CAPTURED, second, "B's crew captures the site from A");
		ctx.EqualStr(idB, LF_Hideout.GetOwner(SITE), "B holds the site");
		ctx.Equal(1, probe.m_iReleasedBy.Get(idA), "A's loss fires the release event the relay refreshes on");
		ctx.Equal(1, probe.m_iLeasedTo.Get(idB), "B's capture fires the lease event");
		ctx.False(LF_GangRadioRelay.HasRelay(idA), "the gang that lost the site has no relay");
		ctx.True(LF_GangRadioRelay.HasRelay(idB), "the new holder has the relay");

		LF_GangRadioRelay.Refresh(idA, radios);
		LF_GangRadioRelay.Refresh(idB, radios);
		ctx.Equal(baseRange, radioA.GetTransceiver(0).GetRange(), "A's radio falls back to its own range");
		ctx.Equal(baseRange * 2, radioB.GetTransceiver(0).GetRange(), "B's radio range is doubled");
	}
}

//------------------------------------------------------------------------------------------------
//! Counts the lease and release events of one site, per organization.
class LF_TestSiteCaptureRelayProbe : LF_EventSubscriber
{
	string m_sSite;
	ref map<string, int> m_iLeasedTo = new map<string, int>();
	ref map<string, int> m_iReleasedBy = new map<string, int>();

	override bool Handle(notnull LF_Event busEvent)
	{
		LF_OnHideoutLeased leased = LF_OnHideoutLeased.Cast(busEvent);
		if (leased && leased.m_sHideoutId == m_sSite)
		{
			m_iLeasedTo.Set(leased.m_sOrgId, m_iLeasedTo.Get(leased.m_sOrgId) + 1);
			return true;
		}

		LF_OnHideoutReleased released = LF_OnHideoutReleased.Cast(busEvent);
		if (released && released.m_sHideoutId == m_sSite)
			m_iReleasedBy.Set(released.m_sOrgId, m_iReleasedBy.Get(released.m_sOrgId) + 1);

		// Another site's event is no error: the bus reads false as one.
		return true;
	}
}

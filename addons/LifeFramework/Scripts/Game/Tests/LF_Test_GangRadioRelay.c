// red-proof: `tools/cli test --no-build --red LF_Test_GangRadioRelay` (RedProof() skips the relay refresh after the lease, so the radio stays on its own range and "twice the base" fails). The run prints the RED-OK line; see the PR body.
//! comms/gang-radio-relay (HO-18, #5322): a member's gang radio has its own range with no relay, twice
//! that while the organization holds a hideout whose door offers RADIO_RELAY, and its own again once the
//! lease is released (the lease events refresh the radios) or the radio is taken off the band. A hideout
//! with another perk gives nothing, and a gang that holds no hideout is unaffected. The test moves the
//! perk on the annex hideout's door and puts the door back at the end.
[LF_TestInfo(LF_TestTier.WORLD)]
class LF_Test_GangRadioRelay : LF_Test
{
	protected static const ResourceName RADIO = "{E1A5D4B878AA8980}Prefabs/Items/Equipment/Radios/Radio_R148.et";
	protected static const string FOUNDER = "gangrelay-founder";
	protected static const string OTHER = "gangrelay-other";

	protected ref array<IEntity> m_aSpawned = {};

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "comms/gang-radio-relay";
	}

	//------------------------------------------------------------------------------------------------
	protected BaseRadioComponent SpawnRadio(int index)
	{
		IEntity entity = LF_Utils.SpawnEntityPrefab(RADIO, Vector(430 + index, 2, 120));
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
	//! The annex hideout's door offers this perk: the annex door steps aside for an anchor that carries it.
	protected void SetPerk(IEntity anchor, LF_EHideoutPerk perk)
	{
		LF_Places.Unregister(LF_Hideout.PLACE_KIND_BASE_DOOR, LF_TestAnnex.HIDEOUT_ID);
		LF_Hideout.MarkBaseDoor(LF_TestAnnex.HIDEOUT_ID, anchor, perk);
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		LF_GangRadio.ResetStatics();
		LF_GangRadioTune.ResetStatics();
		LF_GangRadioRelay.ResetStatics();

		LF_TestLegacySnapshot kept = LF_TestLegacySnapshot.Take();
		IEntity annexDoor = LF_Places.Find(LF_Hideout.PLACE_KIND_BASE_DOOR, LF_TestAnnex.HIDEOUT_ID);
		LF_EHideoutPerk annexPerk = LF_Hideout.PerkOf(LF_TestAnnex.HIDEOUT_ID);
		bool hadPrimary = LF_Places.Find(LF_Hideout.PLACE_KIND_ORG_HIDEOUT, LF_Hideout.PLACE_ID_ORG_HIDEOUT) != null;

		string orgId;
		IEntity anchor = Anchor("3300 0 3300");
		ctx.NotNull(anchor, "the test door spawns");
		if (anchor)
			orgId = RunRelay(ctx, anchor);

		if (!orgId.IsEmpty())
			LF_Hideout.Release(LF_TestAnnex.HIDEOUT_ID, "test over");

		LF_OrganizationManager.LeaveDirect(OTHER);
		LF_OrganizationManager.LeaveDirect(FOUNDER);

		LF_Places.Unregister(LF_Hideout.PLACE_KIND_BASE_DOOR, LF_TestAnnex.HIDEOUT_ID);
		if (annexDoor)
			LF_Hideout.MarkBaseDoor(LF_TestAnnex.HIDEOUT_ID, annexDoor, annexPerk);

		if (!hadPrimary)
			LF_Places.Unregister(LF_Hideout.PLACE_KIND_ORG_HIDEOUT, LF_Hideout.PLACE_ID_ORG_HIDEOUT);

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
	//! \return The gang's id (so the caller releases the lease), "" when it was never founded.
	protected string RunRelay(LF_TestContext ctx, IEntity anchor)
	{
		string orgName = "Relay Crew " + Math.RandomInt(1000, 9999).ToString();
		LF_Organization org = LF_OrganizationManager.Create(FOUNDER, orgName);
		ctx.NotNull(org, "the gang is founded");
		if (!org)
			return "";

		string orgId = org.GetId();
		LF_Organization rival = LF_OrganizationManager.Create(OTHER, orgName + " Rivals");
		ctx.NotNull(rival, "a rival gang is founded");

		BaseRadioComponent radio = SpawnRadio(0);
		BaseRadioComponent rivalRadio = SpawnRadio(1);
		ctx.True(radio && rivalRadio, "two R148 radios spawn with a radio component");
		if (!radio || !rivalRadio || !rival)
			return orgId;

		LF_GangRadioBand band = LF_GangRadio.BandFor(orgId);
		LF_GangRadioBand rivalBand = LF_GangRadio.BandFor(rival.GetId());
		ctx.True(band && rivalBand, "both gangs get a band");
		if (!band || !rivalBand)
			return orgId;

		ctx.True(orgId == band.m_sOrgId, "the band carries its gang's id");
		float baseRange = radio.GetTransceiver(0).GetRange();
		ctx.True(baseRange > 0, "the radio has a range of its own");
		ctx.Equal(2.0, LF_GangRadioRelay.RELAY_FACTOR, "the relay doubles the range");

		// No relay: the member's range is the base.
		SetPerk(anchor, LF_EHideoutPerk.RADIO_RELAY);
		ctx.False(LF_GangRadioRelay.HasRelay(orgId), "a gang that holds no hideout has no relay");
		ctx.True(LF_GangRadioTune.TuneTo(radio, band), "the member's radio tunes to the band");
		ctx.Equal(baseRange, radio.GetTransceiver(0).GetRange(), "with no relay the range is the base");

		// The relay hideout is leased: the lease event refreshes the radio on the band.
		ctx.True(LF_Hideout.Assign(LF_TestAnnex.HIDEOUT_ID, orgId), "the gang leases the relay hideout");
		ctx.True(LF_GangRadioRelay.HasRelay(orgId), "a gang that holds the relay hideout has the relay");
		ctx.Equal(baseRange * 2, LF_GangRadioRelay.RangeFor(orgId, baseRange), "the relay range is twice the base");
		array<BaseRadioComponent> radios = {radio, rivalRadio};
		if (!RedProof())
			LF_GangRadioRelay.Refresh(orgId, radios);

		ctx.Equal(baseRange * 2, radio.GetTransceiver(0).GetRange(), "while the gang holds the relay the member's range is twice the base");
		ctx.Equal(baseRange * 2, LF_GangRadioRelay.Apply(radio, orgId), "a second Apply keeps twice the base, never four times");

		// A rival's radio is not on this band, so the relay does not touch it; its own gang has no relay.
		ctx.True(LF_GangRadioTune.TuneTo(rivalRadio, rivalBand), "the rival's radio tunes to its band");
		ctx.Equal(baseRange, rivalRadio.GetTransceiver(0).GetRange(), "the rival gang's range is the base");
		ctx.Equal(1, LF_GangRadioRelay.Refresh(orgId, radios), "a refresh touches only the radios on the gang's band");

		// A radio tuned to the band while the relay is held takes the doubled range at once.
		BaseRadioComponent late = SpawnRadio(2);
		if (late)
		{
			ctx.True(LF_GangRadioTune.TuneTo(late, band), "a second radio tunes to the band");
			ctx.Equal(baseRange * 2, late.GetTransceiver(0).GetRange(), "a radio tuned while the relay is held has twice the base");
		}

		// A hideout that offers another perk gives no relay.
		SetPerk(anchor, LF_EHideoutPerk.PRESS);
		ctx.False(LF_GangRadioRelay.HasRelay(orgId), "a press hideout is no relay");
		SetPerk(anchor, LF_EHideoutPerk.RADIO_RELAY);

		// The lease ends: the range drops back to the base.
		ctx.True(LF_Hideout.Release(LF_TestAnnex.HIDEOUT_ID, "test release"), "the lease ends");
		ctx.False(LF_GangRadioRelay.HasRelay(orgId), "after the release the gang has no relay");
		LF_GangRadioRelay.Refresh(orgId, radios);
		ctx.Equal(baseRange, radio.GetTransceiver(0).GetRange(), "after the release the member's range is the base again");

		// A radio taken off the band gets its own range back even while the relay is held.
		ctx.True(LF_Hideout.Assign(LF_TestAnnex.HIDEOUT_ID, orgId), "the gang leases the relay hideout again");
		LF_GangRadioRelay.Refresh(orgId, radios);
		ctx.Equal(baseRange * 2, radio.GetTransceiver(0).GetRange(), "the relay is back");
		LF_GangRadioTune.Detune(radio);
		ctx.Equal(baseRange, radio.GetTransceiver(0).GetRange(), "a radio taken off the band has its own range");
		return orgId;
	}
}

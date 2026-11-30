// red-proof: `tools/cli test --no-build --red LF_Test_GangRadioRelayReload` (RedProof() skips the load sync, so a reloaded radio on the band keeps its own range and "twice the base without a tune" fails). The run prints the RED-OK line; see the PR body.
//! comms/gang-radio-relay-reload (#5322, HO-18 follow-up): the relay's doubled range is never saved, so a
//! radio that comes back (a server restart, a member rejoining) must take the range from the saved hold,
//! not from a retune. The test simulates the reload: the relay's memory is wiped, a fresh radio sits on
//! the gang's band as a loaded one does, and the load sync gives it twice its own range with no tune. A
//! radio off the band, a radio of a member of no gang and a gang with no relay stay at their own range.
//! The test moves the perk on the annex hideout's door and puts the door back at the end.
[LF_TestInfo(LF_TestTier.WORLD)]
class LF_Test_GangRadioRelayReload : LF_Test
{
	protected static const ResourceName RADIO = "{E1A5D4B878AA8980}Prefabs/Items/Equipment/Radios/Radio_R148.et";
	protected static const string FOUNDER = "gangreload-founder";

	protected ref array<IEntity> m_aSpawned = {};

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "comms/gang-radio-relay-reload";
	}

	//------------------------------------------------------------------------------------------------
	protected BaseRadioComponent SpawnRadio(int index)
	{
		IEntity entity = LF_Utils.SpawnEntityPrefab(RADIO, Vector(430 + index, 2, 126));
		if (!entity)
			return null;

		m_aSpawned.Insert(entity);
		return BaseRadioComponent.Cast(entity.FindComponent(BaseRadioComponent));
	}

	//------------------------------------------------------------------------------------------------
	//! A radio as a reload leaves it: on the band's frequency and key, its own range, no relay memory.
	protected BaseRadioComponent LoadedOnBand(int index, LF_GangRadioBand band)
	{
		BaseRadioComponent radio = SpawnRadio(index);
		if (!radio)
			return null;

		LF_ServiceRadio.Tune(radio, band.m_iFrequency);
		radio.SetEncryptionKey(band.m_sKey);
		return radio;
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

		EntitySpawnParams params = new EntitySpawnParams();
		params.TransformMode = ETransformMode.WORLD;
		params.Transform[3] = "3300 0 3300";
		IEntity anchor = GetGame().SpawnEntity(GenericEntity, GetGame().GetWorld(), params);
		ctx.NotNull(anchor, "the test door spawns");

		string orgId;
		if (anchor)
		{
			m_aSpawned.Insert(anchor);
			LF_Places.Unregister(LF_Hideout.PLACE_KIND_BASE_DOOR, LF_TestAnnex.HIDEOUT_ID);
			LF_Hideout.MarkBaseDoor(LF_TestAnnex.HIDEOUT_ID, anchor, LF_EHideoutPerk.RADIO_RELAY);
			orgId = RunReload(ctx);
		}

		if (!orgId.IsEmpty())
			LF_Hideout.Release(LF_TestAnnex.HIDEOUT_ID, "test over");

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
	protected string RunReload(LF_TestContext ctx)
	{
		LF_Organization org = LF_OrganizationManager.Create(FOUNDER, "Reload Crew " + Math.RandomInt(1000, 9999).ToString());
		ctx.NotNull(org, "the gang is founded");
		if (!org)
			return "";

		string orgId = org.GetId();
		LF_GangRadioBand band = LF_GangRadio.BandFor(orgId);
		ctx.NotNull(band, "the gang gets a band");
		if (!band)
			return orgId;

		ctx.True(LF_Hideout.Assign(LF_TestAnnex.HIDEOUT_ID, orgId), "the gang holds the relay hideout");
		ctx.True(LF_GangRadioRelay.HasRelay(orgId), "the hold gives the gang the relay");

		// The reload: the relay forgets every radio; the radio comes back on the band at its own range.
		LF_GangRadioRelay.ResetStatics();
		BaseRadioComponent loaded = LoadedOnBand(0, band);
		BaseRadioComponent offBand = SpawnRadio(1);
		BaseRadioComponent stranger = LoadedOnBand(2, band);
		ctx.True(loaded && offBand && stranger, "three R148 radios spawn");
		if (!loaded || !offBand || !stranger)
			return orgId;

		float baseRange = loaded.GetTransceiver(0).GetRange();
		ctx.True(baseRange > 0, "the radio has a range of its own");
		ctx.True(LF_GangRadioTune.IsOnBand(loaded, band), "the loaded radio is on the band");
		ctx.Equal(baseRange, loaded.GetTransceiver(0).GetRange(), "before the sync the loaded radio has its own range");

		array<BaseRadioComponent> radios = {loaded, offBand};
		int synced = 0;
		if (!RedProof())
			synced = LF_GangRadioRelay.SyncRadios(FOUNDER, radios);

		ctx.Equal(1, synced, "the sync sets only the radio on the band");
		ctx.Equal(baseRange * 2, loaded.GetTransceiver(0).GetRange(), "a reloaded radio has twice its range with no tune");
		ctx.Equal(baseRange, offBand.GetTransceiver(0).GetRange(), "a radio off the band keeps its own range");

		// A second sync keeps twice the base, never four times.
		LF_GangRadioRelay.SyncRadios(FOUNDER, radios);
		ctx.Equal(baseRange * 2, loaded.GetTransceiver(0).GetRange(), "a second sync does not stack");

		// Someone in no gang gets nothing, even carrying a radio on the band.
		array<BaseRadioComponent> strangerRadios = {stranger};
		ctx.Equal(0, LF_GangRadioRelay.SyncRadios("gangreload-nobody", strangerRadios), "a character of no gang syncs nothing");
		ctx.Equal(baseRange, stranger.GetTransceiver(0).GetRange(), "a radio of no member keeps its own range");

		// The lease is gone by the time the radio loads: the sync gives back its own range.
		ctx.True(LF_Hideout.Release(LF_TestAnnex.HIDEOUT_ID, "test release"), "the lease ends");
		LF_GangRadioRelay.SyncRadios(FOUNDER, radios);
		ctx.Equal(baseRange, loaded.GetTransceiver(0).GetRange(), "with no hold the synced radio has its own range");
		return orgId;
	}
}

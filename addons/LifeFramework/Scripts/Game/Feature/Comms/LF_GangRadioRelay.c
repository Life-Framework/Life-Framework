//------------------------------------------------------------------------------------------------
//! Gang radio relay (HO-18, #5322, epic #4146): while an organization holds a hideout whose perk is
//! LF_EHideoutPerk.RADIO_RELAY (read through LF_HideoutRegistry.HasPerk), the gang radios of its members
//! reach RELAY_FACTOR times as far; when the lease ends the range drops back to the radio's own. The core
//! gives the perk; which place carries it is the map maker's choice (the perk is set on the site's door).
//!
//! A radio keeps no relay state of its own: the first time a gang radio is tuned the server remembers its
//! own range (by entity id, never saved), and every later Apply or Refresh sets BaseRange * factor or
//! BaseRange again. LF_GangRadioTune.TuneTo applies it, Detune restores it, and a lease or release of a
//! hideout (LF_OnHideoutLeased / LF_OnHideoutReleased) refreshes the radios the members carry on the band.
//! A radio that comes back with its character (a reload, a rejoin) is set by SyncCharacter from the saved hold,
//! never from a saved range. A radio on the floor gets the right range on its next tune.
class LF_GangRadioRelay
{
	//! The relay perk multiplies the radio's own range by this (D4: "doubled").
	static const float RELAY_FACTOR = 2.0;	// lf-fixed: HO-18 "gang radio range doubled"

	protected static ref map<EntityID, float> s_mBaseRange = new map<EntityID, float>();
	protected static ref LF_GangRadioRelayListener s_Listener;

	//------------------------------------------------------------------------------------------------
	static void ResetStatics()
	{
		if (s_Listener)
		{
			LF_EventBus.Unsubscribe(LF_OnHideoutLeased, s_Listener);
			LF_EventBus.Unsubscribe(LF_OnHideoutReleased, s_Listener);
		}

		s_Listener = null;
		s_mBaseRange = new map<EntityID, float>();
	}

	//------------------------------------------------------------------------------------------------
	//! Server: subscribes the lease and release listener. Idempotent. \return True when this call subscribed.
	static bool Watch()
	{
		if (!s_Listener)
			s_Listener = new LF_GangRadioRelayListener();

		// Called on every tune; the bus warns on a second Subscribe of the same instance, and a bus reset
		// drops the listener while s_Listener lives on, so ask the bus.
		if (LF_EventBus.IsSubscribed(LF_OnHideoutLeased, s_Listener))
			return false;

		LF_EventBus.Subscribe(LF_OnHideoutLeased, s_Listener);
		if (!LF_EventBus.IsSubscribed(LF_OnHideoutReleased, s_Listener))
			LF_EventBus.Subscribe(LF_OnHideoutReleased, s_Listener);

		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! True when the organization holds a hideout that offers the relay.
	static bool HasRelay(string orgId)
	{
		if (orgId.IsEmpty())
			return false;

		return LF_HideoutRegistry.HasPerk(orgId, LF_EHideoutPerk.RADIO_RELAY);
	}

	//------------------------------------------------------------------------------------------------
	//! The range a member's gang radio has: `baseRange` as it is, or the relay's multiple of it.
	static float RangeFor(string orgId, float baseRange)
	{
		if (HasRelay(orgId))
			return baseRange * RELAY_FACTOR;

		return baseRange;
	}

	//------------------------------------------------------------------------------------------------
	//! The radio's own range, as remembered before the relay touched it (its current range when it has
	//! not been touched). 0 for a radio with no transceiver.
	static float BaseRangeOf(BaseRadioComponent radio)
	{
		if (!radio || !radio.GetOwner())
			return 0;

		BaseTransceiver transceiver = radio.GetTransceiver(0);
		if (!transceiver)
			return 0;

		float baseRange;
		if (s_mBaseRange.Find(radio.GetOwner().GetID(), baseRange))
			return baseRange;

		return transceiver.GetRange();
	}

	//------------------------------------------------------------------------------------------------
	//! Server: sets the range of a radio on the organization's band: doubled with the relay, the radio's
	//! own without. \return The range now set; 0 (logged) when the radio cannot take one.
	static float Apply(BaseRadioComponent radio, string orgId)
	{
		if (!radio || !radio.GetOwner() || !Replication.IsServer())
			return 0;

		BaseTransceiver transceiver = radio.GetTransceiver(0);
		if (!transceiver)
		{
			LF_Debug.Error(LF_GangRadio.FEATURE, "relay range refused: the radio has no transceiver");
			return 0;
		}

		Watch();
		EntityID id = radio.GetOwner().GetID();
		float baseRange;
		if (!s_mBaseRange.Find(id, baseRange))
		{
			baseRange = transceiver.GetRange();
			s_mBaseRange.Set(id, baseRange);
		}

		float range = RangeFor(orgId, baseRange);
		if (Math.AbsFloat(transceiver.GetRange() - range) >= 0.5)
		{
			transceiver.SetRange(range);
			LF_Debug.Info(LF_GangRadio.FEATURE, string.Format("relay range org=%1 relay=%2 range=%3", orgId, HasRelay(orgId), range));
		}

		return range;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: the radio leaves the gang band, so it gets its own range back.
	static void Restore(BaseRadioComponent radio)
	{
		if (!radio || !radio.GetOwner())
			return;

		EntityID id = radio.GetOwner().GetID();
		float baseRange;
		if (!s_mBaseRange.Find(id, baseRange))
			return;

		BaseTransceiver transceiver = radio.GetTransceiver(0);
		if (transceiver)
			transceiver.SetRange(baseRange);

		s_mBaseRange.Remove(id);
	}

	//------------------------------------------------------------------------------------------------
	//! Server: every radio of the list that sits on the organization's band takes the range the
	//! organization's hideouts give it now. \return How many radios were on the band.
	static int Refresh(string orgId, notnull array<BaseRadioComponent> radios)
	{
		LF_GangRadioBand band = LF_GangRadio.Find(orgId);
		if (!band)
			return 0;

		int refreshed = 0;
		foreach (BaseRadioComponent radio : radios)
		{
			if (!LF_GangRadioTune.IsOnBand(radio, band))
				continue;

			Apply(radio, orgId);
			refreshed++;
		}

		return refreshed;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: radios a member brings back (a reload, a rejoin) take the range the gang's hold gives
	//! them now, derived from the saved hold and never from a saved range. A radio that sits on the
	//! gang's band is set; one off the band, or a character in no gang, is left alone.
	//! \return How many radios were set.
	static int SyncRadios(string characterId, notnull array<BaseRadioComponent> radios)
	{
		if (characterId.IsEmpty() || radios.IsEmpty())
			return 0;

		LF_Organization org = LF_OrganizationManager.GetByCharacter(characterId);
		if (!org)
			return 0;

		int synced = Refresh(org.GetId(), radios);
		if (synced > 0)
			LF_Debug.Info(LF_GangRadio.FEATURE, string.Format("relay range synced on load org=%1 member=%2 radios=%3", org.GetId(), characterId, synced));

		return synced;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: a character spawned with its inventory back (LF_SpawnLogic.OnCharacterCreated); the
	//! gang radios it carries get the range the gang's hold gives. \return How many radios were set.
	static int SyncCharacter(IEntity character)
	{
		if (!character || !Replication.IsServer())
			return 0;

		array<BaseRadioComponent> radios = {};
		LF_ServiceRadio.FindCarried(character, radios);
		if (radios.IsEmpty())
			return 0;

		return SyncRadios(LF_OrganizationPlayer.CharacterId(character), radios);
	}

	//------------------------------------------------------------------------------------------------
	//! Server: a hideout was leased or released; the members of the organization who are online carry
	//! the radios to refresh. \return How many radios were refreshed.
	static int RefreshMembers(string orgId)
	{
		LF_Organization org = LF_OrganizationManager.Get(orgId);
		if (!org)
			return 0;

		LF_OrganizationRecord snapshot = org.ToRecord();
		if (!snapshot || !snapshot.m_aMembers)
			return 0;

		int refreshed = 0;
		foreach (LF_OrganizationMemberRecord member : snapshot.m_aMembers)
		{
			if (!member)
				continue;

			array<BaseRadioComponent> radios = {};
			LF_ServiceRadio.FindCarried(LF_OrgReplication.FindOnline(member.m_sCharacterId), radios);
			refreshed += Refresh(orgId, radios);
		}

		return refreshed;
	}
}

//------------------------------------------------------------------------------------------------
//! Bus subscriber: a hideout lease began or ended, so the holder's radio range is set again.
class LF_GangRadioRelayListener : LF_EventSubscriber
{
	override bool Handle(notnull LF_Event busEvent)
	{
		LF_OnHideoutLeased leased = LF_OnHideoutLeased.Cast(busEvent);
		if (leased)
		{
			LF_GangRadioRelay.RefreshMembers(leased.m_sOrgId);
			return true;
		}

		LF_OnHideoutReleased released = LF_OnHideoutReleased.Cast(busEvent);
		if (released)
		{
			LF_GangRadioRelay.RefreshMembers(released.m_sOrgId);
			return true;
		}

		return false;
	}
}

//------------------------------------------------------------------------------------------------
//! World-end reset of LF_GangRadioRelay's statics (LF_StaticReset finds it by reflection).
class LF_GangRadioRelay_StaticResetHook : LF_StaticResetHook
{
	override string Owner()
	{
		return "LF_GangRadioRelay";
	}

	override void Apply()
	{
		LF_GangRadioRelay.ResetStatics();
	}
}

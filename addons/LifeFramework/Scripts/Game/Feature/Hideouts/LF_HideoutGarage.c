// LF_HideoutGarage.c - the hidden garage perk of a hideout (HO-5, #5300, parent #5214, decision D4).
//
// In a hideout whose perk is GARAGE (the farm compound), a gang member with the stash right parks one
// vehicle of their own at the shed ("Park in the hidden garage") and takes it out again ("Take out").
// Parking is the public garage's store (LF_VehicleOwnership.Store): the car leaves the world, its cargo
// is captured under the vehicle id, its plate and key stay on the record. So a police stop search finds
// nothing (the car is not on the map) and a restart keeps it (the record rides the `vehicles` payload,
// the slot rides the `hideout_garage` section; both hold the stable vehicle id, never an EntityID).
// One slot per hideout: a second park is refused. Only the car's owner takes it out, so no second key
// is ever minted for another member.
//
// A car in a live hidden garage is the hideout's to hand out: the town garage neither lists, counts nor
// retrieves it (the modded LF_VehicleOwnership below). A slot is live while the Hideouts system is on,
// the site still offers GARAGE, the organization that parked it still holds the site and the parker is
// still a member. Anything else (a lost lease, a capture, the parker leaving the gang) drops the hiding
// and the car is back in the owner's town garage list, still stored: nothing is destroyed and nobody
// else drives it away. A lost lease (OnHideoutReleased) also drops the slot at once.

//------------------------------------------------------------------------------------------------
//! One parked vehicle: the `hideout_garage` section row. Fields only appended, version first.
class LF_HideoutGarageRow : Managed
{
	static const int ROW_VERSION = 1;

	int m_iVersion;
	string m_sHideoutId;
	string m_sOrgId;
	string m_sVehicleId;
	string m_sOwnerUid;
	//! The shed pad id (LF_VehicleSpawnPointComponent) the car comes out on.
	string m_sPadId;
	//! The character who parked it (a member of m_sOrgId).
	string m_sParkerId;

	//------------------------------------------------------------------------------------------------
	static LF_HideoutGarageRow Create(string hideoutId, string orgId, string vehicleId, string ownerUid, string padId, string parkerId)
	{
		LF_HideoutGarageRow row = new LF_HideoutGarageRow();
		row.m_iVersion = ROW_VERSION;
		row.m_sHideoutId = hideoutId;
		row.m_sOrgId = orgId;
		row.m_sVehicleId = vehicleId;
		row.m_sOwnerUid = ownerUid;
		row.m_sPadId = padId;
		row.m_sParkerId = parkerId;
		return row;
	}

	//------------------------------------------------------------------------------------------------
	LF_HideoutGarageRow Copy()
	{
		return Create(m_sHideoutId, m_sOrgId, m_sVehicleId, m_sOwnerUid, m_sPadId, m_sParkerId);
	}
}

//------------------------------------------------------------------------------------------------
class LF_HideoutGarage
{
	static const string FEATURE = "HideoutGarage";
	static const string TITLE = "#LF-HideoutGarage_Title";
	static const string KEY_PARKED = "#LF-HideoutGarage_Parked";
	static const string KEY_TOOK_OUT = "#LF-HideoutGarage_TookOut";
	static const string KEY_NO_PERK = "#LF-HideoutGarage_NoPerk";
	static const string KEY_REFUSED = "#LF-HideoutGarage_Refused";
	static const string KEY_FULL = "#LF-HideoutGarage_Full";
	static const string KEY_EMPTY = "#LF-HideoutGarage_Empty";
	static const string KEY_NO_CAR = "#LF-HideoutGarage_NoCar";
	static const string KEY_NOT_YOURS = "#LF-HideoutGarage_NotYours";
	static const string KEY_STORE_REFUSED = "#LF-HideoutGarage_StoreRefused";
	static const string KEY_PAD_BUSY = "#LF-HideoutGarage_PadBusy";
	//! How close the player's car must stand to the shed to be parked, in meters.
	static const float PARK_REACH = 20;	// lf-fixed: a van pulled up at the shed door with room to spare

	//! hideout id -> the parked vehicle.
	protected static ref map<string, ref LF_HideoutGarageRow> s_mSlots = new map<string, ref LF_HideoutGarageRow>();
	protected static ref LF_HideoutGarageReleaseListener s_Listener;

	//------------------------------------------------------------------------------------------------
	static void ResetStatics()
	{
		if (s_Listener)
			LF_EventBus.Unsubscribe(LF_OnHideoutReleased, s_Listener);

		s_Listener = null;
		s_mSlots = new map<string, ref LF_HideoutGarageRow>();
	}

	//------------------------------------------------------------------------------------------------
	//! Server: drop the slot when a lease ends. Idempotent, also after a bus reset.
	static bool Install()
	{
		if (!Replication.IsServer())
			return false;

		if (!s_Listener)
			s_Listener = new LF_HideoutGarageReleaseListener();

		if (LF_EventBus.IsSubscribed(LF_OnHideoutReleased, s_Listener))
			return true;

		return LF_EventBus.Subscribe(LF_OnHideoutReleased, s_Listener);
	}

	//------------------------------------------------------------------------------------------------
	//! The vehicle parked in the hideout's hidden garage, or "".
	static string ParkedAt(string hideoutId)
	{
		LF_HideoutGarageRow row = s_mSlots.Get(hideoutId);
		if (!row)
			return "";

		return row.m_sVehicleId;
	}

	//------------------------------------------------------------------------------------------------
	//! True while the slot can still hand its car back: the system is on, the site offers GARAGE, the
	//! organization that parked holds it and the parker is still one of its members.
	protected static bool Live(LF_HideoutGarageRow row)
	{
		if (!row || !LF_Systems.IsEnabled(LF_Hideout.SYSTEM))
			return false;

		if (LF_Hideout.PerkOf(row.m_sHideoutId) != LF_EHideoutPerk.GARAGE)
			return false;

		if (row.m_sOrgId.IsEmpty() || LF_Hideout.GetOwner(row.m_sHideoutId) != row.m_sOrgId)
			return false;

		LF_Organization org = LF_OrganizationManager.Get(row.m_sOrgId);
		return org && org.IsMember(row.m_sParkerId);
	}

	//------------------------------------------------------------------------------------------------
	//! True when the vehicle sits in a live hidden garage: the town garage leaves it alone. A dead slot
	//! no longer hides its car, so the owner gets it back at any town garage.
	static bool Hides(string vehicleId)
	{
		if (vehicleId.IsEmpty() || !s_mSlots)
			return false;

		foreach (string hideoutId, LF_HideoutGarageRow row : s_mSlots)
		{
			if (row && row.m_sVehicleId == vehicleId)
				return Live(row);
		}

		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: whether the character may use the hideout's hidden garage: the site offers GARAGE and the
	//! character is a member of the holder whose rank has the stash right (a prospect is refused).
	static bool Allows(string characterId, string hideoutId, out string reasonKey)
	{
		reasonKey = KEY_NO_PERK;
		if (LF_Hideout.PerkOf(hideoutId) != LF_EHideoutPerk.GARAGE)
			return false;

		if (!LF_Hideout.AllowsStash(characterId, hideoutId, false))
		{
			reasonKey = LF_Hideout.StashRefusalKey(characterId, hideoutId);
			if (reasonKey.IsEmpty())
				reasonKey = KEY_REFUSED;

			return false;
		}

		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: park ownerUid's vehicle in the hideout's hidden garage.
	//! \param characterId Who parks (membership and rank right).
	//! \param ownerUid The parker's account: only their own car is parked.
	//! \param padId The shed pad the car comes out on later.
	static bool Park(string hideoutId, string characterId, string ownerUid, string vehicleId, string padId, out string reasonKey)
	{
		if (!Replication.IsServer() || LF_Systems.Refuses(LF_Hideout.SYSTEM, "hideout garage park"))
		{
			reasonKey = KEY_REFUSED;
			return false;
		}

		if (!Allows(characterId, hideoutId, reasonKey))
		{
			LF_Debug.Info(FEATURE, string.Format("park refused hideout=%1 character=%2: %3", hideoutId, characterId, reasonKey));
			return false;
		}

		Prune(hideoutId);
		if (s_mSlots.Contains(hideoutId))
		{
			reasonKey = KEY_FULL;
			LF_Debug.Info(FEATURE, string.Format("park refused hideout=%1: %2 already holds the slot", hideoutId, ParkedAt(hideoutId)));
			return false;
		}

		if (vehicleId.IsEmpty() || ownerUid.IsEmpty() || LF_VehicleOwnership.GetOwner(vehicleId) != ownerUid)
		{
			reasonKey = KEY_NO_CAR;
			LF_Debug.Info(FEATURE, string.Format("park refused hideout=%1: '%2' is not a car of '%3'", hideoutId, vehicleId, ownerUid));
			return false;
		}

		if (!LF_VehicleOwnership.Store(vehicleId, ownerUid))
		{
			reasonKey = KEY_STORE_REFUSED;
			LF_Debug.Info(FEATURE, string.Format("park refused hideout=%1: the store of %2 was refused", hideoutId, vehicleId));
			return false;
		}

		string orgId = LF_Hideout.GetOwner(hideoutId);
		s_mSlots.Set(hideoutId, LF_HideoutGarageRow.Create(hideoutId, orgId, vehicleId, ownerUid, padId, characterId));
		reasonKey = KEY_PARKED;
		LF_Debug.Info(FEATURE, string.Format("parked %1 owner=%2 hideout=%3 org=%4 by %5", vehicleId, ownerUid, hideoutId, orgId, characterId));
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: put the parked car on the shed pad. Only its owner takes it out (the key goes to them).
	//! \param takerUid The taker's account; must own the car.
	//! \param keyHolder The taker: receives a fresh key when they hold no live one.
	static bool TakeOut(string hideoutId, string characterId, string takerUid, IEntity keyHolder, out string vehicleId, out string reasonKey)
	{
		vehicleId = "";
		if (!Replication.IsServer() || LF_Systems.Refuses(LF_Hideout.SYSTEM, "hideout garage take out"))
		{
			reasonKey = KEY_REFUSED;
			return false;
		}

		if (!Allows(characterId, hideoutId, reasonKey))
		{
			LF_Debug.Info(FEATURE, string.Format("take out refused hideout=%1 character=%2: %3", hideoutId, characterId, reasonKey));
			return false;
		}

		Prune(hideoutId);
		LF_HideoutGarageRow row = s_mSlots.Get(hideoutId);
		if (!row)
		{
			reasonKey = KEY_EMPTY;
			LF_Debug.Info(FEATURE, string.Format("take out refused hideout=%1: nothing parked", hideoutId));
			return false;
		}

		if (takerUid.IsEmpty() || takerUid != row.m_sOwnerUid)
		{
			reasonKey = KEY_NOT_YOURS;
			LF_Debug.Info(FEATURE, string.Format("take out refused hideout=%1: '%2' does not own %3", hideoutId, takerUid, row.m_sVehicleId));
			return false;
		}

		if (row.m_sPadId.IsEmpty() || !LF_VehicleOwnership.Retrieve(row.m_sVehicleId, row.m_sOwnerUid, row.m_sPadId, keyHolder))
		{
			reasonKey = KEY_PAD_BUSY;
			LF_Debug.Info(FEATURE, string.Format("take out refused hideout=%1: the pad '%2' is not clear", hideoutId, row.m_sPadId));
			return false;
		}

		LF_VehicleOwnership.ApplyCargo(row.m_sVehicleId);
		vehicleId = row.m_sVehicleId;
		s_mSlots.Remove(hideoutId);
		reasonKey = KEY_TOOK_OUT;
		LF_Debug.Info(FEATURE, string.Format("%1 took %2 out of hideout=%3", characterId, vehicleId, hideoutId));
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: the lease ended. The slot is dropped and the car stays stored, so it is back in the owner's
	//! town garage list: nothing is destroyed and whoever took the site gets nothing.
	//! \return True when a parked car was handed back.
	static bool ReturnFor(string hideoutId, string reason)
	{
		if (!Replication.IsServer() || !s_mSlots)
			return false;

		LF_HideoutGarageRow row = s_mSlots.Get(hideoutId);
		if (!row)
			return false;

		s_mSlots.Remove(hideoutId);
		LF_Debug.Info(FEATURE, string.Format("lease ended hideout=%1 (%2): %3 back in the town garage of %4 (stored %5)", hideoutId, reason, row.m_sVehicleId, row.m_sOwnerUid, LF_VehicleOwnership.IsStored(row.m_sVehicleId)));
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Drops the hideout's slot when its car is gone (scrapped), no longer stored, or the slot is dead.
	protected static void Prune(string hideoutId)
	{
		LF_HideoutGarageRow row = s_mSlots.Get(hideoutId);
		if (!row)
			return;

		if (LF_VehicleOwnership.GetOwner(row.m_sVehicleId).IsEmpty() || !LF_VehicleOwnership.IsStored(row.m_sVehicleId) || !Live(row))
		{
			LF_Debug.Warn(FEATURE, string.Format("slot of hideout=%1 dropped: %2 is gone, no longer stored, or its parker or lease is gone", hideoutId, row.m_sVehicleId));
			s_mSlots.Remove(hideoutId);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! The player's car standing within PARK_REACH of the shed, or "".
	static string CarNear(IEntity shed, string ownerUid)
	{
		if (!shed || ownerUid.IsEmpty())
			return "";

		foreach (LF_VehicleRecord record : LF_VehicleOwnership.InWorldFor(ownerUid))
		{
			IEntity vehicle = LF_VehicleOwnership.GetVehicle(record.m_sVehicleId);
			if (vehicle && vector.Distance(vehicle.GetOrigin(), shed.GetOrigin()) <= PARK_REACH)
				return record.m_sVehicleId;
		}

		return "";
	}

	//------------------------------------------------------------------------------------------------
	static array<ref LF_HideoutGarageRow> ExportAll()
	{
		array<ref LF_HideoutGarageRow> rows = new array<ref LF_HideoutGarageRow>();
		foreach (string hideoutId, LF_HideoutGarageRow row : s_mSlots)
		{
			if (row)
				rows.Insert(row.Copy());
		}

		return rows;
	}

	//------------------------------------------------------------------------------------------------
	//! Replaces the slots with rows (null empties them). Idempotent. A row with no hideout or no
	//! vehicle is skipped; a second row for one hideout keeps the first.
	//! \return Rows kept.
	static int ApplyAll(array<ref LF_HideoutGarageRow> rows)
	{
		s_mSlots = new map<string, ref LF_HideoutGarageRow>();
		if (!rows)
			return 0;

		foreach (LF_HideoutGarageRow row : rows)
		{
			if (!row || row.m_sHideoutId.IsEmpty() || row.m_sVehicleId.IsEmpty() || s_mSlots.Contains(row.m_sHideoutId))
				continue;

			s_mSlots.Set(row.m_sHideoutId, row.Copy());
		}

		return s_mSlots.Count();
	}
}

//------------------------------------------------------------------------------------------------
//! Bus subscriber: a lost lease drops the slot; the car stays stored for its owner's town garage.
class LF_HideoutGarageReleaseListener : LF_EventSubscriber
{
	override string GetName()
	{
		return "HideoutGarageRelease";
	}

	override bool Handle(notnull LF_Event busEvent)
	{
		LF_OnHideoutReleased released = LF_OnHideoutReleased.Cast(busEvent);
		if (!released)
			return false;

		LF_HideoutGarage.ReturnFor(released.m_sHideoutId, released.m_sReason);
		return true;
	}
}

//------------------------------------------------------------------------------------------------
//! A car in a live hidden garage is not the town garage's: it is neither listed, counted nor retrieved there.
modded class LF_VehicleOwnership
{
	override static array<ref LF_VehicleRecord> StoredFor(string ownerUid, bool includeHangar = false)
	{
		array<ref LF_VehicleRecord> found = super.StoredFor(ownerUid, includeHangar);
		for (int i = found.Count() - 1; i >= 0; i--)
		{
			if (LF_HideoutGarage.Hides(found[i].m_sVehicleId))
				found.Remove(i);
		}

		return found;
	}

	override static string LatestStored(string ownerUid)
	{
		array<ref LF_VehicleRecord> stored = StoredFor(ownerUid);
		if (stored.IsEmpty())
			return "";

		return stored[stored.Count() - 1].m_sVehicleId;
	}
}

//------------------------------------------------------------------------------------------------
//! Installs the release listener at game start without editing LF_GameModeRoleplay.c.
modded class LF_GameModeRoleplay
{
	protected override void OnGameStart()
	{
		super.OnGameStart();
		if (Replication.IsServer())
			LF_HideoutGarage.Install();
	}
}

//------------------------------------------------------------------------------------------------
//! World-end reset of LF_HideoutGarage's statics (LF_StaticReset finds it by reflection).
class LF_HideoutGarage_StaticResetHook : LF_StaticResetHook
{
	override string Owner()
	{
		return "LF_HideoutGarage";
	}

	override void Apply()
	{
		LF_HideoutGarage.ResetStatics();
	}
}

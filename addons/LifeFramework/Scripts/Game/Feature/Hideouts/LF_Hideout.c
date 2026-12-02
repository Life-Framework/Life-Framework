//------------------------------------------------------------------------------------------------
//! One building owned by an organization. Members unlock its door. The processing
//! machine runs only when that organization owns the hideout and has bought the
//! processing slot. A refusal is logged and the door or machine stays unused.
//!
//! The door identifier is the organization id, written onto the bound
//! LF_LockComponent. Export / Apply replace that owner and the lock flag.
//! Apply is idempotent. The game-mode serializer writes these records at version 3.
//------------------------------------------------------------------------------------------------
class LF_HideoutRecord : Managed
{
	static const int VERSION = 1;

	int m_iVersion;
	string m_sHideoutId;
	string m_sOrganizationId;
	bool m_bLocked;

	//------------------------------------------------------------------------------------------------
	static LF_HideoutRecord Create(string hideoutId, string organizationId, bool locked)
	{
		LF_HideoutRecord record();
		record.m_iVersion = VERSION;
		record.m_sHideoutId = hideoutId;
		record.m_sOrganizationId = organizationId;
		record.m_bLocked = locked;
		return record;
	}
}

//------------------------------------------------------------------------------------------------
//! Held ground on a hideout (#751, "heldground" payload, docs/architecture/record-shape-held-ground.md).
//! One row per hideout whose held ground is not the default, keyed by hideout id (a place id). The
//! holder is always the leasing organization: a row whose holder does not lease the site is dropped
//! on load (a lapsed lease or a disbanded organization loses its points). The member minimum and the
//! points per hour are owner config, never saved. A later field is a new payload, never a new member.
//------------------------------------------------------------------------------------------------
class LF_HeldGroundRow
{
	static const int VERSION = 1;

	int m_iVersion;
	string m_sHideoutId;
	string m_sHolderOrgId;
	int m_iHoldSeconds;
	int m_iHoldPoints;

	//------------------------------------------------------------------------------------------------
	static LF_HeldGroundRow Create(string hideoutId, string holderOrgId, int holdSeconds, int holdPoints)
	{
		LF_HeldGroundRow row();
		row.m_iVersion = VERSION;
		row.m_sHideoutId = hideoutId;
		row.m_sHolderOrgId = holderOrgId;
		row.m_iHoldSeconds = holdSeconds;
		row.m_iHoldPoints = holdPoints;
		return row;
	}
}

//------------------------------------------------------------------------------------------------
//! Idle clock of a hideout lease (#2573, "leaseidle" payload): the last real time (unix seconds) a
//! member of the holding organization was connected. One row per leased hideout, keyed by hideout id
//! (a place id). The limit is owner config (LF_OrgConfig.HideoutLeaseIdleDays), never saved. A later
//! field is a new payload, never a new member.
//------------------------------------------------------------------------------------------------
class LF_HideoutIdleRow
{
	static const int VERSION = 1;

	int m_iVersion;
	string m_sHideoutId;
	int m_iLastActive;

	//------------------------------------------------------------------------------------------------
	static LF_HideoutIdleRow Create(string hideoutId, int lastActive)
	{
		LF_HideoutIdleRow row();
		row.m_iVersion = VERSION;
		row.m_sHideoutId = hideoutId;
		row.m_iLastActive = lastActive;
		return row;
	}
}

//------------------------------------------------------------------------------------------------
//! How an organization holds a hideout (#2816). A BASE lease is the one it takes at the desk (the
//! one-lease limit counts these); a CAPTURED site was won by holding contested ground (#2680) and
//! never counts against that limit, so an organization keeps its base and any number of captures.
enum LF_EHideoutTenancy
{
	BASE,
	CAPTURED
}

//------------------------------------------------------------------------------------------------
//! Tenancy kind of a leased hideout (#2816, "tenancy" payload): one row per CAPTURED site, keyed by
//! hideout id (a place id). A site with no row is a base lease, so a save from before the payload
//! loads every lease as one. A later field is a new payload, never a new member.
//------------------------------------------------------------------------------------------------
class LF_HideoutTenancyRow
{
	static const int VERSION = 1;

	int m_iVersion;
	string m_sHideoutId;
	LF_EHideoutTenancy m_eKind;

	//------------------------------------------------------------------------------------------------
	static LF_HideoutTenancyRow Create(string hideoutId, LF_EHideoutTenancy kind)
	{
		LF_HideoutTenancyRow row();
		row.m_iVersion = VERSION;
		row.m_sHideoutId = hideoutId;
		row.m_eKind = kind;
		return row;
	}
}

//------------------------------------------------------------------------------------------------
class LF_HideoutState : Managed
{
	string m_sHideoutId;
	string m_sOrganizationId;
	bool m_bLocked;

	// Held ground (#751), saved in the "heldground" payload (LF_HeldGroundRow), not in "hideout".
	//! The organization the hold and points belong to; "" = nobody holds the site.
	string m_sHolderOrgId;
	//! Current uninterrupted hold, whole online seconds.
	int m_iHoldSeconds;
	//! Banked points, 0 to LF_OrgConfig.HeldGroundMaxPoints().
	int m_iHoldPoints;

	//! Unix seconds a member of the leasing organization was last connected (#2573), saved in the
	//! "leaseidle" payload (LF_HideoutIdleRow), not in "hideout"; 0 = no lease.
	int m_iLastActive;

	//! BASE (desk lease) or CAPTURED (won as contested ground, #2816), saved in the "tenancy" payload
	//! (LF_HideoutTenancyRow), not in "hideout"; meaningless while the site has no lease.
	LF_EHideoutTenancy m_eTenancy;

	//! Runtime only, never saved: the organization this site's door is registered for as its base
	//! (LF_Places "org_base", #2504); "" = none registered.
	string m_sBaseOrgId;

	//! Runtime only, never saved: the perk the base site's door offers (#5291, the door attribute; layer
	//! data, set again by every world's doors). NONE for a site no door marked as a base.
	LF_EHideoutPerk m_ePerk;

	//------------------------------------------------------------------------------------------------
	void ResetHeldGround()
	{
		m_sHolderOrgId = "";
		m_iHoldSeconds = 0;
		m_iHoldPoints = 0;
	}

	//------------------------------------------------------------------------------------------------
	bool HasDefaultHeldGround()
	{
		return m_sHolderOrgId.IsEmpty() && m_iHoldSeconds == 0 && m_iHoldPoints == 0;
	}
}

//------------------------------------------------------------------------------------------------
class LF_Hideout
{
	//! The system a server switches hideouts off with (#1075). Leases and locks already saved are kept.
	static const string SYSTEM = "Hideouts";

	//! LF_Places kind of a hideout's door (LF_HideoutDoorComponent); the id is the hideout id.
	static const string PLACE_KIND_DOOR = "HideoutDoor";

	//! LF_Places kind and id of the door of the hideout organizations lease at the desk and
	//! contraband starts from (the door's "organization hideout" attribute, #1055).
	static const string PLACE_KIND_ORG_HIDEOUT = "OrgHideout";
	static const string PLACE_ID_ORG_HIDEOUT = "primary";

	//! LF_Places kind of every door an organization can lease at the desk as its base (#3408): each
	//! door with the "organization hideout" attribute registers here under its own hideout id, so a
	//! world can place any number of base sites. The first of them is still "primary" above.
	static const string PLACE_KIND_BASE_DOOR = "HideoutBaseDoor";

	//! LF_Places kind of a door that offers a perk but is no base site (#5322): a contested site the
	//! map maker gives a perk to. Nobody leases it at the desk or a board; whoever holds it by capture
	//! (LF_Hideout.HandOver) has the perk.
	static const string PLACE_KIND_PERK_DOOR = "HideoutPerkDoor";

	//! Base leases one organization may hold at once (#5291, decision D4: two hideouts per gang). A third
	//! is refused. Captured sites (#2816) never count against it.
	static const int MAX_BASE_LEASES = 2;	// lf-fixed: D4 design rule, not a balance knob

	//! A door a member opened is relocked once no member stands this close to it (checked every sweep).
	static const float RELOCK_RADIUS_M = 40;	// lf-fixed: door safety radius, not a balance knob
	static const int RELOCK_SWEEP_MS = 15000;	// lf-fixed: sweep period of the relock check

	//! A lease idle longer than LF_OrgConfig.HideoutLeaseIdleDays() lapses (#2573); the check runs this often.
	static const int IDLE_SWEEP_MS = 300000;	// lf-fixed: sweep period of the idle-lease check, not a balance knob
	static const int DAY_SECONDS = 86400;	// lf-fixed: seconds in a day
	//! A saved clock already past the limit at load means the server was down, so no member could connect:
	//! the lease gets this much more time instead of lapsing before its members can join.
	static const int IDLE_LOAD_GRACE_S = 86400;	// lf-fixed: one day of grace after downtime

	protected static ref map<string, ref LF_HideoutState> s_mHideouts;
	protected static string s_sLastRefusal;
	protected static bool s_bRelockScheduled;
	protected static bool s_bIdleScheduled;
	protected static ref LF_HideoutEmptiedListener s_Emptied;

	//! Character id of an entity no player controls (a test fixture). A player always resolves
	//! through the account, never through this map.
	protected static ref map<EntityID, string> s_mBoundCharacters;

	//------------------------------------------------------------------------------------------------
	//! World end (LF_Hideout_StaticResetHook): forgets every lease, bound fixture and the relock timer
	//! so a same-process world reload starts empty. The next world's doors bind their sites again.
	static void ResetStatics()
	{
		CancelRelockSweep();
		CancelIdleSweep();
		s_sLastRefusal = "";
		s_mBoundCharacters = null;
		s_mHideouts = null;
		if (s_Emptied)
			LF_EventBus.Unsubscribe(LF_OnOrganizationEmptied, s_Emptied);

		s_Emptied = null;
	}

	//------------------------------------------------------------------------------------------------
	static void Reset()
	{
		CancelRelockSweep();
		s_sLastRefusal = "";
		s_mBoundCharacters = null;
		if (!s_mHideouts)
			return;

		foreach (string hideoutId, LF_HideoutState state : s_mHideouts)
		{
			if (!state)
				continue;

			state.m_sOrganizationId = "";
			state.m_eTenancy = LF_EHideoutTenancy.BASE;
			state.m_bLocked = true;
			state.m_iLastActive = 0;
			state.ResetHeldGround();
			PushLock(state);
		}
	}

	//------------------------------------------------------------------------------------------------
	static string GetLastRefusal()
	{
		return s_sLastRefusal;
	}

	//------------------------------------------------------------------------------------------------
	//! Binds a character id to an entity no player controls, so a fixture can stand in for a member.
	static void BindCharacter(IEntity entity, string characterId)
	{
		if (!entity)
			return;

		if (!s_mBoundCharacters)
			s_mBoundCharacters = new map<EntityID, string>();

		s_mBoundCharacters.Set(entity.GetID(), characterId);
	}

	//------------------------------------------------------------------------------------------------
	static string CharacterIdOf(IEntity user)
	{
		if (!user)
			return "";

		string uid = LF_Utils.GetPlayerUid(user);
		if (uid.IsEmpty())
		{
			if (s_mBoundCharacters && s_mBoundCharacters.Contains(user.GetID()))
				return s_mBoundCharacters.Get(user.GetID());

			return "";
		}

		LF_PlayerAccountManager manager = LF_PlayerAccountManager.GetInstance();
		if (!manager)
			return "";

		LF_PlayerAccount account = manager.GetAccount(uid);
		if (!account)
			return "";

		LF_PlayerCharacter character = account.GetActiveCharacter();
		if (!character)
			return "";

		return character.GetId();
	}

	//------------------------------------------------------------------------------------------------
	//! Id of the placed organization hideout, the key its state is saved under; "" when the map
	//! places none (a lease then refuses and contraband reports no owner).
	static string OrgHideoutId()
	{
		IEntity door = LF_Places.Find(PLACE_KIND_ORG_HIDEOUT, PLACE_ID_ORG_HIDEOUT);
		if (!door)
			return "";

		LF_HideoutDoorComponent component = LF_Component<LF_HideoutDoorComponent>.Find(door);
		if (!component)
			return "";

		return component.GetHideoutIdAttribute();
	}

	//------------------------------------------------------------------------------------------------
	//! Marks a door as a base site the desk leases (#3408): its door component calls this for a door
	//! with the "organization hideout" attribute. The first marked door is also the "primary" place
	//! contraband starts from; a later one takes no error for it. `perk` is the door's perk attribute
	//! (#5291), kept on the site for LF_HideoutRegistry and never saved.
	//! \return true when the door is a base site.
	static bool MarkBaseDoor(string hideoutId, IEntity door, LF_EHideoutPerk perk = LF_EHideoutPerk.NONE)
	{
		if (hideoutId.IsEmpty() || !door)
		{
			LF_Debug.Error("Hideout", "base door refused: missing hideout or entity");
			return false;
		}

		if (!LF_Places.Register(PLACE_KIND_BASE_DOOR, hideoutId, door))
			return false;

		LF_Places.Claim(PLACE_KIND_ORG_HIDEOUT, PLACE_ID_ORG_HIDEOUT, door);
		LF_HideoutState state = Ensure(hideoutId);
		state.m_ePerk = perk;
		WatchRelay(perk);
		LF_Debug.Log("Hideout", string.Format("base site hideout=%1 perk=%2", hideoutId, typename.EnumToString(LF_EHideoutPerk, perk)));
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Marks a door that is no base site as offering a perk (#5322): a contested site won only by
	//! capture. It never joins BaseSiteIds, so the desk and the lease boards never offer it; the
	//! organization that captures it (HandOver) holds the perk until the site is lost.
	//! \return true when the door now carries the site's perk.
	static bool MarkPerkDoor(string hideoutId, IEntity door, LF_EHideoutPerk perk)
	{
		if (hideoutId.IsEmpty() || !door || perk == LF_EHideoutPerk.NONE)
		{
			LF_Debug.Error("Hideout", "perk door refused: missing hideout, entity or perk");
			return false;
		}

		if (!LF_Places.Register(PLACE_KIND_PERK_DOOR, hideoutId, door))
			return false;

		LF_HideoutState state = Ensure(hideoutId);
		state.m_ePerk = perk;
		WatchRelay(perk);
		LF_Debug.Log("Hideout", string.Format("perk site hideout=%1 perk=%2 (held by capture only)", hideoutId, typename.EnumToString(LF_EHideoutPerk, perk)));
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! A relay door is on the map (#5322): the relay listens to lease and capture events from world
	//! start, not from the first radio tuned this boot, so a capture before any tune still refreshes
	//! the members' radios already on the band.
	protected static void WatchRelay(LF_EHideoutPerk perk)
	{
		if (perk == LF_EHideoutPerk.RADIO_RELAY && Replication.IsServer())
			LF_GangRadioRelay.Watch();
	}

	//------------------------------------------------------------------------------------------------
	//! The perk a site offers (#5291): NONE when no door marks the site as a base or as a perk site
	//! (MarkPerkDoor) in LF_Places.
	static LF_EHideoutPerk PerkOf(string hideoutId)
	{
		if (hideoutId.IsEmpty())
			return LF_EHideoutPerk.NONE;

		if (!LF_Places.Find(PLACE_KIND_BASE_DOOR, hideoutId) && !LF_Places.Find(PLACE_KIND_PERK_DOOR, hideoutId))
			return LF_EHideoutPerk.NONE;

		LF_HideoutState state = Find(hideoutId);
		if (!state)
			return LF_EHideoutPerk.NONE;

		return state.m_ePerk;
	}

	//------------------------------------------------------------------------------------------------
	//! Every base site the desk can lease, by hideout id: the primary first, then the rest by id.
	//! \return how many were added to into.
	static int BaseSiteIds(notnull array<string> into)
	{
		array<string> ids = {};
		if (s_mHideouts)
		{
			foreach (string hideoutId, LF_HideoutState state : s_mHideouts)
			{
				if (LF_Places.Find(PLACE_KIND_BASE_DOOR, hideoutId))
					ids.Insert(hideoutId);
			}
		}

		ids.Sort();
		string primary = OrgHideoutId();
		int at = ids.Find(primary);
		if (at > 0)
		{
			ids.Remove(at);
			ids.InsertAt(primary, 0);
		}

		foreach (string id : ids)
		{
			into.Insert(id);
		}

		return ids.Count();
	}

	//------------------------------------------------------------------------------------------------
	//! The base site the desk offers an organization (#3408): the base it already leases, else the
	//! first free base site, else the primary (the desk then refuses it as taken). A site whose holder
	//! no longer exists counts as free, as LF_OrgHideoutLease.StateFor does. "" when the map places none.
	static string BaseSiteFor(string organizationId)
	{
		string held = HideoutOf(organizationId);
		if (!held.IsEmpty())
			return held;

		array<string> ids = {};
		BaseSiteIds(ids);
		foreach (string id : ids)
		{
			string owner = GetOwner(id);
			if (owner.IsEmpty() || !LF_OrganizationManager.Get(owner))
				return id;
		}

		if (!ids.IsEmpty())
			return ids[0];

		return OrgHideoutId();
	}

	//------------------------------------------------------------------------------------------------
	//! BaseSiteFor the organization of a character; the primary when the character has none (the
	//! desk then refuses with "no organization").
	static string BaseSiteForCharacter(string characterId)
	{
		LF_Organization org = LF_OrganizationManager.GetByCharacter(characterId);
		if (!org)
			return OrgHideoutId();

		return BaseSiteFor(org.GetId());
	}

	//------------------------------------------------------------------------------------------------
	static void BindDoor(string hideoutId, IEntity door)
	{
		if (!Replication.IsServer())
			return;

		if (hideoutId.IsEmpty() || !door)
		{
			Refuse("door bind refused: missing hideout or entity");
			return;
		}

		LF_LockComponent lock = LF_Component<LF_LockComponent>.Find(door);
		if (!lock)
		{
			Refuse(string.Format("door of hideout %1 has no LF_LockComponent", hideoutId));
			return;
		}

		// The door is found again by component under the hideout id, never by its entity name.
		if (!LF_Places.Register(PLACE_KIND_DOOR, hideoutId, door))
		{
			Refuse(string.Format("door bind refused: hideout %1 already has a door", hideoutId));
			return;
		}

		LF_HideoutState state = Ensure(hideoutId);
		if (!state.m_sOrganizationId.IsEmpty())
		{
			PushLock(state);
			LF_Debug.Log("Hideout", string.Format("door bound hideout=%1 owner=%2", hideoutId, state.m_sOrganizationId));
			return;
		}

		state.m_bLocked = lock.IsLocked();
		LF_Debug.Log("Hideout", string.Format("door bound hideout=%1", hideoutId));
	}

	//------------------------------------------------------------------------------------------------
	//! Leases a free site to an organization as its base (the desk lease). An organization holds up to
	//! MAX_BASE_LEASES bases (#5291): one more is refused. Captured sites (HandOver) do not count against that.
	static bool Assign(string hideoutId, string organizationId)
	{
		return AssignAs(hideoutId, organizationId, LF_EHideoutTenancy.BASE);
	}

	//------------------------------------------------------------------------------------------------
	//! True when leasing this site would be the organization's third base lease (MAX_BASE_LEASES): the
	//! site is not one it already holds and it already holds the most. The lease board reads it to say
	//! so instead of the generic refusal (#5261 round 5b).
	static bool AtBaseLeaseCap(string organizationId, string hideoutId)
	{
		if (GetOwner(hideoutId) == organizationId)
			return false;

		array<string> bases = {};
		return BaseLeasesOf(organizationId, bases) >= MAX_BASE_LEASES;
	}

	//------------------------------------------------------------------------------------------------
	protected static bool AssignAs(string hideoutId, string organizationId, LF_EHideoutTenancy tenancy)
	{
		if (!Server())
			return false;

		if (LF_Systems.Refuses(SYSTEM, "hideout lease " + hideoutId))
			return false;

		if (hideoutId.IsEmpty() || organizationId.IsEmpty())
		{
			Refuse("assign refused: empty id");
			return false;
		}

		LF_Organization org = LF_OrganizationManager.Get(organizationId);
		if (!org)
		{
			Refuse("assign refused: no organization");
			return false;
		}

		// Two base leases per gang (#5291, D4); a site the organization already leases is no new one.
		if (tenancy == LF_EHideoutTenancy.BASE && AtBaseLeaseCap(organizationId, hideoutId))
		{
			Refuse(string.Format("assign refused: organization already leases %1 hideouts, the cap", MAX_BASE_LEASES));
			return false;
		}

		LF_HideoutState state = Ensure(hideoutId);
		if (!state.m_sOrganizationId.IsEmpty() && state.m_sOrganizationId != organizationId)
		{
			Refuse("assign refused: hideout already owned");
			return false;
		}

		if (state.m_sOrganizationId != organizationId || state.m_iLastActive <= 0)
			state.m_iLastActive = System.GetUnixTime();

		// A lease the organization already holds keeps its kind; only a new lease takes the one asked for.
		bool newLease = state.m_sOrganizationId != organizationId;
		if (newLease)
			state.m_eTenancy = tenancy;

		state.m_sOrganizationId = organizationId;
		PushLock(state);
		LF_Debug.Log("Hideout", string.Format("assigned hideout=%1 org=%2 tenancy=%3", hideoutId, organizationId, typename.EnumToString(LF_EHideoutTenancy, state.m_eTenancy)));
		LF_EventBus.Publish(LF_OnHideoutLeaseChanged.Create(hideoutId, organizationId, true));	// #2834: an open ledger refreshes
		if (newLease)
			LF_EventBus.Publish(LF_OnHideoutLeased.Create(hideoutId, organizationId));	// #5291: the HO perks subscribe
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Ends a lease (server): the site has no owner, locks, and loses its held ground (#751: points
	//! are lost when the lease lapses).
	//! \return False when the site has no lease.
	static bool Release(string hideoutId, string reason = "released")
	{
		if (!Server())
			return false;

		LF_HideoutState state = Find(hideoutId);
		if (!state || state.m_sOrganizationId.IsEmpty())
		{
			Refuse("release refused: hideout not leased");
			return false;
		}

		string organizationId = state.m_sOrganizationId;
		state.m_sOrganizationId = "";
		state.m_eTenancy = LF_EHideoutTenancy.BASE;
		state.m_bLocked = true;
		state.m_iLastActive = 0;
		state.ResetHeldGround();
		PushLock(state);
		LF_Debug.Info("Hideout", string.Format("released hideout=%1 org=%2 reason=%3", hideoutId, organizationId, reason));

		// The organization's other base lease (#5291, two per gang) takes the org_base place this one gave up.
		PushLock(Find(OrgBaseSiteOf(organizationId)));
		LF_EventBus.Publish(LF_OnHideoutLeaseChanged.Create(hideoutId, organizationId, false));	// #2834: an open ledger refreshes
		LF_EventBus.Publish(LF_OnHideoutReleased.Create(hideoutId, organizationId, reason));	// #5291: the HO perks subscribe
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Hands a site to another organization (server; a contested-site capture, #2680): the old lease
	//! is released with `reason` (its held ground goes with it), the new organization leases the site
	//! and its held ground starts at zero. The site is held as CAPTURED (#2816): it never counts against
	//! the base-lease cap (MAX_BASE_LEASES), so an organization with a base captures any number of sites. Checked before
	//! anything changes, so a refusal leaves the old lease standing: the new organization must exist
	//! and the hideout system must be on.
	//! \return False when refused (GetLastRefusal says why).
	static bool HandOver(string hideoutId, string organizationId, string reason)
	{
		if (!Server())
			return false;

		if (hideoutId.IsEmpty() || !LF_OrganizationManager.Get(organizationId))
		{
			Refuse("hand-over refused: no organization");
			return false;
		}

		if (LF_Systems.Refuses(SYSTEM, "hideout hand-over " + hideoutId))
			return false;

		string previous = GetOwner(hideoutId);
		if (previous == organizationId)
			return SetHeldGround(hideoutId, organizationId, 0, 0);

		if (!previous.IsEmpty())
			Release(hideoutId, reason);

		if (!AssignAs(hideoutId, organizationId, LF_EHideoutTenancy.CAPTURED))
			return false;

		return SetHeldGround(hideoutId, organizationId, 0, 0);
	}

	//------------------------------------------------------------------------------------------------
	//! Server: an organization with no member left (LF_OnOrganizationEmptied, #2571) holds nothing:
	//! every site it leases is released.
	//! \return How many sites were released.
	static int ReleaseAllOf(string organizationId, string reason)
	{
		if (!s_mHideouts || organizationId.IsEmpty())
			return 0;

		array<string> sites = {};
		foreach (string hideoutId, LF_HideoutState state : s_mHideouts)
		{
			if (state && state.m_sOrganizationId == organizationId)
				sites.Insert(hideoutId);
		}

		int released;
		foreach (string site : sites)
		{
			if (Release(site, reason))
				released++;
		}

		return released;
	}

	//------------------------------------------------------------------------------------------------
	//! Subscribes the empty-organization release to the bus. Idempotent: the bus refuses a second
	//! subscription of the same subscriber, and the subscriber is kept for the world's life.
	protected static void WatchEmptiedOrganizations()
	{
		if (!s_Emptied)
			s_Emptied = new LF_HideoutEmptiedListener();

		// The bus warns on a second Subscribe of the same instance, so ask it first.
		if (LF_EventBus.IsSubscribed(LF_OnOrganizationEmptied, s_Emptied))
			return;

		LF_EventBus.Subscribe(LF_OnOrganizationEmptied, s_Emptied);
	}

	//------------------------------------------------------------------------------------------------
	static string GetOwner(string hideoutId)
	{
		LF_HideoutState state = Find(hideoutId);
		if (!state)
			return "";

		return state.m_sOrganizationId;
	}

	//------------------------------------------------------------------------------------------------
	static bool IsLocked(string hideoutId)
	{
		LF_HideoutState state = Find(hideoutId);
		if (!state)
			return true;

		return state.m_bLocked;
	}

	//------------------------------------------------------------------------------------------------
	static bool TryUnlock(string characterId, string hideoutId)
	{
		if (!AllowsUnlock(characterId, hideoutId, true))
			return false;

		LF_HideoutState state = Ensure(hideoutId);
		state.m_bLocked = false;
		PushLock(state);
		LF_Debug.Log("Hideout", string.Format("door unlocked hideout=%1 character=%2", hideoutId, characterId));
		ScheduleRelockSweep();
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: relocks a site's door when no member of the owning organization stands within
	//! RELOCK_RADIUS_M of it, so a door a member opened does not stay open for everyone once they leave.
	//! \param membersNear Members in reach of the door; a negative number counts them in the world.
	//! \return True when the door was relocked.
	static bool RelockIfAbandoned(string hideoutId, int membersNear = -1)
	{
		if (!Server())
			return false;

		LF_HideoutState state = Find(hideoutId);
		if (!state || state.m_bLocked || state.m_sOrganizationId.IsEmpty())
			return false;

		if (membersNear < 0)
			membersNear = CountMembersNear(state);

		if (membersNear > 0)
			return false;

		state.m_bLocked = true;
		PushLock(state);
		LF_Debug.Info("Hideout", string.Format("door relocked hideout=%1: no member is near it", hideoutId));
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Members of the site's owner standing within RELOCK_RADIUS_M of its door, counted on the server.
	protected static int CountMembersNear(LF_HideoutState state)
	{
		IEntity door = LF_Places.Find(PLACE_KIND_DOOR, state.m_sHideoutId);
		PlayerManager players = GetGame().GetPlayerManager();
		LF_Organization org = LF_OrganizationManager.Get(state.m_sOrganizationId);
		if (!door || !players || !org)
			return 0;

		array<int> playerIds = {};
		players.GetPlayers(playerIds);
		int near;
		foreach (int playerId : playerIds)
		{
			IEntity body = players.GetPlayerControlledEntity(playerId);
			if (!body || vector.Distance(body.GetOrigin(), door.GetOrigin()) > RELOCK_RADIUS_M)
				continue;

			string characterId = CharacterIdOf(body);
			if (!characterId.IsEmpty() && org.IsMember(characterId))
				near++;
		}

		return near;
	}

	//------------------------------------------------------------------------------------------------
	protected static void ScheduleRelockSweep()
	{
		if (s_bRelockScheduled || !GetGame() || !GetGame().GetCallqueue())
			return;

		s_bRelockScheduled = true;
		GetGame().GetCallqueue().CallLater(RelockSweep, RELOCK_SWEEP_MS, false);
	}

	//------------------------------------------------------------------------------------------------
	//! True while a relock sweep is queued (tests read it).
	static bool IsRelockScheduled()
	{
		return s_bRelockScheduled;
	}

	//------------------------------------------------------------------------------------------------
	protected static void CancelRelockSweep()
	{
		if (s_bRelockScheduled && GetGame() && GetGame().GetCallqueue())
			GetGame().GetCallqueue().Remove(RelockSweep);

		s_bRelockScheduled = false;
	}

	//------------------------------------------------------------------------------------------------
	//! One pass over the open doors; it schedules itself again while any door stays open.
	protected static void RelockSweep()
	{
		s_bRelockScheduled = false;
		if (!s_mHideouts)
			return;

		bool stillOpen;
		foreach (string hideoutId, LF_HideoutState state : s_mHideouts)
		{
			if (!state || state.m_bLocked || state.m_sOrganizationId.IsEmpty())
				continue;

			if (!RelockIfAbandoned(hideoutId))
				stillOpen = true;
		}

		if (stillOpen)
			ScheduleRelockSweep();
	}

	//------------------------------------------------------------------------------------------------
	static bool LockDoor(string characterId, string hideoutId)
	{
		if (!AllowsUnlock(characterId, hideoutId, true))
			return false;

		LF_HideoutState state = Ensure(hideoutId);
		state.m_bLocked = true;
		PushLock(state);
		LF_Debug.Log("Hideout", string.Format("door locked hideout=%1 character=%2", hideoutId, characterId));
		return true;
	}

	//------------------------------------------------------------------------------------------------
	static bool AllowsUnlock(string characterId, string hideoutId, bool report)
	{
		if (!Server())
			return false;

		if (LF_Systems.Refuses(SYSTEM, "hideout door " + hideoutId))
			return false;

		if (characterId.IsEmpty())
		{
			if (report)
				Refuse("door refused: not a member");
			return false;
		}

		LF_HideoutState state = Find(hideoutId);
		if (!state || state.m_sOrganizationId.IsEmpty())
		{
			if (report)
				Refuse("door refused: hideout has no owner");
			return false;
		}

		LF_Organization org = LF_OrganizationManager.Get(state.m_sOrganizationId);
		if (!org || !org.IsMember(characterId))
		{
			if (report)
				Refuse("door refused: not a member");
			return false;
		}

		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: whether the character may use the hideout stash. Membership of the owning organization
	//! and the rank's stash right are the key: the door's lock state (breached or open) does not matter.
	static bool AllowsStash(string characterId, string hideoutId, bool report)
	{
		if (!Server())
			return false;

		if (LF_Systems.Refuses(SYSTEM, "hideout stash " + hideoutId))
			return false;

		LF_HideoutState state = Find(hideoutId);
		if (!state || state.m_sOrganizationId.IsEmpty())
		{
			if (report)
				Refuse(string.Format("stash refused: hideout %1 has no owner", hideoutId));
			return false;
		}

		LF_Organization org = LF_OrganizationManager.Get(state.m_sOrganizationId);
		if (characterId.IsEmpty() || !org || !org.IsMember(characterId))
		{
			if (report)
				Refuse("stash refused: not a member");
			return false;
		}

		// The rank's stash right (LF_EOrganizationPermission.USE_STASH): every shipped rung has it, and an
		// owner who takes it off a rank in the config shuts that rank out of the stash.
		if (!org.Allows(characterId, LF_EOrganizationPermission.USE_STASH))
		{
			if (report)
				Refuse("stash refused: the rank lacks the stash right");
			return false;
		}

		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! The toast key for a refused stash open (#4546): no owner, the prospect words for a gang
	//! prospect, otherwise "not a member".
	static string StashRefusalKey(string characterId, string hideoutId)
	{
		string orgId = GetOwner(hideoutId);
		if (orgId.IsEmpty())
			return "#LF-HideoutStash_NoOwner";

		LF_Organization org = LF_OrganizationManager.Get(orgId);
		if (org)
		{
			string prospect = LF_OrgProspect.RefusalFor(org, characterId, LF_EOrganizationPermission.USE_STASH);
			if (!prospect.IsEmpty())
				return prospect;
		}

		return "#LF-HideoutStash_NotMember";
	}

	//------------------------------------------------------------------------------------------------
	static bool CanProcess(string characterId, string hideoutId)
	{
		return EvaluateProcess(characterId, hideoutId, true);
	}

	//------------------------------------------------------------------------------------------------
	static bool CanProcessUser(IEntity user, string hideoutId)
	{
		string characterId = CharacterIdOf(user);
		if (characterId.IsEmpty())
		{
			Refuse("process refused: no character");
			return false;
		}

		return CanProcess(characterId, hideoutId);
	}

	//------------------------------------------------------------------------------------------------
	static array<ref LF_HideoutRecord> ExportAll()
	{
		array<ref LF_HideoutRecord> records = new array<ref LF_HideoutRecord>();
		if (!s_mHideouts)
			return records;

		foreach (string hideoutId, LF_HideoutState state : s_mHideouts)
		{
			if (!state || state.m_sOrganizationId.IsEmpty())
				continue;

			records.Insert(LF_HideoutRecord.Create(state.m_sHideoutId, state.m_sOrganizationId, state.m_bLocked));
		}

		return records;
	}

	//------------------------------------------------------------------------------------------------
	static void ApplyAll(notnull array<ref LF_HideoutRecord> records)
	{
		// Every site loads unheld; the "heldground" payload (#751) puts the held ground back. A save
		// from before it never reaches that payload, so this is what an old save loads with.
		if (s_mHideouts)
		{
			foreach (string heldId, LF_HideoutState held : s_mHideouts)
			{
				if (held)
					held.ResetHeldGround();
			}
		}

		set<string> loaded = new set<string>();
		bool anyOpen = false;
		foreach (LF_HideoutRecord record : records)
		{
			if (!record)
				continue;

			if (record.m_iVersion < 1 || record.m_sHideoutId.IsEmpty() || record.m_sOrganizationId.IsEmpty())
			{
				LF_Debug.Error("Hideout", "load skipped a record with no id or version");
				continue;
			}

			loaded.Insert(record.m_sHideoutId);
			LF_HideoutState state = Ensure(record.m_sHideoutId);
			state.m_sOrganizationId = record.m_sOrganizationId;
			// Every lease loads as a base; the "tenancy" payload (#2816) marks the captured ones.
			state.m_eTenancy = LF_EHideoutTenancy.BASE;
			state.m_bLocked = record.m_bLocked;
			// Every lease loads with its clock at "now"; the "leaseidle" payload (#2573) puts the saved time
			// back. A save from before it never reaches that payload, so no lease lapses on the first boot after.
			state.m_iLastActive = System.GetUnixTime();
			PushLock(state);
			if (!state.m_bLocked)
				anyOpen = true;
		}

		// A gate saved open has no member at it after a restart; only TryUnlock started the sweep, so it
		// stayed open for anyone until a member next used it. The sweep relocks it once nobody is near.
		if (anyOpen)
			ScheduleRelockSweep();

		// Idempotent: a site leased live but absent from the save is unleased by this load, as a
		// fresh load would have left it.
		if (!s_mHideouts)
			return;

		foreach (string leasedId, LF_HideoutState leased : s_mHideouts)
		{
			if (!leased || leased.m_sOrganizationId.IsEmpty() || loaded.Contains(leasedId))
				continue;

			LF_Debug.Info("Hideout", string.Format("load released hideout=%1: the save has no lease for it", leasedId));
			leased.m_sOrganizationId = "";
			leased.m_eTenancy = LF_EHideoutTenancy.BASE;
			leased.m_bLocked = true;
			leased.m_iLastActive = 0;
			leased.ResetHeldGround();
			PushLock(leased);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! The "tenancy" payload (#2816): one row per CAPTURED site. A base lease writes no row.
	static array<ref LF_HideoutTenancyRow> ExportTenancy()
	{
		array<ref LF_HideoutTenancyRow> rows = new array<ref LF_HideoutTenancyRow>();
		if (!s_mHideouts)
			return rows;

		foreach (string hideoutId, LF_HideoutState state : s_mHideouts)
		{
			if (!state || state.m_sOrganizationId.IsEmpty() || state.m_eTenancy != LF_EHideoutTenancy.CAPTURED)
				continue;

			rows.Insert(LF_HideoutTenancyRow.Create(state.m_sHideoutId, state.m_eTenancy));
		}

		return rows;
	}

	//------------------------------------------------------------------------------------------------
	//! Replaces the tenancy of every lease: each starts as a base, then each row marks its site
	//! captured. Runs after "hideout" in the same load. A row whose site has no lease is dropped
	//! (logged); a bad row never stops the others. Every lease's base registration is then redone, so a
	//! captured site never keeps the organization's base place. Idempotent.
	//! \return The number of rows applied.
	static int ApplyTenancy(array<ref LF_HideoutTenancyRow> rows)
	{
		if (s_mHideouts)
		{
			foreach (string hideoutId, LF_HideoutState state : s_mHideouts)
			{
				if (state)
					state.m_eTenancy = LF_EHideoutTenancy.BASE;
			}
		}

		int applied = 0;
		if (rows)
		{
			foreach (LF_HideoutTenancyRow row : rows)
			{
				if (!row || row.m_iVersion < 1 || row.m_sHideoutId.IsEmpty())
				{
					LF_Debug.Error("Hideout", "tenancy load skipped a row with no id or version");
					continue;
				}

				LF_HideoutState site = Find(LF_SaveIds.Resolve(LF_SaveIds.KIND_PLACE, row.m_sHideoutId));
				if (!site || site.m_sOrganizationId.IsEmpty())
				{
					LF_Debug.Warn("Hideout", string.Format("tenancy of %1 dropped: the site has no lease", row.m_sHideoutId));
					continue;
				}

				site.m_eTenancy = row.m_eKind;
				applied++;
			}
		}

		ResyncBases();
		return applied;
	}

	//------------------------------------------------------------------------------------------------
	//! Redoes every lease's base registration: captured sites first (they release the base place a
	//! load gave them), then the rest.
	protected static void ResyncBases()
	{
		if (!s_mHideouts)
			return;

		foreach (string capturedId, LF_HideoutState captured : s_mHideouts)
		{
			if (captured && captured.m_eTenancy == LF_EHideoutTenancy.CAPTURED)
				PushLock(captured);
		}

		foreach (string leasedId, LF_HideoutState leased : s_mHideouts)
		{
			if (leased && leased.m_eTenancy != LF_EHideoutTenancy.CAPTURED)
				PushLock(leased);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! True when the site is leased as captured ground (#2816), false for a base lease or no lease.
	static bool IsCaptured(string hideoutId)
	{
		LF_HideoutState state = Find(hideoutId);
		return state && !state.m_sOrganizationId.IsEmpty() && state.m_eTenancy == LF_EHideoutTenancy.CAPTURED;
	}

	//------------------------------------------------------------------------------------------------
	//! Every site an organization leases, its base and its captures (#2816); the ledger and board read it.
	//! \param capturedOnly True for the captured sites alone.
	static array<string> SitesOf(string organizationId, bool capturedOnly = false)
	{
		array<string> sites = {};
		if (!s_mHideouts || organizationId.IsEmpty())
			return sites;

		foreach (string hideoutId, LF_HideoutState state : s_mHideouts)
		{
			if (!state || state.m_sOrganizationId != organizationId)
				continue;

			if (capturedOnly && state.m_eTenancy != LF_EHideoutTenancy.CAPTURED)
				continue;

			sites.Insert(hideoutId);
		}

		return sites;
	}

	//------------------------------------------------------------------------------------------------
	//! The "leaseidle" payload (#2573): the idle clock of every leased hideout.
	static array<ref LF_HideoutIdleRow> ExportIdle()
	{
		array<ref LF_HideoutIdleRow> rows = new array<ref LF_HideoutIdleRow>();
		if (!s_mHideouts)
			return rows;

		foreach (string hideoutId, LF_HideoutState state : s_mHideouts)
		{
			if (!state || state.m_sOrganizationId.IsEmpty() || state.m_iLastActive <= 0)
				continue;

			rows.Insert(LF_HideoutIdleRow.Create(state.m_sHideoutId, state.m_iLastActive));
		}

		return rows;
	}

	//------------------------------------------------------------------------------------------------
	//! Puts each saved idle clock back on its leased site (runs after "hideout" in the same load, which
	//! seeded every lease at "now"). A row whose site has no lease is dropped; a stamp in the future
	//! reads as now; a stamp already past the limit means the server was down, so the lease gets
	//! IDLE_LOAD_GRACE_S more instead of lapsing before its members can connect. Idempotent.
	//! \return The number of rows applied.
	static int ApplyIdle(array<ref LF_HideoutIdleRow> rows)
	{
		if (!rows)
			return 0;

		int now = System.GetUnixTime();
		int limit = LF_OrgConfig.HideoutLeaseIdleDays() * DAY_SECONDS;
		int applied = 0;
		foreach (LF_HideoutIdleRow row : rows)
		{
			if (!row || row.m_iVersion < 1 || row.m_sHideoutId.IsEmpty())
			{
				LF_Debug.Error("Hideout", "idle load skipped a row with no id or version");
				continue;
			}

			LF_HideoutState state = Find(LF_SaveIds.Resolve(LF_SaveIds.KIND_PLACE, row.m_sHideoutId));
			if (!state || state.m_sOrganizationId.IsEmpty())
			{
				LF_Debug.Warn("Hideout", string.Format("idle clock of %1 dropped: the site has no lease", row.m_sHideoutId));
				continue;
			}

			int lastActive = row.m_iLastActive;
			if (lastActive <= 0 || lastActive > now)
				lastActive = now;

			if (limit > 0 && now - lastActive > limit)
			{
				LF_Debug.Warn("Hideout", string.Format("idle clock of %1 is %2 days old at load (server downtime): the lease gets one more day", state.m_sHideoutId, (now - lastActive) / DAY_SECONDS));
				lastActive = now - limit + IDLE_LOAD_GRACE_S;
			}

			state.m_iLastActive = lastActive;
			applied++;
		}

		return applied;
	}

	//------------------------------------------------------------------------------------------------
	//! Unix seconds a member of the site's leasing organization was last seen connected; 0 = no lease.
	static int LastActiveOf(string hideoutId)
	{
		LF_HideoutState state = Find(hideoutId);
		if (!state || state.m_sOrganizationId.IsEmpty())
			return 0;

		return state.m_iLastActive;
	}

	//------------------------------------------------------------------------------------------------
	//! Sets a leased site's idle clock (server): the seam the sweep tests and the load use.
	//! \return False when the site has no lease.
	static bool SetLastActive(string hideoutId, int lastActive)
	{
		if (!Server())
			return false;

		LF_HideoutState state = Find(hideoutId);
		if (!state || state.m_sOrganizationId.IsEmpty())
			return false;

		state.m_iLastActive = lastActive;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: one pass over the leases (#2573). A lease whose organization has a member connected restarts
	//! its clock at `now`; any other lease idle longer than LF_OrgConfig.HideoutLeaseIdleDays() is
	//! released (0 days = never). Logs `released hideout=<id> org=<org> reason=idle <n> days`.
	//! \param nowUnix Unix seconds to judge by; 0 reads the clock.
	//! \param online Character ids counted as connected; null reads the connected players.
	//! \return How many leases were released.
	static int SweepIdle(int nowUnix = 0, array<string> online = null)
	{
		if (!Replication.IsServer() || !s_mHideouts)
			return 0;

		// A server that switched hideouts off keeps its leases as saved (#1075).
		if (!LF_Systems.IsEnabled(SYSTEM))
			return 0;

		int now = nowUnix;
		if (now <= 0)
			now = System.GetUnixTime();

		array<string> connected = online;
		ref array<string> read;
		if (!connected)
		{
			read = new array<string>();
			CollectOnlineCharacters(read);
			connected = read;
		}

		int limit = LF_OrgConfig.HideoutLeaseIdleDays() * DAY_SECONDS;
		array<string> lapsed = {};
		array<int> idleDays = {};
		foreach (string hideoutId, LF_HideoutState state : s_mHideouts)
		{
			if (!state || state.m_sOrganizationId.IsEmpty())
				continue;

			if (AnyMemberOnline(state.m_sOrganizationId, connected) || state.m_iLastActive <= 0)
			{
				state.m_iLastActive = now;
				continue;
			}

			if (limit > 0 && now - state.m_iLastActive > limit)
			{
				lapsed.Insert(hideoutId);
				idleDays.Insert((now - state.m_iLastActive) / DAY_SECONDS);
			}
		}

		int released;
		foreach (int index, string lapsedId : lapsed)
		{
			if (Release(lapsedId, string.Format("idle %1 days", idleDays.Get(index))))
				released++;
		}

		return released;
	}

	//------------------------------------------------------------------------------------------------
	//! True when a member of the organization is in `online`.
	protected static bool AnyMemberOnline(string organizationId, notnull array<string> online)
	{
		LF_Organization org = LF_OrganizationManager.Get(organizationId);
		if (!org)
			return false;

		foreach (string characterId : online)
		{
			if (org.IsMember(characterId))
				return true;
		}

		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: the active character id of every connected player.
	protected static void CollectOnlineCharacters(notnull array<string> online)
	{
		PlayerManager players = GetGame().GetPlayerManager();
		if (!players)
			return;

		array<int> playerIds = {};
		players.GetPlayers(playerIds);
		foreach (int playerId : playerIds)
		{
			string characterId = CharacterIdOf(players.GetPlayerControlledEntity(playerId));
			if (!characterId.IsEmpty())
				online.Insert(characterId);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected static void ScheduleIdleSweep()
	{
		if (s_bIdleScheduled || !Replication.IsServer() || !GetGame() || !GetGame().GetCallqueue())
			return;

		s_bIdleScheduled = true;
		GetGame().GetCallqueue().CallLater(IdleSweepTick, IDLE_SWEEP_MS, false);
	}

	//------------------------------------------------------------------------------------------------
	protected static void CancelIdleSweep()
	{
		if (s_bIdleScheduled && GetGame() && GetGame().GetCallqueue())
			GetGame().GetCallqueue().Remove(IdleSweepTick);

		s_bIdleScheduled = false;
	}

	//------------------------------------------------------------------------------------------------
	//! The timed sweep: one pass, then it queues itself again for the life of the world.
	protected static void IdleSweepTick()
	{
		s_bIdleScheduled = false;
		SweepIdle();
		ScheduleIdleSweep();
	}

	//------------------------------------------------------------------------------------------------
	//! The "heldground" payload (#751): one row per hideout whose held ground is not the default.
	//! An unheld site writes no row.
	static array<ref LF_HeldGroundRow> ExportHeldGround()
	{
		array<ref LF_HeldGroundRow> rows = new array<ref LF_HeldGroundRow>();
		if (!s_mHideouts)
			return rows;

		foreach (string hideoutId, LF_HideoutState state : s_mHideouts)
		{
			if (!state || state.HasDefaultHeldGround())
				continue;

			rows.Insert(LF_HeldGroundRow.Create(state.m_sHideoutId, state.m_sHolderOrgId, state.m_iHoldSeconds, state.m_iHoldPoints));
		}

		return rows;
	}

	//------------------------------------------------------------------------------------------------
	//! Replaces the held ground of every hideout: each starts unheld, then each row is written onto its
	//! site. Runs after "organizations" and "hideout" in the same load. A row is dropped (logged) when
	//! its site has no lease, when its organization is gone, or when that organization no longer
	//! leases the site; bad numbers are corrected; one bad row never stops the others. Idempotent.
	//! \return The number of rows applied.
	static int ApplyHeldGround(array<ref LF_HeldGroundRow> rows)
	{
		if (s_mHideouts)
		{
			foreach (string hideoutId, LF_HideoutState state : s_mHideouts)
			{
				if (state)
					state.ResetHeldGround();
			}
		}

		if (!rows)
			return 0;

		int applied = 0;
		foreach (LF_HeldGroundRow row : rows)
		{
			if (!row || row.m_iVersion < 1 || row.m_sHideoutId.IsEmpty())
			{
				LF_Debug.Error("Hideout", "held ground load skipped a row with no id or version");
				continue;
			}

			if (SetHeldGround(row.m_sHideoutId, row.m_sHolderOrgId, row.m_iHoldSeconds, row.m_iHoldPoints))
				applied++;
		}

		return applied;
	}

	//------------------------------------------------------------------------------------------------
	//! Sets one site's held ground (server). The writer is the scoring tick (#751 behaviour); bad
	//! values are corrected as on load. An empty holder clears the site.
	//! \return False (the site is left as it was) off the server, or when the holder is gone or does
	//! not lease the site.
	static bool SetHeldGround(string hideoutId, string holderOrgId, int holdSeconds, int holdPoints)
	{
		if (!Server())
			return false;

		LF_HideoutState state = Find(hideoutId);
		if (holderOrgId.IsEmpty())
		{
			if (state)
				state.ResetHeldGround();
			return true;
		}

		if (!LF_OrganizationManager.Get(holderOrgId))
		{
			LF_Debug.Warn("Hideout", string.Format("held ground at %1 dropped: organization %2 is gone", hideoutId, holderOrgId));
			return false;
		}

		if (!state || state.m_sOrganizationId != holderOrgId)
		{
			LF_Debug.Warn("Hideout", string.Format("held ground at %1 dropped: organization %2 does not lease it", hideoutId, holderOrgId));
			return false;
		}

		if (holdSeconds < 0)
		{
			LF_Debug.Error("Hideout", string.Format("held ground at %1: negative hold %2 s reads as 0", hideoutId, holdSeconds));
			holdSeconds = 0;
		}

		int maxPoints = LF_OrgConfig.HeldGroundMaxPoints();
		if (holdPoints < 0)
		{
			LF_Debug.Error("Hideout", string.Format("held ground at %1: negative points %2 read as 0", hideoutId, holdPoints));
			holdPoints = 0;
		}
		else if (holdPoints > maxPoints)
		{
			// A lowered cap is an owner choice, not damage.
			LF_Debug.Warn("Hideout", string.Format("held ground at %1: %2 points clamped to the cap %3", hideoutId, holdPoints, maxPoints));
			holdPoints = maxPoints;
		}

		state.m_sHolderOrgId = holderOrgId;
		state.m_iHoldSeconds = holdSeconds;
		state.m_iHoldPoints = holdPoints;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! The site's held ground as a row (a copy), or null when the site is unknown.
	static LF_HeldGroundRow HeldGroundOf(string hideoutId)
	{
		LF_HideoutState state = Find(hideoutId);
		if (!state)
			return null;

		return LF_HeldGroundRow.Create(state.m_sHideoutId, state.m_sHolderOrgId, state.m_iHoldSeconds, state.m_iHoldPoints);
	}

	//------------------------------------------------------------------------------------------------
	protected static bool EvaluateProcess(string characterId, string hideoutId, bool report)
	{
		if (!Server())
			return false;

		if (LF_Systems.Refuses(SYSTEM, "hideout machine " + hideoutId))
			return false;

		string ownerId = GetOwner(hideoutId);
		LF_Organization org = LF_OrganizationManager.GetByCharacter(characterId);
		if (ownerId.IsEmpty() || !org || org.GetId() != ownerId)
		{
			if (report)
				Refuse("process refused: organization does not own the hideout");
			return false;
		}

		if (!org.HasProcessingSlot())
		{
			if (report)
				Refuse("process refused: no processing upgrade");
			return false;
		}

		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected static void PushLock(LF_HideoutState state)
	{
		if (!state)
			return;

		// The door is placed by LF_HideoutDoorComponent under the hideout id; none placed yet is a no-op.
		IEntity door = LF_Places.Find(PLACE_KIND_DOOR, state.m_sHideoutId);
		if (!door)
			return;

		SyncOrgBase(state, door);

		LF_LockComponent lock = LF_Component<LF_LockComponent>.Find(door);
		if (!lock)
			return;

		// An empty id on a released site makes the door read "Unowned" (LF_HideoutDoorRules.View) and
		// matches no house (LF_HouseLockAction.GetHouse), so a former owner's id never lingers (#2571).
		lock.SetHouseIdentifier(state.m_sOrganizationId);

		LF_HideoutDoorComponent doorComponent = LF_Component<LF_HideoutDoorComponent>.Find(door);
		if (doorComponent)
		{
			string ownerName;
			LF_Organization owner = LF_OrganizationManager.Get(state.m_sOrganizationId);
			if (owner)
				ownerName = owner.GetName();

			doorComponent.SetOwnerName(ownerName);
		}

		lock.SetLocked(state.m_bLocked);
	}

	//------------------------------------------------------------------------------------------------
	//! A leased hideout is its organization's base for placement (#2504): the door is registered in
	//! LF_Places as "org_base" under the organization id, and the place goes when the lease does. Runs
	//! from PushLock, so every lease change, load and door bind keeps it right, and is idempotent.
	//! Server only. An organization with two base leases (#5291) keeps the place on its first base with a
	//! door (OrgBaseSiteOf: the primary, else the lowest id), so a restart puts it back on the same site.
	protected static void SyncOrgBase(notnull LF_HideoutState state, notnull IEntity door)
	{
		if (!Replication.IsServer())
			return;

		string baseKind = LF_PlacementZones.ORG_BASE_KIND;
		if (!state.m_sBaseOrgId.IsEmpty() && state.m_sBaseOrgId != state.m_sOrganizationId)
		{
			if (LF_Places.Find(baseKind, state.m_sBaseOrgId) == door)
				LF_Places.Unregister(baseKind, state.m_sBaseOrgId);

			state.m_sBaseOrgId = "";
		}

		// A captured site (#2816) is held ground, not a base: it never takes the base place.
		if (state.m_eTenancy == LF_EHideoutTenancy.CAPTURED && !state.m_sBaseOrgId.IsEmpty())
		{
			if (LF_Places.Find(baseKind, state.m_sBaseOrgId) == door)
				LF_Places.Unregister(baseKind, state.m_sBaseOrgId);

			state.m_sBaseOrgId = "";
		}

		if (state.m_sOrganizationId.IsEmpty() || state.m_eTenancy == LF_EHideoutTenancy.CAPTURED)
			return;

		// The organization's other base (#5291) does not hold the place: it gives it up if a load gave it.
		if (OrgBaseSiteOf(state.m_sOrganizationId) != state.m_sHideoutId)
		{
			if (LF_Places.Find(baseKind, state.m_sOrganizationId) == door)
				LF_Places.Unregister(baseKind, state.m_sOrganizationId);

			state.m_sBaseOrgId = "";
			return;
		}

		// Checked against the registry, not m_sBaseOrgId alone: a load registers every lease as a base, so
		// a captured door can take the place from the real base before the "tenancy" payload says which is
		// which, leaving the base's m_sBaseOrgId stale (#2816 review). The resync then re-registers it.
		IEntity held = LF_Places.Find(baseKind, state.m_sOrganizationId);
		if (held == door)
		{
			state.m_sBaseOrgId = state.m_sOrganizationId;
			return;
		}

		if (held)
		{
			LF_Debug.Info("Hideout", string.Format("base of org=%1 moves to hideout=%2: its first base", state.m_sOrganizationId, state.m_sHideoutId));
			LF_Places.Unregister(baseKind, state.m_sOrganizationId);
		}

		if (LF_Places.Register(baseKind, state.m_sOrganizationId, door))
			state.m_sBaseOrgId = state.m_sOrganizationId;
	}

	//------------------------------------------------------------------------------------------------
	//! The organization's first base lease (#2816: captured sites do not count): of its base leases
	//! (BaseLeasesOf) the primary, else the lowest id, so it is the same live and after a restart. "" for none.
	protected static string HideoutOf(string organizationId)
	{
		array<string> leases = {};
		if (BaseLeasesOf(organizationId, leases) == 0)
			return "";

		return leases[0];
	}

	//------------------------------------------------------------------------------------------------
	//! Every base lease of an organization (#5291, at most MAX_BASE_LEASES): the primary first, then by id.
	//! Captured sites are not bases.
	//! \return how many were added to into.
	protected static int BaseLeasesOf(string organizationId, notnull array<string> into)
	{
		if (!s_mHideouts || organizationId.IsEmpty())
			return 0;

		array<string> ids = {};
		foreach (string hideoutId, LF_HideoutState state : s_mHideouts)
		{
			if (state && state.m_eTenancy != LF_EHideoutTenancy.CAPTURED && state.m_sOrganizationId == organizationId)
				ids.Insert(hideoutId);
		}

		ids.Sort();
		int at = ids.Find(OrgHideoutId());
		if (at > 0)
		{
			ids.Remove(at);
			ids.InsertAt(OrgHideoutId(), 0);
		}

		foreach (string id : ids)
		{
			into.Insert(id);
		}

		return ids.Count();
	}

	//------------------------------------------------------------------------------------------------
	//! The base lease of an organization whose door holds its org_base place (#5291): its first base
	//! lease with a placed door. "" when none of its bases has a door.
	protected static string OrgBaseSiteOf(string organizationId)
	{
		array<string> leases = {};
		BaseLeasesOf(organizationId, leases);
		foreach (string id : leases)
		{
			if (LF_Places.Find(PLACE_KIND_DOOR, id))
				return id;
		}

		return "";
	}

	//------------------------------------------------------------------------------------------------
	protected static LF_HideoutState Ensure(string hideoutId)
	{
		if (!s_mHideouts)
			s_mHideouts = new map<string, ref LF_HideoutState>();

		WatchEmptiedOrganizations();
		ScheduleIdleSweep();

		LF_HideoutState state = s_mHideouts.Get(hideoutId);
		if (!state)
		{
			state = new LF_HideoutState();
			state.m_sHideoutId = hideoutId;
			state.m_bLocked = true;
			s_mHideouts.Set(hideoutId, state);
		}

		return state;
	}

	//------------------------------------------------------------------------------------------------
	protected static LF_HideoutState Find(string hideoutId)
	{
		if (!s_mHideouts || hideoutId.IsEmpty())
			return null;

		return s_mHideouts.Get(hideoutId);
	}

	//------------------------------------------------------------------------------------------------
	protected static void Refuse(string message)
	{
		bool repeat = s_sLastRefusal == message;
		s_sLastRefusal = message;
		if (repeat)
			return;

		LF_Debug.Error("Hideout", message);
	}

	//------------------------------------------------------------------------------------------------
	protected static bool Server()
	{
		if (Replication.IsServer())
			return true;

		Refuse("rejected: not the server");
		return false;
	}
}

//------------------------------------------------------------------------------------------------
//! Bus subscriber (#2571): an organization that lost its last member loses its hideout lease.
class LF_HideoutEmptiedListener : LF_EventSubscriber
{
	override bool Handle(notnull LF_Event busEvent)
	{
		LF_OnOrganizationEmptied emptied = LF_OnOrganizationEmptied.Cast(busEvent);
		if (!emptied)
			return false;

		LF_Hideout.ReleaseAllOf(emptied.m_sOrgId, "organization emptied: " + emptied.m_sReason);
		return true;
	}
}

//------------------------------------------------------------------------------------------------
//! World-end reset of LF_Hideout's statics (LF_StaticReset finds it by reflection).
class LF_Hideout_StaticResetHook : LF_StaticResetHook
{
	override string Owner()
	{
		return "LF_Hideout";
	}

	override void Apply()
	{
		LF_Hideout.ResetStatics();
	}
}

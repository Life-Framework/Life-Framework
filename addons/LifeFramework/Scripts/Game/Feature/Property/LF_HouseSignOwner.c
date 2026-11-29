//------------------------------------------------------------------------------------------------
//! The owner's side of a house's sale sign (#5312, card #3208). A bought vanilla house has no
//! EL_Door_Base door, so the door actions never show; the sign names the house, so it carries them:
//! "Lock house" / "Unlock house" for the owner and a key holder, "Make this my spawn" for the owner
//! only. A stranger sees only the sign (the Buy / Sold action).
//!
//! LOCK. A house marker (LF_HouseMarker.et) shuts every door of its vanilla building to strangers
//! (LF_BuildingLocks). A sale locks the house (SetOwner on a marker house, below); "Unlock house" sets
//! the house's replicated m_bHouseLocked false and LF_BuildingLocks.HouseReason then lets everyone
//! through, "Lock house" shuts it again. The state is the house's own, so it is saved ("houses") and a
//! client's prompt reads the replicated flag.
//!
//! SPAWN. LF_Properties.SetSpawnHouse, the same call the door action makes. A house with no
//! LF_HouseSpawnComponent wakes the player at the sign (SignSpawnPoint, read by LF_SpawnPriority).
//!
//! WHO DECIDES. The server re-checks the gate in PerformAction and refuses a forged perform with a
//! warning. The house is found from the sign the caller used, never from an id the client sends.
//------------------------------------------------------------------------------------------------
class LF_HouseSignOwner
{
	static const string FEATURE = "Property";
	protected static const float CLIENT_QUERY_RADIUS = 80;	// lf-fixed: a house marker stands inside the building a few metres from its sign
	protected static const int CLIENT_RETRY_MS = 2000;

	protected static ref array<IEntity> s_aFound;
	protected static LF_HouseManagerComponent s_pQueryHouse;
	protected static string s_sQueryId;

	//------------------------------------------------------------------------------------------------
	//! \return The house this sign sells. The server reads its book; a client scans around the sign for
	//! the house marker that replicates the same identifier. Null when it is not there.
	static LF_HouseManagerComponent FindHouse(LF_HouseSaleComponent sign)
	{
		if (!sign || sign.GetHouseId().IsEmpty())
			return null;

		if (Replication.IsServer())
			return LF_Houses.Find(sign.GetHouseId());

		IEntity owner = sign.GetOwner();
		BaseWorld world = GetGame().GetWorld();
		if (!owner || !world)
			return null;

		s_pQueryHouse = null;
		s_sQueryId = sign.GetHouseId();
		world.QueryEntitiesBySphere(owner.GetOrigin(), CLIENT_QUERY_RADIUS, MatchHouse, null, EQueryEntitiesFlags.ALL);
		return s_pQueryHouse;
	}

	//------------------------------------------------------------------------------------------------
	protected static bool MatchHouse(IEntity entity)
	{
		LF_HouseManagerComponent house = LF_Component<LF_HouseManagerComponent>.Find(entity);
		if (house && house.GetHouseIdentifier() == s_sQueryId)
		{
			s_pQueryHouse = house;
			return false;
		}

		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! \return True when the user owns the house or holds a key bound to it (the lock gate).
	static bool MayLock(LF_HouseManagerComponent house, IEntity user)
	{
		if (!house || !user || house.GetHouseIdentifier().IsEmpty() || !LF_Systems.IsEnabled(LF_LockComponent.SYSTEM))
			return false;

		if (!house.GetOwnerKey().IsEmpty() && LF_VehicleLockComponent.IdentifiersMatch(LF_Houses.CharacterKeyOf(user), house.GetOwnerKey()))
			return true;

		return LF_BuildSiteComponent.UserHoldsKey(user, house.GetHouseIdentifier());
	}

	//------------------------------------------------------------------------------------------------
	//! \return True when the house is shut to strangers right now.
	static bool IsShut(LF_HouseManagerComponent house)
	{
		return house && house.IsHouseLocked();
	}

	//------------------------------------------------------------------------------------------------
	//! Server: the spawn point of a house with no LF_HouseSpawnComponent is its sign.
	//! \return False when no live sign sells that house.
	static bool SignSpawnPoint(string houseId, out vector position, out vector yawPitchRoll)
	{
		LF_HouseSaleComponent sign = LF_HouseSaleComponent.FindById(houseId);
		if (!sign || !sign.GetOwner())
			return false;

		IEntity owner = sign.GetOwner();
		position = owner.GetOrigin();
		yawPitchRoll = owner.GetYawPitchRoll();
		return true;
	}

	//------------------------------------------------------------------------------------------------
	static void ResetStatics()
	{
		s_pQueryHouse = null;
		s_sQueryId = "";
	}
}

//------------------------------------------------------------------------------------------------
//! World-end reset of LF_HouseSignOwner's statics (LF_StaticReset finds it by reflection).
class LF_HouseSignOwner_StaticResetHook : LF_StaticResetHook
{
	override string Owner()
	{
		return "LF_HouseSignOwner";
	}

	override void Apply()
	{
		LF_HouseSignOwner.ResetStatics();
	}
}

//------------------------------------------------------------------------------------------------
//! "Lock house" / "Unlock house" on the house's sale sign, for the owner and a key holder.
class LF_HouseSignLockAction : ScriptedUserAction
{
	protected LF_HouseSaleComponent m_Sign;

	//------------------------------------------------------------------------------------------------
	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent)
	{
		m_Sign = LF_Component<LF_HouseSaleComponent>.Find(pOwnerEntity);
		if (!m_Sign)
			LF_Debug.Error(LF_HouseSignOwner.FEATURE, "house sign lock action on an entity with no LF_HouseSaleComponent; action hidden");
	}

	//------------------------------------------------------------------------------------------------
	protected bool UserMay(IEntity user)
	{
		if (!m_Sign || !m_Sign.IsOwned())
			return false;

		return LF_HouseSignOwner.MayLock(LF_HouseSignOwner.FindHouse(m_Sign), user);
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBeShownScript(IEntity user)
	{
		return UserMay(user);
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBePerformedScript(IEntity user)
	{
		return UserMay(user);
	}

	//------------------------------------------------------------------------------------------------
	override bool GetActionNameScript(out string outName)
	{
		if (LF_HouseSignOwner.IsShut(LF_HouseSignOwner.FindHouse(m_Sign)))
			outName = "#LF-HouseLock_Unlock";
		else
			outName = "#LF-HouseLock_Lock";

		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: flips the house lock for the owner or a key holder; anyone else is refused and logged.
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (!Replication.IsServer() || !m_Sign)
			return;

		if (LF_Systems.Refuses(LF_LockComponent.SYSTEM, "house sign lock action"))
			return;

		LF_HouseManagerComponent house = LF_HouseSignOwner.FindHouse(m_Sign);
		if (!LF_HouseSignOwner.MayLock(house, pUserEntity))
		{
			LF_Debug.Warn(LF_HouseSignOwner.FEATURE, string.Format("house sign lock refused: not the owner or a key holder, house=%1", m_Sign.GetHouseId()));
			return;
		}

		house.SetHouseLocked(!house.IsHouseLocked());
	}
}

//------------------------------------------------------------------------------------------------
//! "Make this my spawn" on the house's sale sign, for the owner only.
class LF_HouseSignSpawnAction : ScriptedUserAction
{
	protected LF_HouseSaleComponent m_Sign;

	//------------------------------------------------------------------------------------------------
	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent)
	{
		m_Sign = LF_Component<LF_HouseSaleComponent>.Find(pOwnerEntity);
		if (!m_Sign)
			LF_Debug.Error(LF_HouseSignOwner.FEATURE, "house sign spawn action on an entity with no LF_HouseSaleComponent; action hidden");
	}

	//------------------------------------------------------------------------------------------------
	protected bool UserMay(IEntity user)
	{
		if (!m_Sign || !user || !m_Sign.IsOwned() || !LF_Systems.IsEnabled(LF_LockComponent.SYSTEM))
			return false;

		return LF_SetHomeAction.OfferSet(LF_HouseSignOwner.FindHouse(m_Sign), LF_Houses.CharacterKeyOf(user), !Replication.IsServer());
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBeShownScript(IEntity user)
	{
		return UserMay(user);
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBePerformedScript(IEntity user)
	{
		return UserMay(user);
	}

	//------------------------------------------------------------------------------------------------
	override bool GetActionNameScript(out string outName)
	{
		outName = "#LF-Property_SetHome";
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: makes this house the user's spawn house; LF_Properties refuses anyone but the owner.
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (!Replication.IsServer() || !m_Sign)
			return;

		if (LF_Systems.Refuses(LF_LockComponent.SYSTEM, "house sign spawn action"))
			return;

		LF_HouseManagerComponent house = LF_HouseSignOwner.FindHouse(m_Sign);
		if (!house)
		{
			LF_Debug.Warn(LF_HouseSignOwner.FEATURE, string.Format("set spawn house refused: no house '%1' behind this sign", m_Sign.GetHouseId()));
			return;
		}

		LF_Properties.SetSpawnHouse(LF_Houses.CharacterKeyOf(pUserEntity), house.GetHouseIdentifier());
	}
}

//------------------------------------------------------------------------------------------------
modded class LF_HouseSaleComponent
{
	//------------------------------------------------------------------------------------------------
	//! \return The live sign that sells this house id, null when none is in the world.
	static LF_HouseSaleComponent FindById(string houseId)
	{
		if (!s_aLive || houseId.IsEmpty())
			return null;

		foreach (LF_HouseSaleComponent sign : s_aLive)
		{
			if (sign && sign.GetHouseId() == houseId)
				return sign;
		}

		return null;
	}
}

//------------------------------------------------------------------------------------------------
//! A sale shuts a house marker's building to strangers until its owner unlocks it at the sign. Only a
//! house marker (it carries LF_BuildingLockComponent on the same entity); a house with its own doors
//! keeps the lock state it had. A saved row re-applies its own lock state right after SetOwner.
modded class LF_HouseManagerComponent
{
	//------------------------------------------------------------------------------------------------
	override void SetOwner(string ownerKey)
	{
		string previous = GetOwnerKey();
		super.SetOwner(ownerKey);
		if (!Replication.IsServer() || previous == GetOwnerKey())
			return;

		if (!GetOwnerKey().IsEmpty() && LF_Component<LF_BuildingLockComponent>.Find(GetOwner()))
			SetHouseLocked(true);
	}
}

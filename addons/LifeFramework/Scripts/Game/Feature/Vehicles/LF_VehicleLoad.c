// LF_VehicleLoad.c: chain goods into the vehicle's own storage (0.4.0 WW-6 #5268). A player carrying an ore
// sack, a coal sack or a crate on the shoulder loads it into the trunk of a vehicle next to them; the sack
// becomes an ordinary item of the vehicle's native storage, so feed from the truck (#4191) takes it and the
// vehicle record keeps it (#2809). Logs stay on the cargo bed (D9). The server decides every load: the reach,
// the lock and the room (the car rung's m_iNativeSacks on the capacity ladder, LF_Capacity.c) are checked
// again there; the client only asks. A refusal is said in words and logged `[LFDebug:VehicleLoad]`.

enum LF_EVehicleLoadRefusal
{
	NONE,
	NO_LOAD,
	NOT_CHAIN_GOOD,
	NO_VEHICLE,
	TOO_FAR,
	LOCKED,
	NO_CAPACITY,
	FULL,
	NO_ROOM
}

//------------------------------------------------------------------------------------------------
class LF_VehicleLoad
{
	static const string FEATURE = "VehicleLoad";

	//! The shoulder-carry kinds that load into a trunk. Logs (log, hardwood) ride the cargo bed only (D9).
	static const ref array<string> CHAIN_KINDS = {"ore", "coal", "crate", "cashbox"};

	protected static int s_iLoads;

	//------------------------------------------------------------------------------------------------
	//! Pure: the one rule the action, the server and the test share. First refusal wins.
	static LF_EVehicleLoadRefusal Decide(bool hasLoad, bool chainGood, bool hasVehicle, bool inReach, bool locked, int capacity, int used)
	{
		if (!hasLoad)
			return LF_EVehicleLoadRefusal.NO_LOAD;

		if (!chainGood)
			return LF_EVehicleLoadRefusal.NOT_CHAIN_GOOD;

		if (!hasVehicle)
			return LF_EVehicleLoadRefusal.NO_VEHICLE;

		if (!inReach)
			return LF_EVehicleLoadRefusal.TOO_FAR;

		if (locked)
			return LF_EVehicleLoadRefusal.LOCKED;

		if (capacity <= 0)
			return LF_EVehicleLoadRefusal.NO_CAPACITY;

		if (used >= capacity)
			return LF_EVehicleLoadRefusal.FULL;

		return LF_EVehicleLoadRefusal.NONE;
	}

	//------------------------------------------------------------------------------------------------
	static bool IsChainKind(string kind)
	{
		return CHAIN_KINDS.Contains(kind);
	}

	//------------------------------------------------------------------------------------------------
	//! \return True when \p item is a shoulder load of a chain kind.
	static bool IsChainGood(IEntity item)
	{
		if (!item)
			return false;

		LF_ShoulderCarryComponent profile = LF_Component<LF_ShoulderCarryComponent>.Find(item);
		return profile && IsChainKind(profile.GetKind());
	}

	//------------------------------------------------------------------------------------------------
	//! \return The chain-good sacks \p vehicle's native storage holds now.
	static int Used(IEntity vehicle)
	{
		InventoryStorageManagerComponent storage = LF_FeedFromVehicle.StorageOf(vehicle);
		if (!storage)
			return 0;

		array<IEntity> items = {};
		storage.GetItems(items);
		int used;
		foreach (IEntity item : items)
		{
			if (IsChainGood(item))
				used++;
		}

		return used;
	}

	//------------------------------------------------------------------------------------------------
	//! \return The sacks \p vehicle's trunk takes: the native sacks of its rung on the capacity ladder, 0 (logged
	//! by the ladder) for a vehicle that is not sold or has no class. \p quiet skips that warning for a check that
	//! runs on every inventory query (LF_VehicleLoadGate).
	static int Capacity(IEntity vehicle, bool quiet = false)
	{
		if (!vehicle)
			return 0;

		ResourceName prefab = LF_Utils.GetPrefabName(vehicle);
		LF_CapacityConfig config = LF_CapacityConfig.Get();
		if (config && config.m_aRows)
		{
			// The prefab that stands for a rung first: it needs no price row.
			for (int i = LF_CapacityRules.FIRST_VEHICLE; i < config.m_aRows.Count(); i++)
			{
				LF_CapacityRow standing = config.m_aRows[i];
				if (standing && !standing.m_Prefab.IsEmpty() && LF_Utils.SamePrefab(standing.m_Prefab, prefab))
					return standing.m_iNativeSacks;
			}
		}

		LF_CapacityRow row = LF_CapacityConfig.RowForPrefab(prefab);
		if (!row)
		{
			if (!quiet)
				LF_Debug.Warn(FEATURE, "no capacity rung for " + prefab);

			return 0;
		}

		return row.m_iNativeSacks;
	}

	//------------------------------------------------------------------------------------------------
	//! \return True when \p user stands within the feed reach of \p vehicle's box (the same "backed up" rule).
	static bool InReach(IEntity user, IEntity vehicle)
	{
		if (!user || !vehicle)
			return false;

		return LF_FeedFromVehicle.DistanceToBox(vehicle, user.GetOrigin()) <= LF_FeedFromVehicle.REACH;
	}

	//------------------------------------------------------------------------------------------------
	//! Whether \p user may load what they carry into \p vehicle now. Runs on either side; the server runs it again.
	static LF_EVehicleLoadRefusal Check(IEntity user, IEntity vehicle)
	{
		IEntity item = LF_ShoulderCarry.Carried(user);
		bool isVehicle = vehicle && vehicle.IsInherited(Vehicle) && LF_FeedFromVehicle.StorageOf(vehicle) != null;
		if (isVehicle)
		{
			// A wreck takes nothing: its storage goes with it when it is cleaned up.
			DamageManagerComponent damage = DamageManagerComponent.Cast(vehicle.FindComponent(DamageManagerComponent));
			if (damage && damage.GetState() == EDamageState.DESTROYED)
				isVehicle = false;
		}

		// The cheap rules first: the room is only counted (and a missing rung only logged) for a real offer.
		bool chainGood = IsChainGood(item);
		bool inReach = InReach(user, vehicle);
		bool locked = LF_FeedFromVehicle.IsLocked(vehicle);
		LF_EVehicleLoadRefusal early = Decide(item != null, chainGood, isVehicle, inReach, locked, 1, 0);
		if (early != LF_EVehicleLoadRefusal.NONE)
			return early;

		return Decide(true, true, true, true, false, Capacity(vehicle), Used(vehicle));
	}

	//------------------------------------------------------------------------------------------------
	//! Server: a client's request names the vehicle by RplId (an EntityID differs across machines).
	static LF_EVehicleLoadRefusal ServerRequest(IEntity user, RplId vehicleId)
	{
		return ServerLoad(user, LF_NetworkUtils.FindEntityByRplId(vehicleId));
	}

	//------------------------------------------------------------------------------------------------
	//! Server: moves the shoulder load of \p user into \p vehicle's native storage. NONE when it went in.
	static LF_EVehicleLoadRefusal ServerLoad(IEntity user, IEntity vehicle)
	{
		if (!Replication.IsServer())
			return LF_EVehicleLoadRefusal.NONE;

		LF_EVehicleLoadRefusal refusal = Check(user, vehicle);
		if (refusal != LF_EVehicleLoadRefusal.NONE)
			return Refuse(user, vehicle, refusal);

		IEntity item = LF_ShoulderCarry.Carried(user);
		InventoryStorageManagerComponent vehicleManager = LF_FeedFromVehicle.StorageOf(vehicle);
		BaseInventoryStorageComponent target = vehicleManager.FindStorageForItem(item, EStoragePurpose.PURPOSE_DEPOSIT);
		if (!target)
			target = vehicleManager.FindStorageForItem(item);

		InventoryStorageManagerComponent userManager = LF_InventoryUtils.GetResponsibleStorageManager(user);
		if (!target || !userManager || !userManager.TryMoveItemToStorage(item, target))
			return Refuse(user, vehicle, LF_EVehicleLoadRefusal.NO_ROOM);

		s_iLoads = s_iLoads + 1;
		LF_Debug.Info(FEATURE, string.Format("loaded %1 into %2 (%3 of %4)", LF_Utils.GetPrefabName(item), LF_Utils.GetPrefabName(vehicle), Used(vehicle), Capacity(vehicle)));
		// A reserve cash box in the getaway vehicle may finish the carry (#5900).
		LF_ReserveRun.OnBoxLoaded(item, vehicle, user);
		return LF_EVehicleLoadRefusal.NONE;
	}

	//------------------------------------------------------------------------------------------------
	protected static LF_EVehicleLoadRefusal Refuse(IEntity user, IEntity vehicle, LF_EVehicleLoadRefusal refusal)
	{
		LF_Debug.Warn(FEATURE, "load refused: " + RefusalText(refusal, vehicle));
		string key = RefusalKey(refusal);
		if (user && !key.IsEmpty())
			LF_Utils.NotifyEntity(user, key, "#LF-VehicleLoad_Title", 4.0, RefusalArg(refusal, vehicle));

		return refusal;
	}

	//------------------------------------------------------------------------------------------------
	//! The %1 of a refusal key: "4 of 4" for a full trunk, empty otherwise.
	static string RefusalArg(LF_EVehicleLoadRefusal refusal, IEntity vehicle)
	{
		if (refusal != LF_EVehicleLoadRefusal.FULL)
			return "";

		return string.Format("%1 of %2", Used(vehicle), Capacity(vehicle));
	}

	//------------------------------------------------------------------------------------------------
	static string RefusalKey(LF_EVehicleLoadRefusal refusal)
	{
		switch (refusal)
		{
			case LF_EVehicleLoadRefusal.NO_LOAD: return "#LF-VehicleLoad_NoLoad";
			case LF_EVehicleLoadRefusal.NOT_CHAIN_GOOD: return "#LF-VehicleLoad_NotChainGood";
			case LF_EVehicleLoadRefusal.NO_VEHICLE: return "#LF-VehicleLoad_NoTrunk";
			case LF_EVehicleLoadRefusal.TOO_FAR: return "#LF-VehicleLoad_TooFar";
			case LF_EVehicleLoadRefusal.LOCKED: return "#LF-VehicleLoad_Locked";
			case LF_EVehicleLoadRefusal.NO_CAPACITY: return "#LF-VehicleLoad_NoTrunk";
			case LF_EVehicleLoadRefusal.FULL: return "#LF-VehicleLoad_Full";
			case LF_EVehicleLoadRefusal.NO_ROOM: return "#LF-VehicleLoad_NoRoom";
		}

		return "";
	}

	//------------------------------------------------------------------------------------------------
	//! The log text of a refusal, in the words the player reads.
	static string RefusalText(LF_EVehicleLoadRefusal refusal, IEntity vehicle)
	{
		switch (refusal)
		{
			case LF_EVehicleLoadRefusal.NO_LOAD: return "nothing on the shoulder";
			case LF_EVehicleLoadRefusal.NOT_CHAIN_GOOD: return "the load rides the cargo bed, not the trunk";
			case LF_EVehicleLoadRefusal.NO_VEHICLE: return "no vehicle with a storage";
			case LF_EVehicleLoadRefusal.TOO_FAR: return "the vehicle is out of reach";
			case LF_EVehicleLoadRefusal.LOCKED: return "the vehicle is locked";
			case LF_EVehicleLoadRefusal.NO_CAPACITY: return "the vehicle has no trunk on the capacity ladder";
			case LF_EVehicleLoadRefusal.FULL: return "the trunk is full: " + RefusalArg(refusal, vehicle);
			case LF_EVehicleLoadRefusal.NO_ROOM: return "the native storage did not take the load";
		}

		return "ok";
	}

	//------------------------------------------------------------------------------------------------
	static int GetLoads()
	{
		return s_iLoads;
	}

	//------------------------------------------------------------------------------------------------
	static void ResetStatics()
	{
		s_iLoads = 0;
	}
}

//------------------------------------------------------------------------------------------------
//! World-end reset of LF_VehicleLoad's statics (LF_StaticReset finds it by reflection).
class LF_VehicleLoad_StaticResetHook : LF_StaticResetHook
{
	override string Owner()
	{
		return "LF_VehicleLoad";
	}

	override void Apply()
	{
		LF_VehicleLoad.ResetStatics();
	}
}

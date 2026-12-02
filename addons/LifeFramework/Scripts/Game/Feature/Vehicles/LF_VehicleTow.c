//------------------------------------------------------------------------------------------------
//! Abandoned cars are towed (#2657, the tow part of #774 and #859). A player's car left on the
//! street with nobody in it and its owner more than OWNER_NEAR_METRES away for
//! LF_GarageConfig.TowAfterMinutes is taken off the street. Its record reads TOWED with the unix
//! second it was towed (the "vehiclestate" sidecar, no new payload); it waits at the impound desk
//! like a restart-impounded car, and the desk releases it for LF_GarageConfig.TowFee.
//!
//! Never towed: a car someone sits in, a police car (it carries a siren knob), a car within
//! LF_GarageConfig.TowExemptNearGarage of a garage, and a car flagged stolen (the police and the
//! owner deal with that). Job vehicles are not owned records, so the sweep never sees them.
//------------------------------------------------------------------------------------------------
enum LF_ETowCheck
{
	//! Tow it now.
	TOW,
	//! Somebody is with it: the clock starts again.
	ATTENDED,
	//! Never towed (police car, near a garage, stolen): the clock starts again.
	EXEMPT,
	//! Unattended, but not for long enough yet.
	WAITING
}

//------------------------------------------------------------------------------------------------
//! The pure rule. No world access.
class LF_VehicleTowRules
{
	//------------------------------------------------------------------------------------------------
	//! \param unattendedSince Unix second the car was first seen unattended; 0 when it was attended at the last sweep.
	static LF_ETowCheck Check(bool occupied, bool ownerNear, bool policeCar, bool nearGarage, bool stolen, int unattendedSince, int now, int towAfterSeconds)
	{
		if (occupied || ownerNear)
			return LF_ETowCheck.ATTENDED;

		if (policeCar || nearGarage || stolen)
			return LF_ETowCheck.EXEMPT;

		if (unattendedSince <= 0)
			return LF_ETowCheck.WAITING;

		if (now - unattendedSince < towAfterSeconds)
			return LF_ETowCheck.WAITING;

		return LF_ETowCheck.TOW;
	}
}

//------------------------------------------------------------------------------------------------
class LF_VehicleTow
{
	static const string FEATURE = "VehicleTow";
	static const int SWEEP_MS = 60000; // lf-fixed: the card's cadence; the delay itself is config
	static const float OWNER_NEAR_METRES = 50; // lf-fixed: "abandoned" = no owner within this

	//! Vehicle id -> unix second the car was first seen unattended (session state: a restart
	//! impounds every street car anyway).
	protected static ref map<string, int> s_mUnattendedSince;
	protected static bool s_bScheduled;

	//------------------------------------------------------------------------------------------------
	protected static map<string, int> Since()
	{
		if (!s_mUnattendedSince)
			s_mUnattendedSince = new map<string, int>();

		return s_mUnattendedSince;
	}

	//------------------------------------------------------------------------------------------------
	static void ResetStatics()
	{
		if (s_bScheduled && GetGame() && GetGame().GetCallqueue())
			GetGame().GetCallqueue().Remove(Tick);

		s_bScheduled = false;
		s_mUnattendedSince = null;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: sweep every SWEEP_MS. Called from the game mode start; idempotent.
	static void Start()
	{
		if (s_bScheduled || !Replication.IsServer() || !GetGame() || !GetGame().GetCallqueue())
			return;

		s_bScheduled = true;
		GetGame().GetCallqueue().CallLater(Tick, SWEEP_MS, true);
		LF_Debug.Info(FEATURE, string.Format("tow sweep every %1 ms, tow after %2 min", SWEEP_MS, LF_GarageConfig.TowAfterMinutes()));
	}

	//------------------------------------------------------------------------------------------------
	protected static void Tick()
	{
		Sweep(System.GetUnixTime());
	}

	//------------------------------------------------------------------------------------------------
	//! One pass over the owned cars standing in the world.
	//! \param now Unix seconds.
	//! \return The number of cars towed.
	static int Sweep(int now)
	{
		if (!Replication.IsServer() || !LF_Systems.IsEnabled("Vehicles"))
			return 0;

		int towAfterSeconds = LF_GarageConfig.TowAfterMinutes() * 60;
		float exemptRadius = LF_GarageConfig.TowExemptNearGarage();
		int towed = 0;
		array<string> seen = {};
		// One pass over the players per sweep, not one per car (hundreds of cars x 128 players).
		map<string, int> online = OnlinePlayers();
		array<ref LF_VehicleRecord> records = LF_VehicleOwnership.ExportAll();
		foreach (LF_VehicleRecord record : records)
		{
			if (record.m_bStored)
				continue;

			string vehicleId = record.m_sVehicleId;
			IEntity vehicle = LF_VehicleOwnership.GetVehicle(vehicleId);
			if (!vehicle)
				continue;

			seen.Insert(vehicleId);
			bool occupied = LF_Garage.HasOccupants(vehicle);
			bool ownerNear = OwnerNear(online.Get(record.m_sOwnerUid), vehicle.GetOrigin());
			bool policeCar = LF_Component<LF_SirenKnobComponent>.Find(vehicle) != null;
			bool nearGarage = NearGarage(vehicle.GetOrigin(), exemptRadius);
			bool stolen = false;
			LF_VehicleLockComponent vehicleLock = LF_Component<LF_VehicleLockComponent>.Find(vehicle);
			if (vehicleLock)
				stolen = vehicleLock.IsStolen();

			int since = 0;
			if (Since().Contains(vehicleId))
				since = Since().Get(vehicleId);

			LF_ETowCheck check = LF_VehicleTowRules.Check(occupied, ownerNear, policeCar, nearGarage, stolen, since, now, towAfterSeconds);
			if (check == LF_ETowCheck.ATTENDED || check == LF_ETowCheck.EXEMPT)
			{
				Since().Remove(vehicleId);
				continue;
			}

			if (check == LF_ETowCheck.WAITING)
			{
				if (since <= 0)
					Since().Set(vehicleId, now);
				continue;
			}

			if (Tow(vehicleId, vehicle, now, online.Get(record.m_sOwnerUid)))
				towed++;
		}

		// A car stored, collected or scrapped since the last pass starts fresh next time.
		array<string> stale = {};
		foreach (string trackedId, int trackedSince : Since())
		{
			if (seen.Find(trackedId) < 0)
				stale.Insert(trackedId);
		}

		foreach (string staleId : stale)
		{
			Since().Remove(staleId);
		}

		return towed;
	}

	//------------------------------------------------------------------------------------------------
	//! Takes the car off the street and marks it TOWED. The inspection and compartment fields keep
	//! their values.
	protected static bool Tow(string vehicleId, IEntity vehicle, int now, int ownerPlayerId)
	{
		LF_VehicleStateRow state = LF_VehicleOwnership.StateOf(vehicleId);
		if (!state)
			return false;

		string ownerUid = LF_VehicleOwnership.GetOwner(vehicleId);
		string plate = LF_VehicleOwnership.GetPlate(vehicleId);
		// The cargo goes to the impound with the car (#2809).
		if (!LF_VehicleOwnership.TakeOffStreet(vehicleId, vehicle))
		{
			LF_Debug.Error(FEATURE, string.Format("tow of %1 failed: the entity is still in the world", vehicleId));
			return false;
		}

		LF_VehicleOwnership.SetState(vehicleId, LF_EVehicleTowState.TOWED, now, state.m_iInspectedAt, state.m_iCompartment);
		Since().Remove(vehicleId);
		LF_Debug.Info(FEATURE, string.Format("towed %1 owner=%2 plate=%3 at %4", vehicleId, ownerUid, plate, now));

		if (ownerPlayerId > 0)
			LF_NotificationManagerComponent.NotifyPlayer(ownerPlayerId, "#LF-Impound_Title", "#LF-Tow_Towed", 6.0, LF_ENotificationType.WARNING, plate);

		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! The police tow truck's drop at the lot (#5730): the same TOWED path as the sweep, so the
	//! desk asks the tow fee. The caller has checked the car may be towed.
	static bool TowAt(string vehicleId, IEntity vehicle, int now)
	{
		if (!Replication.IsServer() || !vehicle)
			return false;

		return Tow(vehicleId, vehicle, now, OnlinePlayers().Get(LF_VehicleOwnership.GetOwner(vehicleId)));
	}

	//------------------------------------------------------------------------------------------------
	//! What the impound desk charges: the tow fee for a towed car, else the impound fee.
	static int FeeOf(string vehicleId)
	{
		LF_VehicleStateRow state = LF_VehicleOwnership.StateOf(vehicleId);
		if (state && state.m_iTowState == LF_EVehicleTowState.TOWED)
			return LF_GarageConfig.TowFee();

		return LF_VehicleOwnership.ImpoundFeeOf(vehicleId);
	}

	//------------------------------------------------------------------------------------------------
	//! The impound desk's release: charges FeeOf, and a released towed car is no longer TOWED.
	static bool Collect(string vehicleId, string ownerUid, IEntity payer, string padId, out string reasonKey)
	{
		int fee = FeeOf(vehicleId);
		if (!LF_VehicleOwnership.CollectFromImpound(vehicleId, ownerUid, payer, fee, padId, reasonKey))
			return false;

		LF_VehicleStateRow state = LF_VehicleOwnership.StateOf(vehicleId);
		if (state && state.m_iTowState == LF_EVehicleTowState.TOWED)
		{
			LF_VehicleOwnership.SetState(vehicleId, LF_EVehicleTowState.NONE, 0, state.m_iInspectedAt, state.m_iCompartment);
			LF_Debug.Info(FEATURE, string.Format("towed %1 released to %2 for %3", vehicleId, ownerUid, fee));
			LF_PoliceTowPay.FeeToTreasury(vehicleId, ownerUid, fee);
		}

		return true;
	}

	//------------------------------------------------------------------------------------------------
	static bool NearGarage(vector origin, float radius)
	{
		foreach (LF_VehicleGarageComponent garage : LF_VehicleGarageComponent.GetAll())
		{
			if (garage && garage.GetOwner() && vector.Distance(origin, garage.GetOwner().GetOrigin()) <= radius)
				return true;
		}

		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! param playerId The owner's player id, 0 when the owner is offline.
	protected static bool OwnerNear(int playerId, vector origin)
	{
		if (playerId <= 0 || !GetGame() || !GetGame().GetPlayerManager())
			return false;

		IEntity owner = GetGame().GetPlayerManager().GetPlayerControlledEntity(playerId);
		return owner && vector.Distance(owner.GetOrigin(), origin) <= OWNER_NEAR_METRES;
	}

	//------------------------------------------------------------------------------------------------
	//! Record key (LF_Utils.GetPlayerUID) -> player id of every online player. A missing key reads 0.
	protected static map<string, int> OnlinePlayers()
	{
		map<string, int> online = new map<string, int>();
		if (!GetGame() || !GetGame().GetPlayerManager())
			return online;

		array<int> playerIds = {};
		GetGame().GetPlayerManager().GetPlayers(playerIds);
		foreach (int playerId : playerIds)
		{
			string uid = LF_Utils.GetPlayerUID(playerId);
			if (!uid.IsEmpty())
				online.Set(uid, playerId);
		}

		return online;
	}
}

//------------------------------------------------------------------------------------------------
//! World-end reset of LF_VehicleTow's statics (LF_StaticReset finds it by reflection).
class LF_VehicleTow_StaticResetHook : LF_StaticResetHook
{
	override string Owner()
	{
		return "LF_VehicleTow";
	}

	override void Apply()
	{
		LF_VehicleTow.ResetStatics();
	}
}

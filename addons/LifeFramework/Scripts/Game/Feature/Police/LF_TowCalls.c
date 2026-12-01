//------------------------------------------------------------------------------------------------
//! Tow calls on dispatch (#5731, RF-3 of 0.5.0). A car the abandoned-car sweep (LF_VehicleTow) is going to
//! tow, or one left standing on a road, becomes a TOW call on the police board with its place, so an
//! officer on a quiet shift has a job: take it at the board, drive the police tow truck out (#5730) and
//! drop the car at the impound lot.
//!
//! A car qualifies when it stands on the street, nobody sits in it, its owner is not near, and it is not
//! exempt from the sweep (a police car, a stolen car, a car beside a garage). It is then reported once it
//! has stood unattended for half the sweep's delay (the call comes before the sweep tows it, or the
//! officer never gets the job), or ROAD_WAIT_SECONDS when it stands on a road. One open call per car.
//!
//! The call closes by itself, with no pay (LF_PoliceCalls.CloseFor), when the car leaves the street (a
//! tow truck's drop, the sweep, a garage), when somebody sits in it or its owner comes back, or when it
//! is moved MOVED_METRES from where it was reported. Session state only, like the call list: a restart
//! impounds every street car anyway.
//!
//! The call is keyed "tow:<vehicle id>" in the suspect field (LF_PoliceCalls.Post takes one open call
//! per key); no player is a suspect, so no wanted change closes it and an officer never finds their
//! own crime in it.
//------------------------------------------------------------------------------------------------
class LF_TowCallRules
{
	//------------------------------------------------------------------------------------------------
	//! Pure: how long an unattended car stands before it is reported.
	//! \param onRoad The car stands on a road.
	//! \param towAfterSeconds The sweep's delay (LF_GarageConfig.TowAfterMinutes in seconds).
	static int WaitSeconds(bool onRoad, int towAfterSeconds)
	{
		int abandoned = LF_Utils.MaxInt(LF_TowCalls.MIN_WAIT_SECONDS, towAfterSeconds / 2);
		if (onRoad)
			return LF_Utils.MinInt(abandoned, LF_TowCalls.ROAD_WAIT_SECONDS);

		return abandoned;
	}

	//------------------------------------------------------------------------------------------------
	//! Pure: is this car one the police should be told about? The attended and exempt cars never are.
	//! \param unattendedSince Unix second the car was first seen standing here unattended; 0 when it was not.
	static bool Qualifies(bool occupied, bool ownerNear, bool policeCar, bool nearGarage, bool stolen, bool onRoad, int unattendedSince, int now, int towAfterSeconds)
	{
		if (occupied || ownerNear || policeCar || nearGarage || stolen)
			return false;

		if (unattendedSince <= 0)
			return false;

		return now - unattendedSince >= WaitSeconds(onRoad, towAfterSeconds);
	}

	//------------------------------------------------------------------------------------------------
	//! Pure: has the car been moved off the spot it was reported at?
	static bool Moved(vector reportedAt, vector now)
	{
		return vector.Distance(reportedAt, now) > LF_TowCalls.MOVED_METRES;
	}
}

//------------------------------------------------------------------------------------------------
//! Where and since when one car has stood unattended. Server only, never sent over the network.
class LF_TowCallWatch
{
	int m_iSince;
	vector m_vAt;
}

//------------------------------------------------------------------------------------------------
class LF_TowCalls
{
	static const string FEATURE = "TowCalls";
	static const string KIND_TOW = "TOW";
	static const string KEY_PREFIX = "tow:";
	static const int SCAN_MS = 30000; // lf-fixed: cadence of the scan; the delays are below and the sweep's config
	static const int MIN_WAIT_SECONDS = 60; // lf-fixed: a car is never reported sooner than a minute after its owner left
	static const int ROAD_WAIT_SECONDS = 300; // lf-fixed: a car left on a road blocks it; five minutes, not the sweep's hour
	static const float MOVED_METRES = 20; // lf-fixed: same as LF_PoliceTow.DRIVEN_OFF_METRES, "somebody drove it"
	static const float OWNER_NEAR_METRES = 50; // lf-fixed: same as LF_VehicleTow.OWNER_NEAR_METRES

	protected static ref map<string, ref LF_TowCallWatch> s_mWatch;
	protected static bool s_bScheduled;

	//------------------------------------------------------------------------------------------------
	protected static map<string, ref LF_TowCallWatch> Watches()
	{
		if (!s_mWatch)
			s_mWatch = new map<string, ref LF_TowCallWatch>();

		return s_mWatch;
	}

	//------------------------------------------------------------------------------------------------
	static void ResetStatics()
	{
		if (s_bScheduled && GetGame() && GetGame().GetCallqueue())
			GetGame().GetCallqueue().Remove(Tick);

		s_bScheduled = false;
		s_mWatch = null;
	}

	//------------------------------------------------------------------------------------------------
	//! The call key (the suspect field) of a car.
	static string KeyOf(string vehicleId)
	{
		return KEY_PREFIX + vehicleId;
	}

	//------------------------------------------------------------------------------------------------
	//! The open tow call of this car, or null.
	static LF_PoliceCall CallOf(string vehicleId)
	{
		if (vehicleId.IsEmpty())
			return null;

		return LF_PoliceCalls.FindOpenFor(KeyOf(vehicleId));
	}

	//------------------------------------------------------------------------------------------------
	//! Server: posts the tow call of a car at its place. One open call per car: a second report returns the
	//! open one.
	//! \return The call, or null when the car is unnamed or the call list is full.
	static LF_PoliceCall Report(string vehicleId, string place, vector position)
	{
		if (vehicleId.IsEmpty())
		{
			LF_Debug.Warn(FEATURE, "tow call refused: no vehicle id");
			return null;
		}

		LF_PoliceCall open = CallOf(vehicleId);
		if (open)
			return open;

		LF_PoliceCall call = LF_PoliceCalls.Post(KIND_TOW, KeyOf(vehicleId), place, LF_PoliceRanks.PATROL, true, position);
		if (call)
			LF_Debug.Info(FEATURE, string.Format("tow call #%1 for %2 at '%3'", call.m_iId, vehicleId, place));

		return call;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: closes the car's tow call without pay. \return True when a call was open.
	static bool Close(string vehicleId, string reason)
	{
		if (vehicleId.IsEmpty())
			return false;

		return LF_PoliceCalls.CloseFor(KeyOf(vehicleId), reason);
	}

	//------------------------------------------------------------------------------------------------
	//! Server: one car's state at a scan, the seam the test drives. Reports it when it qualifies, closes
	//! its call when it is attended, exempt, moved or gone.
	//! \param present The car stands on the street (not towed, stored or deleted).
	//! \param exempt A police car, a stolen car or a car beside a garage (never towed by the sweep).
	//! \return True when a tow call is open for the car after this scan.
	static bool Observe(string vehicleId, bool present, bool attended, bool exempt, bool onRoad, string place, vector position, int now, int towAfterSeconds)
	{
		if (!present)
		{
			Watches().Remove(vehicleId);
			Close(vehicleId, "the car left the street");
			return false;
		}

		if (attended || exempt)
		{
			Watches().Remove(vehicleId);
			Close(vehicleId, "the car is attended or exempt");
			return false;
		}

		LF_TowCallWatch watch = Watches().Get(vehicleId);
		if (watch && LF_TowCallRules.Moved(watch.m_vAt, position))
		{
			Close(vehicleId, "the car was moved");
			watch = null;
		}

		if (!watch)
		{
			watch = new LF_TowCallWatch();
			watch.m_iSince = now;
			watch.m_vAt = position;
			Watches().Set(vehicleId, watch);
		}

		if (CallOf(vehicleId))
			return true;

		if (!LF_TowCallRules.Qualifies(false, false, false, false, false, onRoad, watch.m_iSince, now, towAfterSeconds))
			return false;

		return Report(vehicleId, place, position) != null;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: scan every SCAN_MS. Called from the game mode start; idempotent.
	static void Start()
	{
		if (s_bScheduled || !Replication.IsServer() || !GetGame() || !GetGame().GetCallqueue())
			return;

		s_bScheduled = true;
		GetGame().GetCallqueue().CallLater(Tick, SCAN_MS, true);
		LF_Debug.Info(FEATURE, string.Format("tow calls scan every %1 ms", SCAN_MS));
	}

	//------------------------------------------------------------------------------------------------
	protected static void Tick()
	{
		Scan(System.GetUnixTime());
	}

	//------------------------------------------------------------------------------------------------
	//! Server: one pass over the owned cars standing in the world.
	//! \return The number of open tow calls after the pass.
	static int Scan(int now)
	{
		if (!Replication.IsServer() || !LF_Systems.IsEnabled("Vehicles") || !LF_Systems.IsEnabled("Police"))
			return 0;

		int towAfterSeconds = LF_GarageConfig.TowAfterMinutes() * 60;
		float exemptRadius = LF_GarageConfig.TowExemptNearGarage();
		map<string, int> online = OnlinePlayers();
		array<string> seen = {};
		int open;
		foreach (LF_VehicleRecord record : LF_VehicleOwnership.ExportAll())
		{
			if (record.m_bStored)
				continue;

			string vehicleId = record.m_sVehicleId;
			IEntity vehicle = LF_VehicleOwnership.GetVehicle(vehicleId);
			if (!vehicle)
				continue;

			seen.Insert(vehicleId);
			bool attended = LF_Garage.HasOccupants(vehicle) || OwnerNear(online.Get(record.m_sOwnerUid), vehicle.GetOrigin());
			bool exempt = LF_PoliceTow.IsPoliceCar(vehicle) || LF_PoliceTow.IsStolen(vehicle) || LF_VehicleTow.NearGarage(vehicle.GetOrigin(), exemptRadius);
			bool onRoad;
			string place;
			if (!attended && !exempt)
			{
				// Only a car that may be reported pays for the road and place lookups.
				onRoad = LF_PlacementZones.IsOnRoad(vehicle.GetOrigin());
				place = LF_WantedReports.DescribePlace(vehicle.GetOrigin());
			}

			if (Observe(vehicleId, true, attended, exempt, onRoad, place, vehicle.GetOrigin(), now, towAfterSeconds))
				open++;
		}

		// A car towed, stored, collected or scrapped since the last pass closes its call.
		array<string> gone = {};
		foreach (string watchedId, LF_TowCallWatch watch : Watches())
		{
			if (seen.Find(watchedId) < 0)
				gone.Insert(watchedId);
		}

		foreach (string goneId : gone)
		{
			Observe(goneId, false, false, false, false, string.Empty, vector.Zero, now, towAfterSeconds);
		}

		return open;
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
//! World-end reset of LF_TowCalls's statics (LF_StaticReset finds it by reflection).
class LF_TowCalls_StaticResetHook : LF_StaticResetHook
{
	override string Owner()
	{
		return "LF_TowCalls";
	}

	override void Apply()
	{
		LF_TowCalls.ResetStatics();
	}
}

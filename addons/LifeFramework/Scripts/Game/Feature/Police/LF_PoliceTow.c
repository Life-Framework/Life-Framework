//------------------------------------------------------------------------------------------------
//! The police tow truck (#5730, D15: an action, no physics carry). An on-duty officer uses "Hook
//! car" on the tow truck; the nearest owned civilian car within HOOK_METRES is hooked to it. When
//! the truck comes within ARRIVE_METRES of an impound desk, the hooked car leaves the street on
//! LF_VehicleTow's path: its record reads TOWED and the desk asks the tow fee.
//!
//! Refused: an officer off duty, a truck standing in the impound yard, a car too far from the
//! truck, a car that is no owned record (job cars), a police car (it carries a siren knob), a car
//! someone sits in, a stolen car, and a second car on a truck that already carries one ("Unhook
//! car" lets go first). A hooked car that is driven off (or sat in) before the drop is let go. Hooks are session state on the server: a restart impounds every street car anyway.
//------------------------------------------------------------------------------------------------
class LF_PoliceTowRules
{
	//------------------------------------------------------------------------------------------------
	//! The pure hook rule. \return "" when the car may be hooked, else the refusal string key.
	//! \param truckInYard The truck stands in an impound yard: a hook there would drop at once, so a
	//! car just released onto the yard pad could be towed again (and billed again).
	static string Refusal(bool onDuty, float metresToTruck, bool ownedCar, bool policeCar, bool occupied, bool truckLoaded, bool truckInYard, bool stolen)
	{
		if (!onDuty)
			return "#LF-PoliceTow_OnDutyOnly";

		if (truckLoaded)
			return "#LF-PoliceTow_Loaded";

		if (truckInYard)
			return "#LF-PoliceTow_InYard";

		if (!ownedCar || metresToTruck > LF_PoliceTow.HOOK_METRES)
			return "#LF-PoliceTow_NoCar";

		if (policeCar)
			return "#LF-PoliceTow_PoliceCar";

		if (occupied)
			return "#LF-PoliceTow_Occupied";

		// The theft victim never pays a tow fee (the sweep exempts a stolen car too).
		if (stolen)
			return "#LF-PoliceTow_Stolen";

		return "";
	}

	//------------------------------------------------------------------------------------------------
	//! Whether the hook looks at this car first: owned, civilian, empty, not stolen.
	static bool Eligible(bool ownedCar, bool policeCar, bool occupied, bool stolen)
	{
		return ownedCar && !policeCar && !occupied && !stolen;
	}
}

//------------------------------------------------------------------------------------------------
//! One hooked car: server-only, never sent over the network.
class LF_PoliceTowHook
{
	EntityID m_Truck;
	string m_sVehicleId;
	vector m_vHookedAt;
	//! Persistent id of the hooking officer, paid the tow bonus at the drop (LF_PoliceTowPay).
	string m_sOfficerUid;
}

//------------------------------------------------------------------------------------------------
class LF_PoliceTow
{
	static const string FEATURE = "PoliceTow";
	static const float HOOK_METRES = 15; // lf-fixed: "beside the truck"; a Ural plus a car length
	static const float ARRIVE_METRES = 40; // lf-fixed: the truck is in the impound yard
	static const float DRIVEN_OFF_METRES = 20; // lf-fixed: a hooked car moved this far was driven away
	static const int TICK_MS = 2000; // lf-fixed: arrival check cadence while a car is hooked

	protected static ref array<ref LF_PoliceTowHook> s_aHooks;
	protected static bool s_bScheduled;

	//------------------------------------------------------------------------------------------------
	protected static array<ref LF_PoliceTowHook> Hooks()
	{
		if (!s_aHooks)
			s_aHooks = new array<ref LF_PoliceTowHook>();

		return s_aHooks;
	}

	//------------------------------------------------------------------------------------------------
	static void ResetStatics()
	{
		if (s_bScheduled && GetGame() && GetGame().GetCallqueue())
			GetGame().GetCallqueue().Remove(Tick);

		s_bScheduled = false;
		s_aHooks = null;
	}

	//------------------------------------------------------------------------------------------------
	//! The vehicle id of the car the truck carries, "" when none.
	static string HookedOn(IEntity truck)
	{
		LF_PoliceTowHook hook = HookOf(truck);
		if (!hook)
			return "";

		return hook.m_sVehicleId;
	}

	//------------------------------------------------------------------------------------------------
	protected static LF_PoliceTowHook HookOf(IEntity truck)
	{
		if (!truck)
			return null;

		EntityID truckId = truck.GetID();
		foreach (LF_PoliceTowHook hook : Hooks())
		{
			if (hook.m_Truck == truckId)
				return hook;
		}

		return null;
	}

	//------------------------------------------------------------------------------------------------
	//! The owned record id of a live car, "" when the car is no owned record (a job car, a police car from the pool)
	//! or a hangar helicopter (the impound desk never releases one, so its tow fee is never paid, #5732).
	static string OwnedIdOf(IEntity car)
	{
		if (!car)
			return "";

		foreach (LF_VehicleRecord record : LF_VehicleOwnership.ExportAll())
		{
			if (!record.m_bStored && !LF_VehicleOwnership.IsHangarRecord(record) && LF_VehicleOwnership.GetVehicle(record.m_sVehicleId) == car)
				return record.m_sVehicleId;
		}

		return "";
	}

	//------------------------------------------------------------------------------------------------
	//! Server: the nearest car within HOOK_METRES of the truck that may be hooked, so a patrol car or
	//! job van parked closer never blocks the hook. When none may be, the nearest vehicle (Hook then
	//! says why). Null when none.
	static IEntity NearestCar(IEntity truck)
	{
		if (!truck)
			return null;

		IEntity nearest;
		IEntity nearestEligible;
		float best = HOOK_METRES + 1;
		float bestEligible = HOOK_METRES + 1;
		foreach (IEntity vehicle : LF_Utils.GetNearbyVehicles(truck.GetOrigin(), HOOK_METRES))
		{
			if (!vehicle || vehicle == truck)
				continue;

			float metres = vector.Distance(vehicle.GetOrigin(), truck.GetOrigin());
			if (metres < best)
			{
				best = metres;
				nearest = vehicle;
			}

			if (metres < bestEligible && LF_PoliceTowRules.Eligible(!OwnedIdOf(vehicle).IsEmpty(), IsPoliceCar(vehicle), LF_Garage.HasOccupants(vehicle), IsStolen(vehicle)))
			{
				bestEligible = metres;
				nearestEligible = vehicle;
			}
		}

		if (nearestEligible)
			return nearestEligible;

		return nearest;
	}

	//------------------------------------------------------------------------------------------------
	static bool IsStolen(IEntity car)
	{
		LF_VehicleLockComponent vehicleLock = LF_Component<LF_VehicleLockComponent>.Find(car);
		return vehicleLock && vehicleLock.IsStolen();
	}

	//------------------------------------------------------------------------------------------------
	//! Server: the truck lets go of its car (the officer hooked the wrong one).
	//! \return The vehicle id let go, "" when the truck carried none.
	static string Unhook(IEntity truck)
	{
		LF_PoliceTowHook hook = HookOf(truck);
		if (!hook)
			return "";

		string vehicleId = hook.m_sVehicleId;
		Release(vehicleId);
		LF_Debug.Info(FEATURE, string.Format("unhooked %1 from truck %2", vehicleId, truck));
		return vehicleId;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: hooks `car` to `truck`. The officer's duty is read by the caller from the real account.
	//! param officerUid The hooking officer's persistent id; the drop pays them the tow bonus.
	//! \return "" when hooked, else the refusal string key (logged).
	static string Hook(bool onDuty, IEntity truck, IEntity car, string officerUid = "")
	{
		if (!Replication.IsServer() || !truck)
			return "#LF-PoliceTow_NoCar";

		float metres = HOOK_METRES + 1;
		string vehicleId;
		bool policeCar;
		bool occupied;
		bool stolen;
		if (car && car != truck)
		{
			metres = vector.Distance(car.GetOrigin(), truck.GetOrigin());
			vehicleId = OwnedIdOf(car);
			policeCar = IsPoliceCar(car);
			occupied = LF_Garage.HasOccupants(car);
			stolen = IsStolen(car);
		}

		string refusal = LF_PoliceTowRules.Refusal(onDuty, metres, !vehicleId.IsEmpty(), policeCar, occupied, HookOf(truck) != null, AtImpound(truck.GetOrigin()), stolen);
		if (!refusal.IsEmpty())
		{
			LF_Debug.Warn(FEATURE, string.Format("hook refused: %1 car=%2 truck=%3", refusal, vehicleId, truck));
			return refusal;
		}

		// One truck per car: a car another truck already carries moves to this one.
		Release(vehicleId);
		LF_PoliceTowHook hook = new LF_PoliceTowHook();
		hook.m_Truck = truck.GetID();
		hook.m_sVehicleId = vehicleId;
		hook.m_vHookedAt = car.GetOrigin();
		hook.m_sOfficerUid = officerUid;
		Hooks().Insert(hook);
		LF_Debug.Info(FEATURE, string.Format("hooked %1 plate=%2 to truck %3", vehicleId, LF_VehicleOwnership.GetPlate(vehicleId), truck));
		Schedule();
		return "";
	}

	//------------------------------------------------------------------------------------------------
	//! A police car carries a siren knob, on the body or on a child slot (the UAZ's light bar).
	static bool IsPoliceCar(IEntity car)
	{
		if (!car)
			return false;

		if (car.FindComponent(LF_SirenKnobComponent))
			return true;

		IEntity child = car.GetChildren();
		while (child)
		{
			if (child.FindComponent(LF_SirenKnobComponent))
				return true;

			child = child.GetSibling();
		}

		return false;
	}

	//------------------------------------------------------------------------------------------------
	protected static void Release(string vehicleId)
	{
		for (int i = Hooks().Count() - 1; i >= 0; i--)
		{
			if (Hooks()[i].m_sVehicleId == vehicleId)
				Hooks().Remove(i);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected static void Schedule()
	{
		if (s_bScheduled || !GetGame() || !GetGame().GetCallqueue())
			return;

		s_bScheduled = true;
		GetGame().GetCallqueue().CallLater(Tick, TICK_MS, true);
	}

	//------------------------------------------------------------------------------------------------
	protected static void Tick()
	{
		Check(System.GetUnixTime());
		if (Hooks().IsEmpty() && GetGame() && GetGame().GetCallqueue())
		{
			GetGame().GetCallqueue().Remove(Tick);
			s_bScheduled = false;
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Server: one pass over the hooks. A truck inside an impound yard drops its car (TOWED); a hook
	//! whose truck or car is gone, or whose car was driven off or sat in, is let go.
	//! \param now Unix seconds.
	//! \return The number of cars towed to the lot.
	static int Check(int now)
	{
		if (!Replication.IsServer())
			return 0;

		int towed = 0;
		for (int i = Hooks().Count() - 1; i >= 0; i--)
		{
			LF_PoliceTowHook hook = Hooks()[i];
			IEntity truck;
			if (GetGame() && GetGame().GetWorld())
				truck = GetGame().GetWorld().FindEntityByID(hook.m_Truck);

			IEntity car = LF_VehicleOwnership.GetVehicle(hook.m_sVehicleId);
			if (!truck || !car)
			{
				LF_Debug.Info(FEATURE, string.Format("hook on %1 let go: truck or car gone", hook.m_sVehicleId));
				Hooks().Remove(i);
				continue;
			}

			if (LF_Garage.HasOccupants(car) || vector.Distance(car.GetOrigin(), hook.m_vHookedAt) > DRIVEN_OFF_METRES)
			{
				LF_Debug.Info(FEATURE, string.Format("hook on %1 let go: the car was taken", hook.m_sVehicleId));
				Hooks().Remove(i);
				continue;
			}

			if (!AtImpound(truck.GetOrigin()))
				continue;

			Hooks().Remove(i);
			if (LF_VehicleTow.TowAt(hook.m_sVehicleId, car, now))
			{
				towed++;
				LF_Debug.Info(FEATURE, string.Format("truck %1 dropped %2 at the impound lot", truck, hook.m_sVehicleId));
				LF_PoliceTowPay.OnTowed(hook.m_sOfficerUid, hook.m_sVehicleId, now);
			}
		}

		return towed;
	}

	//------------------------------------------------------------------------------------------------
	//! Whether `origin` is within ARRIVE_METRES of an impound desk.
	static bool AtImpound(vector origin)
	{
		if (!GetGame() || !GetGame().GetWorld())
			return false;

		LF_PoliceTowDeskQuery query = new LF_PoliceTowDeskQuery();
		GetGame().GetWorld().QueryEntitiesBySphere(origin, ARRIVE_METRES, query.OnHit, null, EQueryEntitiesFlags.ALL);
		return query.m_bFound;
	}
}

//------------------------------------------------------------------------------------------------
//! One sphere query for an impound desk; no static outlives the call.
class LF_PoliceTowDeskQuery : Managed
{
	bool m_bFound;

	//------------------------------------------------------------------------------------------------
	bool OnHit(IEntity entity)
	{
		if (entity && LF_Component<LF_ImpoundDeskComponent>.Find(entity))
		{
			m_bFound = true;
			return false;
		}

		return true;
	}
}

//------------------------------------------------------------------------------------------------
//! World-end reset of LF_PoliceTow's statics (LF_StaticReset finds it by reflection).
class LF_PoliceTow_StaticResetHook : LF_StaticResetHook
{
	override string Owner()
	{
		return "LF_PoliceTow";
	}

	override void Apply()
	{
		LF_PoliceTow.ResetStatics();
	}
}

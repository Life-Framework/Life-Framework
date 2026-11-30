// LF_LandingRule.c - no landing in a town zone except on a marked pad (WW-13, #5290, decision D7).
//
// Inside a town's safe zone a helicopter may touch down only on a marked landing pad (a prop carrying
// LF_LandingPadComponent, found by kind through LF_Places, never by coordinates). Below WARN_HEIGHT with no pad
// within PAD_RADIUS the pilot is warned in words (a toast, not a window). After an off-pad touchdown in a town
// nobody can get out (the vanilla get-out action refuses) until the helicopter lifts off and lands on a pad or
// outside every town zone. The server decides and writes the hold as a replicated flag on the vehicle, so the
// action row hides on every rider's machine, late boarders and late joiners included (LF_LandingRuleClient.c,
// #5411). A hover below LOW_HOVER_HEIGHT that is almost still counts as a touchdown: riders could step out of it.
// Nothing is saved: a restart frees every helicopter.

//------------------------------------------------------------------------------------------------
class LF_LandingRule
{
	static const string FEATURE = "LandingRule";
	static const string KIND_PAD = "LandingPad";
	static const string TITLE = "#LF-LandingRule_Title";
	static const string KEY_WARN = "#LF-LandingRule_Warn";
	static const string KEY_REFUSED = "#LF-LandingRule_Refused";
	static const string KEY_NO_EXIT = "#LF-LandingRule_NoExit";
	//! A pad covers this many meters around its origin, flat (XZ).
	static const float PAD_RADIUS = 20;	// lf-fixed: the D7 rule, a marked pad is one UH-1H rotor span plus room
	//! The pilot is warned below this height above ground.
	static const float WARN_HEIGHT = 30;	// lf-fixed: the D7 rule
	//! A hover lower than this (meters above the terrain) and slower than LOW_HOVER_SPEED is a touchdown (#5411).
	static const float LOW_HOVER_HEIGHT = 3;	// lf-fixed: low enough to step out, not a tunable
	//! Meters per second; below this a low hover is a hold-still drop-off, not a pass.
	static const float LOW_HOVER_SPEED = 2;	// lf-fixed: not a tunable
	//! A helicopter that moves this far (flat) while down is judged again (a hover-taxi onto or off a pad).
	static const float REJUDGE_DISTANCE = 5;	// lf-fixed: well inside PAD_RADIUS, not a tunable
	static const int TICK_MS = 500;	// lf-fixed: detection cadence, not a gameplay tunable
	static const int WARN_GAP_MS = 8000;	// lf-fixed: one warning per pilot per 8 s, not a tunable

	//! Helicopters held on the ground after an off-pad touchdown in a town.
	protected static ref array<EntityID> s_aHeld;
	//! Helicopters seen in the air since their last touchdown (a touchdown is the air-to-ground change).
	protected static ref array<EntityID> s_aAirborne;
	//! Where each helicopter that is down was last judged (cleared when it flies again).
	protected static ref map<EntityID, vector> s_mGroundAt;
	protected static ref map<int, int> s_mLastWarn;
	protected static bool s_bStarted;
	protected static int s_iRefused;

	//------------------------------------------------------------------------------------------------
	static void ResetStatics()
	{
		if (s_bStarted && GetGame() && GetGame().GetCallqueue())
			GetGame().GetCallqueue().Remove(Tick);

		s_bStarted = false;
		s_aHeld = null;
		s_aAirborne = null;
		s_mGroundAt = null;
		s_mLastWarn = null;
		s_iRefused = 0;
	}

	//------------------------------------------------------------------------------------------------
	//! \return How many touchdowns the rule refused this session (tests read it).
	static int RefusedCount()
	{
		return s_iRefused;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: starts the tick once (the first pad placed starts it; with no pad there is nothing to land on).
	static void Ensure()
	{
		if (s_bStarted || !Replication.IsServer() || !GetGame() || !GetGame().GetCallqueue())
			return;

		s_bStarted = true;
		GetGame().GetCallqueue().CallLater(Tick, TICK_MS, true);
	}

	//------------------------------------------------------------------------------------------------
	//! Pure: a town zone needs a pad; anywhere else is free.
	static bool Allows(bool inTown, bool nearPad)
	{
		if (!inTown)
			return true;

		return nearPad;
	}

	//------------------------------------------------------------------------------------------------
	//! Pure: warn a pilot who is low over a town with no pad in reach.
	static bool ShouldWarn(bool inTown, bool nearPad, float height)
	{
		return inTown && !nearPad && height < WARN_HEIGHT;
	}

	//------------------------------------------------------------------------------------------------
	static bool InTown(vector point)
	{
		return LF_Zones.IsSafe(point);
	}

	//------------------------------------------------------------------------------------------------
	//! A placed landing pad within PAD_RADIUS of point (flat).
	static bool NearPad(vector point)
	{
		array<IEntity> pads = {};
		LF_Places.FindAll(KIND_PAD, pads);
		float limit = PAD_RADIUS * PAD_RADIUS;
		foreach (IEntity pad : pads)
		{
			if (pad && vector.DistanceSqXZ(pad.GetOrigin(), point) <= limit)
				return true;
		}

		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! Whether a touchdown at point is allowed (no state, no log).
	static bool AllowsTouchdownAt(vector point)
	{
		return Allows(InTown(point), NearPad(point));
	}

	//------------------------------------------------------------------------------------------------
	//! Server: a helicopter touched down at point. An off-pad touchdown in a town holds it (nobody gets out);
	//! an allowed one frees it. \param playerId The pilot, or 0 (nobody is told). \return True when allowed.
	static bool Touchdown(EntityID vehicleId, int playerId, vector point)
	{
		if (!s_aHeld)
			s_aHeld = {};

		if (AllowsTouchdownAt(point))
		{
			if (s_aHeld.Contains(vehicleId))
			{
				s_aHeld.RemoveItem(vehicleId);
				LF_Debug.Info(FEATURE, string.Format("released: helicopter landed at %1 where landing is allowed", point));
				SendHold(vehicleId, false);
			}

			return true;
		}

		s_iRefused++;
		LF_Debug.Warn(FEATURE, string.Format("refused: touchdown at %1 in a town zone with no landing pad within %2 m; nobody can get out until it lifts off", point, PAD_RADIUS));
		if (!s_aHeld.Contains(vehicleId))
			s_aHeld.Insert(vehicleId);

		SendHold(vehicleId, true);
		if (playerId > 0)
			LF_NotificationManagerComponent.NotifyPlayer(playerId, TITLE, KEY_REFUSED, 6.0, LF_ENotificationType.WARNING);

		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: whether anyone may get out of this vehicle (false after a refused touchdown).
	static bool MayExit(EntityID vehicleId)
	{
		if (!s_aHeld)
			return true;

		return !s_aHeld.Contains(vehicleId);
	}

	//------------------------------------------------------------------------------------------------
	//! The get-out check for any machine: the server's held list, or the vehicle's replicated hold flag.
	static bool MayExitVehicle(IEntity vehicle)
	{
		if (!vehicle)
			return true;

		if (!MayExit(vehicle.GetID()))
			return false;

		Vehicle asVehicle = Vehicle.Cast(vehicle);
		if (!asVehicle)
			return true;

		return !asVehicle.LF_IsLandingHeld();
	}

	//------------------------------------------------------------------------------------------------
	//! Pure: whether a reading is a touchdown: ground contact, or a hover low and slow enough to step out of.
	static bool CountsAsGround(bool contact, float height, float speed)
	{
		if (contact)
			return true;

		return height < LOW_HOVER_HEIGHT && speed < LOW_HOVER_SPEED;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: write the hold to the vehicle's replicated flag (every machine reads it).
	protected static void SendHold(EntityID vehicleId, bool held)
	{
		if (!Replication.IsServer() || !GetGame() || !GetGame().GetWorld())
			return;

		Vehicle vehicle = Vehicle.Cast(GetGame().GetWorld().FindEntityByID(vehicleId));
		if (vehicle)
			vehicle.LF_SetLandingHeld(held);
	}

	//------------------------------------------------------------------------------------------------
	protected static void Warn(int playerId)
	{
		if (!s_mLastWarn)
			s_mLastWarn = new map<int, int>();

		int now = GetGame().GetWorld().GetWorldTime();
		int last;
		if (s_mLastWarn.Find(playerId, last) && now - last < WARN_GAP_MS)
			return;

		s_mLastWarn.Set(playerId, now);
		LF_NotificationManagerComponent.NotifyPlayer(playerId, TITLE, KEY_WARN, 4.0, LF_ENotificationType.WARNING);
	}

	//------------------------------------------------------------------------------------------------
	//! Server tick: each helicopter pilot is read like the flight check reads them (LF_FlightCheckGateWatch).
	protected static void Tick()
	{
		if (!Replication.IsServer() || !GetGame().GetPlayerManager() || !GetGame().GetWorld())
			return;

		if (!s_aAirborne)
			s_aAirborne = {};

		ReleaseGrounded();
		array<int> players = {};
		GetGame().GetPlayerManager().GetPlayers(players);
		foreach (int playerId : players)
		{
			IEntity body = GetGame().GetPlayerManager().GetPlayerControlledEntity(playerId);
			if (!body)
				continue;

			Vehicle vehicle = Vehicle.Cast(SCR_CompartmentAccessComponent.GetVehicleIn(body));
			if (!vehicle || vehicle.GetPilot() != body)
				continue;

			VehicleHelicopterSimulation simulation = VehicleHelicopterSimulation.Cast(vehicle.FindComponent(VehicleHelicopterSimulation));
			if (!simulation)
				continue;

			vector point = vehicle.GetOrigin();
			float height = point[1] - GetGame().GetWorld().GetSurfaceY(point[0], point[2]);
			// The low-hover test measures the skids (the lowest point of the bounds), not the origin.
			vector mins;
			vector maxs;
			vehicle.GetWorldBounds(mins, maxs);
			float clearance = mins[1] - GetGame().GetWorld().GetSurfaceY(point[0], point[2]);
			float speed = simulation.GetVelocity().Length();
			Step(vehicle.GetID(), playerId, point, height, CountsAsGround(simulation.HasAnyGroundContact(), clearance, speed));
		}
	}

	//------------------------------------------------------------------------------------------------
	//! A held helicopter nobody can lift off (deleted, destroyed, or no player in the pilot's seat: dead, gone) is
	//! freed, so no rider is trapped for good.
	protected static void ReleaseGrounded()
	{
		if (!s_aHeld || s_aHeld.IsEmpty())
			return;

		array<EntityID> held = {};
		held.Copy(s_aHeld);
		foreach (EntityID vehicleId : held)
		{
			Vehicle vehicle = Vehicle.Cast(GetGame().GetWorld().FindEntityByID(vehicleId));
			if (vehicle)
			{
				DamageManagerComponent damage = DamageManagerComponent.Cast(vehicle.FindComponent(DamageManagerComponent));
				IEntity pilot = vehicle.GetPilot();
				bool wrecked = damage && damage.IsDestroyed();
				if (!wrecked && pilot && GetGame().GetPlayerManager().GetPlayerIdFromControlledEntity(pilot) > 0)
					continue;
			}

			s_aHeld.RemoveItem(vehicleId);
			LF_Debug.Info(FEATURE, "released: the held helicopter is gone, wrecked or has no pilot to lift it off");
			if (vehicle)
				SendHold(vehicleId, false);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Tests: forget the held, airborne and warning state without stopping the live tick.
	static void ClearState()
	{
		if (s_aHeld)
		{
			foreach (EntityID vehicleId : s_aHeld)
			{
				SendHold(vehicleId, false);
			}
		}

		s_aHeld = null;
		s_aAirborne = null;
		s_mGroundAt = null;
		s_mLastWarn = null;
		s_iRefused = 0;
	}

	//------------------------------------------------------------------------------------------------
	//! One pilot's reading: in the air it may warn; the air-to-ground change is a touchdown.
	static void Step(EntityID vehicleId, int playerId, vector point, float height, bool onGround)
	{
		if (!s_aAirborne)
			s_aAirborne = {};

		if (!onGround)
		{
			if (s_mGroundAt)
				s_mGroundAt.Remove(vehicleId);

			if (!s_aAirborne.Contains(vehicleId))
				s_aAirborne.Insert(vehicleId);

			if (ShouldWarn(InTown(point), NearPad(point), height))
				Warn(playerId);

			return;
		}

		if (!s_mGroundAt)
			s_mGroundAt = new map<EntityID, vector>();

		if (s_aAirborne.Contains(vehicleId))
		{
			s_aAirborne.RemoveItem(vehicleId);
			s_mGroundAt.Set(vehicleId, point);
			Touchdown(vehicleId, playerId, point);
			return;
		}

		// Still down (on the skids or in a low hover): a hover-taxi or crawl of more than REJUDGE_DISTANCE is judged
		// again, so taxiing onto a pad frees the helicopter and crawling off one holds it.
		vector last;
		if (!s_mGroundAt.Find(vehicleId, last) || vector.DistanceSqXZ(last, point) < REJUDGE_DISTANCE * REJUDGE_DISTANCE)
			return;

		s_mGroundAt.Set(vehicleId, point);
		Touchdown(vehicleId, playerId, point);
	}
}

//------------------------------------------------------------------------------------------------
//! The vanilla get-out row also asks the rule: nobody leaves a helicopter held after an off-pad touchdown.
modded class SCR_GetOutAction
{
	//------------------------------------------------------------------------------------------------
	override bool CanBePerformedScript(IEntity user)
	{
		if (!super.CanBePerformedScript(user))
			return false;

		if (!GetOwner() || LF_LandingRule.MayExitVehicle(GetOwner().GetRootParent()))
			return true;

		SetCannotPerformReason(LF_LandingRule.KEY_NO_EXIT);
		return false;
	}
}

//------------------------------------------------------------------------------------------------
//! "Jump out" is a separate vanilla row with no height limit; a held helicopter refuses it too.
modded class SCR_JumpOutAction
{
	//------------------------------------------------------------------------------------------------
	override bool CanBePerformedScript(IEntity user)
	{
		if (!super.CanBePerformedScript(user))
			return false;

		if (!GetOwner() || LF_LandingRule.MayExitVehicle(GetOwner().GetRootParent()))
			return true;

		SetCannotPerformReason(LF_LandingRule.KEY_NO_EXIT);
		return false;
	}
}

//------------------------------------------------------------------------------------------------
//! World-end reset of LF_LandingRule's statics (LF_StaticReset finds it by reflection).
class LF_LandingRule_StaticResetHook : LF_StaticResetHook
{
	override string Owner()
	{
		return "LF_LandingRule";
	}

	override void Apply()
	{
		LF_LandingRule.ResetStatics();
	}
}

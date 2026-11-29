//------------------------------------------------------------------------------------------------
//! A marker of the pilot check flight (#5342, split from #5277): four stand on the course, each with
//! an order 0 to 3, and register in LF_Places as kind FlightCheckGate under `flight_check#<order>`, so
//! the course is found by component and never by coordinates (the pack places them). What each order
//! asks of the helicopter:
//!   0 lift off   the helicopter is at least m_fLiftHeight metres above the ground
//!   1 hover      inside m_fRadius of the marker, slower than m_fHoverSpeed, held m_fHoverSeconds
//!   2 cross      inside m_fRadius of the marker
//!   3 land       inside m_fRadius of the marker, on the ground, slower than m_fLandSpeed, engine off
//! The server tick (LF_FlightCheckGateWatch) reads the state of the helicopter each pilot with an open
//! flight sits in and feeds the course (FeedCourse). A detected gate calls LF_FlightCheck.ReachGate
//! with its order; the rules there decide pass, next gate or fail. Before lift off only gate 0 is
//! watched (a helicopter parked on the pad is not a landing); after it every gate still ahead is, so a
//! gate flown out of order fails the run and LastFailedGate names the one that was due.
//------------------------------------------------------------------------------------------------

//! What the tick read off one helicopter this frame. Pure data: a test fills it by hand.
class LF_FlightGateState : Managed
{
	vector m_vPosition;
	//! Metres above the ground under the helicopter.
	float m_fHeight;
	//! Metres per second.
	float m_fSpeed;
	bool m_bGrounded;
	bool m_bEngineOn;

	static LF_FlightGateState Make(vector position, float height, float speed, bool grounded, bool engineOn)
	{
		LF_FlightGateState state = new LF_FlightGateState();
		state.m_vPosition = position;
		state.m_fHeight = height;
		state.m_fSpeed = speed;
		state.m_bGrounded = grounded;
		state.m_bEngineOn = engineOn;
		return state;
	}
}

//------------------------------------------------------------------------------------------------
[ComponentEditorProps(category: "LifeFramework/Feature/License", description: "A marker of the pilot check flight: lift off, hover, cross or land by its order.")]
class LF_FlightCheckGateComponentClass : ScriptComponentClass
{
}

//------------------------------------------------------------------------------------------------
class LF_FlightCheckGateComponent : ScriptComponent
{
	static const string PLACE_KIND = "FlightCheckGate";
	static const string COURSE_ID = "flight_check";
	static const int LIFT_OFF = 0;
	static const int HOVER = 1;
	static const int CROSS = 2;
	static const int LAND = 3;

	[Attribute("-1", UIWidgets.Auto, desc: "Position on the course: 0 lift off, 1 hover, 2 cross, 3 land. Flown in this order; any other gate fails the check.")]
	protected int m_iOrder;

	[Attribute("15", UIWidgets.EditBox, desc: "Metres from the marker's origin (flat, height ignored) that count as at the marker.")]
	protected float m_fRadius;

	[Attribute("5", UIWidgets.EditBox, desc: "Lift off: metres above the ground the helicopter must reach.")]
	protected float m_fLiftHeight;

	[Attribute("3", UIWidgets.EditBox, desc: "Hover: the top speed in metres per second that still counts as hovering.")]
	protected float m_fHoverSpeed;

	[Attribute("3", UIWidgets.EditBox, desc: "Hover: seconds the hover must be held inside the radius.")]
	protected float m_fHoverSeconds;

	[Attribute("1", UIWidgets.EditBox, desc: "Land: the top speed in metres per second that counts as stopped on the pad.")]
	protected float m_fLandSpeed;

	//! Hover seconds held so far, by account.
	protected ref map<string, float> m_mHeld = new map<string, float>();

	//------------------------------------------------------------------------------------------------
	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);

		Register(owner);
		LF_FlightCheckGateWatch.Ensure();
	}

	//------------------------------------------------------------------------------------------------
	protected void Register(IEntity owner)
	{
		if (!owner)
			return;

		if (m_iOrder < 0)
		{
			LF_Debug.Warn(LF_FlightCheck.FEATURE, string.Format("flight check gate on %1 has no order yet; no flight can meet it", owner.GetName()));
			return;
		}

		if (m_iOrder >= LF_FlightCheck.GATE_COUNT)
		{
			LF_Debug.Error(LF_FlightCheck.FEATURE, string.Format("flight check gate on %1 has order %2; the course has gates 0 to %3", owner.GetName(), m_iOrder, LF_FlightCheck.GATE_COUNT - 1));
			return;
		}

		LF_Places.Register(PLACE_KIND, LF_Places.OrderedId(COURSE_ID, m_iOrder), owner);
	}

	//------------------------------------------------------------------------------------------------
	//! Sets this gate's order and radius after it was spawned (tests, a spawner), and registers it.
	void Configure(int order, float radius)
	{
		IEntity owner = GetOwner();
		if (owner && m_iOrder >= 0 && m_iOrder < LF_FlightCheck.GATE_COUNT)
		{
			if (LF_Places.Find(PLACE_KIND, LF_Places.OrderedId(COURSE_ID, m_iOrder)) == owner)
				LF_Places.Unregister(PLACE_KIND, LF_Places.OrderedId(COURSE_ID, m_iOrder));
		}

		m_iOrder = order;
		m_fRadius = radius;
		m_mHeld.Clear();
		Register(owner);
	}

	//------------------------------------------------------------------------------------------------
	int GetOrder()
	{
		return m_iOrder;
	}

	//------------------------------------------------------------------------------------------------
	float GetRadius()
	{
		return m_fRadius;
	}

	//------------------------------------------------------------------------------------------------
	//! The gate of this order on the course, or null when none is placed.
	static LF_FlightCheckGateComponent Find(int order)
	{
		IEntity entity = LF_Places.Find(PLACE_KIND, LF_Places.OrderedId(COURSE_ID, order));
		if (!entity)
			return null;

		return LF_FlightCheckGateComponent.Cast(entity.FindComponent(LF_FlightCheckGateComponent));
	}

	//------------------------------------------------------------------------------------------------
	protected bool Inside(vector position)
	{
		IEntity owner = GetOwner();
		if (!owner)
			return false;

		return vector.DistanceXZ(owner.GetOrigin(), position) <= m_fRadius;
	}

	//------------------------------------------------------------------------------------------------
	//! Whether state meets this gate now. Hover counts dt toward the hold for uid and resets it when
	//! the helicopter leaves the radius or speeds up.
	bool Detect(string uid, notnull LF_FlightGateState state, float dt)
	{
		switch (m_iOrder)
		{
			case LIFT_OFF:
				return !state.m_bGrounded && state.m_fHeight >= m_fLiftHeight;

			case HOVER:
			{
				if (state.m_bGrounded || !Inside(state.m_vPosition) || state.m_fSpeed > m_fHoverSpeed)
				{
					m_mHeld.Remove(uid);
					return false;
				}

				float held = m_mHeld.Get(uid) + dt;
				if (held < m_fHoverSeconds)
				{
					m_mHeld.Set(uid, held);
					return false;
				}

				m_mHeld.Remove(uid);
				return true;
			}

			case CROSS:
				return Inside(state.m_vPosition);

			case LAND:
				return state.m_bGrounded && !state.m_bEngineOn && state.m_fSpeed <= m_fLandSpeed && Inside(state.m_vPosition);
		}

		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: feed one helicopter's state to the gates of uid's open flight. Before lift off only
	//! gate 0 is watched; after it every gate still ahead, in order, and the first detected one calls
	//! LF_FlightCheck.ReachGate with its order.
	//! \param[out] gate The order of the gate that was met, or -1.
	//! \return The check's answer for the gate met; NO_RUN when no flight is open or no gate was met.
	static LF_EFlightCheck FeedCourse(IEntity player, string uid, notnull LF_FlightGateState state, float dt, out int gate)
	{
		gate = -1;
		int next = LF_FlightCheck.NextGate(uid);
		if (next < 0)
			return LF_EFlightCheck.NO_RUN;

		int last = LF_FlightCheck.GATE_COUNT - 1;
		if (next == LIFT_OFF)
			last = LIFT_OFF;

		for (int order = next; order <= last; order++)
		{
			LF_FlightCheckGateComponent component = Find(order);
			if (!component || !component.Detect(uid, state, dt))
				continue;

			gate = order;
			LF_EFlightCheck outcome = LF_FlightCheck.ReachGate(player, uid, order);
			LF_Debug.Info(LF_FlightCheck.FEATURE, string.Format("flight check gate %1: %2 met it, the check says %3", order, uid, typename.EnumToString(LF_EFlightCheck, outcome)));
			return outcome;
		}

		return LF_EFlightCheck.NO_RUN;
	}
}

//------------------------------------------------------------------------------------------------
//! The server tick that reads each pilot's helicopter while a check flight is open. Started by the
//! first gate placed; idle when no flight is open. A player who is not the pilot of a helicopter
//! feeds nothing (the run waits; the desk can FailGate an abandoned one).
class LF_FlightCheckGateWatch
{
	static const int TICK_MS = 250;	// lf-fixed: detection cadence; the hover hold counts these ticks, not a tunable
	protected static bool s_bStarted;

	//------------------------------------------------------------------------------------------------
	static void ResetStatics()
	{
		if (s_bStarted && GetGame() && GetGame().GetCallqueue())
			GetGame().GetCallqueue().Remove(Tick);

		s_bStarted = false;
	}

	//------------------------------------------------------------------------------------------------
	static void Ensure()
	{
		if (s_bStarted || !GetGame() || !GetGame().GetCallqueue())
			return;

		s_bStarted = true;
		GetGame().GetCallqueue().CallLater(Tick, TICK_MS, true);
	}

	//------------------------------------------------------------------------------------------------
	protected static void Tick()
	{
		if (!Replication.IsServer() || !GetGame().GetPlayerManager())
			return;

		array<int> players = {};
		GetGame().GetPlayerManager().GetPlayers(players);
		foreach (int playerId : players)
		{
			IEntity body = GetGame().GetPlayerManager().GetPlayerControlledEntity(playerId);
			if (!body)
				continue;

			string uid = LF_Utils.GetPlayerUID(body);
			if (uid.IsEmpty() || LF_FlightCheck.NextGate(uid) < 0)
				continue;

			LF_FlightGateState state = ReadState(body);
			if (!state)
				continue;

			int gate;
			LF_FlightCheckGateComponent.FeedCourse(body, uid, state, TICK_MS * 0.001, gate);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! The state of the helicopter body pilots, or null when body is not a helicopter's pilot.
	static LF_FlightGateState ReadState(IEntity body)
	{
		Vehicle vehicle = Vehicle.Cast(SCR_CompartmentAccessComponent.GetVehicleIn(body));
		if (!vehicle || vehicle.GetPilot() != body)
			return null;

		VehicleHelicopterSimulation simulation = VehicleHelicopterSimulation.Cast(vehicle.FindComponent(VehicleHelicopterSimulation));
		if (!simulation)
			return null;

		vector position = vehicle.GetOrigin();
		float height = position[1] - GetGame().GetWorld().GetSurfaceY(position[0], position[2]);
		float speed = 0;
		Physics physics = vehicle.GetPhysics();
		if (physics)
			speed = physics.GetVelocity().Length();

		return LF_FlightGateState.Make(position, height, speed, simulation.HasAnyGroundContact(), simulation.EngineIsOn());
	}
}

//------------------------------------------------------------------------------------------------
//! World-end reset of LF_FlightCheckGateWatch's statics (LF_StaticReset finds it by reflection).
class LF_FlightCheckGateWatch_StaticResetHook : LF_StaticResetHook
{
	override string Owner()
	{
		return "LF_FlightCheckGateWatch";
	}

	override void Apply()
	{
		LF_FlightCheckGateWatch.ResetStatics();
	}
}

// LF_HeliHarness.c - harness verb `heli`: the hangar rows and a helicopter move, for the first-flight proof (#5295).
//
// A session cannot fly: the harness `drive` verb steers a car and the flight check has no stick. So the proof
// sets the helicopter where a pilot would fly it and lets the server's own rules judge what they see
// (LF_LandingRule reads the pilot's helicopter, the hangar reads the owner's records). All server side, behind
// the harness gate (LF_DevGate.CheckHarnessRequest) and the LF_HARNESS build.
//
//   heli buy|takeout|putaway   the hangar row of that name for the sender, through LF_HangarPad (the same
//                              server functions the three scroll rows call; the reach check is the rows' too)
//   heli list                  `stored=<vehicle id|none> inworld=<n> lot=<id>`: what the hangar lists for the sender
//   heli pads                  `pads=<n> x,z;x,z;...`: every placed landing pad (LF_Places kind LandingPad)
//   heli allow <x> <z>         `town=0|1 nearpad=0|1 allowed=0|1`: the landing rule's verdict at that spot
//   heli fly <x> <z> <height>  sets the helicopter the sender pilots that many metres above the ground at x,z,
//                              at rest; a height under 1 sets it down on the ground (a touchdown)
//   heli state                 `pos=x,y,z height=<m> pilot=0|1` of the helicopter the sender sits in
//   heli hover <x> <z> <h> <ms>  holds the helicopter the sender sits in h metres above x,z, at rest, for ms
//                              milliseconds (re-set every 100 ms: an engine-off airframe would fall), then lets go
//   heli exitrow               `exitrows=<n> refused=<n> mayexit=0|1 seatrows=<n> seatrefused=<n> speedsq= agl=
//                              switching=0|1`: the get-out and jump-out rows of the helicopter the sender pilots, asked
//                              whether they would let the sender out (the landing hold); seat* counts only the rows
//                              of the sender's own seat, and the readings are what the vanilla get-out row checks
//   heli gates                 `gates=<n> 0:x,z;1:x,z;...`: the placed check-flight markers by order
//   heli trainer               `out=0|1 open=0|1 next=<gate>`: the sender's school trainer and check flight
//
// `heli fly` and `heli hover` are stand-ins: a teleport, not a flight (no lift, no rotor). The stand-in is said
// in the proof. The check-flight gates still judge what they read off the seated pilot's helicopter.
// HARNESS ONLY: it refuses in any build without -scrDefine LF_HARNESS.

//------------------------------------------------------------------------------------------------
class LF_HeliHarness
{
	static const string FEATURE = "AgentHarness";
	static const string VERB = "heli";
	static const float GROUND_CLEARANCE = 0.4;	// lf-fixed: harness stand-in; metres the skids are set above the ground to settle

	//------------------------------------------------------------------------------------------------
	//! Pure: whether a harness tool string is this verb.
	static bool IsVerb(string tool)
	{
		return tool == VERB || tool.StartsWith(VERB + " ");
	}

	//------------------------------------------------------------------------------------------------
	//! Pure: a point's height over the ground to place the helicopter at; under 1 m is a set-down.
	static float PlaceHeight(float height)
	{
		if (height < 1)
			return GROUND_CLEARANCE;

		return height;
	}

	//------------------------------------------------------------------------------------------------
	protected static LF_HangarPadComponent Hangar()
	{
		return LF_HangarPadComponent.Find(LF_HangarPad.DEFAULT_LOT_ID);
	}

	//------------------------------------------------------------------------------------------------
	protected static string Listing(string uid, LF_HangarPadComponent hangar)
	{
		string stored = LF_HangarPad.StoredHere(uid, hangar.GetLotId());
		if (stored.IsEmpty())
			stored = "none";

		int inWorld = 0;
		foreach (LF_VehicleRecord record : LF_VehicleOwnership.InWorldFor(uid))
		{
			if (record.m_sShopId == hangar.GetLotId())
				inWorld++;
		}

		return string.Format("stored=%1 inworld=%2 lot=%3", stored, inWorld, hangar.GetLotId());
	}

	//------------------------------------------------------------------------------------------------
	protected static Vehicle PilotedBy(IEntity character)
	{
		Vehicle vehicle = Vehicle.Cast(SCR_CompartmentAccessComponent.GetVehicleIn(character));
		if (!vehicle)
			return null;

		return vehicle;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: set the vehicle `height` metres above the ground at x,z, at rest, telling replication it moved.
	static void Place(Vehicle vehicle, float x, float z, float height)
	{
		vector previous = vehicle.GetOrigin();
		vector transform[4];
		vehicle.GetWorldTransform(transform);
		transform[3] = Vector(x, GetGame().GetWorld().GetSurfaceY(x, z) + PlaceHeight(height), z);
		vehicle.SetWorldTransform(transform);
		vehicle.Update();
		RplComponent rpl = RplComponent.Cast(vehicle.FindComponent(RplComponent));
		if (rpl)
			rpl.ForceNodeMovement(previous);

		Physics physics = vehicle.GetPhysics();
		if (physics)
		{
			physics.SetVelocity(vector.Zero);
			physics.SetAngularVelocity(vector.Zero);
			physics.SetActive(ActiveState.ACTIVE);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Counts the get-out and jump-out rows under an entity and how many of them refuse the user (depth is bounded).
	protected static void CountExitRows(IEntity entity, IEntity user, BaseCompartmentSlot seat, out int rows, out int refused, out int seatRows, out int seatRefused, int depth)
	{
		if (!entity || depth > 6)
			return;

		BaseActionsManagerComponent mgr = BaseActionsManagerComponent.Cast(entity.FindComponent(BaseActionsManagerComponent));
		if (mgr)
		{
			array<BaseUserAction> actions = {};
			mgr.GetActionsList(actions);
			foreach (BaseUserAction action : actions)
			{
				if (!SCR_GetOutAction.Cast(action) && !SCR_JumpOutAction.Cast(action))
					continue;

				rows++;
				bool mine = false;
				CompartmentUserAction compartmentRow = CompartmentUserAction.Cast(action);
				if (seat && compartmentRow && compartmentRow.GetCompartmentSlot() == seat)
				{
					mine = true;
					seatRows++;
				}

				ScriptedUserAction scripted = ScriptedUserAction.Cast(action);
				if (scripted && !scripted.CanBePerformedScript(user))
				{
					refused++;
					if (mine)
						seatRefused++;
				}
			}
		}

		IEntity child = entity.GetChildren();
		while (child)
		{
			CountExitRows(child, user, seat, rows, refused, seatRows, seatRefused, depth + 1);
			child = child.GetSibling();
		}
	}

	//------------------------------------------------------------------------------------------------
	//! What the vanilla get-out row reads besides the seat: speed squared (m/s), the helicopter's AGL, and whether
	//! the sender is mid get-in or get-out (#5974).
	protected static string ExitReadings(Vehicle vehicle, IEntity user)
	{
		float speedSq = -1;
		if (vehicle.GetPhysics())
			speedSq = vehicle.GetPhysics().GetVelocity().LengthSq();

		float agl = -1;
		HelicopterControllerComponent controller = HelicopterControllerComponent.Cast(vehicle.GetVehicleController());
		if (controller)
		{
			VehicleHelicopterSimulation simulation = VehicleHelicopterSimulation.Cast(controller.GetBaseSimulation());
			if (simulation)
				agl = simulation.GetAltitudeAGL();
		}

		int moving = 0;
		ChimeraCharacter character = ChimeraCharacter.Cast(user);
		if (character && character.GetCompartmentAccessComponent())
		{
			CompartmentAccessComponent access = character.GetCompartmentAccessComponent();
			if (access.IsGettingIn() || access.IsGettingOut())
				moving = 1;
		}

		return string.Format("speedsq=%1 agl=%2 switching=%3", speedSq, agl, moving);
	}

	//------------------------------------------------------------------------------------------------
	//! Server: one `heli ...` tool for the sender's character. \return "ok <detail>" or "error <reason>".
	static string Run(IEntity character, string tool)
	{
		if (!LF_DevGate.HarnessBuild())
		{
			LF_Debug.Warn(FEATURE, "heli refused: not a LF_HARNESS build");
			return "error harness_only";
		}

		array<string> words = {};
		tool.Split(" ", words, true);
		if (words.Count() < 2)
			return "error usage_heli_buy|takeout|putaway|list|pads|allow|fly|state";

		string uid = LF_Utils.GetPlayerUID(character);
		string word = words[1];
		if (word == "pads")
		{
			array<IEntity> pads = {};
			LF_Places.FindAll(LF_LandingRule.KIND_PAD, pads);
			string spots;
			foreach (IEntity pad : pads)
			{
				if (!pad)
					continue;

				vector at = pad.GetOrigin();
				spots += string.Format("%1,%2;", Math.Round(at[0]), Math.Round(at[2]));
			}

			return string.Format("ok pads=%1 %2", pads.Count(), spots);
		}

		if (word == "allow")
		{
			if (words.Count() < 4)
				return "error usage_heli_allow_x_z";

			vector point = Vector(words[2].ToFloat(), 0, words[3].ToFloat());
			bool town = LF_LandingRule.InTown(point);
			bool near = LF_LandingRule.NearPad(point);
			return string.Format("ok town=%1 nearpad=%2 allowed=%3", town, near, LF_LandingRule.Allows(town, near));
		}

		if (word == "gates")
		{
			string marks;
			int found = 0;
			for (int order = 0; order < LF_FlightCheck.GATE_COUNT; order++)
			{
				LF_FlightCheckGateComponent gate = LF_FlightCheckGateComponent.Find(order);
				if (!gate || !gate.GetOwner())
					continue;

				vector g = gate.GetOwner().GetOrigin();
				marks += string.Format("%1:%2,%3;", order, Math.Round(g[0]), Math.Round(g[2]));
				found++;
			}

			return string.Format("ok gates=%1 %2", found, marks);
		}

		if (word == "trainer")
		{
			int lent = 0;
			if (LF_FlightTrainer.HasTrainer(uid))
				lent = 1;

			int open = 0;
			if (LF_FlightCheck.IsRunning(uid))
				open = 1;

			return string.Format("ok out=%1 open=%2 next=%3", lent, open, LF_FlightCheck.NextGate(uid));
		}

		if (word == "hover")
		{
			Vehicle held = PilotedBy(character);
			if (!held)
				return "error not_in_a_vehicle";

			if (words.Count() < 6)
				return "error usage_heli_hover_x_z_height_ms";

			LF_HeliHover.Start(held, words[2].ToFloat(), words[3].ToFloat(), words[4].ToFloat(), words[5].ToInt());
			return string.Format("ok hover=%1,%2 height=%3 ms=%4", words[2], words[3], words[4], words[5]);
		}

		if (word == "exitrow")
		{
			// What the vanilla get-out and jump-out rows answer for the sender in the helicopter they pilot: the same
			// CanBePerformedScript a rider's press reaches, asked of every such row on the helicopter and its children.
			Vehicle seated = PilotedBy(character);
			if (!seated)
				return "error not_in_a_vehicle";

			BaseCompartmentSlot seat;
			ChimeraCharacter rider = ChimeraCharacter.Cast(character);
			if (rider && rider.GetCompartmentAccessComponent())
				seat = rider.GetCompartmentAccessComponent().GetCompartment();

			int rows = 0;
			int refused = 0;
			int seatRows = 0;
			int seatRefused = 0;
			CountExitRows(seated, character, seat, rows, refused, seatRows, seatRefused, 0);
			int mayExit = 0;
			if (LF_LandingRule.MayExitVehicle(seated))
				mayExit = 1;

			return string.Format("ok exitrows=%1 refused=%2 mayexit=%3 seatrows=%4 seatrefused=%5 %6", rows, refused, mayExit, seatRows, seatRefused, ExitReadings(seated, character));
		}

		if (word == "fly" || word == "state")
		{
			Vehicle vehicle = PilotedBy(character);
			if (!vehicle)
				return "error not_in_a_vehicle";

			if (word == "fly")
			{
				if (words.Count() < 5)
					return "error usage_heli_fly_x_z_height";

				Place(vehicle, words[2].ToFloat(), words[3].ToFloat(), words[4].ToFloat());
				LF_Debug.Info(FEATURE, string.Format("heli fly: set at %1 (%2 m up) as a stand-in for a flight", vehicle.GetOrigin(), words[4]));
			}

			vector pos = vehicle.GetOrigin();
			float height = pos[1] - GetGame().GetWorld().GetSurfaceY(pos[0], pos[2]);
			int pilot = 0;
			if (vehicle.GetPilot() == character)
				pilot = 1;

			return string.Format("ok pos=%1,%2,%3 height=%4 pilot=%5", Math.Round(pos[0]), Math.Round(pos[1]), Math.Round(pos[2]), Math.Round(height), pilot);
		}

		LF_HangarPadComponent hangar = Hangar();
		if (!hangar)
			return "error no_hangar";

		if (word == "list")
			return "ok " + Listing(uid, hangar);

		if (word != "buy" && word != "takeout" && word != "putaway")
			return "error usage_heli_buy|takeout|putaway|list|pads|allow|fly|state";

		if (!LF_Garage.WithinReach(character, hangar.GetOwner()))
			return "error out_of_reach";

		string vehicleId;
		string reasonKey;
		LF_EHangarResult result;
		int charged;
		if (word == "takeout")
			result = LF_HangarPad.TakeOut(hangar, character, uid, vehicleId, reasonKey);
		else if (word == "putaway")
			result = LF_HangarPad.PutAway(hangar, uid, vehicleId, reasonKey);
		else
			result = LF_HangarPad.Buy(hangar, character, uid, vehicleId, charged, reasonKey);

		string verdict = "refused";
		if (result == LF_EHangarResult.OK)
			verdict = "done";

		return string.Format("ok %1 %2 charged=%3 vehicle=%4 reason=%5", word, verdict, charged, vehicleId, reasonKey);
	}
}

//------------------------------------------------------------------------------------------------
//! `heli hover`: one helicopter held at a point, re-set every HOLD_MS until the time is up. Harness only.
class LF_HeliHover
{
	static const int HOLD_MS = 100;	// lf-fixed: harness stand-in; an engine-off airframe falls under 1 m/s between sets

	protected static EntityID s_Vehicle = EntityID.INVALID;
	protected static float s_fX;
	protected static float s_fZ;
	protected static float s_fHeight;
	protected static int s_iLeftMs;

	//------------------------------------------------------------------------------------------------
	static void Start(notnull Vehicle vehicle, float x, float z, float height, int ms)
	{
		Stop();
		s_Vehicle = vehicle.GetID();
		s_fX = x;
		s_fZ = z;
		s_fHeight = height;
		s_iLeftMs = ms;
		LF_HeliHarness.Place(vehicle, x, z, height);
		LF_Debug.Info(LF_HeliHarness.FEATURE, string.Format("heli hover: held %1 m over %2,%3 for %4 ms as a stand-in for a hover", height, x, z, ms));
		if (GetGame() && GetGame().GetCallqueue())
			GetGame().GetCallqueue().CallLater(Hold, HOLD_MS, true);
	}

	//------------------------------------------------------------------------------------------------
	protected static void Hold()
	{
		s_iLeftMs -= HOLD_MS;
		Vehicle vehicle;
		if (GetGame() && GetGame().GetWorld())
			vehicle = Vehicle.Cast(GetGame().GetWorld().FindEntityByID(s_Vehicle));

		if (!vehicle || s_iLeftMs <= 0)
		{
			Stop();
			return;
		}

		LF_HeliHarness.Place(vehicle, s_fX, s_fZ, s_fHeight);
	}

	//------------------------------------------------------------------------------------------------
	static void Stop()
	{
		if (GetGame() && GetGame().GetCallqueue())
			GetGame().GetCallqueue().Remove(Hold);

		s_Vehicle = EntityID.INVALID;
		s_iLeftMs = 0;
	}
}

//------------------------------------------------------------------------------------------------
//! World-end reset of LF_HeliHover's statics (LF_StaticReset finds it by reflection).
class LF_HeliHover_StaticResetHook : LF_StaticResetHook
{
	override string Owner()
	{
		return "LF_HeliHover";
	}

	override void Apply()
	{
		LF_HeliHover.Stop();
	}
}

//------------------------------------------------------------------------------------------------
modded class LF_AgentHarnessVerbs
{
	override bool Handle(LF_AgentCommand cmd)
	{
		if (cmd.Verb != LF_HeliHarness.VERB)
			return super.Handle(cmd);

		SCR_ChimeraCharacter character = LF_Utils.GetLocalCharacter();
		if (!character)
		{
			LF_AgentHarness.Answer(cmd.Id, "error", "no_character");
			return true;
		}

		string tool = LF_HeliHarness.VERB + " " + cmd.Arg1;
		if (!cmd.Arg2.IsEmpty())
			tool = tool + " " + cmd.Arg2;

		if (!cmd.Arg3.IsEmpty())
			tool = tool + " " + cmd.Arg3;

		if (!cmd.Arg4.IsEmpty())
			tool = tool + " " + cmd.Arg4;

		if (!cmd.Arg5.IsEmpty())
			tool = tool + " " + cmd.Arg5;

		character.LF_AskHarnessHeli(cmd.Id, tool);
		return true;
	}
}

//------------------------------------------------------------------------------------------------
modded class SCR_ChimeraCharacter
{
	//------------------------------------------------------------------------------------------------
	void LF_AskHarnessHeli(int commandId, string tool)
	{
		if (Replication.IsServer())
		{
			LF_HarnessReplyHeli(commandId, tool);
			return;
		}

		Rpc(RpcAsk_LF_HarnessHeli, commandId, tool);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_LF_HarnessHeli(int commandId, string tool)
	{
		if (!LF_DevGate.CheckHarnessRequest(this, "heli"))
		{
			LF_HarnessReply(commandId, "error", LF_AgentHarness.REFUSED_DEV_GATE);
			return;
		}

		LF_HarnessReplyHeli(commandId, tool);
	}

	//------------------------------------------------------------------------------------------------
	protected void LF_HarnessReplyHeli(int commandId, string tool)
	{
		string result = LF_HeliHarness.Run(this, tool);
		if (result.StartsWith("ok "))
			LF_HarnessReply(commandId, "ok", result.Substring(3, result.Length() - 3));
		else
			LF_HarnessReply(commandId, "error", result.Substring(6, result.Length() - 6));
	}
}

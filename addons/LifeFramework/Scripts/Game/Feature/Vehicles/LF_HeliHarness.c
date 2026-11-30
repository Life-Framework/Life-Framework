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
//
// `heli fly` is a stand-in: a teleport, not a flight (no lift, no rotor). The stand-in is said in the proof.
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

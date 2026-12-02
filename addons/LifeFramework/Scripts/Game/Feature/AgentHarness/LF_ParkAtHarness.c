//------------------------------------------------------------------------------------------------
//! Harness stand-in for driving one car up behind another (#4425 proof: run a plate on a car ahead).
//! The harness cannot drive, so a proof that needs a stolen car in front of a police car sets it there:
//!   parkat <EntityName> [metres]   (server, behind the harness gate) sets the sending player's newest
//!                                  car in the world that many metres (default 8) ahead of the placed
//!                                  entity, facing the way it faces; replies `ok parkat plate=<plate>`
//! `park` does the same beside the nearest garage. HARNESS ONLY: Run refuses in any build without
//! -scrDefine LF_HARNESS, on top of the gate the RPC already passed (LF_DevGate.CheckHarnessRequest).
//------------------------------------------------------------------------------------------------
class LF_ParkAtHarness
{
	static const string FEATURE = "AgentHarness";
	static const string VERB = "parkat";
	static const string STOLEN_VERB = "markstolen";
	static const float DEFAULT_BESIDE_METRES = 4;	// lf-fixed: a car width and a half clear of a player
	static const float DEFAULT_METRES = 8;	// lf-fixed: inside the run-plate reach (30 m), clear of a car length

	//------------------------------------------------------------------------------------------------
	//! Pure: whether a harness tool string is this verb.
	static bool IsVerb(string tool)
	{
		return tool.StartsWith(VERB + " ") || tool == STOLEN_VERB || tool.StartsWith(STOLEN_VERB + " ") || tool.StartsWith(LF_PlayerWalkHarness.VERB + " ");
	}

	//------------------------------------------------------------------------------------------------
	//! Pure: the transform that puts a car beside a character: `metres` out along the character's right, facing the
	//! way it faces, at the character's height.
	static void BesideTransform(IEntity character, float metres, vector transform[4])
	{
		character.GetWorldTransform(transform);
		// The axis can carry the entity's scale: use its direction only, from the character's own origin.
		vector right = transform[0];
		right[1] = 0;
		right.Normalize();
		transform[3] = character.GetOrigin() + right * metres;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: set a car at a transform, at rest, telling the replication node it moved.
	static void SetCar(IEntity vehicle, vector transform[4])
	{
		vector previous = vehicle.GetOrigin();
		vector spot = transform[3];
		spot[1] = GetGame().GetWorld().GetSurfaceY(spot[0], spot[2]) + 0.5;
		transform[3] = spot;
		vehicle.SetWorldTransform(transform);
		vehicle.Update();
		// A replicated entity moved far on the server stays where it was for the clients unless its node is told.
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
	//! Server: `parkat <player...> [metres]` with no placed entity of that name: the sender's newest car goes beside
	//! the named player's character (default 4 m to its right).
	static string RunBesidePlayer(IEntity character, array<string> words)
	{
		float metres = DEFAULT_BESIDE_METRES;
		int last = words.Count();
		IEntity anchor;
		string name;
		// The whole rest is a name; failing that, a trailing number is the distance.
		for (int i = 1; i < last; i++)
		{
			if (!name.IsEmpty())
				name += " ";

			name += words[i];
		}

		anchor = LF_PlayerWalkHarness.FindPlayer(name);
		if (!anchor && last > 2)
		{
			name = "";
			for (int j = 1; j < last - 1; j++)
			{
				if (!name.IsEmpty())
					name += " ";

				name += words[j];
			}

			anchor = LF_PlayerWalkHarness.FindPlayer(name);
			if (anchor)
				metres = words[last - 1].ToFloat();
		}

		if (!anchor)
		{
			LF_Debug.Error(FEATURE, string.Format("parkat refused: no placed entity or player called '%1'", name));
			return "error no_player " + name;
		}

		string vehicleId = LF_VehicleOwnership.LatestInWorld(LF_Utils.GetPlayerUid(character));
		IEntity vehicle = LF_VehicleOwnership.GetVehicle(vehicleId);
		if (!vehicle)
			return "error no_vehicle";

		vector transform[4];
		BesideTransform(anchor, metres, transform);
		SetCar(vehicle, transform);
		string plate = LF_VehicleOwnership.GetPlate(vehicleId);
		LF_Debug.Info(FEATURE, string.Format("parkat: %1 set %2 m beside player %3, now at %4 heading %5", plate, metres, name, vehicle.GetOrigin(), vehicle.GetYawPitchRoll()[0]));
		return "ok parkat plate=" + plate + " beside=" + name;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: `markstolen` marks the sending player's newest car in the world stolen (what a hotwire does, #412),
	//! so a proof tests the STOLEN read of the report and Run plate on every run instead of on a hotwire roll.
	//! \return "ok markstolen plate=<plate>" or "error <reason>"
	static string RunMarkStolen(IEntity character)
	{
		if (!LF_DevGate.HarnessBuild())
		{
			LF_Debug.Warn(FEATURE, "markstolen refused: not a LF_HARNESS build");
			return "error harness_only";
		}

		string vehicleId = LF_VehicleOwnership.LatestInWorld(LF_Utils.GetPlayerUid(character));
		IEntity vehicle = LF_VehicleOwnership.GetVehicle(vehicleId);
		if (!vehicle)
			return "error no_vehicle";

		LF_VehicleLockComponent vehicleLock = LF_Component<LF_VehicleLockComponent>.Find(vehicle);
		if (!vehicleLock)
			return "error no_vehicle_lock";

		vehicleLock.SetStolen(true);
		string plate = LF_VehicleOwnership.GetPlate(vehicleId);
		LF_Debug.Info(FEATURE, string.Format("markstolen: %1 marked stolen (stand-in for a hotwire)", plate));
		return "ok markstolen plate=" + plate;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: set the sending player's newest car ahead of the named entity.
	//! \return "ok ..." or "error <reason>"
	static string Run(IEntity character, string tool)
	{
		if (tool == STOLEN_VERB || tool.StartsWith(STOLEN_VERB + " "))
			return RunMarkStolen(character);

		if (tool.StartsWith(LF_PlayerWalkHarness.VERB + " "))
			return LF_PlayerWalkHarness.Run(character, tool);

		if (!LF_DevGate.HarnessBuild())
		{
			LF_Debug.Warn(FEATURE, "parkat refused: not a LF_HARNESS build");
			return "error harness_only";
		}

		array<string> words = {};
		tool.Split(" ", words, true);
		if (words.Count() < 2)
			return "error usage_parkat_entity_metres";

		IEntity anchor = GetGame().GetWorld().FindEntityByName(words[1]);
		if (!anchor)
			return RunBesidePlayer(character, words);

		float metres = DEFAULT_METRES;
		if (words.Count() > 2)
			metres = words[2].ToFloat();

		string vehicleId = LF_VehicleOwnership.LatestInWorld(LF_Utils.GetPlayerUid(character));
		IEntity vehicle = LF_VehicleOwnership.GetVehicle(vehicleId);
		if (!vehicle)
			return "error no_vehicle";

		vector transform[4];
		anchor.GetWorldTransform(transform);
		transform[3] = transform[3] + transform[2] * metres;
		SetCar(vehicle, transform);
		string plate = LF_VehicleOwnership.GetPlate(vehicleId);
		LF_Debug.Info(FEATURE, string.Format("parkat: %1 set %2 m ahead of %3", plate, metres, words[1]));
		return "ok parkat plate=" + plate;
	}
}

//------------------------------------------------------------------------------------------------
//! Client side of `parkat`: hands the words to the sending character's server request.
modded class LF_AgentHarnessVerbs
{
	override bool Handle(LF_AgentCommand cmd)
	{
		if (cmd.Verb != LF_ParkAtHarness.VERB && cmd.Verb != LF_ParkAtHarness.STOLEN_VERB)
			return super.Handle(cmd);

		SCR_ChimeraCharacter character = LF_Utils.GetLocalCharacter();
		if (!character)
		{
			LF_AgentHarness.Answer(cmd.Id, "error", "no_character");
			return true;
		}

		if (cmd.Verb == LF_ParkAtHarness.STOLEN_VERB)
		{
			character.LF_AskHarnessScanner(cmd.Id, LF_ParkAtHarness.STOLEN_VERB);
			return true;
		}

		string tool = LF_ParkAtHarness.VERB + " " + cmd.Arg1;
		if (!cmd.Arg2.IsEmpty())
			tool = tool + " " + cmd.Arg2;

		if (!cmd.Arg3.IsEmpty())
			tool = tool + " " + cmd.Arg3;

		if (!cmd.Arg4.IsEmpty())
			tool = tool + " " + cmd.Arg4;

		character.LF_AskHarnessScanner(cmd.Id, tool);
		return true;
	}
}

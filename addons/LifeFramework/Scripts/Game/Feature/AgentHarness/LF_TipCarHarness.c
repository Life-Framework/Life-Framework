//------------------------------------------------------------------------------------------------
//! Harness verb `tipcar [name] [radius]` (#6409): the server names the nearest unnamed vehicle within radius
//! metres (default 10) of the caller `HarnessCar`, so `ctxs HarnessCar` finds a bought car that has no
//! layer name, and without `name` also rolls it (empty) onto its roof, so a proof can aim at it and
//! press the real "Push it back over" row (LF_VehicleUnflipAction) instead of calling the action. A
//! missing or occupied vehicle logs an error and changes nothing. Runs on the server behind the dev gate.
//------------------------------------------------------------------------------------------------
class LF_TipCarHarness
{
	static const string FEATURE = "AgentHarness";
	static const string VERB = "tipcar";
	static const string NAME = "HarnessCar";
	//! Metres searched round the caller when the verb names no radius.
	static const float RADIUS = 10; // lf-fixed: harness reach, not a gameplay knob
	//! Metres the car is lifted before it is rolled, so the roof clears the ground.
	static const float LIFT = 1.5; // lf-fixed: harness geometry, not a gameplay knob

	protected static IEntity s_Found;
	protected static float s_fBest;
	protected static vector s_vFrom;

	//------------------------------------------------------------------------------------------------
	protected static bool Collect(IEntity entity)
	{
		if (!Vehicle.Cast(entity))
			return true;

		// A vehicle a layer or feature named keeps its name: features look such cars up by it.
		string name = entity.GetName();
		if (!name.IsEmpty() && name != NAME)
			return true;

		float d = vector.Distance(entity.GetOrigin(), s_vFrom);
		if (d < s_fBest)
		{
			s_fBest = d;
			s_Found = entity;
		}

		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: name the nearest vehicle, and unless nameOnly roll it (empty) onto its roof.
	//! \return "ok named|tipped <prefab> at=<pos>" or "error <reason>"; the failures change nothing.
	static string Apply(IEntity caller, float radius, bool nameOnly)
	{
		if (!caller)
		{
			LF_Debug.Error(FEATURE, "tipcar refused: no caller");
			return "error no_caller";
		}

		if (radius <= 0)
			radius = RADIUS;

		s_Found = null;
		s_fBest = radius;
		s_vFrom = caller.GetOrigin();
		GetGame().GetWorld().QueryEntitiesBySphere(s_vFrom, radius, Collect, null, EQueryEntitiesFlags.DYNAMIC);
		IEntity car = s_Found;
		s_Found = null;
		if (!car)
		{
			LF_Debug.Error(FEATURE, string.Format("tipcar refused: no vehicle within %1 m", radius));
			return "error no_vehicle";
		}

		// One HarnessCar at a time: the one named before gives the name up.
		IEntity named = GetGame().GetWorld().FindEntityByName(NAME);
		if (named && named != car)
			named.SetName(string.Empty);

		car.SetName(NAME);
		string prefab = LF_Utils.GetPrefabName(car);
		if (nameOnly)
		{
			LF_Debug.Info(FEATURE, string.Format("tipcar named %1 %2 at %3", prefab, NAME, car.GetOrigin()));
			return string.Format("ok named %1 at=%2", prefab, car.GetOrigin());
		}

		if (LF_VehicleUnflip.HasOccupant(car))
		{
			LF_Debug.Error(FEATURE, "tipcar refused: the vehicle is occupied");
			return "error occupied";
		}

		// Lift it, then roll it 180 degrees about its own length: the roof goes where the wheels were.
		car.SetOrigin(car.GetOrigin() + Vector(0, LIFT, 0));
		vector ypr = car.GetYawPitchRoll();
		ypr[2] = ypr[2] + 180;
		car.SetYawPitchRoll(ypr);
		Physics physics = car.GetPhysics();
		if (physics)
		{
			physics.SetVelocity(vector.Zero);
			physics.SetAngularVelocity(vector.Zero);
			// Wake it, as LF_VehicleUnflip.SetUpright does: a sleeping body's new transform never reaches the clients.
			physics.SetActive(ActiveState.ACTIVE);
		}

		car.Update();
		LF_Debug.Info(FEATURE, string.Format("tipcar rolled %1 onto its roof at %2 (overturned=%3)", prefab, car.GetOrigin(), LF_VehicleUnflip.IsOverturned(car)));
		return string.Format("ok tipped %1 at=%2", prefab, car.GetOrigin());
	}
}

//------------------------------------------------------------------------------------------------
modded class LF_AgentHarnessVerbs
{
	override bool Handle(LF_AgentCommand cmd)
	{
		if (cmd.Verb != LF_TipCarHarness.VERB)
			return super.Handle(cmd);

		SCR_ChimeraCharacter local = LF_Utils.GetLocalCharacter();
		if (!local)
		{
			LF_AgentHarness.Answer(cmd.Id, "error", "no_character");
			return true;
		}

		bool nameOnly = cmd.Arg1 == "name";
		string radius = cmd.Arg1;
		if (nameOnly)
			radius = cmd.Arg2;

		local.LF_AskHarnessTipCar(cmd.Id, radius.ToFloat(), nameOnly);
		return true;
	}
}

//------------------------------------------------------------------------------------------------
modded class SCR_ChimeraCharacter
{
	//------------------------------------------------------------------------------------------------
	//! Harness `tipcar`: this character asks the server to roll the nearest empty vehicle over.
	void LF_AskHarnessTipCar(int commandId, float radius, bool nameOnly)
	{
		if (Replication.IsServer())
		{
			LF_ApplyHarnessTipCar(commandId, radius, nameOnly, true);
			return;
		}

		Rpc(RpcAsk_LF_HarnessTipCar, commandId, radius, nameOnly);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_LF_HarnessTipCar(int commandId, float radius, bool nameOnly)
	{
		bool gateOpen = LF_DevGate.CheckHarnessRequest(this, LF_TipCarHarness.VERB);
		LF_ApplyHarnessTipCar(commandId, radius, nameOnly, gateOpen);
	}

	//------------------------------------------------------------------------------------------------
	protected void LF_ApplyHarnessTipCar(int commandId, float radius, bool nameOnly, bool gateOpen)
	{
		if (!gateOpen)
		{
			LF_HarnessReply(commandId, "error", LF_AgentHarness.REFUSED_DEV_GATE);
			return;
		}

		string result = LF_TipCarHarness.Apply(this, radius, nameOnly);
		if (result.StartsWith("ok "))
			LF_HarnessReply(commandId, "ok", result.Substring(3, result.Length() - 3));
		else
			LF_HarnessReply(commandId, "error", result.Substring(6, result.Length() - 6));
	}
}

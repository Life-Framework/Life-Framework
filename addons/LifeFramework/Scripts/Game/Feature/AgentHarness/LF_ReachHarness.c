//------------------------------------------------------------------------------------------------
//! Harness verbs that aim at an action context's own point, for the `island-actions` proof.
//!
//! The old proof stood 1 m off an entity's origin and pitched at fixed angles, so a context that is not at the
//! entity's centre (a town-board card, a sign 3 m up, a tank hatch, a saw at one end of a bench) was missed or
//! passed only on some runs. These verbs let the proof go to each context instead:
//!
//!   ctxs <entity>                  server: `ctxs ent=x,y,z n=<k> c=<name>:x,y,z:r;...`, every context of the
//!                                  entity (and its children) that carries an action, at its world point
//!   reach <x> <y> <z> <entity> [n] server: the n-th (default 0) clear, grounded spot within reach of the point with a
//!                                  line of sight to it; the owner is moved there facing it. `reach at=x,y,z yaw=<deg>`
//!                                  or `error no_spot tried=<k> ground=<k> height=<k> clear=<k> sight=<k>`
//!   lookat <x> <y> <z>             client: set the view (aim yaw and pitch) straight at the point from the camera.
//!                                  `lookat cam=x,y,z yaw=<deg> pitch=<deg> dist=<m>`
//!
//! The server runs ctxs and reach behind the dev gate (LF_DevGate.CheckHarnessRequest), like `stand`.
class LF_ReachHarness
{
	static const string FEATURE = "AgentHarness";
	//! Horizontal rings around the point the spot search tries, nearest first.
	static const float RING_NEAR_M = 0.8; // lf-fixed: harness reach search, not a gameplay value
	static const float RING_STEP_M = 0.45; // lf-fixed: harness reach search
	static const int RING_COUNT = 3; // lf-fixed: harness reach search
	static const int RING_STEPS = 16; // lf-fixed: harness reach search
	//! Eye height over the feet of a standing character.
	static const float EYE_M = 1.6; // lf-fixed: harness approximation of the first-person eye
	//! How far below and above the eye a context may sit for a standing player to aim at it.
	static const float BELOW_EYE_M = 1.7; // lf-fixed: harness reach search (a crate on the floor)
	static const float ABOVE_EYE_M = 2.2; // lf-fixed: harness reach search (a plate about 3.5 m up)
	//! Longest eye-to-point distance a spot may leave (the interaction pick reaches about this far).
	static const float MAX_REACH_M = 2.6; // lf-fixed: harness reach search
	static const int MAX_CONTEXTS = 16; // lf-fixed: keeps the reply short

	//------------------------------------------------------------------------------------------------
	static string Num(float value)
	{
		return (Math.Round(value * 100) / 100).ToString(); // lf-float: a printed coordinate
	}

	//------------------------------------------------------------------------------------------------
	static string Point(vector p)
	{
		return Num(p[0]) + "," + Num(p[1]) + "," + Num(p[2]);
	}

	//------------------------------------------------------------------------------------------------
	protected static void Collect(IEntity entity, array<UserActionContext> contexts, int depth)
	{
		if (!entity || depth > 3)
			return;

		BaseActionsManagerComponent manager = BaseActionsManagerComponent.Cast(entity.FindComponent(BaseActionsManagerComponent));
		if (manager)
		{
			array<UserActionContext> own = {};
			manager.GetContextList(own);
			foreach (UserActionContext context : own)
			{
				if (context && context.GetActionsCount() > 0)
					contexts.Insert(context);
			}
		}

		IEntity child = entity.GetChildren();
		while (child)
		{
			Collect(child, contexts, depth + 1);
			child = child.GetSibling();
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Server: the reply for `ctxs`, or "" with the refusal in error.
	static string ListContexts(string entityName, out string error)
	{
		IEntity target = LF_AgentHarness.ResolveNamed(entityName);
		if (!target)
		{
			error = "entity_not_found";
			return "";
		}

		array<UserActionContext> contexts = {};
		Collect(target, contexts, 0);
		string list;
		int shown;
		foreach (UserActionContext context : contexts)
		{
			if (shown >= MAX_CONTEXTS)
				break;

			vector mat[4];
			if (!context.GetTransformationWorld(mat))
				continue;

			if (!list.IsEmpty())
				list = list + ";";

			list = list + context.GetContextName() + ":" + Point(mat[3]) + ":" + Num(context.GetRadius());
			shown++;
		}

		if (list.IsEmpty())
			list = "none";

		return string.Format("ctxs ent=%1 n=%2 c=%3", Point(target.GetOrigin()), shown, list);
	}

	//------------------------------------------------------------------------------------------------
	protected static IEntity Root(IEntity entity)
	{
		IEntity root = entity;
		while (root && root.GetParent())
			root = root.GetParent();

		return root;
	}

	//------------------------------------------------------------------------------------------------
	//! Radius of the target's context nearest to point (0 when it has none).
	protected static float ContextRadiusAt(IEntity target, vector point)
	{
		array<UserActionContext> contexts = {};
		Collect(target, contexts, 0);
		float best = -1;
		float radius = 0;
		foreach (UserActionContext context : contexts)
		{
			vector mat[4];
			if (!context.GetTransformationWorld(mat))
				continue;

			float d = vector.Distance(mat[3], point);
			if (best < 0 || d < best)
			{
				best = d;
				radius = context.GetRadius();
			}
		}

		return radius;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: the n-th spot a player could stand on and aim at point from. False (with the counts of each
	//! rejection in why) when there is none.
	static bool FindSpot(IEntity character, IEntity target, vector point, int skip, out vector spot, out float yaw, out string why)
	{
		// Rings start on the side facing away from the entity's centre: a context on a face points outwards.
		vector outward = point - target.GetOrigin();
		outward[1] = 0;
		float startRad = Math.Atan2(outward[2], outward[0]);
		if (outward.Length() < 0.05)
		{
			vector mat[4];
			target.GetWorldTransform(mat);
			startRad = Math.Atan2(mat[2][2], mat[2][0]);
		}

		// The context this point belongs to: a wide sphere (a pallet's 2.5 m) is reached from its edge, and the aim
		// ray only has to enter it, so the rings go out to its radius and the sight test stops at its surface.
		float sphere = ContextRadiusAt(target, point);
		float reach = Math.Max(MAX_REACH_M, sphere + 1.0);
		float rings = Math.Max(RING_COUNT, Math.Ceil((sphere + 0.4 - RING_NEAR_M) / RING_STEP_M) + 1);
		float slack = Math.Max(0.3, sphere * 0.8);
		IEntity targetRoot = Root(target);
		int tried;
		int noGround;
		int badHeight;
		int blocked;
		int noSight;
		int found;
		for (int ring = 0; ring < rings && ring < 8; ring++)
		{
			float radius = RING_NEAR_M + ring * RING_STEP_M;
			// Nearest to the outward direction first: 0, +1, -1, +2, -2, ...
			for (int k = 0; k < RING_STEPS; k++)
			{
				int step = (k + 1) / 2;
				if (k % 2 == 0)
					step = -step;

				float rad = startRad + step * Math.PI * 2 / RING_STEPS;
				float x = point[0] + Math.Cos(rad) * radius;
				float z = point[2] + Math.Sin(rad) * radius;
				tried++;
				float groundY;
				if (!LF_AgentHarness.StandGround(character, x, z, point[1] + 0.3, groundY))
				{
					noGround++;
					continue;
				}

				float eyeY = groundY + EYE_M;
				float rise = point[1] - eyeY;
				if (rise < -BELOW_EYE_M || rise > ABOVE_EYE_M)
				{
					badHeight++;
					continue;
				}

				vector feet = Vector(x, groundY, z);
				vector eye = Vector(x, eyeY, z);
				float dist = vector.Distance(eye, point);
				if (dist > reach)
				{
					badHeight++;
					continue;
				}

				if (!LF_AgentHarness.StandSpotClear(character, feet))
				{
					blocked++;
					continue;
				}

				IEntity hit;
				float travelled = LF_PlacementAudit.Trace(eye, point, character, hit);
				bool sight = travelled >= dist - slack;
				if (!sight && hit && Root(hit) == targetRoot)
					sight = true;

				if (!sight)
				{
					noSight++;
					continue;
				}

				if (found < skip)
				{
					found++;
					continue;
				}

				spot = feet;
				yaw = Math.Atan2(point[0] - x, point[2] - z) * Math.RAD2DEG;
				return true;
			}
		}

		why = string.Format("no_spot tried=%1 ground=%2 height=%3 clear=%4 sight=%5 skipped=%6", tried, noGround, badHeight, blocked, noSight, found);
		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! Client: aim the view straight at point from the current camera. "" on success, else the refusal.
	static string LookAt(vector point, out string detail)
	{
		SCR_ChimeraCharacter character = LF_Utils.GetLocalCharacter();
		if (!character)
			return "no_character";

		CharacterControllerComponent controller = character.GetCharacterController();
		if (!controller || !controller.GetInputContext())
			return "no_controller";

		vector from = character.GetOrigin() + Vector(0, EYE_M, 0);
		CameraManager cameras = GetGame().GetCameraManager();
		if (cameras && cameras.CurrentCamera())
		{
			vector cam[4];
			cameras.CurrentCamera().GetWorldTransform(cam);
			// Just after a teleport the camera can still sit at the feet (pitch 80 on the range targets); only a
			// camera at head height over the body is the eye.
			vector feet = character.GetOrigin();
			vector flat = cam[3] - feet;
			float lift = flat[1];
			flat[1] = 0;
			if (lift > 1.2 && lift < 2.0 && flat.Length() < 0.6)
				from = cam[3];
		}

		vector dir = point - from;
		float dist = dir.Length();
		if (dist < 0.05)
			return "too_close";

		float yawDeg = Math.Atan2(dir[0], dir[2]) * Math.RAD2DEG; // lf-float: a view angle
		float pitchDeg = Math.Asin(dir[1] / dist) * Math.RAD2DEG; // lf-float: a view angle
		CharacterInputContext input = controller.GetInputContext();
		vector aim = input.GetAimingAngles();
		aim[0] = yawDeg * Math.DEG2RAD;
		input.SetAimingAngles(LF_AimHarness.PitchTo(aim, pitchDeg));
		detail = string.Format("lookat cam=%1 yaw=%2 pitch=%3 dist=%4", Point(from), Num(yawDeg), Num(pitchDeg), Num(dist));
		return "";
	}
}

//------------------------------------------------------------------------------------------------
modded class SCR_ChimeraCharacter
{
	//------------------------------------------------------------------------------------------------
	//! Harness `ctxs` and `reach`: mode "ctxs" lists the entity's contexts, "reach" moves this character
	//! to the n-th spot in reach of point. The server answers.
	void LF_AskHarnessReach(int commandId, string mode, string entityName, vector point, int skip)
	{
		if (Replication.IsServer())
		{
			LF_ApplyHarnessReach(commandId, mode, entityName, point, skip, true);
			return;
		}

		Rpc(RpcAsk_LF_HarnessReach, commandId, mode, entityName, point, skip);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_LF_HarnessReach(int commandId, string mode, string entityName, vector point, int skip)
	{
		// A client could otherwise teleport itself anywhere.
		bool gateOpen = LF_DevGate.CheckHarnessRequest(this, "reach");
		LF_ApplyHarnessReach(commandId, mode, entityName, point, skip, gateOpen);
	}

	//------------------------------------------------------------------------------------------------
	protected void LF_ApplyHarnessReach(int commandId, string mode, string entityName, vector point, int skip, bool gateOpen)
	{
		if (!gateOpen)
		{
			LF_HarnessReply(commandId, "error", LF_AgentHarness.REFUSED_DEV_GATE);
			return;
		}

		if (mode == "ctxs")
		{
			string error;
			string list = LF_ReachHarness.ListContexts(entityName, error);
			if (list.IsEmpty())
				LF_HarnessReply(commandId, "error", error);
			else
				LF_HarnessReply(commandId, "ok", list);

			return;
		}

		IEntity target = LF_AgentHarness.ResolveNamed(entityName);
		if (!target)
		{
			LF_HarnessReply(commandId, "error", "entity_not_found");
			return;
		}

		vector spot;
		float yaw;
		string why;
		if (!LF_ReachHarness.FindSpot(this, target, point, skip, spot, yaw, why))
		{
			LF_Debug.Warn(LF_ReachHarness.FEATURE, string.Format("reach %1 at %2: %3", entityName, point, why));
			LF_HarnessReply(commandId, "error", why);
			return;
		}

		string detail = string.Format("reach at=%1 yaw=%2", LF_ReachHarness.Point(spot), Math.Round(yaw));
		LF_Debug.Log(LF_ReachHarness.FEATURE, string.Format("reach %1 point %2 %3", entityName, point, detail));
		if (LF_Utils.GetLocalCharacter() == this)
		{
			LF_MoveHarnessBody(spot, yaw);
			LF_HarnessReply(commandId, "ok", detail);
			return;
		}

		Rpc(RpcDo_LF_HarnessReach, commandId, spot, yaw, detail);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_LF_HarnessReach(int commandId, vector spot, float yaw, string detail)
	{
		LF_MoveHarnessBody(spot, yaw);
		LF_AgentHarness.Reply(commandId, "ok", detail);
	}
}

//------------------------------------------------------------------------------------------------
modded class LF_AgentHarnessVerbs
{
	override bool Handle(LF_AgentCommand cmd)
	{
		if (cmd.Verb != "ctxs" && cmd.Verb != "reach" && cmd.Verb != "lookat")
			return super.Handle(cmd);

		if (cmd.Verb == "lookat")
		{
			if (cmd.Arg3.IsEmpty())
			{
				LF_AgentHarness.Answer(cmd.Id, "error", "need_point");
				return true;
			}

			string detail;
			string error = LF_ReachHarness.LookAt(Vector(cmd.Arg1.ToFloat(), cmd.Arg2.ToFloat(), cmd.Arg3.ToFloat()), detail);
			if (error.IsEmpty())
				LF_AgentHarness.Answer(cmd.Id, "ok", detail);
			else
				LF_AgentHarness.Answer(cmd.Id, "error", error);

			return true;
		}

		SCR_ChimeraCharacter character = LF_Utils.GetLocalCharacter();
		if (!character)
		{
			LF_AgentHarness.Answer(cmd.Id, "error", "no_character");
			return true;
		}

		if (cmd.Verb == "ctxs")
		{
			if (cmd.Arg1.IsEmpty())
			{
				LF_AgentHarness.Answer(cmd.Id, "error", "need_entity");
				return true;
			}

			// A part only the client has (the town board's cork child, which hosts its card rows and is not on a dedicated
			// server, #6227) is listed from this client's own world; anything else is the server's answer.
			string localError;
			string localList = LF_ReachHarness.ListContexts(cmd.Arg1, localError);
			if (!localList.IsEmpty() && !localList.Contains(" c=none") && LF_TownBoardCardAction.HostOf(LF_AgentHarness.ResolveNamed(cmd.Arg1)) != LF_AgentHarness.ResolveNamed(cmd.Arg1))
			{
				LF_AgentHarness.Answer(cmd.Id, "ok", localList);
				return true;
			}

			character.LF_AskHarnessReach(cmd.Id, "ctxs", cmd.Arg1, vector.Zero, 0);
			return true;
		}

		if (cmd.Arg4.IsEmpty())
		{
			LF_AgentHarness.Answer(cmd.Id, "error", "need_point_and_entity");
			return true;
		}

		int skip = 0;
		if (!cmd.Arg5.IsEmpty())
			skip = cmd.Arg5.ToInt();

		character.LF_AskHarnessReach(cmd.Id, "reach", cmd.Arg4, Vector(cmd.Arg1.ToFloat(), cmd.Arg2.ToFloat(), cmd.Arg3.ToFloat()), skip);
		return true;
	}
}

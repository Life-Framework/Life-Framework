//------------------------------------------------------------------------------------------------
//! Harness stand-in for pictures of a character in motion (the parcel hold proof):
//!   walk <seconds> [speed]   this client's character walks straight ahead (held forward key, like W;
//!                            the speed word is accepted and ignored) for that many seconds, then stops
//! It runs on the client that owns the character; the harness poll itself is behind the dev gate.
//! The movement input is given at the end of each frame's own input (OnPrepareControls below), so
//! the player's absent keys do not cancel it. A hold that only looks right standing still is a bad
//! hold; the pictures during a walk show it.
//------------------------------------------------------------------------------------------------
class LF_WalkHarness
{
	static const string FEATURE = "AgentHarness";
	static const int MAX_SECONDS = 30; // lf-fixed: harness guard

	protected static float s_fEndMs; // lf-float: world time in ms for a harness walk, not a saved value
	protected static float s_fSpeed;

	// `walk to x,z`: a walk to a spot.
	static const float TO_MAX_SECONDS = 300; // lf-fixed: harness guard
	static const float TO_TOL_M = 6; // lf-fixed: harness geometry
	static const float TO_STILL_MS = 1500; // lf-fixed: harness tuning
	static const float TO_STILL_M = 0.6; // lf-fixed: harness geometry
	static const float TO_SIDE_MS = 2500; // lf-fixed: harness tuning
	protected static string s_sTo = "idle";
	protected static vector s_vTo;
	protected static float s_fToTol;
	protected static bool s_bToWalkOnly; // no sprint: a second player's walk to a counter
	protected static float s_fToSideDeg; // the turn off the straight line while a tree or rock is rounded
	protected static float s_fToSideUntilMs; // lf-float: world time in ms for a harness walk, not a saved value
	protected static float s_fToCheckMs; // lf-float: world time in ms for a harness walk, not a saved value
	protected static vector s_vToCheck;
	protected static int s_iToSides;
	protected static float s_fToEndMs; // lf-float: world time in ms for a harness walk, not a saved value

	//------------------------------------------------------------------------------------------------
	static string Start(float seconds, float speed)
	{
		SCR_ChimeraCharacter character = LF_Utils.GetLocalCharacter();
		if (!character)
			return "error no_character";

		if (seconds <= 0 || seconds > MAX_SECONDS)
			return "error seconds_out_of_range";

		if (speed <= 0)
			speed = 1;

		s_fEndMs = GetGame().GetWorld().GetWorldTime() + seconds * 1000;
		s_fSpeed = speed;
		LF_Debug.Info(FEATURE, string.Format("walk %1 s at speed %2", seconds, speed));
		return string.Format("ok walking %1 s", seconds);
	}

	//------------------------------------------------------------------------------------------------
	//! The speed to give the movement input this frame, 0 when no walk is running.
	static float Speed()
	{
		if (s_fEndMs <= 0)
			return 0;

		if (GetGame().GetWorld().GetWorldTime() >= s_fEndMs)
		{
			s_fEndMs = 0;
			return 0;
		}

		return s_fSpeed;
	}

	//------------------------------------------------------------------------------------------------
	//! `walk to x,z [seconds] [tol]`: this client's character walks to that spot as a player does: turns to it, holds
	//! forward (sprint while far), stops within `tol` metres (default 6) or when the seconds (default 120, at most
	//! TO_MAX_SECONDS) run out. A drive that ended short of its goal finishes on foot with it (the tour's off-road tail).
	static string StartTo(string spot, float seconds, float tol, bool walkOnly = false)
	{
		SCR_ChimeraCharacter character = LF_Utils.GetLocalCharacter();
		if (!character)
			return "error no_character";

		array<string> parts = {};
		spot.Split(",", parts, true);
		if (parts.Count() != 2)
			return "error spot_is_x,z";

		if (seconds <= 0)
			seconds = 120;

		seconds = Math.Min(seconds, TO_MAX_SECONDS); // lf-float: a walk budget in seconds, never large
		if (tol <= 0)
			tol = TO_TOL_M;

		s_vTo = Vector(parts[0].ToFloat(), 0, parts[1].ToFloat());
		s_fToTol = tol;
		s_fToEndMs = GetGame().GetWorld().GetWorldTime() + seconds * 1000;
		s_sTo = "walking";
		s_bToWalkOnly = walkOnly;
		s_fToSideDeg = 0;
		s_fToSideUntilMs = 0;
		s_fToCheckMs = 0;
		s_iToSides = 0;
		LF_Debug.Info(FEATURE, string.Format("walk to %1,%2 within %3 m, %4 s: from %5, %6 m away", s_vTo[0], s_vTo[2], tol, seconds, character.GetOrigin(), Math.Round(vector.DistanceXZ(character.GetOrigin(), s_vTo))));
		return string.Format("ok walking to %1,%2 left=%3", s_vTo[0], s_vTo[2], Math.Round(vector.DistanceXZ(character.GetOrigin(), s_vTo)));
	}

	//------------------------------------------------------------------------------------------------
	//! `walk state`: idle, walking, arrived or timeout, and the metres left.
	static string StateLine()
	{
		string line = "ok walk=" + s_sTo;
		SCR_ChimeraCharacter character = LF_Utils.GetLocalCharacter();
		if (character && s_sTo != "idle")
			line += string.Format(" left=%1 at=%2,%3", Math.Round(vector.DistanceXZ(character.GetOrigin(), s_vTo)), Math.Round(character.GetOrigin()[0]), Math.Round(character.GetOrigin()[2]));

		return line;
	}

	//------------------------------------------------------------------------------------------------
	//! One frame of the walk to a spot: the aiming yaw to it and the movement input. True while it walks.
	static bool ToTick(IEntity owner, CharacterInputContext context, ActionManager am)
	{
		if (s_sTo != "walking" || !owner || !context)
			return false;

		vector at = owner.GetOrigin();
		float left = vector.DistanceXZ(at, s_vTo);
		if (left <= s_fToTol)
		{
			s_sTo = "arrived";
			LF_Debug.Info(FEATURE, string.Format("walk to %1,%2 arrived: %3 m left", s_vTo[0], s_vTo[2], Math.Round(left)));
			return false;
		}

		if (GetGame().GetWorld().GetWorldTime() >= s_fToEndMs)
		{
			s_sTo = "timeout";
			LF_Debug.Warn(FEATURE, string.Format("walk to %1,%2 timed out %3 m short at %4", s_vTo[0], s_vTo[2], Math.Round(left), at));
			return false;
		}

		// Not moving for TO_STILL_MS (a trunk, a boulder, a fence): turn off the line for TO_SIDE_MS, the other side next time.
		float now = GetGame().GetWorld().GetWorldTime();
		if (s_fToCheckMs <= 0 || now - s_fToCheckMs > TO_STILL_MS)
		{
			if (s_fToCheckMs > 0 && now > s_fToSideUntilMs && vector.DistanceXZ(at, s_vToCheck) < TO_STILL_M)
			{
				s_iToSides++;
				int widen = s_iToSides % 3;
				int flip = s_iToSides % 2;
				s_fToSideDeg = 70 + 20 * widen;
				if (flip == 0)
					s_fToSideDeg = -s_fToSideDeg;

				s_fToSideUntilMs = now + TO_SIDE_MS;
				LF_Debug.Info(FEATURE, string.Format("walk to %1,%2 held at %3: turning %4 degrees for a while", s_vTo[0], s_vTo[2], at, s_fToSideDeg));
			}

			s_fToCheckMs = now;
			s_vToCheck = at;
		}

		float yaw = Math.Atan2(s_vTo[0] - at[0], s_vTo[2] - at[2]);
		if (now < s_fToSideUntilMs)
			yaw += s_fToSideDeg * Math.DEG2RAD;

		while (yaw < 0)
			yaw += Math.PI2;

		while (yaw >= Math.PI2)
			yaw -= Math.PI2;

		context.SetHeadingAngle(yaw);
		vector aim = context.GetAimingAngles();
		aim[0] = 0;
		aim[1] = 0;
		context.SetAimingAngles(aim);
		am.SetActionValue("CharacterForward", 1);
		if (left > 15 && !s_bToWalkOnly)
			am.SetActionValue("CharacterSprint", 1);

		return true;
	}
}

//------------------------------------------------------------------------------------------------
//! `walk <player> <x z>` (#5233): a player's character goes to a spot on foot at walking speed, a step every tick, never
//! set there in one move. Server side, behind the dev gate and the LF_HARNESS build (LF_ParkAtHarness.Run forwards the
//! `walkplayer` tool word). A player's own body is owned by that player's client, which overwrites a server move, so the
//! server asks the owner to walk it with its input (`walk to x,z`, no sprint, #5773); any other character (a test body)
//! is stepped kinematically (the origin moves a walking pace each tick, no animation). The player is found by name (case
//! blind, the whole name or a part of it) or by player id (give the spot too: `walk 2 4578 10747`).
//------------------------------------------------------------------------------------------------
class LF_PlayerWalk : Managed
{
	EntityID m_Id;
	vector m_vTarget;
	string m_sName;
	float m_fEndMs; // lf-float: world time in ms for a harness walk, not a saved value
	string m_sState = "walking";

	//------------------------------------------------------------------------------------------------
	void Tick()
	{
		IEntity entity = GetGame().GetWorld().FindEntityByID(m_Id);
		if (!entity)
		{
			Finish("lost");
			LF_Debug.Warn(LF_PlayerWalkHarness.FEATURE, string.Format("walk %1: the character is gone", m_sName));
			return;
		}

		string state = LF_PlayerWalkHarness.Advance(entity, m_vTarget, LF_PlayerWalkHarness.TICK_MS / 1000, LF_PlayerWalkHarness.WALK_MPS);
		if (state == "arrived")
		{
			Finish(state);
			LF_Debug.Info(LF_PlayerWalkHarness.FEATURE, string.Format("walk %1 arrived at %2", m_sName, entity.GetOrigin()));
			return;
		}

		if (GetGame().GetWorld().GetWorldTime() >= m_fEndMs)
		{
			Finish("timeout");
			LF_Debug.Warn(LF_PlayerWalkHarness.FEATURE, string.Format("walk %1 timed out %2 m short", m_sName, Math.Round(vector.DistanceXZ(entity.GetOrigin(), m_vTarget))));
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void Finish(string state)
	{
		m_sState = state;
		if (GetGame() && GetGame().GetCallqueue())
			GetGame().GetCallqueue().Remove(Tick);
	}
}

//------------------------------------------------------------------------------------------------
class LF_PlayerWalkHarness
{
	static const string FEATURE = "AgentHarness";
	static const string VERB = "walkplayer";
	static const float WALK_MPS = 1.7; // lf-fixed: a walking pace, metres per second
	static const float RUN_MPS = 5.5; // lf-fixed: the ceiling a harness walk must stay under
	static const float TICK_MS = 100; // lf-fixed: harness tuning
	static const float ARRIVE_M = 1.0; // lf-fixed: harness geometry
	static const float OWNER_TOL_M = 1.5; // lf-fixed: harness geometry, the input walk stops this near its spot
	static const float MAX_SECONDS = 300; // lf-fixed: harness guard

	protected static ref array<ref LF_PlayerWalk> s_aWalks;

	//------------------------------------------------------------------------------------------------
	static void ResetStatics()
	{
		if (s_aWalks)
		{
			foreach (LF_PlayerWalk walk : s_aWalks)
			{
				if (walk.m_sState == "walking" && GetGame() && GetGame().GetCallqueue())
					GetGame().GetCallqueue().Remove(walk.Tick);
			}
		}

		s_aWalks = null;
	}

	//------------------------------------------------------------------------------------------------
	//! Pure: whether a player's name is the one asked for: the same name, or the asked words inside it, case blind.
	static bool NameMatches(string have, string want)
	{
		string wantLower = want;
		wantLower.TrimInPlace();
		if (wantLower.IsEmpty())
			return false;

		wantLower.ToLower();
		string haveLower = have;
		haveLower.ToLower();
		return haveLower == wantLower || haveLower.Contains(wantLower);
	}

	//------------------------------------------------------------------------------------------------
	//! Pure: whether a `walk` is the player form: the first word is not "to", "state", and is a name, or a third word
	//! follows (a player id then reads as the target, not as seconds).
	static bool IsPlayerForm(string first, string third = "")
	{
		if (first.IsEmpty() || first == "to" || first == "state")
			return false;

		// `walk <seconds> [speed]` has at most two words; a third one means `<player> <x> <z>`, so a player
		// id (a number) can name the target too (#5773).
		if (!third.IsEmpty())
			return true;

		return first.ToFloat() <= 0 && first != "0";
	}

	//------------------------------------------------------------------------------------------------
	//! The server tool string of a `walk <player...> <x> <z>` command.
	static string ToolOf(LF_AgentCommand cmd)
	{
		string tool = VERB + " " + cmd.Arg1;
		if (!cmd.Arg2.IsEmpty())
			tool = tool + " " + cmd.Arg2;

		if (!cmd.Arg3.IsEmpty())
			tool = tool + " " + cmd.Arg3;

		if (!cmd.Arg4.IsEmpty())
			tool = tool + " " + cmd.Arg4;

		if (!cmd.Arg5.IsEmpty())
			tool = tool + " " + cmd.Arg5;

		return tool;
	}

	//------------------------------------------------------------------------------------------------
	//! The id of the player called that (a name, part of one, or a player id), or -1.
	static int FindPlayerId(string name)
	{
		PlayerManager manager = GetGame().GetPlayerManager();
		if (!manager)
			return -1;

		string trimmed = name;
		trimmed.TrimInPlace();
		if (trimmed.IsEmpty())
			return -1;

		array<int> ids = {};
		manager.GetPlayers(ids);
		int found = -1;
		foreach (int id : ids)
		{
			if (trimmed == id.ToString())
				return id;

			string have = manager.GetPlayerName(id);
			if (have == trimmed)
				return id;

			if (found < 0 && NameMatches(have, trimmed))
				found = id;
		}

		return found;
	}

	//------------------------------------------------------------------------------------------------
	//! The character a player controls, or null.
	static IEntity FindPlayer(string name)
	{
		int id = FindPlayerId(name);
		if (id < 0)
			return null;

		return GetGame().GetPlayerManager().GetPlayerControlledEntity(id);
	}

	//------------------------------------------------------------------------------------------------
	//! Pure: the next position, at most `speed` x `dt` metres toward the target in the ground plane, height kept.
	static vector StepToward(vector from, vector target, float dt, float speed)
	{
		float left = vector.DistanceXZ(from, target);
		if (left < 0.001)
			return from;

		float step = Math.Min(speed * dt, left); // lf-float: a metre distance, never large
		vector next = from;
		next[0] = from[0] + (target[0] - from[0]) / left * step;
		next[2] = from[2] + (target[2] - from[2]) / left * step;
		return next;
	}

	//------------------------------------------------------------------------------------------------
	//! One step of a walk for a character: "arrived" when it is within ARRIVE_M of the target, else "walking" after it
	//! moved up to `speed` x `dt` metres toward it, set on the ground there.
	static string Advance(IEntity entity, vector target, float dt, float speed)
	{
		if (!entity)
			return "lost";

		vector at = entity.GetOrigin();
		if (vector.DistanceXZ(at, target) <= ARRIVE_M)
			return "arrived";

		vector next = StepToward(at, target, dt, speed);
		next[1] = GetGame().GetWorld().GetSurfaceY(next[0], next[2]);
		entity.SetOrigin(next);
		entity.Update();
		if (vector.DistanceXZ(next, target) <= ARRIVE_M)
			return "arrived";

		return "walking";
	}

	//------------------------------------------------------------------------------------------------
	//! Server: `walkplayer <player...> <x> <z>` from the sending character: the named player walks to that spot.
	//! \return "ok walkplayer ..." or "error <reason>"
	static string Run(IEntity sender, string tool)
	{
		if (!LF_DevGate.HarnessBuild())
		{
			LF_Debug.Warn(FEATURE, "walkplayer refused: not a LF_HARNESS build");
			return "error harness_only";
		}

		array<string> words = {};
		tool.Split(" ", words, true);
		if (words.Count() < 4)
			return "error usage_walk_player_x_z";

		int count = words.Count();
		string name;
		for (int i = 1; i < count - 2; i++)
		{
			if (!name.IsEmpty())
				name += " ";

			name += words[i];
		}

		vector target = Vector(words[count - 2].ToFloat(), 0, words[count - 1].ToFloat());
		IEntity entity = FindPlayer(name);
		if (!entity)
		{
			LF_Debug.Error(FEATURE, string.Format("walkplayer refused: no player called '%1'", name));
			return "error no_such_player " + name;
		}

		// A player's character is owned by that player's client, which overwrites a server SetOrigin on its next
		// update (the character never moved, #5773). The owner walks it with its own input, as `walk to x,z` does.
		SCR_ChimeraCharacter body = SCR_ChimeraCharacter.Cast(entity);
		if (body && GetGame().GetPlayerManager().GetPlayerIdFromControlledEntity(body) > 0)
		{
			LF_Debug.Info(FEATURE, string.Format("walkplayer %1: from %2 to %3, the owning client walks it", name, entity.GetOrigin(), target));
			body.LF_HarnessWalkOwner(target[0], target[2]);
			return string.Format("ok walkplayer %1 left=%2 owner", name, Math.Round(vector.DistanceXZ(entity.GetOrigin(), target)));
		}

		if (!s_aWalks)
			s_aWalks = {};

		foreach (LF_PlayerWalk running : s_aWalks)
		{
			if (running.m_sState == "walking" && running.m_Id == entity.GetID())
			{
				running.m_vTarget = target;
				return string.Format("ok walkplayer %1 redirected", name);
			}
		}

		LF_PlayerWalk walk = new LF_PlayerWalk();
		walk.m_Id = entity.GetID();
		walk.m_vTarget = target;
		walk.m_sName = name;
		walk.m_fEndMs = GetGame().GetWorld().GetWorldTime() + MAX_SECONDS * 1000;
		s_aWalks.Insert(walk);
		GetGame().GetCallqueue().CallLater(walk.Tick, TICK_MS, true);
		LF_Debug.Info(FEATURE, string.Format("walkplayer %1: from %2 to %3 at %4 m/s", name, entity.GetOrigin(), target, WALK_MPS));
		return string.Format("ok walkplayer %1 left=%2", name, Math.Round(vector.DistanceXZ(entity.GetOrigin(), target)));
	}
}

//------------------------------------------------------------------------------------------------
class LF_PlayerWalkHarness_StaticResetHook : LF_StaticResetHook
{
	override string Owner()
	{
		return "LF_PlayerWalkHarness";
	}

	override void Apply()
	{
		LF_PlayerWalkHarness.ResetStatics();
	}
}

//------------------------------------------------------------------------------------------------
//! `walk <player> <x> <z>` for a player's own body (#5773): the server asks the owning client to walk it.
modded class SCR_ChimeraCharacter
{
	//------------------------------------------------------------------------------------------------
	//! Server (or the listen host's own body): this character's owner walks to the spot with its own input.
	void LF_HarnessWalkOwner(float x, float z)
	{
		if (LF_Utils.GetLocalCharacter() == this)
		{
			LF_WalkHarness.StartTo(string.Format("%1,%2", x, z), LF_WalkHarness.TO_MAX_SECONDS, LF_PlayerWalkHarness.OWNER_TOL_M, true);
			return;
		}

		Rpc(RpcDo_LF_HarnessWalkTo, x, z);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_LF_HarnessWalkTo(float x, float z)
	{
		LF_Debug.Info(LF_WalkHarness.FEATURE, string.Format("owner walks to %1,%2 (walkplayer)", x, z));
		LF_WalkHarness.StartTo(string.Format("%1,%2", x, z), LF_WalkHarness.TO_MAX_SECONDS, LF_PlayerWalkHarness.OWNER_TOL_M, true);
	}
}

//------------------------------------------------------------------------------------------------
modded class SCR_CharacterControllerComponent
{
	override void OnPrepareControls(IEntity owner, ActionManager am, float dt, bool player)
	{
		// Held forward like the W key (vanilla's own SCR_CharacterControllerComponent_Test does the same).
		if (player && am && LF_WalkHarness.Speed() > 0)
			am.SetActionValue("CharacterForward", 1);

		if (player && am)
			LF_WalkHarness.ToTick(owner, GetInputContext(), am);

		super.OnPrepareControls(owner, am, dt, player);
	}
}

//------------------------------------------------------------------------------------------------
modded class LF_AgentHarnessVerbs
{
	override bool Handle(LF_AgentCommand cmd)
	{
		if (cmd.Verb != "walk")
			return super.Handle(cmd);

		string result;
		if (LF_PlayerWalkHarness.IsPlayerForm(cmd.Arg1, cmd.Arg3))
		{
			// `walk <player> <x> <z>`: the server walks that player's character (LF_ParkAtHarness.Run forwards it).
			SCR_ChimeraCharacter sender = LF_Utils.GetLocalCharacter();
			if (!sender)
			{
				LF_AgentHarness.Answer(cmd.Id, "error", "no_character");
				return true;
			}

			sender.LF_AskHarnessScanner(cmd.Id, LF_PlayerWalkHarness.ToolOf(cmd));
			return true;
		}

		if (cmd.Arg1 == "to")
		{
			result = LF_WalkHarness.StartTo(cmd.Arg2, cmd.Arg3.ToFloat(), cmd.Arg4.ToFloat());
		}
		else if (cmd.Arg1 == "state")
		{
			result = LF_WalkHarness.StateLine();
		}
		else
		{
			float speed = 1;
			if (!cmd.Arg2.IsEmpty())
				speed = cmd.Arg2.ToFloat();

			result = LF_WalkHarness.Start(cmd.Arg1.ToFloat(), speed);
		}

		if (result.StartsWith("ok "))
			LF_AgentHarness.Answer(cmd.Id, "ok", result.Substring(3, result.Length() - 3));
		else
			LF_AgentHarness.Answer(cmd.Id, "error", result.Substring(6, result.Length() - 6));

		return true;
	}
}

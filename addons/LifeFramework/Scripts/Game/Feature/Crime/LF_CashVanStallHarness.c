//------------------------------------------------------------------------------------------------
//! Harness verb `vanstall <mode> <routeId>` (#5630): runs one part of the cash van step on the server
//! and times the longest server frame in the 4 s after it (and the 1 s before, as the baseline). The
//! answer is `vanstall mode=<m> pre=<ms> post=<ms> frames=<n>` and the same line goes to the server log
//! as `[LFDebug:Perf] vanstall ...`. Modes split the step so the stall can be pinned on one part:
//!   none      measure only
//!   cleanup   one LF_Cleanup sweep as it runs now (dynamic entities only)
//!   cleanupall the same sweep over every entity in the world, as it ran before #5630
//!   cleanupsliced the timer's sweep, one slice of at most LF_Cleanup.SLICE_BUDGET_MS a frame
//!   refreshall    the account refresh over 128 player entries (the online ids repeated), one frame
//!   refreshsliced the same 128 entries through the timer's slices
//!   step      the route's own step (van, box, restock), ignoring players near
//!   van       LF_CashVanRoute.MoveVan only
//!   box       the box set down beside the van where it stands
//!   restock   LF_Bank.Restock of the box's vault
//!   vanraw    SetTransform and velocity reset, no Update()
//!   vanport   BaseGameEntity.Teleport, velocity reset, RplComponent.ForceNodeMovement (the Game Master path)
//!   vansleep  SetTransform, Update, physics set INACTIVE (asleep) after
//!   vanoff    physics out of the world (SimulationState.NONE), moved, back to SIMULATION
//! The van modes move it to the route's next stop (the box stays behind; `box` after it catches up).
//------------------------------------------------------------------------------------------------
class LF_CashVanStallHarness
{
	static const string VERB = "vanstall";
	static const int PRE_MS = 1000; // lf-fixed: harness probe window, not gameplay
	static const int POST_MS = 4000; // lf-fixed: harness probe window, not gameplay
	static const int REFRESH_SYNTH = 128; // lf-fixed: the 128-player target, harness only

	protected static int s_iCommandId;
	protected static EntityID s_AskerId = EntityID.INVALID;
	protected static string s_sMode;
	protected static string s_sRouteId;
	protected static int s_iPhase; // 0 idle, 1 pre window, 2 post window
	protected static int s_iPhaseStart;
	protected static int s_iLastTick;
	protected static int s_iPreMax;
	protected static int s_iPostMax;
	protected static int s_iPostFrames;
	protected static int s_iStop;
	protected static string s_sNote;
	protected static EntityID s_BoxId = EntityID.INVALID;

	//------------------------------------------------------------------------------------------------
	static string Start(IEntity asker, int commandId, string mode, string routeId)
	{
		if (s_iPhase != 0)
			return "error busy";

		if (!LF_CashVanRoute.FindVan(routeId))
			return "error no_van " + routeId;

		s_iCommandId = commandId;
		s_AskerId = EntityID.INVALID;
		if (asker)
			s_AskerId = asker.GetID();

		s_sMode = mode;
		s_sRouteId = routeId;
		s_iPhase = 1;
		s_iPreMax = 0;
		s_iPostMax = 0;
		s_iPostFrames = 0;
		s_iPhaseStart = System.GetTickCount();
		s_iLastTick = s_iPhaseStart;
		GetGame().GetCallqueue().CallLater(Tick, 0, true);
		return string.Empty;
	}

	//------------------------------------------------------------------------------------------------
	static void Tick()
	{
		int now = System.GetTickCount();
		int frame = now - s_iLastTick;
		s_iLastTick = now;
		if (s_iPhase == 1)
		{
			s_iPreMax = LF_Utils.MaxInt(s_iPreMax, frame);
			if (now - s_iPhaseStart < PRE_MS)
				return;

			string acted = Act(s_sMode, s_sRouteId);
			if (!acted.IsEmpty())
			{
				Finish("error", acted);
				return;
			}

			// s_iLastTick stays at the frame start: the next sample holds the act's own script time too.
			s_iPhase = 2;
			s_iPhaseStart = now;
			return;
		}

		if (s_iPhase != 2)
			return;

		s_iPostFrames++;
		s_iPostMax = LF_Utils.MaxInt(s_iPostMax, frame);
		if (now - s_iPhaseStart < POST_MS)
			return;

		string line = string.Format("vanstall mode=%1 pre=%2 post=%3 frames=%4", s_sMode, s_iPreMax, s_iPostMax, s_iPostFrames) + s_sNote;
		LF_Debug.Info("Perf", line);
		Finish("ok", line);
	}

	//------------------------------------------------------------------------------------------------
	protected static void Finish(string status, string detail)
	{
		GetGame().GetCallqueue().Remove(Tick);
		s_iPhase = 0;
		SCR_ChimeraCharacter asker = SCR_ChimeraCharacter.Cast(GetGame().GetWorld().FindEntityByID(s_AskerId));
		if (asker)
			asker.LF_HarnessReply(s_iCommandId, status, detail);
	}

	//------------------------------------------------------------------------------------------------
	//! \return empty, or the error.
	protected static string Act(string mode, string routeId)
	{
		IEntity van = LF_CashVanRoute.FindVan(routeId);
		if (!van)
			return "no_van";

		s_sNote = string.Empty;
		if (mode == "none")
			return string.Empty;

		// The cleanup sweep shares the van's five-minute beat; these time it on its own (#5630).
		if (mode == "cleanup")
		{
			array<IEntity> candidates = LF_Cleanup.Candidates();
			s_sNote = string.Format(" entities=%1 removed=%2", candidates.Count(), LF_Cleanup.SweepWith(candidates));
			return string.Empty;
		}

		// The timer's sliced sweep: one slice a frame, so the post window holds the whole pass.
		if (mode == "cleanupsliced")
		{
			if (!LF_Cleanup.StartTimedPass())
				return "cleanup_busy";

			s_sNote = " sliced";
			return string.Empty;
		}

		// The sliced collection against the one-frame scan on this world: missing and extra ids.
		if (mode == "cleanupcompare")
		{
			set<string> scan = new set<string>();
			foreach (IEntity e : LF_Cleanup.Candidates())
				scan.Insert(e.GetID().ToString());

			LF_CleanupPass pass = LF_CleanupPass.World({}, 0);
			pass.CollectStep(0);
			set<string> tiles = new set<string>();
			foreach (EntityID id : pass.Ids())
				tiles.Insert(id.ToString());

			int missing;
			foreach (string key : scan)
			{
				if (!tiles.Contains(key))
					missing++;
			}

			s_sNote = string.Format(" scan=%1 tiles=%2 unique=%3 missing=%4", scan.Count(), pass.Ids().Count(), tiles.Count(), missing);
			return string.Empty;
		}

		// The account refresh at 128 players: the connected players' ids repeated up to REFRESH_SYNTH
		// entries, in one frame (refreshall) or the timer's slices (refreshsliced).
		if (mode == "refreshall" || mode == "refreshsliced")
		{
			array<int> synth = SyntheticPlayers();
			if (synth.IsEmpty())
				return "no_players";

			if (mode == "refreshsliced")
			{
				if (!LF_AccountReplication.BeginRefreshPass(synth))
					return "refresh_busy";

				GetGame().GetCallqueue().CallLater(RefreshSliceStep, 0, true);
			}
			else
			{
				LF_AccountReplication.BeginRefreshPass(synth);
				LF_AccountReplication.StepRefreshPass(0, 0);
			}

			s_sNote = string.Format(" players=%1", synth.Count());
			return string.Empty;
		}

		if (mode == "cleanupall")
		{
			array<IEntity> all = LF_WorldResetScan.All();
			s_sNote = string.Format(" entities=%1 removed=%2", all.Count(), LF_Cleanup.SweepWith(all));
			return string.Empty;
		}

		array<IEntity> stops = {};
		LF_CashVanRoute.FindStops(routeId, stops);
		if (stops.Count() < 2)
			return "no_stops";

		// Found beside the van once, then by id: a query near the van later can miss the moved box.
		LF_CashVanRouteComponent route;
		IEntity box = GetGame().GetWorld().FindEntityByID(s_BoxId);
		if (box)
			route = LF_CashVanRouteComponent.Cast(box.FindComponent(LF_CashVanRouteComponent));

		if (!route)
		{
			LF_CashVanStallQuery query = new LF_CashVanStallQuery();
			route = query.Find(van, routeId);
			if (route)
				s_BoxId = route.GetOwner().GetID();
		}
		if (mode == "step" || mode == "box" || mode == "restock")
		{
			if (!route)
				return "no_box_near_van";

			route.StepPart(mode);
			return string.Empty;
		}

		s_iStop = LF_CashVanRoute.NextStop(s_iStop, stops.Count());
		vector transform[4];
		stops[s_iStop].GetWorldTransform(transform);
		Physics physics = van.GetPhysics();
		if (mode == "van")
		{
			LF_CashVanRoute.MoveVan(van, transform);
			return string.Empty;
		}

		if (mode == "vanraw")
		{
			van.SetTransform(transform);
			if (physics)
			{
				physics.SetVelocity(vector.Zero);
				physics.SetAngularVelocity(vector.Zero);
			}

			return string.Empty;
		}

		if (mode == "vanport")
		{
			vector before = van.GetOrigin();
			BaseGameEntity game = BaseGameEntity.Cast(van);
			if (!game)
				return "not_base_game_entity";

			game.Teleport(transform);
			if (physics)
			{
				physics.SetVelocity(vector.Zero);
				physics.SetAngularVelocity(vector.Zero);
			}

			RplComponent rpl = RplComponent.Cast(van.FindComponent(RplComponent));
			if (rpl)
				rpl.ForceNodeMovement(before);

			return string.Empty;
		}

		if (mode == "vansleep")
		{
			LF_CashVanRoute.MoveVan(van, transform);
			if (physics)
				physics.SetActive(ActiveState.INACTIVE);

			return string.Empty;
		}

		if (mode == "vanoff")
		{
			if (physics)
				physics.ChangeSimulationState(SimulationState.NONE);

			van.SetTransform(transform);
			van.Update();
			if (physics)
			{
				physics.ChangeSimulationState(SimulationState.SIMULATION);
				physics.SetVelocity(vector.Zero);
				physics.SetAngularVelocity(vector.Zero);
			}

			return string.Empty;
		}

		return "unknown_mode " + mode;
	}

	//------------------------------------------------------------------------------------------------
	//! The connected players' ids, repeated to REFRESH_SYNTH entries (a 128-player pass on a small session).
	protected static array<int> SyntheticPlayers()
	{
		array<int> ids = {};
		array<int> synth = {};
		GetGame().GetPlayerManager().GetPlayers(ids);
		if (ids.IsEmpty())
			return synth;

		for (int i = 0; i < REFRESH_SYNTH; i++)
			synth.Insert(ids[i % ids.Count()]);

		return synth;
	}

	//------------------------------------------------------------------------------------------------
	protected static void RefreshSliceStep()
	{
		if (LF_AccountReplication.StepRefreshPass(0, LF_AccountReplication.REFRESH_SLICE_BUDGET_MS))
			GetGame().GetCallqueue().Remove(RefreshSliceStep);
	}

	//------------------------------------------------------------------------------------------------
	static void ResetStatics()
	{
		if (GetGame() && GetGame().GetCallqueue())
			GetGame().GetCallqueue().Remove(RefreshSliceStep);

		if (s_iPhase != 0 && GetGame() && GetGame().GetCallqueue())
			GetGame().GetCallqueue().Remove(Tick);

		s_iPhase = 0;
		s_iStop = 0;
		s_iCommandId = 0;
		s_AskerId = EntityID.INVALID;
		s_BoxId = EntityID.INVALID;
	}
}

//------------------------------------------------------------------------------------------------
//! The box is set down beside its van: its route component is within a few metres of it.
class LF_CashVanStallQuery
{
	protected string m_sRouteId;
	protected LF_CashVanRouteComponent m_Found;

	//------------------------------------------------------------------------------------------------
	LF_CashVanRouteComponent Find(IEntity van, string routeId)
	{
		m_sRouteId = routeId;
		m_Found = null;
		van.GetWorld().QueryEntitiesBySphere(van.GetOrigin(), 12, OnEntity, null, EQueryEntitiesFlags.ALL);
		return m_Found;
	}

	//------------------------------------------------------------------------------------------------
	protected bool OnEntity(IEntity e)
	{
		LF_CashVanRouteComponent route = LF_CashVanRouteComponent.Cast(e.FindComponent(LF_CashVanRouteComponent));
		if (route && route.GetRouteId() == m_sRouteId)
		{
			m_Found = route;
			return false;
		}

		return true;
	}
}

//------------------------------------------------------------------------------------------------
class LF_CashVanStallHarness_StaticResetHook : LF_StaticResetHook
{
	override string Owner()
	{
		return "LF_CashVanStallHarness";
	}

	override void Apply()
	{
		LF_CashVanStallHarness.ResetStatics();
	}
}

//------------------------------------------------------------------------------------------------
modded class LF_AgentHarnessVerbs
{
	override bool Handle(LF_AgentCommand cmd)
	{
		if (cmd.Verb != LF_CashVanStallHarness.VERB)
			return super.Handle(cmd);

		SCR_ChimeraCharacter local = LF_Utils.GetLocalCharacter();
		if (!local)
		{
			LF_AgentHarness.Answer(cmd.Id, "error", "no_character");
			return true;
		}

		local.LF_AskHarnessVanStall(cmd.Id, cmd.Arg1, cmd.Arg2);
		return true;
	}
}

//------------------------------------------------------------------------------------------------
modded class SCR_ChimeraCharacter
{
	//------------------------------------------------------------------------------------------------
	void LF_AskHarnessVanStall(int commandId, string mode, string routeId)
	{
		if (Replication.IsServer())
		{
			LF_ApplyHarnessVanStall(commandId, mode, routeId, true);
			return;
		}

		Rpc(RpcAsk_LF_HarnessVanStall, commandId, mode, routeId);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_LF_HarnessVanStall(int commandId, string mode, string routeId)
	{
		bool gateOpen = LF_DevGate.CheckHarnessRequest(this, LF_CashVanStallHarness.VERB);
		LF_ApplyHarnessVanStall(commandId, mode, routeId, gateOpen);
	}

	//------------------------------------------------------------------------------------------------
	protected void LF_ApplyHarnessVanStall(int commandId, string mode, string routeId, bool gateOpen)
	{
		if (!gateOpen)
		{
			LF_HarnessReply(commandId, "error", LF_AgentHarness.REFUSED_DEV_GATE);
			return;
		}

		string error = LF_CashVanStallHarness.Start(this, commandId, mode, routeId);
		if (!error.IsEmpty())
			LF_HarnessReply(commandId, "error", error);
	}
}

//------------------------------------------------------------------------------------------------
//! Harness verb `prisonbreak escape|end` (#5315 follow-up): puts the prison break event in its escape
//! phase, or ends it, without the starter's preconditions (an organisation with a member inside,
//! police on duty, the contact NPC). The island jail's two charges are the event's escape step, so a
//! proof that blows them needs the phase; the real start (the contact's "Start the job",
//! LF_PrisonBreakEvent.BeginPrep) is the break proof's own subject (BB-14). `escape` swaps in a test
//! config (the break on, no police needed, a 10 s prep and a 300 s escape phase), takes the big-job
//! lock like BeginPrep and advances to the escape phase; `end` finishes the break and loads the real
//! config again. The escape phase picks an extraction point and a break with none placed ends at once
//! (LF_PrisonBreakExtract), and the island has none until BB-11, so `escape` places a plain marker of
//! its own 30 m from the caller when no point is placed, and `end` removes it. Runs on the server
//! behind the dev gate, like `cash`.
//------------------------------------------------------------------------------------------------
class LF_PrisonBreakHarness
{
	static const string FEATURE = "AgentHarness";
	static const string VERB = "prisonbreak";
	static const string STARTER = "harness";	// lf-fixed: the starter key the lock records for a forced break
	static const int PREP_SECONDS = 10;	// lf-fixed: the shortest prep the schema allows
	static const int WINDOW_SECONDS = 300;	// lf-fixed: long enough for two charges and their fuses
	static const string POINT_ID = "harness-extract";	// lf-fixed: the place id of the marker this verb places

	//! The marker `escape` placed because no extraction point existed, so `end` can take it away.
	protected static EntityID s_PointId = EntityID.INVALID;

	//------------------------------------------------------------------------------------------------
	//! Server: `escape` or `end`.
	//! \param origin Where a marker goes when `escape` has to place one (the caller's body).
	//! \return "ok <what happened>" or "error <reason>"; a failure changes nothing it did not already change.
	static string Apply(string action, vector origin = "0 0 0")
	{
		if (action == "escape")
			return Escape(origin);

		if (action == "end")
			return End();

		LF_Debug.Error(FEATURE, string.Format("prisonbreak refused: unknown action '%1'", action));
		return "error usage_prisonbreak_escape_end";
	}

	//------------------------------------------------------------------------------------------------
	protected static string Escape(vector origin)
	{
		LF_EPrisonBreakPhase phase = LF_PrisonBreakEvent.Phase();
		if (phase == LF_EPrisonBreakPhase.ESCAPE)
			return "ok prisonbreak already in the escape phase";

		if (phase > LF_EPrisonBreakPhase.ESCAPE)
		{
			LF_Debug.Error(FEATURE, string.Format("prisonbreak escape refused: the break is already in phase %1", phase));
			return "error past_escape";
		}

		PlacePointIfNone(origin);
		LF_PrisonBreakConfig config = LF_PrisonBreakConfig.CreateDefault();
		config.m_bEnabled = true;
		config.m_iMinOfficersOnDuty = 0;
		config.m_iPrepSeconds = PREP_SECONDS;
		config.m_iWindowSeconds = WINDOW_SECONDS;
		LF_PrisonBreakConfig.UseForTest(config);

		if (phase == LF_EPrisonBreakPhase.NONE)
		{
			LF_EBigJobLock lock = LF_BigJobLock.TryBegin(LF_PrisonBreakEvent.JOB_KEY, STARTER, 0, LF_BigJobLock.Now());
			if (lock != LF_EBigJobLock.OK)
			{
				LF_Debug.Error(FEATURE, "prisonbreak escape refused: another big job holds the lock");
				return "error big_job_busy";
			}

			LF_PrisonBreakEvent.Advance(LF_EPrisonBreakPhase.PREP);
		}

		if (!LF_PrisonBreakEvent.Advance(LF_EPrisonBreakPhase.ESCAPE))
		{
			LF_Debug.Error(FEATURE, "prisonbreak escape refused: the event would not advance");
			return "error no_advance";
		}

		LF_Debug.Info(FEATURE, string.Format("prisonbreak forced into the escape phase, %1 s", WINDOW_SECONDS));
		return "ok prisonbreak escape phase";
	}

	//------------------------------------------------------------------------------------------------
	//! A plain marker 30 m from `origin`, registered as an extraction point, when none is placed.
	protected static void PlacePointIfNone(vector origin)
	{
		array<IEntity> places = {};
		LF_Places.FindAll(LF_PrisonBreakExtract.PLACE_KIND, places);
		if (!places.IsEmpty())
			return;

		vector at = origin + "30 0 0";
		IEntity point = LF_Utils.SpawnEntityPrefab(LF_Bank.DOOR_PREFAB, at, "0 0 0", false);
		if (!point || !LF_Places.Register(LF_PrisonBreakExtract.PLACE_KIND, POINT_ID, point))
		{
			LF_Debug.Error(FEATURE, "prisonbreak escape: the extraction marker could not be placed; the break will end at once");
			if (point)
				SCR_EntityHelper.DeleteEntityAndChildren(point);

			return;
		}

		s_PointId = point.GetID();
		LF_Debug.Info(FEATURE, string.Format("prisonbreak: no extraction point was placed, marker %1 put at %2", POINT_ID, at));
	}

	//------------------------------------------------------------------------------------------------
	protected static void RemovePoint()
	{
		if (s_PointId == EntityID.INVALID)
			return;

		LF_Places.Unregister(LF_PrisonBreakExtract.PLACE_KIND, POINT_ID);
		if (GetGame() && GetGame().GetWorld())
		{
			IEntity point = GetGame().GetWorld().FindEntityByID(s_PointId);
			if (point)
				SCR_EntityHelper.DeleteEntityAndChildren(point);
		}

		s_PointId = EntityID.INVALID;
	}

	//------------------------------------------------------------------------------------------------
	protected static string End()
	{
		bool finished = LF_PrisonBreakEvent.Finish("harness");
		RemovePoint();
		LF_PrisonBreakConfig.Reload();
		if (!finished)
			return "ok prisonbreak idle";

		return "ok prisonbreak ended";
	}

	//------------------------------------------------------------------------------------------------
	//! World-end reset: forget the marker (the world deletes the entity itself).
	static void ResetStatics()
	{
		s_PointId = EntityID.INVALID;
	}
}

//------------------------------------------------------------------------------------------------
//! World-end reset of LF_PrisonBreakHarness's statics (LF_StaticReset finds it by reflection).
class LF_PrisonBreakHarness_StaticResetHook : LF_StaticResetHook
{
	override string Owner()
	{
		return "LF_PrisonBreakHarness";
	}

	override void Apply()
	{
		LF_PrisonBreakHarness.ResetStatics();
	}
}

//------------------------------------------------------------------------------------------------
modded class LF_AgentHarnessVerbs
{
	override bool Handle(LF_AgentCommand cmd)
	{
		if (cmd.Verb != LF_PrisonBreakHarness.VERB)
			return super.Handle(cmd);

		SCR_ChimeraCharacter local = LF_Utils.GetLocalCharacter();
		if (!local)
		{
			LF_AgentHarness.Answer(cmd.Id, "error", "no_character");
			return true;
		}

		local.LF_AskHarnessPrisonBreak(cmd.Id, cmd.Arg1, local.GetOrigin());
		return true;
	}
}

//------------------------------------------------------------------------------------------------
modded class SCR_ChimeraCharacter
{
	//------------------------------------------------------------------------------------------------
	//! Harness `prisonbreak`: this character asks the server to force or end the break, behind the dev gate.
	void LF_AskHarnessPrisonBreak(int commandId, string action, vector origin)
	{
		if (Replication.IsServer())
		{
			LF_ApplyHarnessPrisonBreak(commandId, action, origin, true);
			return;
		}

		Rpc(RpcAsk_LF_HarnessPrisonBreak, commandId, action, origin);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_LF_HarnessPrisonBreak(int commandId, string action, vector origin)
	{
		bool gateOpen = LF_DevGate.CheckHarnessRequest(this, "prisonbreak");
		LF_ApplyHarnessPrisonBreak(commandId, action, origin, gateOpen);
	}

	//------------------------------------------------------------------------------------------------
	protected void LF_ApplyHarnessPrisonBreak(int commandId, string action, vector origin, bool gateOpen)
	{
		if (!gateOpen)
		{
			LF_HarnessReply(commandId, "error", LF_AgentHarness.REFUSED_DEV_GATE);
			return;
		}

		string result = LF_PrisonBreakHarness.Apply(action, origin);
		if (result.StartsWith("ok "))
			LF_HarnessReply(commandId, "ok", result.Substring(3, result.Length() - 3));
		else
			LF_HarnessReply(commandId, "error", result.Substring(6, result.Length() - 6));
	}
}

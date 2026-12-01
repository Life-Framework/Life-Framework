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
	static string Apply(string action, vector origin = "0 0 0", string arg = "", IEntity who = null)
	{
		if (action == "escape")
			return Escape(origin);

		if (action == "end")
			return End();

		if (action == "tune")
			return Tune(arg);

		if (action == "jail")
			return Jail(arg, who);

		if (action == "crew")
			return Crew(arg, who);

		if (action == "transfer")
			return Transfer(who);

		if (action == "reset")
			return Reset(who);

		LF_Debug.Error(FEATURE, string.Format("prisonbreak refused: unknown action '%1'", action));
		return "error usage_prisonbreak_escape_end_tune_jail_crew_reset";
	}

	//------------------------------------------------------------------------------------------------
	//! `reset`: the state one break proof leaves behind, cleared so the next proof in the same session starts
	//! clean (prison-break-proof and island-jail-breach-proof ran in either order failed on it). The break
	//! ends and its marker goes, the island cooldown and the jail doors' cooldown are forgotten, an open
	//! door is locked, and the caller is no longer barred, escaped or serving: the sentence ends as a bail
	//! does, so the prison outfit goes and the property bag comes back (a prisoner has no pockets, so a
	//! charge the next proof adds is not carried).
	protected static string Reset(IEntity who)
	{
		bool wasRunning = LF_PrisonBreakEvent.Phase() != LF_EPrisonBreakPhase.NONE;
		End();
		LF_PrisonBreakRules.ResetStatics();
		LF_JailBreak.ClearForSession();
		bool freed;
		string uid = LF_PrisonBreakEvent.KeyOf(who);
		if (!uid.IsEmpty())
		{
			LF_PrisonBreakEvent.Bar(uid, 0);
			LF_PrisonBreak.ClearEscaped(uid);
			if (LF_Jail.IsServing(uid))
				freed = LF_Jail.EndOnBail(uid);
		}

		LF_Debug.Info(FEATURE, string.Format("prisonbreak reset for %1: break was running %2, sentence ended %3, cooldowns cleared", uid, wasRunning, freed));
		return string.Format("ok prisonbreak reset running=%1 freed=%2", wasRunning, freed);
	}

	//------------------------------------------------------------------------------------------------
	//! `tune <key>=<seconds or count>`: shortens one number of the live break config for this session (the
	//! proof of the whole break cannot wait ten real minutes of prep). Keys: officers (police count),
	//! prep, window, extraction (seconds) and lead (the driver's lead time). `end` loads the real config
	//! again. Every change is logged.
	protected static string Tune(string arg)
	{
		array<string> parts = {};
		arg.Split("=", parts, true);
		if (parts.Count() != 2)
		{
			LF_Debug.Error(FEATURE, string.Format("prisonbreak tune refused: '%1' is not key=value", arg));
			return "error usage_tune_key_value";
		}

		string key = parts[0];
		int value = parts[1].ToInt();
		LF_PrisonBreakConfig config = LF_PrisonBreakConfig.Get();
		if (!config)
		{
			LF_Debug.Error(FEATURE, "prisonbreak tune refused: the break config did not load");
			return "error no_config";
		}

		if (key == "officers")
			config.m_iMinOfficersOnDuty = value;
		else if (key == "prep")
			config.m_iPrepSeconds = value;
		else if (key == "window")
			config.m_iWindowSeconds = value;
		else if (key == "extraction")
			config.m_iExtractionSeconds = value;
		else if (key == "lead")
			LF_PrisonBreakExtract.SetDriverDelayForSession(value);
		else
		{
			LF_Debug.Error(FEATURE, string.Format("prisonbreak tune refused: unknown key '%1'", key));
			return "error unknown_key";
		}

		LF_Debug.Info(FEATURE, string.Format("prisonbreak tune: %1 set to %2 for this session (config officers %3, prep %4 s, window %5 s, extraction %6 s, driver lead %7 s)", key, value, config.MinOfficers(), config.PrepSeconds(), config.WindowSeconds(), config.ExtractionSeconds(), LF_PrisonBreakExtract.DriverDelaySeconds()));
		return string.Format("ok prisonbreak tune %1=%2", key, value);
	}

	//------------------------------------------------------------------------------------------------
	//! `jail <seconds>`: the caller serves a sentence of that length in the island cell, with no arrest.
	protected static string Jail(string arg, IEntity who)
	{
		// The jail's key (the record key booking uses), not the org desk's character id (#5512).
		string uid = LF_PrisonBreakEvent.KeyOf(who);
		int seconds = arg.ToInt();
		if (uid.IsEmpty() || seconds <= 0)
		{
			LF_Debug.Error(FEATURE, string.Format("prisonbreak jail refused: uid '%1', seconds '%2'", uid, arg));
			return "error usage_jail_seconds";
		}

		if (!LF_Jail.Imprison(uid, seconds, 1, who))
		{
			LF_Debug.Error(FEATURE, string.Format("prisonbreak jail refused for %1: no cell, or already serving", uid));
			return "error no_jail";
		}

		LF_Debug.Info(FEATURE, string.Format("prisonbreak jail: %1 serves %2 s", uid, seconds));
		return string.Format("ok prisonbreak jail %1 s", seconds);
	}

	//------------------------------------------------------------------------------------------------
	//! `transfer` (#5938): the caller's signed run arrives at the gate without the 7.5 km drive (the
	//! prison-term proof's `--transfer harness`, for proofs whose subject is the term, not the road). The
	//! run takes its real arrival step (LF_PrisonTransfer.Step at the gate: tier, pay, coverall) and the
	//! body is walked to the compound arrival point.
	protected static string Transfer(IEntity who)
	{
		string uid = LF_PrisonBreakEvent.KeyOf(who);
		if (uid.IsEmpty() || !LF_PrisonTransfer.IsRunning(uid))
		{
			LF_Debug.Error(FEATURE, string.Format("prisonbreak transfer refused for '%1': no signed run", uid));
			return "error no_signed_run";
		}

		if (LF_PrisonTransfer.Step(uid, 1, true, true, true) != LF_EPrisonTransferState.COMPLETE)
		{
			LF_Debug.Error(FEATURE, string.Format("prisonbreak transfer refused for %1: the arrival step did not complete", uid));
			return "error not_complete";
		}

		LF_Jail.MoveBody(who, LF_Jail.SpawnTarget(uid));
		LF_Debug.Info(FEATURE, string.Format("prisonbreak transfer: %1 arrived at the compound by harness", uid));
		return "ok prisonbreak transfer";
	}

	//------------------------------------------------------------------------------------------------
	//! `crew <name>`: the caller founds the organisation `name`, or joins it as a plain member when it
	//! exists (no registry desk, no invitation: the proof is about the break, not the founding).
	//! Keyed by character id as the org desk keys it (LF_OrganizationPlayer), so the break must translate.
	protected static string Crew(string arg, IEntity who)
	{
		string uid = LF_Hideout.CharacterIdOf(who);
		if (uid.IsEmpty() || arg.IsEmpty())
		{
			LF_Debug.Error(FEATURE, "prisonbreak crew refused: no character or no name");
			return "error usage_crew_name";
		}

		string name = arg;
		name.Replace("_", " ");
		LF_Organization org = LF_OrganizationManager.FindByName(name);
		if (!org)
		{
			org = LF_OrganizationManager.Create(uid, name);
			if (!org)
			{
				LF_Debug.Error(FEATURE, string.Format("prisonbreak crew refused: %1 could not found '%2'", uid, name));
				return "error no_found";
			}

			LF_Debug.Info(FEATURE, string.Format("prisonbreak crew: %1 founded '%2'", uid, name));
			return "ok prisonbreak crew founded";
		}

		// A second run of the proof in one session: the crew is already theirs.
		if (org.IsMember(uid))
		{
			LF_Debug.Info(FEATURE, string.Format("prisonbreak crew: %1 is already in '%2'", uid, name));
			return "ok prisonbreak crew joined";
		}

		if (!LF_OrganizationManager.JoinDirect(org.GetId(), uid, LF_OrganizationConfig.RANK_MEMBER))
		{
			LF_Debug.Error(FEATURE, string.Format("prisonbreak crew refused: %1 could not join '%2'", uid, name));
			return "error no_join";
		}

		LF_Debug.Info(FEATURE, string.Format("prisonbreak crew: %1 joined '%2'", uid, name));
		return "ok prisonbreak crew joined";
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
		LF_PrisonBreakExtract.SetDriverDelayForSession(-1);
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

		local.LF_AskHarnessPrisonBreak(cmd.Id, cmd.Arg1, local.GetOrigin(), cmd.Arg2);
		return true;
	}
}

//------------------------------------------------------------------------------------------------
modded class SCR_ChimeraCharacter
{
	//------------------------------------------------------------------------------------------------
	//! Harness `prisonbreak`: this character asks the server to force or end the break, behind the dev gate.
	void LF_AskHarnessPrisonBreak(int commandId, string action, vector origin, string arg = "")
	{
		if (Replication.IsServer())
		{
			LF_ApplyHarnessPrisonBreak(commandId, action, origin, arg, true);
			return;
		}

		Rpc(RpcAsk_LF_HarnessPrisonBreak, commandId, action, origin, arg);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_LF_HarnessPrisonBreak(int commandId, string action, vector origin, string arg)
	{
		bool gateOpen = LF_DevGate.CheckHarnessRequest(this, "prisonbreak");
		LF_ApplyHarnessPrisonBreak(commandId, action, origin, arg, gateOpen);
	}

	//------------------------------------------------------------------------------------------------
	protected void LF_ApplyHarnessPrisonBreak(int commandId, string action, vector origin, string arg, bool gateOpen)
	{
		if (!gateOpen)
		{
			LF_HarnessReply(commandId, "error", LF_AgentHarness.REFUSED_DEV_GATE);
			return;
		}

		string result = LF_PrisonBreakHarness.Apply(action, origin, arg, this);
		if (result.StartsWith("ok "))
			LF_HarnessReply(commandId, "ok", result.Substring(3, result.Length() - 3));
		else
			LF_HarnessReply(commandId, "error", result.Substring(6, result.Length() - 6));
	}
}

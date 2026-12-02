//------------------------------------------------------------------------------------------------
//! LF_TurfPoles.c: the server sweep of turf poles (#5678, turf chapter #5645, D17). Every SWEEP_SECONDS
//! it takes each pole registered under LF_Places kind `turf-pole`, finds the living player characters
//! of an organisation inside the pole's radius (LF_ContestedSites.Gather) and scores the pole with
//! LF_SiteHold.Step, the contested-site maths: a gang alone on an unheld or rival pole raises it, two
//! gangs on one pole freeze it (contested), the holder alone holds it and wipes a rival's progress.
//! Raising takes RAISE_SECONDS of presence whatever the head count (counted members capped at one);
//! one member on the square is enough (D17, #5907). The holder of every pole is
//! the "turf_poles" save section (LF_TurfSavePayload), and since its version 2 so is a raise in progress
//! (the raiser and its seconds); a contest is not saved, the next sweep finds it again.

class LF_TurfPoles
{
	static const string FEATURE = "Turf";
	//! LF_Places kind of a turf pole (LF_TurfPoleComponent); the id is the pole's turf id.
	static const string PLACE_KIND = "turf-pole";
	static const int SWEEP_MS = 5000;	// lf-fixed: sweep period, not a balance knob
	static const int SWEEP_SECONDS = 5;	// lf-fixed: SWEEP_MS in seconds, the step each sweep scores
	static const int RAISE_SECONDS = 1800;	// lf-fixed: D17, a 30-minute raise

	protected static ref map<string, ref LF_SiteHoldState> s_mStates;
	protected static ref array<string> s_aContested;
	protected static bool s_bScheduled;
	protected static int s_iRaises;
	protected static int s_iContestStarts;

	//------------------------------------------------------------------------------------------------
	static void ResetStatics()
	{
		Stop();
		ClearState();
	}

	//------------------------------------------------------------------------------------------------
	//! Forgets every pole's state and the counters but keeps the sweep running (tests use it, so a
	//! later test in the same boot still finds a live sweep).
	static void ClearState()
	{
		s_mStates = null;
		s_aContested = null;
		s_iRaises = 0;
		s_iContestStarts = 0;
	}

	//------------------------------------------------------------------------------------------------
	//! The pole's scoring rules: the contested-site defaults with a fixed 30-minute raise that one
	//! member is enough for (D17, the player manual; #5907: the site minimum of two kept a lone raiser out).
	static LF_SiteRules Rules()
	{
		LF_SiteRules rules = LF_SitesConfig.For(PLACE_KIND).ToHoldRules();
		rules.m_iMinMembersPresent = 1;
		rules.m_iMaxCountedPerOrg = 1;
		rules.m_fCaptureSeconds = RAISE_SECONDS;
		return rules;
	}

	//------------------------------------------------------------------------------------------------
	//! Starts the sweep on the server (idempotent); the pole component calls it.
	static void Start()
	{
		if (s_bScheduled || !Replication.IsServer() || !GetGame() || !GetGame().GetCallqueue())
			return;

		s_bScheduled = true;
		GetGame().GetCallqueue().CallLater(Tick, SWEEP_MS, false);
	}

	//------------------------------------------------------------------------------------------------
	protected static void Stop()
	{
		if (s_bScheduled && GetGame() && GetGame().GetCallqueue())
			GetGame().GetCallqueue().Remove(Tick);

		s_bScheduled = false;
	}

	//------------------------------------------------------------------------------------------------
	protected static void Tick()
	{
		s_bScheduled = false;
		SweepAll(SWEEP_SECONDS);
		Start();
	}

	//------------------------------------------------------------------------------------------------
	//! One pass over every registered pole (server).
	static void SweepAll(float elapsedSeconds)
	{
		array<IEntity> poles = {};
		LF_Places.FindAll(PLACE_KIND, poles);
		foreach (IEntity pole : poles)
		{
			LF_TurfPoleComponent component = LF_TurfPoleComponent.Cast(pole.FindComponent(LF_TurfPoleComponent));
			if (!component)
				continue;

			string poleId = component.GetPoleId();
			DropGoneHolder(poleId);
			array<ref LF_SiteSighting> sightings = {};
			LF_ContestedSites.Gather(pole.GetOrigin(), component.GetRadius(), sightings);
			SweepPole(poleId, sightings, elapsedSeconds);
			component.PublishState(StateOf(poleId));
		}
	}

	//------------------------------------------------------------------------------------------------
	//! A holder whose organisation was disbanded leaves the pole unheld.
	protected static void DropGoneHolder(string poleId)
	{
		LF_SiteHoldState state = StateOf(poleId);
		if (!state || state.m_sHolderOrgId.IsEmpty() || LF_OrganizationManager.Get(state.m_sHolderOrgId))
			return;

		LF_Debug.Info(FEATURE, string.Format("turf pole %1 unheld: holder %2 no longer exists", poleId, state.m_sHolderOrgId));
		state.m_sHolderOrgId = "";
		state.m_fHoldSeconds = 0;
		state.m_fHoldPoints = 0;
	}

	//------------------------------------------------------------------------------------------------
	//! Scores one pole from these sightings (server). The world sweep and tests both come here.
	static LF_ESiteHoldOutcome SweepPole(string poleId, notnull array<ref LF_SiteSighting> sightings, float elapsedSeconds)
	{
		if (!Replication.IsServer() || poleId.IsEmpty())
			return LF_ESiteHoldOutcome.NONE;

		LF_SiteHoldState state = StateFor(poleId);
		array<ref LF_SitePresence> presence = {};
		map<string, int> orgs = new map<string, int>();
		foreach (LF_SiteSighting row : sightings)
		{
			if (!row || row.m_sOrgId.IsEmpty())
				continue;

			presence.Insert(LF_SitePresence.Create(row.m_sOrgId, 1, 0));
			orgs.Set(row.m_sOrgId, orgs.Get(row.m_sOrgId) + 1);
		}

		string holderBefore = state.m_sHolderOrgId;
		LF_ESiteHoldOutcome outcome = LF_SiteHold.Step(state, presence, elapsedSeconds, Rules());
		NoteContest(poleId, holderBefore, outcome, orgs.Count());
		if (outcome == LF_ESiteHoldOutcome.CAPTURED)
		{
			s_iRaises++;
			LF_Debug.Info(FEATURE, string.Format("turf pole raised pole=%1 from=%2 to=%3", poleId, holderBefore, state.m_sHolderOrgId));
			LF_EventBus.Publish(LF_OnTurfPoleRaised.Create(poleId, holderBefore, state.m_sHolderOrgId));
		}

		return outcome;
	}

	//------------------------------------------------------------------------------------------------
	protected static void NoteContest(string poleId, string holderOrgId, LF_ESiteHoldOutcome outcome, int organisations)
	{
		if (!s_aContested)
			s_aContested = {};

		int at = s_aContested.Find(poleId);
		if (outcome != LF_ESiteHoldOutcome.CONTESTED)
		{
			if (at >= 0)
				s_aContested.Remove(at);
			return;
		}

		if (at >= 0)
			return;

		s_aContested.Insert(poleId);
		s_iContestStarts++;
		LF_Debug.Info(FEATURE, string.Format("turf pole contested pole=%1 holder=%2 organisations=%3", poleId, holderOrgId, organisations));
		LF_EventBus.Publish(LF_OnTurfPoleContested.Create(poleId, holderOrgId, organisations));
	}

	//------------------------------------------------------------------------------------------------
	protected static LF_SiteHoldState StateFor(string poleId)
	{
		if (!s_mStates)
			s_mStates = new map<string, ref LF_SiteHoldState>();

		LF_SiteHoldState state = s_mStates.Get(poleId);
		if (!state)
		{
			state = new LF_SiteHoldState();
			s_mStates.Set(poleId, state);
		}

		return state;
	}

	//------------------------------------------------------------------------------------------------
	//! The pole's scoring state, null before its first sweep or load.
	static LF_SiteHoldState StateOf(string poleId)
	{
		if (!s_mStates)
			return null;

		return s_mStates.Get(poleId);
	}

	//------------------------------------------------------------------------------------------------
	//! The organisation that holds the pole; "" when nobody does.
	static string HolderOf(string poleId)
	{
		LF_SiteHoldState state = StateOf(poleId);
		if (!state)
			return "";

		return state.m_sHolderOrgId;
	}

	//------------------------------------------------------------------------------------------------
	//! Raise progress of the pole's current challenger in seconds, 0 when none.
	static float RaiseProgressOf(string poleId)
	{
		LF_SiteHoldState state = StateOf(poleId);
		if (!state)
			return 0;

		return state.m_fCaptureProgress;
	}

	//------------------------------------------------------------------------------------------------
	//! Every held pole: pole ids and their holders, index for index.
	static void Holders(notnull array<string> poleIds, notnull array<string> orgIds, notnull array<int> holdSeconds)
	{
		if (!s_mStates)
			return;

		foreach (string poleId, LF_SiteHoldState state : s_mStates)
		{
			if (!state || state.m_sHolderOrgId.IsEmpty())
				continue;

			poleIds.Insert(poleId);
			orgIds.Insert(state.m_sHolderOrgId);
			holdSeconds.Insert(state.HoldSeconds());
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Replaces every pole's state with these holders (the save load): progress and contests start
	//! at zero, the flip cooldown too. Idempotent.
	static void RestoreHolders(notnull array<string> poleIds, notnull array<string> orgIds, notnull array<int> holdSeconds)
	{
		s_mStates = new map<string, ref LF_SiteHoldState>();
		s_aContested = null;
		for (int i = 0; i < poleIds.Count(); i++)
		{
			LF_SiteHoldState state = StateFor(poleIds[i]);
			state.m_sHolderOrgId = orgIds[i];
			state.m_fHoldSeconds = holdSeconds[i];
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Every raise in progress: pole ids, the raising organisation and its whole seconds, index for
	//! index. The holder's own presence is no raise and is left out.
	static void RaisesInProgress(notnull array<string> poleIds, notnull array<string> raiserOrgIds, notnull array<int> progressSeconds)
	{
		if (!s_mStates)
			return;

		foreach (string poleId, LF_SiteHoldState state : s_mStates)
		{
			if (!state || state.m_sCapturerOrgId.IsEmpty() || state.m_sCapturerOrgId == state.m_sHolderOrgId)
				continue;

			int seconds = Math.Floor(state.m_fCaptureProgress);
			if (seconds <= 0)
				continue;

			poleIds.Insert(poleId);
			raiserOrgIds.Insert(state.m_sCapturerOrgId);
			progressSeconds.Insert(seconds);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Puts a saved raise back on its pole (the save load, after RestoreHolders): the raiser and its
	//! seconds, clamped to RAISE_SECONDS. A raise by the pole's own holder is refused. \return Applied.
	static bool RestoreRaise(string poleId, string raiserOrgId, int progressSeconds)
	{
		if (poleId.IsEmpty() || raiserOrgId.IsEmpty() || progressSeconds <= 0)
			return false;

		LF_SiteHoldState state = StateFor(poleId);
		if (state.m_sHolderOrgId == raiserOrgId)
			return false;

		state.m_sCapturerOrgId = raiserOrgId;
		state.m_fCaptureProgress = LF_Utils.MinInt(progressSeconds, RAISE_SECONDS);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Raises (changes of holder) since the last reset.
	static int Raises()
	{
		return s_iRaises;
	}

	//------------------------------------------------------------------------------------------------
	//! Contest starts since the last reset.
	static int ContestStarts()
	{
		return s_iContestStarts;
	}
}

//------------------------------------------------------------------------------------------------
//! World-end reset of LF_TurfPoles's statics (LF_StaticReset finds it by reflection).
class LF_TurfPoles_StaticResetHook : LF_StaticResetHook
{
	override string Owner()
	{
		return "LF_TurfPoles";
	}

	override void Apply()
	{
		LF_TurfPoles.ResetStatics();
	}
}

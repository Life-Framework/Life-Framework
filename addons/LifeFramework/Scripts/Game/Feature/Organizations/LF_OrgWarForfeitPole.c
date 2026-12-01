//------------------------------------------------------------------------------------------------
//! A lapsed war declaration forfeits a pole (#5679, turf chapter #5645). A gang that lets a declaration
//! lapse unanswered loses one turf pole to the declarer, on top of the lapse cooldown: the declarer
//! picks the NEWEST pole the target holds (the shortest current hold, LF_SiteHoldState.HoldSeconds), so
//! a gang's long-held home square is the last to go. A target holding no pole only gets the cooldown.
//! The subscriber listens to LF_OnOrgWarEnded with reason "lapsed" and a declaration that never became a
//! war; a forfeit (reason "forfeit": an organisation emptied or disbanded) and an answered war move
//! nothing. The pole changes holder as a raise does: hold clock, points and raise progress start at zero,
//! and LF_OnTurfPoleRaised tells the radio and the street tax. Server only; holders are the turf_poles
//! save section, so the move is saved with the next save.
//------------------------------------------------------------------------------------------------
class LF_OrgWarForfeitPole
{
	static const string FEATURE = "OrgWars";

	protected static int s_iForfeits;
	protected static ref LF_OrgWarForfeitPoleListener s_Listener;

	//------------------------------------------------------------------------------------------------
	static void ResetStatics()
	{
		if (s_Listener)
			LF_EventBus.Unsubscribe(LF_OnOrgWarEnded, s_Listener);

		s_Listener = null;
		s_iForfeits = 0;
	}

	//------------------------------------------------------------------------------------------------
	//! Subscribes to the end of a war. Idempotent: a second call finds the subscriber on the bus.
	static void Install()
	{
		if (!s_Listener)
			s_Listener = new LF_OrgWarForfeitPoleListener();

		LF_EventBus.Subscribe(LF_OnOrgWarEnded, s_Listener);
	}

	//------------------------------------------------------------------------------------------------
	//! Poles moved by a lapse since the world started (test seam).
	static int Forfeits()
	{
		return s_iForfeits;
	}

	//------------------------------------------------------------------------------------------------
	//! The pole id the target holds that it raised last (smallest hold seconds; the first found on a
	//! tie), "" when it holds none.
	static string NewestHeldPole(string orgId)
	{
		if (orgId.IsEmpty())
			return "";

		array<string> poleIds = {};
		array<string> holders = {};
		array<int> holdSeconds = {};
		LF_TurfPoles.Holders(poleIds, holders, holdSeconds);
		string newest;
		int newestSeconds;
		for (int i = 0; i < poleIds.Count(); i++)
		{
			if (holders[i] != orgId)
				continue;

			if (newest.IsEmpty() || holdSeconds[i] < newestSeconds)
			{
				newest = poleIds[i];
				newestSeconds = holdSeconds[i];
			}
		}

		return newest;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: a declaration lapsed; the target loses its newest pole to the declarer.
	//! \return The pole id that moved, "" when nothing did.
	static string OnEnded(notnull LF_OnOrgWarEnded ended)
	{
		if (!Replication.IsServer() || ended.m_bWasAtWar || ended.m_sReason != LF_OrgWars.REASON_LAPSED)
			return "";

		return Forfeit(ended.m_sTargetOrgId, ended.m_sDeclarerOrgId);
	}

	//------------------------------------------------------------------------------------------------
	//! Moves the loser's newest held pole to the winner. A winner that no longer exists, an empty
	//! pair or a loser with no pole moves nothing.
	static string Forfeit(string loserOrgId, string winnerOrgId)
	{
		if (loserOrgId.IsEmpty() || winnerOrgId.IsEmpty() || loserOrgId == winnerOrgId)
			return "";

		string poleId = NewestHeldPole(loserOrgId);
		if (poleId.IsEmpty())
		{
			LF_Debug.Info(FEATURE, string.Format("lapse forfeit: %1 holds no pole, only the cooldown applies", loserOrgId));
			return "";
		}

		if (!LF_OrganizationManager.Get(winnerOrgId))
		{
			LF_Debug.Warn(FEATURE, string.Format("lapse forfeit: declarer %1 no longer exists, pole %2 stays with %3", winnerOrgId, poleId, loserOrgId));
			return "";
		}

		LF_SiteHoldState state = LF_TurfPoles.StateOf(poleId);
		if (!state)
			return "";

		state.m_sHolderOrgId = winnerOrgId;
		state.m_sCapturerOrgId = "";
		state.m_fCaptureProgress = 0;
		state.m_fHoldPoints = 0;
		state.m_fHoldSeconds = 0;
		s_iForfeits++;
		LF_Debug.Info(FEATURE, string.Format("lapse forfeit: pole %1 moves from %2 to %3", poleId, loserOrgId, winnerOrgId));
		LF_EventBus.Publish(LF_OnTurfPoleRaised.Create(poleId, loserOrgId, winnerOrgId));
		return poleId;
	}
}

//------------------------------------------------------------------------------------------------
//! Bus subscriber: a lapsed declaration forfeits the target's newest pole.
class LF_OrgWarForfeitPoleListener : LF_EventSubscriber
{
	override bool Handle(notnull LF_Event busEvent)
	{
		LF_OnOrgWarEnded ended = LF_OnOrgWarEnded.Cast(busEvent);
		if (!ended)
			return false;

		LF_OrgWarForfeitPole.OnEnded(ended);
		return true;
	}
}

//------------------------------------------------------------------------------------------------
//! World-end reset of LF_OrgWarForfeitPole's statics (found by reflection; Core/LF_StaticReset.c).
class LF_OrgWarForfeitPole_StaticResetHook : LF_StaticResetHook
{
	override string Owner()
	{
		return "LF_OrgWarForfeitPole";
	}

	override void Apply()
	{
		LF_OrgWarForfeitPole.ResetStatics();
	}
}

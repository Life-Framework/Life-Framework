//------------------------------------------------------------------------------------------------
//! The police side of the break (#5319, BB-7 of #5215). While escapees are out (the escape and
//! extraction phases of LF_PrisonBreakEvent) every officer on duty sees a map mark at each escapee's
//! last position. The server samples the positions; a mark moves at most once per SAMPLE_SECONDS per
//! escapee (no live tracking, no per-frame traffic). The mark is a ROLE police shared mark
//! (LF_MapShares, the same path as the dispatch marks in LF_ServiceCallMapMarks): only on-duty
//! officers get it. It goes when the escapee got away (NoteGotAway), is retaken, or the break leaves
//! the extraction phase.
//!
//! "Take back to cell" (LF_PrisonBreakTrackAction.c): an on-duty officer next to a restrained
//! escapee puts them back in the cell at once through LF_Jail.Recapture (the rest of the sentence
//! plus the escape term, LF_PrisonEscape.TermSeconds). The outcome `retaken` is kept with the
//! officer's uid for the outcome card (BB-8).
//!
//! Which bodies are escapees reaches clients as a short RplProp string of RplIds on the game mode
//! (never EntityIDs), bumped only when the set changes, so the action row can name itself.
//!
//! Server state, session only: a restart ends the break (BB-9 owns resuming), so nothing is saved.
class LF_PrisonBreakTrack
{
	static const string FEATURE = "PrisonBreak";	// lf-fixed: the log tag, same as LF_PrisonBreakEvent.FEATURE
	static const string KEY_PREFIX = "escapee:";	// lf-fixed: the share key prefix, "escapee:<uid>"
	static const int SAMPLE_SECONDS = 30;	// lf-fixed: card BB-7, an escapee's mark moves once per 30 s
	static const int TICK_MS = 5000;	// lf-fixed: timer cadence; the per-escapee throttle is SAMPLE_SECONDS
	static const int MARK_LIFE_SECONDS = 75;	// lf-fixed: a mark the sampler stopped refreshing leaves on its own
	static const float REACH_METRES = 4;	// lf-fixed: "next to" for the take-back, the interaction reach
	static const int ICON = 0;	// lf-fixed: vanilla placed-marker config index (LF_ServiceCallMapMarks.ICON)
	static const int COLOUR = 4;	// lf-fixed: vanilla placed-marker config index, red
	static const string MARK_TEXT = "#LF-PrisonBreak_EscapeeMark";

	static const string OUTCOME_RETAKEN = "retaken";
	static const string OUTCOME_ESCAPED = "escaped";

	static const string REFUSE_NOT_OFFICER = "not-officer";
	static const string REFUSE_NOT_ESCAPEE = "not-escapee";
	static const string REFUSE_NOT_RESTRAINED = "not-restrained";
	static const string REFUSE_TOO_FAR = "too-far";
	static const string REFUSE_NO_SENTENCE = "no-sentence";

	//! Escapee uid to the unix second their mark was last sent.
	protected static ref map<string, int> s_mLastSample;
	//! Escapee uid to their outcome this break (OUTCOME_*), and who caused it.
	protected static ref map<string, string> s_mOutcome;
	protected static ref map<string, string> s_mOutcomeBy;
	//! Tests only: escapee uid to a fixed position (no bodies in a logic test).
	protected static ref map<string, vector> s_mTestPositions;
	protected static bool s_bTimer;

	//------------------------------------------------------------------------------------------------
	//! Server: start the sampling timer (idempotent).
	static void Install()
	{
		if (!Replication.IsServer() || s_bTimer || !GetGame() || !GetGame().GetCallqueue())
			return;

		GetGame().GetCallqueue().CallLater(TickLive, TICK_MS, true);
		s_bTimer = true;
	}

	//------------------------------------------------------------------------------------------------
	//! The timer: one sample at the event clock in the event's phase.
	static void TickLive()
	{
		Sample(LF_PrisonBreakEvent.Now(), LF_PrisonBreakEvent.Phase());
	}

	//------------------------------------------------------------------------------------------------
	//! Escape and extraction: the escapees are out and the police look for them.
	static bool IsHunting(LF_EPrisonBreakPhase phase)
	{
		// An escapee who left the prison zone outside a break (#5655) is hunted in any phase.
		return phase == LF_EPrisonBreakPhase.ESCAPE || phase == LF_EPrisonBreakPhase.EXTRACTION || LF_PrisonZone.HasEscapees();
	}

	//------------------------------------------------------------------------------------------------
	//! Server: one pass of the sampler. In a hunting phase each escapee with no outcome whose mark is
	//! SAMPLE_SECONDS old gets a fresh mark; the rest are left alone. Outside it every mark goes.
	//! \return How many marks were sent this pass.
	static int Sample(int now, LF_EPrisonBreakPhase phase)
	{
		if (!Replication.IsServer())
			return 0;

		if (phase == LF_EPrisonBreakPhase.PREP && s_mOutcome && !s_mOutcome.IsEmpty())
		{
			s_mOutcome.Clear();
			s_mOutcomeBy.Clear();
		}

		array<string> escapees = {};
		if (IsHunting(phase))
			Escapees(escapees);

		DropMarksExcept(escapees);
		PublishBodies(escapees);

		int sent;
		foreach (string uid : escapees)
		{
			int last;
			if (LastSample().Find(uid, last) && now - last < SAMPLE_SECONDS)
				continue;

			vector position;
			if (!PositionOf(uid, position))
			{
				LF_Debug.Info(FEATURE, string.Format("escapee %1 has no body to mark this pass", uid));
				continue;
			}

			LastSample().Set(uid, now);
			LF_MapShareRow row = LF_MapShareRow.Make(KEY_PREFIX + uid, LF_EMapShareAudience.ROLE, LF_MapShares.ROLE_POLICE, Math.Round(position[0]), Math.Round(position[2]), ICON, COLOUR, MARK_TEXT, LF_MapShares.Now() + MARK_LIFE_SECONDS);
			if (LF_MapShares.Put(row))
				sent++;
		}

		return sent;
	}

	//------------------------------------------------------------------------------------------------
	//! Escaped, still serving, and no outcome this break.
	protected static void Escapees(notnull array<string> outUids)
	{
		array<ref LF_PrisonBreakRow> rows = LF_PrisonBreak.ExportAll();
		foreach (LF_PrisonBreakRow row : rows)
		{
			if (row && !row.m_sUid.IsEmpty() && !HasOutcome(row.m_sUid))
				outUids.Insert(row.m_sUid);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Removes the mark of every tracked uid not in `keep`.
	protected static void DropMarksExcept(notnull array<string> keep)
	{
		if (!s_mLastSample)
			return;

		array<string> gone = {};
		foreach (string uid, int last : s_mLastSample)
		{
			if (keep.Find(uid) == -1)
				gone.Insert(uid);
		}

		foreach (string uid : gone)
			DropMark(uid);
	}

	//------------------------------------------------------------------------------------------------
	protected static void DropMark(string uid)
	{
		if (s_mLastSample)
			s_mLastSample.Remove(uid);

		if (LF_MapShares.Remove(KEY_PREFIX + uid))
			LF_Debug.Info(FEATURE, string.Format("escapee mark of %1 removed", uid));
	}

	//------------------------------------------------------------------------------------------------
	protected static bool PositionOf(string uid, out vector position)
	{
		if (s_mTestPositions)
			return s_mTestPositions.Find(uid, position);

		IEntity body = BodyOf(uid);
		if (!body)
			return false;

		position = body.GetOrigin();
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected static IEntity BodyOf(string uid)
	{
		LF_PlayerAccount account;
		return LF_PoliceUtils.FindPlayerEntityByUid(uid, account);
	}

	//------------------------------------------------------------------------------------------------
	//! Writes the escapee bodies' RplIds to the game mode for the clients' action row.
	protected static void PublishBodies(notnull array<string> uids)
	{
		if (!GetGame() || s_mTestPositions)
			return;

		LF_GameModeRoleplay gameMode = LF_GameModeRoleplay.Cast(GetGame().GetGameMode());
		if (!gameMode)
			return;

		string ids = "";
		foreach (string uid : uids)
		{
			IEntity body = BodyOf(uid);
			if (!body)
				continue;

			RplComponent rpl = RplComponent.Cast(body.FindComponent(RplComponent));
			if (!rpl)
				continue;

			ids = ids + "," + rpl.Id().ToString();
		}

		if (!ids.IsEmpty())
			ids = ids + ",";

		gameMode.LF_SetEscapeeBodies(ids);
	}

	//------------------------------------------------------------------------------------------------
	//! Any machine: the body is a tracked escapee (the replicated RplId list).
	static bool IsEscapeeBody(IEntity body)
	{
		if (!body || !GetGame())
			return false;

		LF_GameModeRoleplay gameMode = LF_GameModeRoleplay.Cast(GetGame().GetGameMode());
		if (!gameMode)
			return false;

		string ids = gameMode.LF_GetEscapeeBodies();
		if (ids.IsEmpty())
			return false;

		RplComponent rpl = RplComponent.Cast(body.FindComponent(RplComponent));
		if (!rpl)
			return false;

		return ids.Contains("," + rpl.Id().ToString() + ",");
	}

	//------------------------------------------------------------------------------------------------
	//! Server, from the action: the entity side of TakeBack (who, on duty, restrained, reach).
	//! \return "" when the escapee is back in the cell, else the refusal code.
	static string TakeBackBody(IEntity officer, IEntity prisoner)
	{
		if (!officer || !prisoner)
			return REFUSE_NOT_ESCAPEE;

		string officerUid = LF_Utils.GetPlayerUID(officer);
		string prisonerUid = LF_Utils.GetPlayerUID(prisoner);
		bool onDuty = LF_AccountStateBits.IsOnDutyPolice(LF_AccountReplication.GetState(officer));
		if (vector.Distance(officer.GetOrigin(), prisoner.GetOrigin()) > REACH_METRES)
		{
			LF_Debug.Info(FEATURE, string.Format("take back of %1 by %2 refused: %3", prisonerUid, officerUid, REFUSE_TOO_FAR));
			return REFUSE_TOO_FAR;
		}

		return TakeBack(officerUid, onDuty, prisonerUid, LF_Restraint.IsRestrained(prisoner), prisoner, officer);
	}

	//------------------------------------------------------------------------------------------------
	//! Server: an on-duty officer takes a restrained escapee back to the cell (LF_Jail.Recapture adds
	//! the escape term). Records `retaken` by the officer and removes the mark. The cuffs come off in the
	//! cell and go back to the officer's inventory (0.4.0: they were lost, and the escapee stayed cuffed).
	//! \return "" on success, else the refusal code (logged).
	static string TakeBack(string officerUid, bool officerOnDuty, string prisonerUid, bool restrained, IEntity body = null, IEntity officer = null)
	{
		string refusal;
		if (!officerOnDuty || officerUid.IsEmpty())
			refusal = REFUSE_NOT_OFFICER;
		else if (!LF_PrisonBreak.IsEscaped(prisonerUid))
			refusal = REFUSE_NOT_ESCAPEE;
		else if (!restrained)
			refusal = REFUSE_NOT_RESTRAINED;
		else if (!LF_Jail.Recapture(prisonerUid, LF_PrisonEscape.TermSeconds(), body))
			refusal = REFUSE_NO_SENTENCE;

		if (!refusal.IsEmpty())
		{
			LF_Debug.Info(FEATURE, string.Format("take back of %1 by %2 refused: %3", prisonerUid, officerUid, refusal));
			return refusal;
		}

		LF_Restraint.OnJailed(prisonerUid, officerUid, body, officer);
		RecordOutcome(prisonerUid, OUTCOME_RETAKEN, officerUid);
		DropMark(prisonerUid);
		RefreshBodies();
		LF_Debug.Warn(FEATURE, string.Format("%1 taken back to the cell by %2", prisonerUid, officerUid));
		return "";
	}

	//------------------------------------------------------------------------------------------------
	//! Server, from the extraction (BB-6): the escapee got away. Their mark goes and is not sent again.
	static void NoteGotAway(string prisonerUid, string byUid = "")
	{
		if (prisonerUid.IsEmpty())
			return;

		RecordOutcome(prisonerUid, OUTCOME_ESCAPED, byUid);
		DropMark(prisonerUid);
		RefreshBodies();
	}

	//------------------------------------------------------------------------------------------------
	//! Republishes the escapee bodies at once (after an outcome), so the row changes before the next tick.
	protected static void RefreshBodies()
	{
		array<string> escapees = {};
		if (IsHunting(LF_PrisonBreakEvent.Phase()))
			Escapees(escapees);

		PublishBodies(escapees);
	}

	//------------------------------------------------------------------------------------------------
	protected static void RecordOutcome(string uid, string outcome, string byUid)
	{
		if (!s_mOutcome)
		{
			s_mOutcome = new map<string, string>();
			s_mOutcomeBy = new map<string, string>();
		}

		s_mOutcome.Set(uid, outcome);
		s_mOutcomeBy.Set(uid, byUid);
		LF_Debug.Info(FEATURE, string.Format("outcome of %1: %2 by %3", uid, outcome, byUid));
	}

	//------------------------------------------------------------------------------------------------
	static bool HasOutcome(string uid)
	{
		return s_mOutcome && s_mOutcome.Contains(uid);
	}

	//------------------------------------------------------------------------------------------------
	//! The escapee's outcome this break (OUTCOME_*), "" when none yet.
	static string Outcome(string uid)
	{
		string outcome;
		if (s_mOutcome)
			s_mOutcome.Find(uid, outcome);

		return outcome;
	}

	//------------------------------------------------------------------------------------------------
	//! Who caused the outcome (the retaking officer), "" when none.
	static string OutcomeBy(string uid)
	{
		string by;
		if (s_mOutcomeBy)
			s_mOutcomeBy.Find(uid, by);

		return by;
	}

	//------------------------------------------------------------------------------------------------
	//! Tests only: fixed positions instead of bodies; null goes back to the bodies.
	static void SetPositionsForTests(map<string, vector> positions)
	{
		if (!positions)
		{
			s_mTestPositions = null;
			return;
		}

		s_mTestPositions = new map<string, vector>();
		s_mTestPositions.Copy(positions);
	}

	//------------------------------------------------------------------------------------------------
	protected static map<string, int> LastSample()
	{
		if (!s_mLastSample)
			s_mLastSample = new map<string, int>();

		return s_mLastSample;
	}

	//------------------------------------------------------------------------------------------------
	static void ResetStatics()
	{
		if (s_mLastSample)
		{
			foreach (string uid, int last : s_mLastSample)
				LF_MapShares.Remove(KEY_PREFIX + uid);
		}

		s_mLastSample = null;
		s_mOutcome = null;
		s_mOutcomeBy = null;
		s_mTestPositions = null;
		if (s_bTimer && GetGame() && GetGame().GetCallqueue())
			GetGame().GetCallqueue().Remove(TickLive);

		s_bTimer = false;
	}
}

//------------------------------------------------------------------------------------------------
//! World-end reset of LF_PrisonBreakTrack's statics (LF_StaticReset finds it by reflection).
class LF_PrisonBreakTrack_StaticResetHook : LF_StaticResetHook
{
	override string Owner()
	{
		return "LF_PrisonBreakTrack";
	}

	override void Apply()
	{
		LF_PrisonBreakTrack.ResetStatics();
	}
}

//------------------------------------------------------------------------------------------------
//! The escapee bodies for every client (the "Take back to cell" row), and the server timer.
modded class LF_GameModeRoleplay
{
	//! ",<rplId>,<rplId>," of the tracked escapees' bodies, "" when none. Bumped on a change only.
	[RplProp()]
	protected string m_sLF_EscapeeBodies;

	//------------------------------------------------------------------------------------------------
	protected override void OnGameStart()
	{
		super.OnGameStart();
		LF_PrisonBreakTrack.Install();
	}

	//------------------------------------------------------------------------------------------------
	//! Server: bumps only when the list changes.
	void LF_SetEscapeeBodies(string ids)
	{
		if (!Replication.IsServer() || ids == m_sLF_EscapeeBodies)
			return;

		m_sLF_EscapeeBodies = ids;
		Replication.BumpMe();
	}

	//------------------------------------------------------------------------------------------------
	string LF_GetEscapeeBodies()
	{
		return m_sLF_EscapeeBodies;
	}
}

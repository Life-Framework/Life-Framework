//------------------------------------------------------------------------------------------------
//! The phases of one prison break. NONE is "no break runs". The values are replicated: append only.
enum LF_EPrisonBreakPhase
{
	NONE,
	PREP,
	ESCAPE,
	EXTRACTION,
	OUTCOME
}

//------------------------------------------------------------------------------------------------
//! The prison break as one server event (#5308, BB-1 of #5215) at the station jail: prep, escape,
//! extraction, outcome. One runs at a time island wide, under the big-job lock (job key
//! `prison-break`), so it never overlaps a bank or pharmacy job.
//!
//! BeginPrep checks the D3 rules (LF_PrisonBreakRules) and takes the lock; the clock (Tick, driven
//! by a call-queue timer per phase) walks the phases; Finish releases the lock and starts the island
//! cooldown. The escape phase is the door window: LF_PrisonBreak (the breach at the jail door) opens
//! it, and leaving the escape phase locks the door again. Every phase change raises
//! LF_OnPrisonBreakPhase on the bus and writes the phase and its end time to the game mode's RplProp
//! pair (JIP gets them in the snapshot).
//!
//! Server only. The running break and the bars are the "prisonbreak_event" save section
//! (LF_PrisonBreakSave.c).
class LF_PrisonBreakEvent
{
	static const string FEATURE = "PrisonBreak";	// lf-fixed: the log tag, same as LF_PrisonBreakRules.FEATURE
	static const string JOB_KEY = "prison-break";	// lf-fixed: the big-job lock key, stable across boots
	static const int STALE_GRACE_SECONDS = 60;	// lf-fixed: a phase this far past its end lost its timer

	// Refusal codes beyond LF_PrisonBreakRules'.
	static const string REFUSE_RUNNING = "running";
	static const string REFUSE_BIG_JOB_BUSY = "big-job-busy";
	static const string REFUSE_BAD_INPUT = "bad-input";
	static const string REFUSE_NOT_SERVER = "not-server";

	protected static LF_EPrisonBreakPhase s_ePhase;
	protected static int s_iPhaseEndsAt;
	protected static string s_sStarterUid;
	//! Members of the starter's organisation who counted at BeginPrep.
	protected static ref array<string> s_aPrisoners;
	//! Everyone who walked out of the door in this break's window, crew or not (the stale settle).
	protected static ref array<string> s_aWalkedOut;
	//! Character key to the unix second their bar ends.
	protected static ref map<string, int> s_mBars;
	//! Tests only: a fixed unix clock; negative uses System.GetUnixTime.
	protected static int s_iClockOverride = -1;
	//! Tests only: the ranks of the officers on duty; null counts the connected players.
	protected static ref array<int> s_aTestRanks;

	//------------------------------------------------------------------------------------------------
	//! Unix seconds now, or the test clock.
	static int Now()
	{
		if (s_iClockOverride >= 0)
			return s_iClockOverride;

		return System.GetUnixTime();
	}

	//------------------------------------------------------------------------------------------------
	//! Tests only: fix the clock; a negative value goes back to the real clock.
	static void SetClockForTests(int unixSeconds)
	{
		s_iClockOverride = unixSeconds;
	}

	//------------------------------------------------------------------------------------------------
	//! Tests only: the ranks of the officers on duty; null goes back to the connected players.
	static void SetOfficersForTests(array<int> ranks)
	{
		if (!ranks)
		{
			s_aTestRanks = null;
			return;
		}

		s_aTestRanks = new array<int>();
		s_aTestRanks.Copy(ranks);
	}

	//------------------------------------------------------------------------------------------------
	//! The police ranks of the connected on-duty officers (or the test list).
	protected static void RanksOnDuty(notnull array<int> ranks)
	{
		if (s_aTestRanks)
		{
			ranks.Copy(s_aTestRanks);
			return;
		}

		if (!GetGame())
			return;

		PlayerManager players = GetGame().GetPlayerManager();
		LF_PlayerAccountManager accounts = LF_PlayerAccountManager.GetInstance();
		if (!players || !accounts)
			return;

		array<int> playerIds = {};
		players.GetPlayers(playerIds);
		foreach (int playerId : playerIds)
		{
			LF_PlayerAccount account = accounts.GetAccount(LF_Utils.GetAccountUID(playerId));
			if (account && LF_AccountStateBits.IsOnDutyPolice(LF_AccountStateBits.FromAccount(account)))
				ranks.Insert(account.GetPoliceRank());
		}
	}

	//------------------------------------------------------------------------------------------------
	//! The police weight on duty now (a Sergeant or above counts double).
	static int PoliceWeightNow(LF_PrisonBreakConfig config)
	{
		array<int> ranks = {};
		RanksOnDuty(ranks);
		int doubleFrom = -1;
		if (config)
			doubleFrom = config.DoubleRankIndex();

		return LF_PrisonBreakRules.PoliceWeight(ranks, doubleFrom);
	}

	//------------------------------------------------------------------------------------------------
	//! The key the break works in for a body: the jail's record key (LF_Utils.GetPlayerUID), which
	//! LF_Jail keys sentences by. Not LF_Hideout.CharacterIdOf: an account's first character has a
	//! record key (the account uid) that differs from its character id (#5512).
	static string KeyOf(IEntity body)
	{
		return LF_Utils.GetPlayerUID(body);
	}

	//------------------------------------------------------------------------------------------------
	//! The organisation of a jail key. Organisations list members by character id; the key is
	//! translated first, then tried as it is (a test, or a key that is its own character id).
	static LF_Organization OrgOf(string jailKey)
	{
		if (jailKey.IsEmpty())
			return null;

		LF_Organization org = LF_OrganizationManager.GetByCharacter(LF_PlayerAccountManager.CharacterIdOfKey(jailKey));
		if (!org)
			org = LF_OrganizationManager.GetByCharacter(jailKey);

		return org;
	}

	//------------------------------------------------------------------------------------------------
	//! The jail keys of `org`'s members (each character id translated to its record key).
	static void MemberKeys(notnull LF_Organization org, notnull array<string> outKeys)
	{
		outKeys.Clear();
		array<string> ids = {};
		org.GetMemberIds(ids);
		foreach (string id : ids)
		{
			outKeys.Insert(LF_PlayerAccountManager.RecordKeyOfCharacterId(id));
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Members of the organisation of `uid` (not `uid`) who count as inside at `now`. Every key is a
	//! jail key (KeyOf).
	//! \param[out] isMember Whether `uid` belongs to an organisation.
	static int MembersInside(LF_PrisonBreakConfig config, string uid, int now, out bool isMember, array<string> outUids = null)
	{
		isMember = false;
		LF_Organization org = OrgOf(uid);
		if (!org)
			return 0;

		isMember = true;
		array<string> ids = {};
		MemberKeys(org, ids);
		int inside = 0;
		foreach (string id : ids)
		{
			if (id == uid || !LF_Jail.IsServing(id))
				continue;

			if (!LF_PrisonBreakRules.MemberCounts(config, LF_Jail.GetRemaining(id), IsBarred(id, now)))
				continue;

			inside++;
			if (outUids)
				outUids.Insert(id);
		}

		return inside;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: asks to start a break for `starterUid`. On success the lock is held and the prep phase
	//! runs. Every refusal is logged as [LFDebug:PrisonBreak].
	//! \return "" when the break started, else the refusal code.
	static string BeginPrep(string starterUid)
	{
		string refusal = Refusal(starterUid);
		if (!refusal.IsEmpty())
		{
			LF_Debug.Info(FEATURE, string.Format("break for %1 refused: %2", starterUid, refusal));
			return refusal;
		}

		int now = Now();
		LF_PrisonBreakConfig config = LF_PrisonBreakConfig.Get();
		array<string> inside = {};
		bool isMember;
		MembersInside(config, starterUid, now, isMember, inside);
		s_sStarterUid = starterUid;
		s_aPrisoners = inside;
		s_aWalkedOut = null;
		LF_Debug.Info(FEATURE, string.Format("break started by %1: %2 member(s) inside, police weight %3", starterUid, inside.Count(), PoliceWeightNow(config)));
		Advance(LF_EPrisonBreakPhase.PREP);
		return "";
	}

	//------------------------------------------------------------------------------------------------
	//! The checks of BeginPrep; takes the lock as the last step when all pass.
	protected static string Refusal(string starterUid)
	{
		if (!Replication.IsServer())
			return REFUSE_NOT_SERVER;

		if (starterUid.IsEmpty())
			return REFUSE_BAD_INPUT;

		int now = Now();
		// A phase long past its end lost its timer: finish it rather than block breaks for good.
		if (s_ePhase != LF_EPrisonBreakPhase.NONE && now >= s_iPhaseEndsAt + STALE_GRACE_SECONDS)
		{
			LF_Debug.Warn(FEATURE, string.Format("break by %1 in phase %2 is %3 s past its end; finishing it", s_sStarterUid, s_ePhase, now - s_iPhaseEndsAt));
			Finish("stale");
		}

		if (s_ePhase != LF_EPrisonBreakPhase.NONE)
			return REFUSE_RUNNING;

		LF_PrisonBreakConfig config = LF_PrisonBreakConfig.Get();
		bool isMember;
		int inside = MembersInside(config, starterUid, now, isMember);
		bool starterFree = !LF_Jail.IsServing(starterUid);
		string refusal = LF_PrisonBreakRules.Refuse(config, starterFree, isMember, inside, PoliceWeightNow(config), now);
		if (!refusal.IsEmpty())
			return refusal;

		// The island cooldown is ours (from the finish); the lock only keeps big jobs apart.
		LF_EBigJobLock lock = LF_BigJobLock.TryBegin(JOB_KEY, starterUid, 0, LF_BigJobLock.Now());
		if (lock == LF_EBigJobLock.BUSY)
			return REFUSE_BIG_JOB_BUSY;

		if (lock != LF_EBigJobLock.OK)
			return REFUSE_BAD_INPUT;

		return "";
	}

	//------------------------------------------------------------------------------------------------
	static LF_EPrisonBreakPhase Phase()
	{
		return s_ePhase;
	}

	//------------------------------------------------------------------------------------------------
	//! Unix second the current phase ends, 0 when no break runs.
	static int PhaseEndsAt()
	{
		return s_iPhaseEndsAt;
	}

	//------------------------------------------------------------------------------------------------
	//! The organisation member keys that counted as inside when the break began.
	static array<string> Prisoners()
	{
		array<string> uids = {};
		if (s_aPrisoners)
			uids.Copy(s_aPrisoners);

		return uids;
	}

	//------------------------------------------------------------------------------------------------
	//! Server, from LF_PrisonBreak.OnWalkedOut: `uid` walked out in this break's window.
	static void NoteWalkedOut(string uid)
	{
		if (s_ePhase == LF_EPrisonBreakPhase.NONE || uid.IsEmpty())
			return;

		if (!s_aWalkedOut)
			s_aWalkedOut = new array<string>();

		if (!s_aWalkedOut.Contains(uid))
			s_aWalkedOut.Insert(uid);
	}

	//------------------------------------------------------------------------------------------------
	//! Everyone who walked out in this break's window: the crew's members and anyone else.
	static array<string> WalkedOut()
	{
		array<string> uids = {};
		if (s_aWalkedOut)
			uids.Copy(s_aWalkedOut);

		return uids;
	}

	//------------------------------------------------------------------------------------------------
	static string StarterUid()
	{
		return s_sStarterUid;
	}

	//------------------------------------------------------------------------------------------------
	//! Seconds a phase lasts under `config`.
	static int PhaseSeconds(LF_PrisonBreakConfig config, LF_EPrisonBreakPhase phase)
	{
		if (!config)
			return 0;

		if (phase == LF_EPrisonBreakPhase.PREP)
			return config.PrepSeconds();

		if (phase == LF_EPrisonBreakPhase.ESCAPE)
			return config.WindowSeconds();

		if (phase == LF_EPrisonBreakPhase.EXTRACTION)
			return config.ExtractionSeconds();

		if (phase == LF_EPrisonBreakPhase.OUTCOME)
			return config.OutcomeSeconds();

		return 0;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: moves the running break forward to `phase` (never back; NONE is Finish's).
	//! \return False when no break runs or `phase` is not ahead of the current one.
	static bool Advance(LF_EPrisonBreakPhase phase)
	{
		if (phase == LF_EPrisonBreakPhase.NONE || phase <= s_ePhase)
		{
			LF_Debug.Warn(FEATURE, string.Format("advance to phase %1 ignored: the break is in phase %2", phase, s_ePhase));
			return false;
		}

		if (s_ePhase == LF_EPrisonBreakPhase.NONE && phase != LF_EPrisonBreakPhase.PREP)
		{
			LF_Debug.Warn(FEATURE, string.Format("advance to phase %1 ignored: no break runs", phase));
			return false;
		}

		int now = Now();
		LF_PrisonBreakConfig config = LF_PrisonBreakConfig.Get();
		LF_EPrisonBreakPhase old = s_ePhase;

		// Leaving the escape phase locks the door again; whoever is out is escaped.
		if (old == LF_EPrisonBreakPhase.ESCAPE)
		{
			LF_PrisonBreak.Close();
			LF_PrisonBreakRules.CloseWindow();
		}

		s_ePhase = phase;
		s_iPhaseEndsAt = now + PhaseSeconds(config, phase);
		if (phase == LF_EPrisonBreakPhase.ESCAPE && config)
			LF_PrisonBreakRules.OpenWindow(config, now);

		Announce(old, "");
		// A listener may end the break inside the change (no getaway point): then nothing moved on.
		if (s_ePhase != phase)
			return false;

		ScheduleTick(PhaseSeconds(config, phase));
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! The clock: a phase whose time is up moves to the next one; the end of the outcome finishes.
	//! \return The phase after the call.
	static LF_EPrisonBreakPhase Tick(int now)
	{
		if (s_ePhase == LF_EPrisonBreakPhase.NONE || now < s_iPhaseEndsAt)
			return s_ePhase;

		if (s_ePhase == LF_EPrisonBreakPhase.OUTCOME)
		{
			Finish("over");
			return s_ePhase;
		}

		int next = s_ePhase + 1;
		Advance(next);
		return s_ePhase;
	}

	//------------------------------------------------------------------------------------------------
	//! The call-queue end of a phase.
	static void TickLive()
	{
		Tick(Now());
	}

	//------------------------------------------------------------------------------------------------
	protected static void ScheduleTick(int seconds)
	{
		if (!GetGame() || !GetGame().GetCallqueue())
			return;

		GetGame().GetCallqueue().Remove(TickLive);
		if (seconds > 0)
			GetGame().GetCallqueue().CallLater(TickLive, seconds * 1000, false);
	}

	//------------------------------------------------------------------------------------------------
	//! Server: the break ended (its outcome is over, its timer was lost, no getaway point, a test).
	//! An ending that skipped the outcome phase settles the outcomes here (bars, recapture pay, the
	//! summary notice), once per break. Releases the lock, locks the door and starts the island cooldown.
	//! \return False when no break runs.
	static bool Finish(string reason)
	{
		if (s_ePhase == LF_EPrisonBreakPhase.NONE)
			return false;

		int now = Now();
		LF_EPrisonBreakPhase old = s_ePhase;
		if (!LF_PrisonBreakOutcome.IsSettled())
		{
			LF_Debug.Info(FEATURE, string.Format("break by %1 ends (%2) in phase %3 before its outcome: settling now", s_sStarterUid, reason, old));
			LF_PrisonBreakOutcome.Settle(now, Prisoners());
		}

		LF_PrisonBreak.Close();
		LF_BigJobLock.Finish(JOB_KEY, LF_BigJobLock.Now());
		LF_PrisonBreakRules.NoteFinished(now);
		s_ePhase = LF_EPrisonBreakPhase.NONE;
		s_iPhaseEndsAt = 0;
		LF_Debug.Info(FEATURE, string.Format("break by %1 finished (%2); the island cooldown starts", s_sStarterUid, reason));
		Announce(old, reason);
		s_sStarterUid = "";
		s_aPrisoners = null;
		s_aWalkedOut = null;
		ScheduleTick(0);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Raises the phase event and writes the replicated pair.
	protected static void Announce(LF_EPrisonBreakPhase old, string reason)
	{
		LF_PrisonBreakCompound.OnPhase(s_ePhase);	// the site first: the extraction pick reads it (#5677)
		LF_Debug.Info(FEATURE, string.Format("phase %1 -> %2, ends at %3", old, s_ePhase, s_iPhaseEndsAt));
		LF_EventBus.Publish(LF_OnPrisonBreakPhase.Create(old, s_ePhase, s_iPhaseEndsAt, s_sStarterUid, reason));
		if (!GetGame())
			return;

		LF_GameModeRoleplay gameMode = LF_GameModeRoleplay.Cast(GetGame().GetGameMode());
		if (gameMode)
			gameMode.LF_SetPrisonBreakPhase(s_ePhase, s_iPhaseEndsAt);
	}

	//------------------------------------------------------------------------------------------------
	//! Session state: `uid` does not count as inside for a break until `untilUnix` (BB-9 saves it).
	static void Bar(string uid, int untilUnix)
	{
		if (uid.IsEmpty())
			return;

		if (!s_mBars)
			s_mBars = new map<string, int>();

		s_mBars.Set(uid, untilUnix);
		LF_Debug.Info(FEATURE, string.Format("%1 barred from breaks until %2", uid, untilUnix));
	}

	//------------------------------------------------------------------------------------------------
	static bool IsBarred(string uid, int now)
	{
		int until;
		if (!s_mBars || !s_mBars.Find(uid, until))
			return false;

		return now < until;
	}

	//------------------------------------------------------------------------------------------------
	//! Clears the event. A break still holding the big-job lock gives it back, so a reset (a test, the
	//! world end) never leaves the island locked.
	static void ResetStatics()
	{
		if (s_ePhase != LF_EPrisonBreakPhase.NONE && LF_BigJobLock.RunningJob(LF_BigJobLock.Now()) == JOB_KEY)
			LF_BigJobLock.Finish(JOB_KEY, LF_BigJobLock.Now());

		s_ePhase = LF_EPrisonBreakPhase.NONE;
		s_iPhaseEndsAt = 0;
		s_sStarterUid = "";
		s_aPrisoners = null;
		s_aWalkedOut = null;
		s_mBars = null;
		s_iClockOverride = -1;
		s_aTestRanks = null;
		if (GetGame() && GetGame().GetCallqueue())
			GetGame().GetCallqueue().Remove(TickLive);
	}
}

//------------------------------------------------------------------------------------------------
//! World-end reset of LF_PrisonBreakEvent's statics (LF_StaticReset finds it by reflection).
class LF_PrisonBreakEvent_StaticResetHook : LF_StaticResetHook
{
	override string Owner()
	{
		return "LF_PrisonBreakEvent";
	}

	override void Apply()
	{
		LF_PrisonBreakEvent.ResetStatics();
	}
}

//------------------------------------------------------------------------------------------------
//! The break's phase and its end time for every client (the HUD line, BB-10), on the always
//! replicated game mode: JIP gets the pair in the snapshot. Bumped on a phase change only.
modded class LF_GameModeRoleplay
{
	[RplProp()]
	protected int m_iLF_PrisonBreakPhase;

	//! Unix second the phase ends (server clock), 0 when no break runs.
	[RplProp()]
	protected int m_iLF_PrisonBreakEndsAt;

	//! The same end on the replicated server clock (LF_ProcessRunFxComponent.ServerNow), 0 when no break
	//! runs. The HUD line counts against this, so a client whose own clock is off, or a late joiner, reads
	//! the true time left. Written with the pair in the one bump: nothing goes over the network per second.
	[RplProp()]
	protected int m_iLF_PrisonBreakEndsAtServerClock;

	//------------------------------------------------------------------------------------------------
	//! Server: bumps only when the pair changes.
	void LF_SetPrisonBreakPhase(int phase, int endsAt)
	{
		if (!Replication.IsServer())
			return;

		if (phase == m_iLF_PrisonBreakPhase && endsAt == m_iLF_PrisonBreakEndsAt)
			return;

		m_iLF_PrisonBreakPhase = phase;
		m_iLF_PrisonBreakEndsAt = endsAt;
		m_iLF_PrisonBreakEndsAtServerClock = LF_EventTimerLine.ServerClockEnd(endsAt, LF_PrisonBreakEvent.Now(), LF_ProcessRunFxComponent.ServerNow());
		Replication.BumpMe();
	}

	//------------------------------------------------------------------------------------------------
	//! The phase end in server-clock seconds, on any machine (0 when no break runs).
	int LF_GetPrisonBreakEndsAtServerClock()
	{
		return m_iLF_PrisonBreakEndsAtServerClock;
	}

	//------------------------------------------------------------------------------------------------
	//! LF_EPrisonBreakPhase, on any machine.
	int LF_GetPrisonBreakPhase()
	{
		return m_iLF_PrisonBreakPhase;
	}

	//------------------------------------------------------------------------------------------------
	int LF_GetPrisonBreakEndsAt()
	{
		return m_iLF_PrisonBreakEndsAt;
	}
}

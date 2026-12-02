//------------------------------------------------------------------------------------------------
//! The reserve depot's alarm (RV-10, #5706, D14). Server only.
//!
//! When the outer door goes (LF_ReserveVault.OnOpened) or a guard lies stunned past the alarm delay
//! (LF_ReserveAlarmGuards), the alarm is raised once for the run: ONE police service call goes
//! through LF_Dispatch.Report, which radios every officer on duty and nobody else, and the event
//! timer starts (the HUD line under the jail clock, "Reserve alarm: 9:30"). The crew and the
//! officers on duty see the line; bystanders do not (LF_EventTimerLine.ShouldShow).
//!
//! The call names the depot, never a transport route (#5758). The timer's end is replicated as a
//! pair on the game mode in server-clock seconds, like the prison break's (#5434, #5437): a client
//! whose own clock is off, or a late joiner, reads the true time left. The alarm ends with the run.
class LF_ReserveAlarm
{
	static const string FEATURE = "Reserve";
	//! Seconds the alarm line runs; RV-11 moves the number into the pack config.
	//! The event timer's length in seconds (pack config LF_ReserveJobConfig.m_iAlarmWindowSeconds, D14: 600).
	static int WindowSeconds()
	{
		return LF_ReserveJobSettings.Get().m_iAlarmWindowSeconds;
	}
	//! The call officers read on the radio and the board (a string-table key).
	static const string CALL_KEY = "#LF-Reserve_AlarmCall";
	//! What raised the alarm (logs and tests).
	static const string SOURCE_DOOR = "door";
	static const string SOURCE_GUARD = "guard";

	// Refusal codes: machine-readable, not player text.
	static const string REFUSE_NOT_SERVER = "not_server";
	static const string REFUSE_NO_RUN = "no_run";
	static const string REFUSE_RAISED = "raised";

	protected static bool s_bRaised;
	protected static int s_iEndsAt;
	protected static int s_iEndsAtServerClock;
	protected static int s_iOfficersCalled;
	protected static string s_sSource;
	//! A raised alarm whose call waits on a cut substation (RV-8): the site and the second it goes out.
	protected static bool s_bPending;
	protected static vector s_vPendingSite;
	protected static int s_iDeliverAt;
	//! Tests only: the player uids the roster is read from instead of the connected players.
	protected static ref array<string> s_aTestRoster;

	//------------------------------------------------------------------------------------------------
	static void ResetStatics()
	{
		s_bRaised = false;
		s_iEndsAt = 0;
		s_iEndsAtServerClock = 0;
		s_iOfficersCalled = 0;
		s_sSource = string.Empty;
		s_bPending = false;
		s_vPendingSite = vector.Zero;
		s_iDeliverAt = 0;
		s_aTestRoster = null;
	}

	//------------------------------------------------------------------------------------------------
	//! Tests only: the uids that count as connected players (null: the real roster).
	static void SetRosterForTests(array<string> uids)
	{
		if (!uids)
		{
			s_aTestRoster = null;
			return;
		}

		s_aTestRoster = {};
		s_aTestRoster.Copy(uids);
	}

	//------------------------------------------------------------------------------------------------
	//! The uids of the connected players.
	protected static void Roster(notnull array<string> uids)
	{
		if (s_aTestRoster)
		{
			uids.Copy(s_aTestRoster);
			return;
		}

		if (!GetGame() || !GetGame().GetPlayerManager())
			return;

		array<int> playerIds = {};
		GetGame().GetPlayerManager().GetPlayers(playerIds);
		foreach (int playerId : playerIds)
		{
			uids.Insert(LF_Utils.GetPlayerUID(playerId));
		}
	}

	//------------------------------------------------------------------------------------------------
	//! The uids among \p uids whose account is an officer on duty, counted on the server from the
	//! accounts (never from a client). An off-duty officer, a medic and a civilian are not in it.
	static void OfficersOnDuty(notnull array<string> uids, notnull array<string> officers)
	{
		LF_PlayerAccountManager accounts = LF_PlayerAccountManager.GetInstance();
		if (!accounts)
			return;

		foreach (string uid : uids)
		{
			if (LF_PoliceUtils.IsOnDutyOfficer(accounts.GetAccount(uid)))
				officers.Insert(uid);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Why the alarm may not be raised now, as a REFUSE_* code; "" when it may.
	static string Refuse(int now)
	{
		if (!LF_ReserveJob.IsAuthority())
			return REFUSE_NOT_SERVER;

		if (LF_ReserveJob.Phase(now) == LF_EReservePhase.NONE)
			return REFUSE_NO_RUN;

		if (s_bRaised)
			return REFUSE_RAISED;

		return string.Empty;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: raises the alarm for the run under way. One service call goes to the officers on duty
	//! (LF_Dispatch.Report radios each of them once, nobody off duty) and the event timer starts. A
	//! second trigger in the same run changes nothing.
	//! \param source SOURCE_DOOR or SOURCE_GUARD.
	//! \param site Where the alarm sounds (the outer door).
	//! \return True when the alarm was raised now.
	static bool Raise(string source, vector site, int now)
	{
		string refusal = Refuse(now);
		if (!refusal.IsEmpty())
		{
			LF_Debug.Info(FEATURE, string.Format("reserve alarm (%1) not raised: %2", source, refusal));
			return false;
		}

		s_bRaised = true;
		s_sSource = source;

		// A cut substation holds the call back (RV-8): the alarm is raised, the officers hear later.
		int delay = LF_ReserveSubstation.AlarmDelay();
		if (delay > 0)
		{
			s_bPending = true;
			s_vPendingSite = site;
			s_iDeliverAt = now + delay;
			if (GetGame() && GetGame().GetCallqueue())
				GetGame().GetCallqueue().CallLater(DeliverDue, delay * 1000, false);

			LF_Debug.Info(FEATURE, string.Format("reserve alarm raised by %1: the substation is cut, the call waits %2 s", source, delay));
			return true;
		}

		Deliver(site, now);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: a delayed call is due. \return True when it went out now.
	static bool DeliverDue()
	{
		if (!s_bPending)
			return false;

		int now = LF_BigJobLock.Now();
		if (now < s_iDeliverAt)
			return false;

		s_bPending = false;
		if (LF_ReserveJob.Phase(now) == LF_EReservePhase.NONE)
			return false;

		Deliver(s_vPendingSite, now);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: the call goes to the officers on duty and the timer starts.
	protected static void Deliver(vector site, int now)
	{
		string source = s_sSource;
		s_iEndsAt = now + WindowSeconds();
		s_iEndsAtServerClock = LF_EventTimerLine.ServerClockEnd(s_iEndsAt, now, LF_ProcessRunFxComponent.ServerNow());

		array<string> uids = {};
		Roster(uids);
		array<string> officers = {};
		OfficersOnDuty(uids, officers);
		s_iOfficersCalled = officers.Count();

		string holder = LF_ReserveJob.Holder();
		LF_DispatchRecord record = LF_Dispatch.Report(holder, null, LF_WantedReports.OFFENCE_BREAK_IN, site, officers.Count(), false, "", false, CALL_KEY);
		if (!record)
			LF_Debug.Error(FEATURE, string.Format("reserve alarm (%1): the dispatch call was not logged", source));

		PublishTimer();
		LF_Debug.Info(FEATURE, string.Format("reserve alarm raised by %1: %2 officers on duty called, timer runs %3 s", source, s_iOfficersCalled, WindowSeconds()));
	}

	//------------------------------------------------------------------------------------------------
	//! Server, from LF_ReserveJob when the run ends: the alarm and its timer end with it.
	static void OnRunEnded()
	{
		// The substation cut and any delayed call end with the run (RV-8).
		LF_ReserveSubstation.OnRunEnded();
		s_bPending = false;
		s_iDeliverAt = 0;
		if (!s_bRaised && s_iEndsAt == 0)
			return;

		s_bRaised = false;
		s_iEndsAt = 0;
		s_iEndsAtServerClock = 0;
		s_iOfficersCalled = 0;
		s_sSource = string.Empty;
		PublishTimer();
		LF_Debug.Info(FEATURE, "reserve alarm ended with the run");
	}

	//------------------------------------------------------------------------------------------------
	//! Server: bump the replicated pair on the game mode (nothing goes over the network per second).
	protected static void PublishTimer()
	{
		if (!GetGame())
			return;

		LF_GameModeRoleplay gameMode = LF_GameModeRoleplay.Cast(GetGame().GetGameMode());
		if (gameMode)
			gameMode.LF_SetReserveAlarm(s_iEndsAtServerClock);
	}

	//------------------------------------------------------------------------------------------------
	static bool IsRaised()
	{
		return s_bRaised;
	}

	//------------------------------------------------------------------------------------------------
	//! Unix second the alarm line runs out, 0 when no alarm runs.
	static int EndsAt()
	{
		return s_iEndsAt;
	}

	//------------------------------------------------------------------------------------------------
	//! The same end in server-clock seconds (what the game mode replicates), 0 when no alarm runs.
	static int EndsAtServerClock()
	{
		return s_iEndsAtServerClock;
	}

	//------------------------------------------------------------------------------------------------
	//! How many officers the last alarm's call reached (the ones on duty when it was raised).
	static int OfficersCalled()
	{
		return s_iOfficersCalled;
	}

	//------------------------------------------------------------------------------------------------
	static string Source()
	{
		return s_sSource;
	}
}

//------------------------------------------------------------------------------------------------
//! World-end reset of LF_ReserveAlarm's statics (LF_StaticReset finds it by reflection).
class LF_ReserveAlarm_StaticResetHook : LF_StaticResetHook
{
	override string Owner()
	{
		return "LF_ReserveAlarm";
	}

	override void Apply()
	{
		LF_ReserveAlarm.ResetStatics();
	}
}

//------------------------------------------------------------------------------------------------
//! The alarm's end for every client (the HUD line), on the always replicated game mode: JIP gets it
//! in the snapshot. Server-clock seconds, 0 when no alarm runs. Bumped on a change only.
modded class LF_GameModeRoleplay
{
	[RplProp()]
	protected int m_iLF_ReserveAlarmEndsAtServerClock;

	//------------------------------------------------------------------------------------------------
	//! Server: bumps only when the end changes.
	void LF_SetReserveAlarm(int endsAtServerClock)
	{
		if (!Replication.IsServer())
			return;

		if (endsAtServerClock == m_iLF_ReserveAlarmEndsAtServerClock)
			return;

		m_iLF_ReserveAlarmEndsAtServerClock = endsAtServerClock;
		Replication.BumpMe();
	}

	//------------------------------------------------------------------------------------------------
	//! The alarm's end in server-clock seconds, on any machine (0 when no alarm runs).
	int LF_GetReserveAlarmEndsAtServerClock()
	{
		return m_iLF_ReserveAlarmEndsAtServerClock;
	}
}

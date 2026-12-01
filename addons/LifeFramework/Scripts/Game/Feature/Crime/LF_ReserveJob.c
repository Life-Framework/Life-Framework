//------------------------------------------------------------------------------------------------
//! The reserve depot job's phases (D14): the crew preps (the rota, the substation), breaches the
//! outer door and the vault, carries the cash boxes to a vehicle and escapes. NONE: no run.
enum LF_EReservePhase
{
	NONE,
	PREP,
	BREACH,
	CARRY,
	ESCAPE
}

//------------------------------------------------------------------------------------------------
//! The server events that move a reserve run on. Each is accepted only in its own phase.
enum LF_EReserveEvent
{
	//! Prep is over: the crew is at the outer door (PREP -> BREACH).
	AT_DOOR,
	//! The inner vault is open (BREACH -> CARRY).
	VAULT_OPEN,
	//! The cash boxes are in the getaway vehicle (CARRY -> ESCAPE).
	BOXES_LOADED,
	//! The crew got away (ESCAPE -> the run ends, paid).
	ESCAPED
}

//------------------------------------------------------------------------------------------------
//! How a reserve run ended. Every one of them releases the big-job lock.
enum LF_EReserveOutcome
{
	ESCAPED,
	//! The crew was arrested, killed or the vehicle lost.
	FAILED,
	//! The crew left or logged off; the run was called off.
	ABANDONED,
	//! The big-job lock expired under the run (a lost Finish); the run is dropped.
	EXPIRED
}

//------------------------------------------------------------------------------------------------
//! Whether a gang holds a valid rota for the depot (RV-4 sells the rota papers). The shell's own
//! check refuses every gang, so no reserve run starts before the rota exists; RV-4 installs its
//! check with LF_ReserveJob.SetRotaCheck.
class LF_ReserveJobRotaCheck : Managed
{
	//------------------------------------------------------------------------------------------------
	bool IsValid(string gangId, int now)
	{
		return false;
	}
}

//------------------------------------------------------------------------------------------------
//! Tests only: a rota check that answers what it is told.
class LF_ReserveJobRotaFixed : LF_ReserveJobRotaCheck
{
	protected bool m_bValid;

	//------------------------------------------------------------------------------------------------
	void LF_ReserveJobRotaFixed(bool valid)
	{
		m_bValid = valid;
	}

	//------------------------------------------------------------------------------------------------
	override bool IsValid(string gangId, int now)
	{
		return m_bValid && !gangId.IsEmpty();
	}
}

//------------------------------------------------------------------------------------------------
//! The reserve depot job shell (RV-3, D14). Server only.
//!
//! A run starts only with: a crew of MinCrew() from one gang (the starter and the armed members of
//! the starter's gang near them), police weight MinPoliceWeight() on duty (an officer counts 1, a
//! sergeant or above 2), a valid rota for that gang, and no reserve run yet this real (UTC) day
//! server-wide. It then takes the big-job lock (LF_BigJobLock, key JOB_KEY) and walks
//! PREP -> BREACH -> CARRY -> ESCAPE, one step per server event (Advance). Every outcome (End)
//! releases the lock and starts the reserve cooldown; a lock that expired under the run drops it.
//!
//! The starting day counts as used whatever the outcome. The day and the run do not survive a
//! restart yet (RV-12 adds the section); a restart frees the day and the lock comes back as the
//! reserve cooldown (the "bigjob" section).
class LF_ReserveJob
{
	static const string FEATURE = "Reserve";
	//! The big-job lock key; stable across boots.
	static const string JOB_KEY = "reserve";
	//! D14's crew and police weight live in the pack config (LF_ReserveJobConfig, RV-11): MinCrew, MinPoliceWeight.
	static const string DOUBLE_RANK_ID = "sergeant"; // lf-fixed: D14, a sergeant or above counts double

	// Refusal codes: machine-readable, not player text. "" means the run may start.
	static const string REFUSE_NOT_SERVER = "not_server";
	static const string REFUSE_NO_GANG = "no_gang";
	//! The starter is not a civilian (an officer or medic, on duty or not).
	static const string REFUSE_NOT_CIVILIAN = "not_civilian";
	static const string REFUSE_CREW = "crew";
	static const string REFUSE_ROTA = "rota";
	static const string REFUSE_POLICE = "police";
	static const string REFUSE_DAY = "day";
	static const string REFUSE_RUNNING = "running";
	static const string REFUSE_LOCK_BUSY = "lock_busy";
	static const string REFUSE_LOCK_COOLDOWN = "lock_cooldown";

	protected static LF_EReservePhase s_ePhase = LF_EReservePhase.NONE;
	protected static string s_sHolder;
	protected static string s_sGangId;
	protected static int s_iPhaseSince;
	//! How many robbers the run started with: the public count the Courier prints, never who.
	protected static int s_iCrewSize;
	//! The UTC day (yyyymmdd) of the last run started, 0 for none.
	protected static int s_iLastRunDay;
	protected static ref LF_ReserveJobRotaCheck s_RotaCheck;
	//! Tests only: -1 the real UTC day, otherwise this day key.
	protected static int s_iDayOverride = -1;
	//! Tests only: -1 the real authority, 0 a client, 1 the server.
	protected static int s_iAuthorityOverride = -1;
	//! Tests only: the on-duty police ranks instead of the connected officers.
	protected static ref array<int> s_aTestRanks;

	//------------------------------------------------------------------------------------------------
	//! The crew a run needs (pack config, D14: 4).
	static int MinCrew()
	{
		return LF_ReserveJobSettings.Get().m_iMinCrew;
	}

	//------------------------------------------------------------------------------------------------
	//! The police weight on duty a run needs (pack config, D14: 3).
	static int MinPoliceWeight()
	{
		return LF_ReserveJobSettings.Get().m_iMinPoliceWeight;
	}

	//------------------------------------------------------------------------------------------------
	static void ResetStatics()
	{
		s_ePhase = LF_EReservePhase.NONE;
		s_sHolder = string.Empty;
		s_sGangId = string.Empty;
		s_iPhaseSince = 0;
		s_iCrewSize = 0;
		s_iLastRunDay = 0;
		s_RotaCheck = null;
		s_iDayOverride = -1;
		s_iAuthorityOverride = -1;
		s_aTestRanks = null;
	}

	//------------------------------------------------------------------------------------------------
	//! RV-4: the rota check to use; null puts back the shell's refuse-all check.
	static void SetRotaCheck(LF_ReserveJobRotaCheck check)
	{
		s_RotaCheck = check;
	}

	//------------------------------------------------------------------------------------------------
	//! Tests only: fix the day key (yyyymmdd); negative uses the real UTC day.
	static void SetDayForTests(int dayKey)
	{
		s_iDayOverride = dayKey;
	}

	//------------------------------------------------------------------------------------------------
	//! Tests only: 0 acts as a client, 1 as the server, -1 the real authority.
	static void SetAuthorityForTests(int authority)
	{
		s_iAuthorityOverride = authority;
	}

	//------------------------------------------------------------------------------------------------
	//! Tests only: the ranks of the officers on duty (null: the connected officers).
	static void SetRanksOnDutyForTests(array<int> ranks)
	{
		if (!ranks)
		{
			s_aTestRanks = null;
			return;
		}

		s_aTestRanks = {};
		s_aTestRanks.Copy(ranks);
	}

	//------------------------------------------------------------------------------------------------
	//! True where the run's state lives: the server (a listen host too).
	static bool IsAuthority()
	{
		if (s_iAuthorityOverride >= 0)
			return s_iAuthorityOverride == 1;

		return Replication.IsServer();
	}

	//------------------------------------------------------------------------------------------------
	//! The real UTC day as yyyymmdd (the "one run a day" key), or the test day.
	static int Today()
	{
		if (s_iDayOverride >= 0)
			return s_iDayOverride;

		int year, month, day;
		System.GetYearMonthDayUTC(year, month, day);
		return year * 10000 + month * 100 + day;
	}

	//------------------------------------------------------------------------------------------------
	//! The UTC day of the last run started (0: none since the boot). RV-12's persistence seam.
	static int LastRunDay()
	{
		return s_iLastRunDay;
	}

	//------------------------------------------------------------------------------------------------
	//! RV-12's persistence seam: the saved last-run day. Idempotent.
	static void ApplyLastRunDay(int dayKey)
	{
		s_iLastRunDay = LF_Utils.MaxInt(0, dayKey);
	}

	//------------------------------------------------------------------------------------------------
	//! The police weight of the officers on duty: 1 each, 2 at the sergeant rank or above. Pure.
	//! \param doubleFromRank The rank index from which an officer counts double, -1 for nobody.
	static int PoliceWeight(notnull array<int> ranksOnDuty, int doubleFromRank)
	{
		return LF_PrisonBreakRules.PoliceWeight(ranksOnDuty, doubleFromRank);
	}

	//------------------------------------------------------------------------------------------------
	//! The police rank index of DOUBLE_RANK_ID in the police config, -1 when no rank has it.
	static int DoubleRankIndex()
	{
		LF_PoliceConfig police = LF_PoliceConfig.Get();
		if (!police || !police.m_aRanks)
			return -1;

		foreach (int i, LF_PoliceRank rank : police.m_aRanks)
		{
			if (rank && rank.m_sId == DOUBLE_RANK_ID)
				return i;
		}

		return -1;
	}

	//------------------------------------------------------------------------------------------------
	//! The police weight on duty now, counted on the server from the accounts (never from a client).
	static int PoliceWeightNow()
	{
		array<int> ranks = {};
		if (s_aTestRanks)
		{
			ranks.Copy(s_aTestRanks);
		}
		else if (GetGame())
		{
			PlayerManager players = GetGame().GetPlayerManager();
			LF_PlayerAccountManager accounts = LF_PlayerAccountManager.GetInstance();
			if (players && accounts)
			{
				array<int> playerIds = {};
				players.GetPlayers(playerIds);
				foreach (int playerId : playerIds)
				{
					LF_PlayerAccount account = accounts.GetAccount(LF_Utils.GetAccountUID(playerId));
					if (account && LF_AccountStateBits.IsOnDutyPolice(LF_AccountStateBits.FromAccount(account)))
						ranks.Insert(account.GetPoliceRank());
				}
			}

			// Harness stand-in officers (LF_HARNESS builds only; none on a live server).
			LF_ReserveStandIns.PoliceRanks(ranks);
		}

		return PoliceWeight(ranks, DoubleRankIndex());
	}

	//------------------------------------------------------------------------------------------------
	//! Why a run may not start, as a REFUSE_* code; "" when every precondition holds. Checks the
	//! run and the lock last, so a crew told "no" learns the reason it can fix. Reads the lock, never
	//! takes it.
	//! \param gangId The starter's gang ("" for none).
	//! \param crewCount The starter plus the armed members of the starter's gang near them.
	//! \param policeWeight PoliceWeightNow().
	//! \param now LF_BigJobLock.Now().
	static string Refuse(string gangId, int crewCount, int policeWeight, int now)
	{
		if (!IsAuthority())
			return REFUSE_NOT_SERVER;

		if (gangId.IsEmpty())
			return REFUSE_NO_GANG;

		if (crewCount < MinCrew())
			return REFUSE_CREW;

		LF_ReserveJobRotaCheck rota = s_RotaCheck;
		if (!rota || !rota.IsValid(gangId, now))
			return REFUSE_ROTA;

		if (policeWeight < MinPoliceWeight())
			return REFUSE_POLICE;

		if (s_iLastRunDay != 0 && s_iLastRunDay == Today())
			return REFUSE_DAY;

		if (Phase(now) != LF_EReservePhase.NONE)
			return REFUSE_RUNNING;

		string running = LF_BigJobLock.RunningJob(now);
		if (!running.IsEmpty())
			return REFUSE_LOCK_BUSY;

		if (LF_BigJobLock.CooldownLeft(JOB_KEY, now) > 0)
			return REFUSE_LOCK_COOLDOWN;

		return string.Empty;
	}

	//------------------------------------------------------------------------------------------------
	//! Starts a run when Refuse finds nothing: takes the big-job lock and enters PREP. Server only.
	//! \param holderKey The starter's identity key.
	//! \param[out] code The REFUSE_* code on a refusal, "" on a start.
	//! \return True when the run started.
	static bool TryStart(string holderKey, string gangId, int crewCount, int policeWeight, int now, out string code)
	{
		code = Refuse(gangId, crewCount, policeWeight, now);
		if (code.IsEmpty() && holderKey.IsEmpty())
			code = REFUSE_NO_GANG;

		if (!code.IsEmpty())
		{
			LF_Debug.Info(FEATURE, string.Format("reserve run for %1 (gang '%2', crew %3, police weight %4) refused: %5", holderKey, gangId, crewCount, policeWeight, code));
			return false;
		}

		LF_EBigJobLock lock = LF_BigJobLock.TryBegin(JOB_KEY, holderKey, LF_BigJobLock.COOLDOWN_RESERVE, now);
		if (lock != LF_EBigJobLock.OK)
		{
			if (lock == LF_EBigJobLock.COOLDOWN)
				code = REFUSE_LOCK_COOLDOWN;
			else
				code = REFUSE_LOCK_BUSY;

			LF_Debug.Info(FEATURE, string.Format("reserve run for %1 refused by the big-job lock: %2", holderKey, code));
			return false;
		}

		s_ePhase = LF_EReservePhase.PREP;
		s_sHolder = holderKey;
		s_sGangId = gangId;
		s_iPhaseSince = now;
		s_iCrewSize = crewCount;
		s_iLastRunDay = Today();
		LF_Debug.Info(FEATURE, string.Format("reserve run started by %1 for gang %2 (crew %3, police weight %4); day %5 is used; phase PREP", holderKey, gangId, crewCount, policeWeight, s_iLastRunDay));
		// The world watches the run from here: the crew, the boxes, the clock (#5900).
		LF_ReserveRun.OnStarted(now);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: starts a run for the player \p starter, counting the crew and the police here on the
	//! server. A client's word is never taken for either.
	//! \param[out] code The REFUSE_* code on a refusal.
	static bool RequestStart(IEntity starter, out string code)
	{
		int now = LF_BigJobLock.Now();
		if (!IsAuthority())
		{
			code = REFUSE_NOT_SERVER;
			LF_Debug.Warn(FEATURE, "reserve run asked for off the server; refused");
			return false;
		}

		if (!starter)
		{
			code = REFUSE_NO_GANG;
			LF_Debug.Error(FEATURE, "reserve run asked for with no starter; refused");
			return false;
		}

		array<ref LF_CrewRobMember> crew = {};
		LF_CrewRob.GatherCrew(starter, crew);
		string holder;
		string gangId;
		int crewCount;
		if (!crew.IsEmpty())
		{
			holder = crew[0].m_sUid;
			// GatherCrew filters the others by faction, never the starter: a police officer in a gang
			// would count toward both the crew and the police weight.
			if (!LF_RobAction.IsFactionAllowedToRob(holder))
			{
				code = REFUSE_NOT_CIVILIAN;
				LF_Debug.Info(FEATURE, string.Format("reserve run for %1 refused: %2", holder, code));
				return false;
			}

			gangId = LF_OrgWarKills.OrgIdOfUid(holder);
			array<string> others = {};
			for (int i = 1; i < crew.Count(); i++)
			{
				others.Insert(LF_OrgWarKills.OrgIdOfUid(crew[i].m_sUid));
			}

			crewCount = LF_HeistRun.SameOrgCount(gangId, others);
		}

		// The crew the run watches (#5900): the starter and the members of their gang beside them.
		array<string> crewUids = {};
		foreach (LF_CrewRobMember member : crew)
		{
			if (member && !gangId.IsEmpty() && LF_OrgWarKills.OrgIdOfUid(member.m_sUid) == gangId)
				crewUids.Insert(member.m_sUid);
		}

		// Harness stand-ins (LF_HARNESS builds only; none on a live server) count as members of the gang they joined.
		array<EntityID> standIns = {};
		if (!gangId.IsEmpty())
			crewCount += LF_ReserveStandIns.CrewNear(gangId, starter.GetOrigin(), LF_CrewRob.JOIN_RADIUS, standIns);

		if (!TryStart(holder, gangId, crewCount, PoliceWeightNow(), now, code))
			return false;

		LF_ReserveRun.SetCrew(crewUids, standIns);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! The phase now. A run whose big-job lock is gone (expired after LF_BigJobLock.MAX_RUN_SECONDS)
	//! is dropped here as EXPIRED, so the run and the lock never disagree.
	static LF_EReservePhase Phase(int now)
	{
		if (s_ePhase == LF_EReservePhase.NONE)
			return s_ePhase;

		if (LF_BigJobLock.RunningJob(now) != JOB_KEY)
		{
			LF_Debug.Warn(FEATURE, string.Format("reserve run of %1 lost its big-job lock in phase %2; the run is dropped", s_sHolder, typename.EnumToString(LF_EReservePhase, s_ePhase)));
			Clear();
		}

		return s_ePhase;
	}

	//------------------------------------------------------------------------------------------------
	//! The identity key of the run's starter, "" for none (the alarm's call is filed under it).
	static string Holder()
	{
		return s_sHolder;
	}

	//------------------------------------------------------------------------------------------------
	//! The gang running the reserve now, "" for none.
	static string RunningGang(int now)
	{
		if (Phase(now) == LF_EReservePhase.NONE)
			return string.Empty;

		return s_sGangId;
	}

	//------------------------------------------------------------------------------------------------
	//! The event that moves \p phase on; -1 for NONE.
	static int ExpectedEvent(LF_EReservePhase phase)
	{
		if (phase == LF_EReservePhase.PREP)
			return LF_EReserveEvent.AT_DOOR;

		if (phase == LF_EReservePhase.BREACH)
			return LF_EReserveEvent.VAULT_OPEN;

		if (phase == LF_EReservePhase.CARRY)
			return LF_EReserveEvent.BOXES_LOADED;

		if (phase == LF_EReservePhase.ESCAPE)
			return LF_EReserveEvent.ESCAPED;

		return -1;
	}

	//------------------------------------------------------------------------------------------------
	//! A server event moves the run on one phase; ESCAPED in ESCAPE ends it (End ESCAPED). An event
	//! off the server, with no run, or out of its phase changes nothing and logs why.
	//! \return True when the run moved on.
	static bool Advance(LF_EReserveEvent ev, int now)
	{
		string evName = typename.EnumToString(LF_EReserveEvent, ev);
		if (!IsAuthority())
		{
			LF_Debug.Warn(FEATURE, string.Format("reserve event %1 off the server ignored", evName));
			return false;
		}

		LF_EReservePhase phase = Phase(now);
		if (phase == LF_EReservePhase.NONE)
		{
			LF_Debug.Info(FEATURE, string.Format("reserve event %1 with no run ignored", evName));
			return false;
		}

		if (ExpectedEvent(phase) != ev)
		{
			LF_Debug.Warn(FEATURE, string.Format("reserve event %1 out of order in phase %2 ignored", evName, typename.EnumToString(LF_EReservePhase, phase)));
			return false;
		}

		if (phase == LF_EReservePhase.ESCAPE)
			return End(LF_EReserveOutcome.ESCAPED, now);

		if (phase == LF_EReservePhase.PREP)
			s_ePhase = LF_EReservePhase.BREACH;
		else if (phase == LF_EReservePhase.BREACH)
			s_ePhase = LF_EReservePhase.CARRY;
		else
			s_ePhase = LF_EReservePhase.ESCAPE;

		s_iPhaseSince = now;
		LF_Debug.Info(FEATURE, string.Format("reserve run of %1: %2, phase %3", s_sHolder, evName, typename.EnumToString(LF_EReservePhase, s_ePhase)));
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! The run ends with \p outcome: the big-job lock is released and the reserve cooldown starts.
	//! Server only. \return False with no run (nothing changes).
	static bool End(LF_EReserveOutcome outcome, int now)
	{
		string outName = typename.EnumToString(LF_EReserveOutcome, outcome);
		if (!IsAuthority())
		{
			LF_Debug.Warn(FEATURE, string.Format("reserve end %1 off the server ignored", outName));
			return false;
		}

		if (Phase(now) == LF_EReservePhase.NONE)
		{
			LF_Debug.Info(FEATURE, string.Format("reserve end %1 with no run ignored", outName));
			return false;
		}

		LF_Debug.Info(FEATURE, string.Format("reserve run of %1 (gang %2) ended %3 in phase %4", s_sHolder, s_sGangId, outName, typename.EnumToString(LF_EReservePhase, s_ePhase)));
		LF_BigJobLock.Finish(JOB_KEY, now);
		// The public fact of the run (RV-13): its outcome and crew count, no gang and no player.
		LF_EventBus.Publish(LF_OnReserveRunEnded.Create(outcome, s_iCrewSize));
		Clear();
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected static void Clear()
	{
		// The depot alarm and its timer end with the run (RV-10).
		LF_ReserveAlarm.OnRunEnded();
		LF_ReserveRun.OnCleared();
		s_ePhase = LF_EReservePhase.NONE;
		s_sHolder = string.Empty;
		s_sGangId = string.Empty;
		s_iPhaseSince = 0;
		s_iCrewSize = 0;
	}

	//------------------------------------------------------------------------------------------------
	//! The string-table key for a refusal code, empty for "".
	static string RefusalKey(string code)
	{
		if (code == REFUSE_NO_GANG)
			return "#LF-Reserve_NeedGang";

		if (code == REFUSE_NOT_CIVILIAN)
			return "#LF-Reserve_CiviliansOnly";

		if (code == REFUSE_CREW)
			return "#LF-Reserve_NeedCrew";

		if (code == REFUSE_ROTA)
			return "#LF-Reserve_NeedRota";

		if (code == REFUSE_POLICE)
			return "#LF-Reserve_NeedPolice";

		if (code == REFUSE_DAY)
			return "#LF-Reserve_RanToday";

		if (code == REFUSE_RUNNING || code == REFUSE_LOCK_BUSY)
			return LF_BigJobLock.RefusalKey(LF_EBigJobLock.BUSY);

		if (code == REFUSE_LOCK_COOLDOWN)
			return LF_BigJobLock.RefusalKey(LF_EBigJobLock.COOLDOWN);

		if (code == REFUSE_NOT_SERVER)
			return LF_BigJobLock.RefusalKey(LF_EBigJobLock.BAD_INPUT);

		return string.Empty;
	}

	//------------------------------------------------------------------------------------------------
	//! The refusal in words for the player; empty for "".
	static string RefusalText(string code, int now)
	{
		string key = RefusalKey(code);
		if (key.IsEmpty())
			return string.Empty;

		if (code == REFUSE_CREW)
			return LF_Terms.Text(key, MinCrew().ToString());

		if (code == REFUSE_LOCK_COOLDOWN)
			return LF_BigJobLock.RefusalText(LF_EBigJobLock.COOLDOWN, JOB_KEY, now);

		return LF_Terms.Text(key);
	}
}

//------------------------------------------------------------------------------------------------
//! World-end reset of LF_ReserveJob's statics (LF_StaticReset finds it by reflection).
class LF_ReserveJob_StaticResetHook : LF_StaticResetHook
{
	override string Owner()
	{
		return "LF_ReserveJob";
	}

	override void Apply()
	{
		LF_ReserveJob.ResetStatics();
	}
}

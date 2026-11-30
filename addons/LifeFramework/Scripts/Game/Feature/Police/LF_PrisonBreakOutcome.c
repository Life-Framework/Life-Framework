//------------------------------------------------------------------------------------------------
//! The outcome of a prison break (#5321, BB-8 of #5215). When the break reaches its outcome phase
//! (the extraction time ran out, or EndIfAllSettled saw every escapee got away or was retaken) each
//! prisoner is settled once:
//! - escaped (LF_PrisonBreakExtract or LF_PrisonBreakTrack recorded it): free, sentence cleared;
//! - retaken (LF_PrisonBreakTrack.TakeBack, which already added the escape term): barred from any
//!   break for BAR_SECONDS (LF_PrisonBreakEvent.Bar);
//! - still out: left as escaped custody, wanted (the #3422 search).
//! Every officer on duty at the settle gets PRISON_RECAPTURE ($50) per retaken escapee through
//! LF_DutyBonus (the rank's hourly cap cuts it, logged) plus police XP. Every player gets one summary
//! notice. The event's own clock then ends the outcome phase and Finish starts the cooldown. An ending
//! that skips the outcome phase (a lost timer, no getaway point) settles in LF_PrisonBreakEvent.Finish,
//! still once per break.
//!
//! Server only. The bars and the outcomes are saved with the "prisonbreak_event" section.
class LF_PrisonBreakOutcome
{
	static const string FEATURE = "PrisonBreak";	// lf-fixed: the log tag, same as LF_PrisonBreakEvent.FEATURE
	static const int BAR_SECONDS = 86400;	// lf-fixed: card BB-8, a retaken escapee sits out breaks for 24 h
	static const int XP_PER_RECAPTURE = 50;	// lf-fixed: card BB-8, police XP per retaken escapee per officer
	static const string XP_JOB = "POLICE";	// lf-fixed: the police track in LF_Jobs.conf
	static const string XP_REASON = "prison-recapture";	// lf-fixed: the XP log reason
	static const int EARLY_END_MS = 5000;	// lf-fixed: how often the extraction checks whether everyone is settled
	static const string NOTICE_TITLE = "#LF-PrisonBreakOutcome_Title";
	static const string NOTICE_MESSAGE = "#LF-PrisonBreakOutcome_Summary";

	protected static bool s_bSettled;
	protected static bool s_bTimer;
	protected static int s_iNotices;
	protected static string s_sLastNoticeArg;
	//! Tests only: the uids of the officers on duty; null reads the connected players.
	protected static ref array<string> s_aTestOfficers;

	//------------------------------------------------------------------------------------------------
	//! Tests only: the officers on duty during the break; null goes back to the connected players.
	static void SetOfficersForTests(array<string> uids)
	{
		if (!uids)
		{
			s_aTestOfficers = null;
			return;
		}

		s_aTestOfficers = new array<string>();
		s_aTestOfficers.Copy(uids);
	}

	//------------------------------------------------------------------------------------------------
	//! The connected on-duty police (or the test list): the account uid (the bonus ledger is per
	//! account) and, at the same index, the character key (job XP is per character).
	protected static void OfficersOnDuty(notnull array<string> uids, notnull array<string> characters)
	{
		if (s_aTestOfficers)
		{
			uids.Copy(s_aTestOfficers);
			characters.Copy(s_aTestOfficers);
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
			string uid = LF_Utils.GetAccountUID(playerId);
			LF_PlayerAccount account = accounts.GetAccount(uid);
			if (account && LF_AccountStateBits.IsOnDutyPolice(LF_AccountStateBits.FromAccount(account)))
			{
				uids.Insert(uid);
				characters.Insert(LF_Utils.GetPlayerUID(playerId));
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	//! The settled outcome of `uid` this break: LF_PrisonBreakTrack.OUTCOME_RETAKEN, OUTCOME_ESCAPED,
	//! "" when they are still out or never left.
	static string OutcomeOf(string uid)
	{
		string tracked = LF_PrisonBreakTrack.Outcome(uid);
		if (tracked == LF_PrisonBreakTrack.OUTCOME_RETAKEN)
			return LF_PrisonBreakTrack.OUTCOME_RETAKEN;

		if (tracked == LF_PrisonBreakTrack.OUTCOME_ESCAPED || LF_PrisonBreakExtract.OutcomeOf(uid) == LF_PrisonBreakExtract.OUTCOME_ESCAPED)
			return LF_PrisonBreakTrack.OUTCOME_ESCAPED;

		return "";
	}

	//------------------------------------------------------------------------------------------------
	//! Server, from the extraction timer: when at least one escapee got away or was retaken and none is
	//! still out, the break moves to its outcome at once.
	//! \return True when it moved the break to the outcome phase.
	static bool EndIfAllSettled(int now)
	{
		if (!Replication.IsServer() || LF_PrisonBreakEvent.Phase() != LF_EPrisonBreakPhase.EXTRACTION)
			return false;

		array<string> prisoners = LF_PrisonBreakEvent.Prisoners();
		int settled;
		foreach (string uid : prisoners)
		{
			if (LF_PrisonBreak.IsEscaped(uid))
				return false;

			if (!OutcomeOf(uid).IsEmpty())
				settled++;
		}

		if (settled == 0)
			return false;

		LF_Debug.Info(FEATURE, string.Format("every escapee is settled (%1): the break moves to its outcome", settled));
		return LF_PrisonBreakEvent.Advance(LF_EPrisonBreakPhase.OUTCOME);
	}

	//------------------------------------------------------------------------------------------------
	//! Server: settles each prisoner once per break (a second call is refused and pays nothing).
	//! \return The number of retaken escapees paid for, -1 when refused.
	static int Settle(int now, notnull array<string> prisoners)
	{
		if (!Replication.IsServer())
			return -1;

		if (s_bSettled)
		{
			LF_Debug.Warn(FEATURE, "outcome settle refused: this break is already settled");
			return -1;
		}

		s_bSettled = true;
		int gotAway;
		int retaken;
		int stillOut;
		foreach (string uid : prisoners)
		{
			string outcome = OutcomeOf(uid);
			if (outcome == LF_PrisonBreakTrack.OUTCOME_RETAKEN)
			{
				retaken++;
				LF_PrisonBreakEvent.Bar(uid, now + BAR_SECONDS);
				continue;
			}

			if (outcome == LF_PrisonBreakTrack.OUTCOME_ESCAPED)
			{
				gotAway++;
				if (LF_Jail.IsServing(uid))
					LF_Jail.EndOnBail(uid);

				LF_PrisonBreak.ClearEscaped(uid);
				continue;
			}

			if (LF_PrisonBreak.IsEscaped(uid))
			{
				stillOut++;
				LF_Debug.Info(FEATURE, string.Format("%1 is still out at the outcome: escaped custody, wanted", uid));
			}
		}

		PayOfficers(retaken, prisoners);
		LF_Debug.Info(FEATURE, string.Format("break settled: %1 got away, %2 back inside, %3 still out", gotAway, retaken, stillOut));
		// A break that ended before anyone left (in prep, or with no getaway point) has nothing to tell.
		if (gotAway + retaken + stillOut > 0)
		{
			Announce(gotAway + stillOut, retaken);
			LF_EventBus.Publish(LF_OnPrisonBreakSettled.Create(gotAway + stillOut, retaken));	// #5245: the Courier's break column
		}

		return retaken;
	}

	//------------------------------------------------------------------------------------------------
	//! Whether this break's outcome is settled (LF_PrisonBreakEvent.Finish settles one that is not).
	static bool IsSettled()
	{
		return s_bSettled;
	}

	//------------------------------------------------------------------------------------------------
	//! Server, from the resume of a saved break: a break saved in its outcome phase was settled
	//! before the save; one saved earlier is not.
	static void SetSettledForResume(bool settled)
	{
		s_bSettled = settled;
	}

	//------------------------------------------------------------------------------------------------
	//! One PRISON_RECAPTURE bonus and the XP per retaken escapee to every officer on duty, except an
	//! officer who is one of the prisoners on another character (no pay for your own recapture).
	protected static void PayOfficers(int retaken, notnull array<string> prisoners)
	{
		if (retaken <= 0)
			return;

		array<string> officers = {};
		array<string> characters = {};
		OfficersOnDuty(officers, characters);
		foreach (int index, string officer : officers)
		{
			if (IsPrisonerAccount(officer, prisoners))
			{
				LF_Debug.Warn(FEATURE, string.Format("recapture pay for %1 refused: the same player is a prisoner of this break", officer));
				continue;
			}

			int paid;
			for (int i = 0; i < retaken; i++)
				paid += LF_DutyBonus.AwardUid(officer, LF_DutyBonusKind.PRISON_RECAPTURE);

			int xp = LF_JobLevels.AddXp(characters[index], XP_JOB, XP_PER_RECAPTURE * retaken, XP_REASON);
			LF_Debug.Info(FEATURE, string.Format("recapture pay for %1: +$%2 bonus, +%3 xp for %4 retaken", officer, paid, xp, retaken));
		}
	}

	//------------------------------------------------------------------------------------------------
	protected static bool IsPrisonerAccount(string officer, notnull array<string> prisoners)
	{
		foreach (string prisoner : prisoners)
		{
			if (LF_DutyBonus.SameAccount(officer, prisoner))
				return true;
		}

		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! The one summary notice to every player. The single message argument carries both counts.
	protected static void Announce(int away, int back)
	{
		s_iNotices++;
		s_sLastNoticeArg = string.Format("%1 / %2", away, back);
		LF_Debug.Info(FEATURE, string.Format("summary notice to everyone: %1 got away / %2 back inside", away, back));
		LF_NotificationManagerComponent.NotifyAll(NOTICE_TITLE, NOTICE_MESSAGE, 8.0, LF_ENotificationType.INFO, s_sLastNoticeArg);
	}

	//------------------------------------------------------------------------------------------------
	//! Summary notices sent since the last reset.
	static int NoticeCount()
	{
		return s_iNotices;
	}

	//------------------------------------------------------------------------------------------------
	//! The argument of the last summary notice ("<out> / <back inside>").
	static string LastNoticeArg()
	{
		return s_sLastNoticeArg;
	}

	//------------------------------------------------------------------------------------------------
	//! Server, from the phase change: a new break may settle again; the outcome phase settles.
	static void OnPhase(int phase)
	{
		if (!Replication.IsServer())
			return;

		if (phase == LF_EPrisonBreakPhase.PREP)
		{
			// A new break: last break's retaken/escaped records must not count (a door breach goes
			// from prep to escape in one call, before the tracker's own prep pass clears them).
			s_bSettled = false;
			LF_PrisonBreakTrack.ResetStatics();
			LF_PrisonBreakTrack.Install();
			return;
		}

		if (phase == LF_EPrisonBreakPhase.OUTCOME)
			Settle(LF_PrisonBreakEvent.Now(), LF_PrisonBreakEvent.Prisoners());
	}

	//------------------------------------------------------------------------------------------------
	//! Server: start the early-end timer (idempotent).
	static void Install()
	{
		if (!Replication.IsServer() || s_bTimer || !GetGame() || !GetGame().GetCallqueue())
			return;

		GetGame().GetCallqueue().CallLater(TickLive, EARLY_END_MS, true);
		s_bTimer = true;
	}

	//------------------------------------------------------------------------------------------------
	static void TickLive()
	{
		EndIfAllSettled(LF_PrisonBreakEvent.Now());
	}

	//------------------------------------------------------------------------------------------------
	static void ResetStatics()
	{
		s_bSettled = false;
		s_iNotices = 0;
		s_sLastNoticeArg = "";
		s_aTestOfficers = null;
		if (s_bTimer && GetGame() && GetGame().GetCallqueue())
			GetGame().GetCallqueue().Remove(TickLive);

		s_bTimer = false;
	}
}

//------------------------------------------------------------------------------------------------
//! World-end reset of LF_PrisonBreakOutcome's statics (LF_StaticReset finds it by reflection).
class LF_PrisonBreakOutcome_StaticResetHook : LF_StaticResetHook
{
	override string Owner()
	{
		return "LF_PrisonBreakOutcome";
	}

	override void Apply()
	{
		LF_PrisonBreakOutcome.ResetStatics();
	}
}

//------------------------------------------------------------------------------------------------
//! The outcome hears every phase change on the event's replicated pair (as the extraction does), and
//! the server starts the early-end timer.
modded class LF_GameModeRoleplay
{
	//------------------------------------------------------------------------------------------------
	override void LF_SetPrisonBreakPhase(int phase, int endsAt)
	{
		super.LF_SetPrisonBreakPhase(phase, endsAt);
		LF_PrisonBreakOutcome.OnPhase(phase);
	}

	//------------------------------------------------------------------------------------------------
	protected override void OnGameStart()
	{
		super.OnGameStart();
		LF_PrisonBreakOutcome.Install();
	}
}

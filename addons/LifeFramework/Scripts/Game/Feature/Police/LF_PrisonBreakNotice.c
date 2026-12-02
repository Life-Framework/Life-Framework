//------------------------------------------------------------------------------------------------
//! Bus subscriber: the prison break changed phase.
class LF_PrisonBreakNoticeSubscriber : LF_EventSubscriber
{
	override bool Handle(notnull LF_Event busEvent)
	{
		LF_OnPrisonBreakPhase phase = LF_OnPrisonBreakPhase.Cast(busEvent);
		if (!phase)
			return false;

		LF_PrisonBreakNotice.OnPhase(phase);
		return true;
	}
}

//------------------------------------------------------------------------------------------------
//! The prison break's notices (#5313, BB-4 of #5215). When the break enters prep, every on-duty
//! officer gets one dispatch tip-off naming the break's prisoners ("Tip-off: a crew is moving on the
//! station jail for Marc Duval, Luc Bernard") and each of those prisoners hears "Hold tight. Help is
//! coming." Nobody else is told. When the escape phase starts, the jail siren sounds and dispatch
//! takes a jailbreak call (the alarm kind LF_JailBreak.ALARM_KIND). Each phase of a break is told
//! once, however many times its event arrives. The police radio speaks too (#5415): when the escape begins
//! and when the break ends, every on-duty officer and each of the break's crew (its prisoners and starter)
//! hears the pack's voiced radio line (LF_PrisonBreakConfig.m_sRadioDialogue; the core names none and the
//! radio stays silent). A line goes to one player (LF_Dialogue.AnnounceToPlayer), whatever their distance.
//!
//! Server only; it listens to LF_OnPrisonBreakPhase from the world's start and keeps no save state.
class LF_PrisonBreakNotice
{
	static const string FEATURE = "PrisonBreak";	// lf-fixed: the log tag, same as LF_PrisonBreakEvent.FEATURE
	static const string TITLE_KEY = "#LF-Dispatch_Title";
	static const string TIP_KEY = "#LF-PrisonBreakNotice_Tip";
	static const string HELP_KEY = "#LF-PrisonBreakNotice_Help";
	static const string UNKNOWN_NAME_KEY = "#LF-PrisonBreakNotice_Inmate";
	//! The radio lines' string keys; the pack's radio dialogue has a line voiced for each.
	static const string RADIO_START_KEY = "#LF-PrisonBreakCast_RadioStart";
	static const string RADIO_OVER_KEY = "#LF-PrisonBreakCast_RadioOver";
	static const float NOTICE_SECONDS = 10.0;	// lf-fixed: how long a toast shows, not a rule
	//! Notices kept in memory (SentAt); older ones are dropped.
	static const int MAX_SENT = 64;	// lf-fixed: memory bound for the sent list, not a rule

	protected static ref LF_PrisonBreakNoticeSubscriber s_Subscriber;
	//! Phases already told in the running break, `starter|phase|endsAt`.
	protected static ref array<string> s_aTold;
	//! The starter the escape call was filed for in the running break, "" before it.
	protected static string s_sEscapeCaller;
	//! Notices given, `uid|key|argument`.
	protected static ref array<string> s_aSent;
	//! Radio lines said, `uid|key`; older ones are dropped like the notices.
	protected static ref array<string> s_aRadio;
	//! The running break's crew when the radio said its start line (the same people hear "break over").
	protected static ref array<string> s_aRadioCrew;
	//! Tests only: the connected players' keys (player id = index + 1); null uses the real players.
	protected static ref array<string> s_aTestConnected;
	//! Tests only: no toast is shown (a logic test has no notification manager).
	protected static bool s_bQuiet;

	//------------------------------------------------------------------------------------------------
	static void SetConnectedForTests(array<string> uids)
	{
		if (!uids)
		{
			s_aTestConnected = null;
			return;
		}

		s_aTestConnected = new array<string>();
		s_aTestConnected.Copy(uids);
	}

	//------------------------------------------------------------------------------------------------
	static void SetQuiet(bool quiet)
	{
		s_bQuiet = quiet;
	}

	//------------------------------------------------------------------------------------------------
	//! Notices given since the last reset.
	static int SentCount()
	{
		if (!s_aSent)
			return 0;

		return s_aSent.Count();
	}

	//------------------------------------------------------------------------------------------------
	//! Notice `index` as `uid|key|argument`, "" when out of range.
	static string SentAt(int index)
	{
		if (!s_aSent || index < 0 || index >= s_aSent.Count())
			return "";

		return s_aSent[index];
	}

	//------------------------------------------------------------------------------------------------
	//! Notices of `key` given to `uid`.
	static int SentTo(string uid, string key)
	{
		if (!s_aSent)
			return 0;

		string prefix = uid + "|" + key + "|";
		int count;
		foreach (string entry : s_aSent)
		{
			if (entry.IndexOf(prefix) == 0)
				count++;
		}

		return count;
	}

	//------------------------------------------------------------------------------------------------
	//! The argument of the newest notice of `key` given to `uid`, "" when there is none.
	static string ArgumentTo(string uid, string key)
	{
		if (!s_aSent)
			return "";

		string prefix = uid + "|" + key + "|";
		string argument;
		foreach (string entry : s_aSent)
		{
			if (entry.IndexOf(prefix) == 0)
				argument = entry.Substring(prefix.Length(), entry.Length() - prefix.Length());
		}

		return argument;
	}

	//------------------------------------------------------------------------------------------------
	//! Radio lines of `key` said to `uid` since the last reset.
	static int RadioTo(string uid, string key)
	{
		if (!s_aRadio)
			return 0;

		string entry = uid + "|" + key;
		int count;
		foreach (string said : s_aRadio)
		{
			if (said == entry)
				count++;
		}

		return count;
	}

	//------------------------------------------------------------------------------------------------
	//! Radio lines said since the last reset.
	static int RadioCount()
	{
		if (!s_aRadio)
			return 0;

		return s_aRadio.Count();
	}

	//------------------------------------------------------------------------------------------------
	static void ResetStatics()
	{
		Uninstall();
		s_aRadio = null;
		s_aRadioCrew = null;
		s_aTold = null;
		s_sEscapeCaller = "";
		s_aSent = null;
		s_aTestConnected = null;
		s_bQuiet = false;
	}

	//------------------------------------------------------------------------------------------------
	//! Who the running break's escape call was filed against ("" when none was). The jail door's breach
	//! (LF_PrisonBreak.Start) files no jailbreak call of its own while this is set: one break, one call.
	static string EscapeCaller()
	{
		return s_sEscapeCaller;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: listens to the phase event once. Safe to call again. \return true when subscribed.
	static bool EnsureSubscribed()
	{
		if (!Replication.IsServer())
			return false;

		if (s_Subscriber && LF_EventBus.IsSubscribed(LF_OnPrisonBreakPhase, s_Subscriber))
			return true;

		s_Subscriber = new LF_PrisonBreakNoticeSubscriber();
		return LF_EventBus.Subscribe(LF_OnPrisonBreakPhase, s_Subscriber);
	}

	//------------------------------------------------------------------------------------------------
	static void Uninstall()
	{
		if (s_Subscriber)
			LF_EventBus.Unsubscribe(LF_OnPrisonBreakPhase, s_Subscriber);

		s_Subscriber = null;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: the break changed phase. Prep tips off the officers and calms the prisoners; escape sounds
	//! the siren and calls dispatch. A phase already told for this break is skipped; the end of the break
	//! forgets them.
	static void OnPhase(notnull LF_OnPrisonBreakPhase phase)
	{
		if (!Replication.IsServer())
			return;

		if (phase.m_iPhase == LF_EPrisonBreakPhase.NONE)
		{
			s_aTold = null;
			s_sEscapeCaller = "";
			RadioOver();
			return;
		}

		if (phase.m_iPhase != LF_EPrisonBreakPhase.PREP && phase.m_iPhase != LF_EPrisonBreakPhase.ESCAPE)
			return;

		if (!s_aTold)
			s_aTold = new array<string>();

		string told = string.Format("%1|%2|%3", phase.m_sStarterUid, phase.m_iPhase, phase.m_iEndsAt);
		if (s_aTold.Contains(told))
		{
			LF_Debug.Info(FEATURE, string.Format("notice for %1 already given", told));
			return;
		}

		s_aTold.Insert(told);
		if (phase.m_iPhase == LF_EPrisonBreakPhase.PREP)
			TellPrep();
		else
		{
			SoundEscape(phase.m_sStarterUid);
			RadioStart(phase.m_sStarterUid);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! The connected players: id, the account key and the character key (what the break names).
	protected static void Connected(notnull array<int> playerIds, notnull array<string> accountUids, notnull array<string> characterUids)
	{
		if (s_aTestConnected)
		{
			for (int i = 0; i < s_aTestConnected.Count(); i++)
			{
				playerIds.Insert(i + 1);
				accountUids.Insert(s_aTestConnected[i]);
				characterUids.Insert(s_aTestConnected[i]);
			}

			return;
		}

		if (!GetGame() || !GetGame().GetPlayerManager())
			return;

		array<int> ids = {};
		GetGame().GetPlayerManager().GetPlayers(ids);
		foreach (int playerId : ids)
		{
			playerIds.Insert(playerId);
			accountUids.Insert(LF_Utils.GetAccountUID(playerId));
			characterUids.Insert(LF_Utils.GetPlayerUID(playerId));
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Escape: the radio calls the breakout to every on-duty officer and the break's crew.
	protected static void RadioStart(string starterUid)
	{
		s_aRadioCrew = new array<string>();
		array<string> prisoners = LF_PrisonBreakEvent.Prisoners();
		foreach (string prisoner : prisoners)
		{
			s_aRadioCrew.Insert(prisoner);
		}

		if (!starterUid.IsEmpty() && !s_aRadioCrew.Contains(starterUid))
			s_aRadioCrew.Insert(starterUid);

		SayRadio(RADIO_START_KEY);
	}

	//------------------------------------------------------------------------------------------------
	//! The break ended: the radio calls it over to the same crew and every on-duty officer. A break that
	//! never reached the escape (the radio said nothing) ends silently.
	protected static void RadioOver()
	{
		if (!s_aRadioCrew)
			return;

		SayRadio(RADIO_OVER_KEY);
		s_aRadioCrew = null;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: every on-duty officer and each of the crew hears the radio line voiced for `key`.
	//! Nothing is said when the pack names no radio dialogue.
	protected static void SayRadio(string key)
	{
		LF_PrisonBreakConfig config = LF_PrisonBreakConfig.Get();
		if (!config || config.m_sRadioDialogue.IsEmpty())
			return;

		array<int> playerIds = {};
		array<string> accountUids = {};
		array<string> characterUids = {};
		Connected(playerIds, accountUids, characterUids);
		LF_PlayerAccountManager accounts = LF_PlayerAccountManager.GetInstance();
		int heard;
		for (int i = 0; i < playerIds.Count(); i++)
		{
			bool crew = s_aRadioCrew && s_aRadioCrew.Contains(characterUids[i]);
			bool officer = accounts && LF_PoliceUtils.IsOnDutyOfficer(accounts.GetAccount(accountUids[i]));
			if (!crew && !officer)
				continue;

			if (!s_aRadio)
				s_aRadio = new array<string>();

			s_aRadio.Insert(characterUids[i] + "|" + key);
			while (s_aRadio.Count() > MAX_SENT)
				s_aRadio.RemoveOrdered(0);

			heard++;
			if (s_bQuiet)
				continue;

			IEntity body = GetGame().GetPlayerManager().GetPlayerControlledEntity(playerIds[i]);
			if (body)
				LF_Dialogue.AnnounceToPlayer(playerIds[i], body, config.m_sRadioDialogue, key);
		}

		LF_Debug.Info(FEATURE, string.Format("radio '%1' said to %2 listener(s)", key, heard));
	}

	//------------------------------------------------------------------------------------------------
	//! The character's name for the tip-off: their account's active character, else the body they
	//! control, else a plain "an inmate".
	protected static string NameOf(string uid)
	{
		LF_PlayerAccountManager accounts = LF_PlayerAccountManager.GetInstance();
		if (accounts)
		{
			LF_PlayerAccount account = accounts.GetAccount(uid);
			if (account && account.GetActiveCharacter())
				return account.GetActiveCharacter().GetFullName();
		}

		LF_PlayerAccount found;
		IEntity body = LF_PoliceUtils.FindPlayerEntityByUid(uid, found);
		string name = LF_Utils.GetCharacterName(body);
		if (!name.IsEmpty())
			return name;

		return WidgetManager.Translate(UNKNOWN_NAME_KEY);
	}

	//------------------------------------------------------------------------------------------------
	//! Prep: one tip-off to every on-duty officer, one "help is coming" to each prisoner of the break.
	protected static void TellPrep()
	{
		array<string> prisoners = LF_PrisonBreakEvent.Prisoners();
		if (prisoners.IsEmpty())
		{
			LF_Debug.Info(FEATURE, "prep notice skipped: no prisoner counted for the break");
			return;
		}

		string names;
		foreach (string prisoner : prisoners)
		{
			if (!names.IsEmpty())
				names += ", ";

			names += NameOf(prisoner);
		}

		array<int> playerIds = {};
		array<string> accountUids = {};
		array<string> characterUids = {};
		Connected(playerIds, accountUids, characterUids);
		LF_PlayerAccountManager accounts = LF_PlayerAccountManager.GetInstance();
		int officers;
		int calmed;
		for (int i = 0; i < playerIds.Count(); i++)
		{
			if (prisoners.Contains(characterUids[i]))
			{
				Tell(playerIds[i], characterUids[i], HELP_KEY, "");
				calmed++;
				continue;
			}

			if (accounts && LF_PoliceUtils.IsOnDutyOfficer(accounts.GetAccount(accountUids[i])))
			{
				Tell(playerIds[i], characterUids[i], TIP_KEY, names);
				officers++;
			}
		}

		LF_Debug.Info(FEATURE, string.Format("prep notices: tip-off to %1 officer(s) naming '%2', help-is-coming to %3 prisoner(s)", officers, names, calmed));
	}

	//------------------------------------------------------------------------------------------------
	protected static void Tell(int playerId, string uid, string key, string argument)
	{
		if (!s_aSent)
			s_aSent = new array<string>();

		s_aSent.Insert(string.Format("%1|%2|%3", uid, key, argument));
		while (s_aSent.Count() > MAX_SENT)
			s_aSent.RemoveOrdered(0);

		if (s_bQuiet)
			return;

		LF_NotificationManagerComponent.NotifyPlayer(playerId, TITLE_KEY, key, NOTICE_SECONDS, LF_ENotificationType.POLICE_ALERT, argument);
	}

	//------------------------------------------------------------------------------------------------
	//! Escape: the jail siren (alarm kind `jail`, at the cell or the compound) and a dispatch call for the jailbreak.
	protected static void SoundEscape(string starterUid)
	{
		vector site = vector.Zero;
		if (LF_PrisonBreakCompound.IsCompoundBreak())
			LF_PrisonZone.ArrivalPoint(site);	// a compound break sounds at the compound (#5677)
		else if (LF_Jail.HasCell())
			site = LF_Jail.GetCellOrigin();

		// The starter's body, when they are in the world, so the call describes what they wear.
		LF_PlayerAccount found;
		IEntity body = LF_PoliceUtils.FindPlayerEntityByUid(starterUid, found);
		LF_DispatchRecord record = LF_Dispatch.Report(starterUid, body, LF_WantedReports.OFFENCE_JAILBREAK, site, -1, false, LF_JailBreak.ALARM_KIND);
		if (!record)
		{
			LF_Debug.Error(FEATURE, string.Format("escape dispatch call for %1 was not logged", starterUid));
			return;
		}

		s_sEscapeCaller = starterUid;

		LF_Debug.Info(FEATURE, string.Format("escape notice: jail siren and dispatch call #%1 for the jailbreak", record.m_iSequence));
	}
}

//------------------------------------------------------------------------------------------------
//! Self-start: the notice listens from the world's start, on the server only.
modded class LF_GameModeRoleplay
{
	//------------------------------------------------------------------------------------------------
	protected override void OnGameStart()
	{
		super.OnGameStart();
		LF_PrisonBreakNotice.EnsureSubscribed();
	}
}

//------------------------------------------------------------------------------------------------
//! World-end reset of LF_PrisonBreakNotice's statics (LF_StaticReset finds it by reflection).
class LF_PrisonBreakNotice_StaticResetHook : LF_StaticResetHook
{
	override string Owner()
	{
		return "LF_PrisonBreakNotice";
	}

	override void Apply()
	{
		LF_PrisonBreakNotice.ResetStatics();
	}
}

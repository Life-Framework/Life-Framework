//------------------------------------------------------------------------------------------------
//! "Call my crew" (#5309, BB-2 of #5215): the wall phone in the cell. A prisoner who is serving and
//! stands inside the cell pages every free member of their organisation: "<name> is in the cell at
//! the station jail and wants out." Free means online, not serving and not in restraints. The call
//! does not start the break; the crew starts it at the contact (LF_PrisonBreakContact).
//!
//! One call per prisoner per CALL_COOLDOWN_SECONDS, whatever it ended in. A prisoner with no
//! organisation (or no free member) hears "Nobody picks up."; with a break already in prep or
//! further on, the line is "Help is already coming." The page is a toast and, for a member who
//! carries a pager, a pager entry (LF_Pager). The decision is the server's; the client only asks.
class LF_JailCallCrew
{
	static const string FEATURE = "Jail";	// lf-fixed: the log tag, same as LF_Jail
	static const int CALL_COOLDOWN_SECONDS = 300;	// lf-fixed: design rule BB-2, one call per 5 minutes per prisoner
	static const float REACH = 4.0;	// lf-fixed: talking distance at the phone in metres
	static const float CELL_RADIUS_M = 8.0;	// lf-fixed: the placed cell's default confinement radius (LF_JailCellComponent)

	static const string LINE_NO_ANSWER = "#LF-JailCall_NoAnswer";
	static const string LINE_HELP_COMING = "#LF-JailCall_HelpComing";
	static const string LINE_SENT = "#LF-JailCall_Sent";
	static const string LINE_COOLDOWN = "#LF-JailCall_Cooldown";
	static const string LINE_NOT_IN_CELL = "#LF-JailCall_NotInCell";
	static const string LINE_NOT_SERVING = "#LF-JailCall_NotServing";
	static const string LINE_PAGE = "#LF-JailCall_Page";
	static const string LINE_PAGER = "#LF-JailCall_PagerLine";

	//! Result codes of Call. SENT, NO_ANSWER and HELP_COMING used the phone and start the cooldown.
	static const string RESULT_SENT = "sent";
	static const string RESULT_NO_ANSWER = "no-answer";
	static const string RESULT_HELP_COMING = "help-coming";
	static const string RESULT_COOLDOWN = "cooldown";
	static const string RESULT_NOT_IN_CELL = "not-in-cell";
	static const string RESULT_NOT_SERVING = "not-serving";
	static const string RESULT_BAD_INPUT = "bad-input";

	//! Prisoner key to the unix second of their last call.
	protected static ref map<string, int> s_mLast;
	//! Tests: the members online, and the pages Call sent (a test has no player to toast).
	protected static ref array<string> s_aOnlineForTests;
	protected static ref array<string> s_aPaged;

	//------------------------------------------------------------------------------------------------
	protected static map<string, int> Last()
	{
		if (!s_mLast)
			s_mLast = new map<string, int>();

		return s_mLast;
	}

	//------------------------------------------------------------------------------------------------
	static void ResetStatics()
	{
		s_mLast = null;
		s_aOnlineForTests = null;
		s_aPaged = null;
	}

	//------------------------------------------------------------------------------------------------
	//! Tests: these keys count as online and unrestrained; null reads the connected players.
	static void SetOnlineForTests(array<string> uids)
	{
		s_aOnlineForTests = uids;
		s_aPaged = new array<string>();
	}

	//------------------------------------------------------------------------------------------------
	//! The caller's in-game name on the page: the account's active character, never the account (the
	//! platform) name, which GetPlayerName falls back to when the body carries no identity (0.4.0 rounds #5255/#5258).
	//! \param fallback Used only when the account has no active character.
	static string CharacterNameOf(string uid, string fallback)
	{
		LF_PlayerAccountManager accounts = LF_PlayerAccountManager.GetInstance();
		if (accounts)
		{
			LF_PlayerAccount account = accounts.GetAccount(uid);
			if (account && account.GetActiveCharacter())
			{
				string name = account.GetActiveCharacter().GetFullName();
				if (!name.IsEmpty())
					return name;
			}
		}

		return fallback;
	}

	//------------------------------------------------------------------------------------------------
	//! Tests: the keys Call paged since SetOnlineForTests.
	static array<string> PagedForTests()
	{
		return s_aPaged;
	}

	//------------------------------------------------------------------------------------------------
	//! Pure: the player stands in the cell volume and at the phone.
	static bool InCell(vector user, vector cellOrigin, vector phone)
	{
		return vector.Distance(user, cellOrigin) <= CELL_RADIUS_M && vector.Distance(user, phone) <= REACH;
	}

	//------------------------------------------------------------------------------------------------
	//! Pure: seconds left of the cooldown at `now`; 0 when the prisoner may call.
	static int CooldownLeft(int now, int last)
	{
		if (last <= 0)
			return 0;

		return LF_Utils.MaxInt(0, last + CALL_COOLDOWN_SECONDS - now);
	}

	//------------------------------------------------------------------------------------------------
	//! Pure: the toast line key for a result.
	static string LineKey(string result)
	{
		if (result == RESULT_SENT)
			return LINE_SENT;
		if (result == RESULT_HELP_COMING)
			return LINE_HELP_COMING;
		if (result == RESULT_COOLDOWN)
			return LINE_COOLDOWN;
		if (result == RESULT_NOT_IN_CELL)
			return LINE_NOT_IN_CELL;
		if (result == RESULT_NOT_SERVING)
			return LINE_NOT_SERVING;

		return LINE_NO_ANSWER;
	}

	//------------------------------------------------------------------------------------------------
	//! The free members of the caller's organisation: not the caller, online, not serving and not in
	//! restraints. Fills `outUids` and, for a live player, `outPlayerIds` (same order; -1 in a test).
	static void FreeMembers(string callerUid, notnull array<string> outUids, notnull array<int> outPlayerIds)
	{
		outUids.Clear();
		outPlayerIds.Clear();
		LF_Organization org = LF_PrisonBreakEvent.OrgOf(callerUid);
		if (!org)
			return;

		array<string> members = {};
		LF_PrisonBreakEvent.MemberKeys(org, members);
		foreach (string uid : members)
		{
			if (uid == callerUid || LF_Jail.IsServing(uid))
				continue;

			if (s_aOnlineForTests)
			{
				if (s_aOnlineForTests.Find(uid) >= 0)
				{
					outUids.Insert(uid);
					outPlayerIds.Insert(-1);
				}

				continue;
			}

			int playerId = PlayerIdOf(uid);
			if (playerId <= 0)
				continue;

			IEntity body = GetGame().GetPlayerManager().GetPlayerControlledEntity(playerId);
			if (!body || LF_Restraint.IsRestrained(body))
				continue;

			outUids.Insert(uid);
			outPlayerIds.Insert(playerId);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! The connected player behind a character key, 0 when offline.
	protected static int PlayerIdOf(string uid)
	{
		if (!GetGame() || !GetGame().GetPlayerManager())
			return 0;

		array<int> playerIds = {};
		GetGame().GetPlayerManager().GetPlayers(playerIds);
		foreach (int playerId : playerIds)
		{
			if (LF_Utils.GetPlayerUID(playerId) == uid)
				return playerId;
		}

		return 0;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: the prisoner uses the phone. Checks the rules, stamps the cooldown for a call that went
	//! out and pages the free members. \return the result code; `pages` is how many were paged.
	static string Call(string callerUid, string callerName, bool inCell, int now, out int pages)
	{
		pages = 0;
		if (callerUid.IsEmpty())
		{
			LF_Debug.Error(FEATURE, "call my crew refused: no caller");
			return RESULT_BAD_INPUT;
		}

		if (!LF_Jail.IsServing(callerUid))
		{
			LF_Debug.Warn(FEATURE, string.Format("call my crew refused for %1: not serving", callerUid));
			return RESULT_NOT_SERVING;
		}

		if (!inCell)
		{
			LF_Debug.Warn(FEATURE, string.Format("call my crew refused for %1: outside the cell", callerUid));
			return RESULT_NOT_IN_CELL;
		}

		int last;
		if (Last().Find(callerUid, last) && CooldownLeft(now, last) > 0)
		{
			LF_Debug.Info(FEATURE, string.Format("call my crew refused for %1: cooldown, %2 s left", callerUid, CooldownLeft(now, last)));
			return RESULT_COOLDOWN;
		}

		Last().Set(callerUid, now);
		if (!LF_PrisonBreakEvent.OrgOf(callerUid))
		{
			LF_Debug.Info(FEATURE, string.Format("call my crew from %1: no organisation, nobody picks up", callerUid));
			return RESULT_NO_ANSWER;
		}

		if (LF_PrisonBreakEvent.Phase() != LF_EPrisonBreakPhase.NONE)
		{
			LF_Debug.Info(FEATURE, string.Format("call my crew from %1: a break is already under way", callerUid));
			return RESULT_HELP_COMING;
		}

		array<string> uids = {};
		array<int> playerIds = {};
		FreeMembers(callerUid, uids, playerIds);
		foreach (int i, string uid : uids)
		{
			Page(uid, playerIds[i], callerName);
			pages++;
		}

		if (pages == 0)
		{
			LF_Debug.Info(FEATURE, string.Format("call my crew from %1: no free member online, nobody picks up", callerUid));
			return RESULT_NO_ANSWER;
		}

		LF_Debug.Info(FEATURE, string.Format("call my crew from %1: %2 member(s) paged", callerUid, pages));
		return RESULT_SENT;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: one page. A toast to the player and, when they carry a pager, an entry on it.
	protected static void Page(string uid, int playerId, string callerName)
	{
		if (s_aPaged)
			s_aPaged.Insert(uid);

		if (playerId <= 0)
			return;

		LF_NotificationManagerComponent.NotifyPlayer(playerId, "#LF-JailCall_Title", LINE_PAGE, 10.0, LF_ENotificationType.INFO, callerName);

		array<LF_PagerComponent> pagers = {};
		array<int> ids = {playerId};
		LF_Pager.FindForPlayers(ids, pagers);
		string entry = LF_Pager.Entry(LF_Dispatch.ClockText(), LINE_PAGER, callerName);
		foreach (LF_PagerComponent pager : pagers)
		{
			pager.Receive(entry, LF_ServiceCallsConfig.PagerMessages());
		}
	}
}

//------------------------------------------------------------------------------------------------
//! The row on the cell phone: "Call my crew". Shown to anyone near the phone with the Police system
//! on; the server decides and answers with a toast, never a window.
class LF_JailCallCrewAction : ScriptedUserAction
{
	override bool CanBeShownScript(IEntity user)
	{
		return LF_Systems.IsEnabled("Police");
	}

	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (LF_Systems.Refuses("Police", "LF_JailCallCrewAction"))
			return;

		if (!Replication.IsServer() || !pOwnerEntity || !pUserEntity)
			return;

		string uid = LF_PrisonBreakEvent.KeyOf(pUserEntity);
		bool inCell = LF_Jail.HasCell() && LF_JailCallCrew.InCell(pUserEntity.GetOrigin(), LF_Jail.GetCellOrigin(), pOwnerEntity.GetOrigin());
		int now = LF_PrisonBreakEvent.Now();
		int pages;
		string result = LF_JailCallCrew.Call(uid, LF_JailCallCrew.CharacterNameOf(uid, LF_Utils.GetPlayerName(pUserEntity)), inCell, now, pages);
		LF_Utils.NotifyEntity(pUserEntity, LF_JailCallCrew.LineKey(result), "#LF-JailCall_Title", 6.0);
	}
}

//------------------------------------------------------------------------------------------------
//! World-end reset of LF_JailCallCrew's statics (LF_StaticReset finds it by reflection).
class LF_JailCallCrew_StaticResetHook : LF_StaticResetHook
{
	override string Owner()
	{
		return "LF_JailCallCrew";
	}

	override void Apply()
	{
		LF_JailCallCrew.ResetStatics();
	}
}

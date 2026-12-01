//------------------------------------------------------------------------------------------------
enum LF_EPrisonPhoneCall
{
	OK,
	NOT_PRISONER,
	USED,
	NO_FRIEND
}

//------------------------------------------------------------------------------------------------
//! Pure rules, for LOGIC use.
class LF_PrisonPhoneRules
{
	//------------------------------------------------------------------------------------------------
	//! A call needs a prisoner at the Correctional Center, no call made this stay and a friend who can
	//! take it. A refusal that made no call (no friend) does not spend the stay's call.
	static LF_EPrisonPhoneCall Check(bool atPrison, bool used, bool friendFree)
	{
		if (!atPrison)
			return LF_EPrisonPhoneCall.NOT_PRISONER;

		if (used)
			return LF_EPrisonPhoneCall.USED;

		if (!friendFree)
			return LF_EPrisonPhoneCall.NO_FRIEND;

		return LF_EPrisonPhoneCall.OK;
	}

	//------------------------------------------------------------------------------------------------
	//! The refusal line for a check that is not OK.
	static string RefusalKey(LF_EPrisonPhoneCall check)
	{
		if (check == LF_EPrisonPhoneCall.USED)
			return "#LF-PrisonPhone_Used";

		if (check == LF_EPrisonPhoneCall.NO_FRIEND)
			return "#LF-PrisonPhone_NoFriend";

		return "#LF-PrisonPhone_NotPrisoner";
	}
}

//------------------------------------------------------------------------------------------------
//! One prisoner who has made their call this stay. Plain values, keyed like the jail's records.
class LF_PrisonPhoneRow
{
	string m_sPlayerUid;

	//------------------------------------------------------------------------------------------------
	static LF_PrisonPhoneRow Create(string playerUid)
	{
		LF_PrisonPhoneRow row = new LF_PrisonPhoneRow();
		row.m_sPlayerUid = playerUid;
		return row;
	}
}

//------------------------------------------------------------------------------------------------
//! The visitor phone at the Correctional Center (#5665, DT-12 of docs/roadmap/next-release-0.5.0.md, P6).
//! A prisoner serving at the prison (LF_Custody tier PRISON) makes ONE call per stay to a friend's
//! pager: the friend is a free player online (not serving, not in restraints), chosen by the row the
//! prisoner picks at the phone (LF_PrisonPhoneAction, one row per candidate). The page is a toast and,
//! for a friend who carries a pager, a pager entry (LF_Pager), the same path as LF_JailCallCrew.
//! The server decides; the stay ends at release (LF_Jail.Complete or a jailbreak), which hands the
//! call back. The spent call is saved as the "prisonphone" section (LF_PrisonPhoneSavePayload), so a
//! restart does not give a second call.
class LF_PrisonPhone
{
	static const string FEATURE = "PrisonPhone";
	static const int MAX_SLOTS = 8;	// lf-fixed: rows a placed phone can carry, one per candidate

	protected static ref array<string> s_aUsed;
	//! Tests: the keys Call paged (a test has no player to toast).
	protected static ref array<string> s_aPaged;

	//------------------------------------------------------------------------------------------------
	static void ResetStatics()
	{
		s_aUsed = null;
		s_aPaged = null;
	}

	//------------------------------------------------------------------------------------------------
	protected static array<string> Used()
	{
		if (!s_aUsed)
			s_aUsed = new array<string>();

		return s_aUsed;
	}

	//------------------------------------------------------------------------------------------------
	//! Tests: start recording the pages Call sends.
	static void RecordPagesForTests()
	{
		s_aPaged = new array<string>();
	}

	//------------------------------------------------------------------------------------------------
	static array<string> PagedForTests()
	{
		return s_aPaged;
	}

	//------------------------------------------------------------------------------------------------
	protected static bool AtPrison(string playerUid)
	{
		return LF_Jail.IsServing(playerUid) && LF_Custody.GetTier(playerUid) == LF_ECustodyTier.PRISON;
	}

	//------------------------------------------------------------------------------------------------
	//! True once this prisoner has made their call this stay.
	static bool HasCalled(string playerUid)
	{
		return Used().Find(playerUid) >= 0;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: the prisoner's one call. `friendPlayerId` is the friend's connected player (-1 in a test,
	//! 0 for none). Pages the friend and spends the call only when the check passes.
	static LF_EPrisonPhoneCall Call(string callerUid, string callerName, string friendUid, int friendPlayerId)
	{
		bool friendFree = !friendUid.IsEmpty() && friendUid != callerUid && friendPlayerId != 0 && !LF_Jail.IsServing(friendUid);
		LF_EPrisonPhoneCall check = LF_PrisonPhoneRules.Check(AtPrison(callerUid), HasCalled(callerUid), friendFree);
		if (check != LF_EPrisonPhoneCall.OK)
		{
			LF_Debug.Info(FEATURE, string.Format("call refused for %1: %2", callerUid, typename.EnumToString(LF_EPrisonPhoneCall, check)));
			return check;
		}

		Used().Insert(callerUid);
		Page(friendUid, friendPlayerId, callerName);
		LF_Debug.Info(FEATURE, string.Format("%1 called the pager of %2", callerUid, friendUid));
		return LF_EPrisonPhoneCall.OK;
	}

	//------------------------------------------------------------------------------------------------
	//! A new stay starts with its call back: the sentence ended (release, bail, jailbreak).
	static void OnReleased(string playerUid)
	{
		int at = Used().Find(playerUid);
		if (at < 0)
			return;

		Used().Remove(at);
		LF_Debug.Info(FEATURE, string.Format("%1 released: the call is theirs again next stay", playerUid));
	}

	//------------------------------------------------------------------------------------------------
	static array<ref LF_PrisonPhoneRow> ExportAll()
	{
		array<ref LF_PrisonPhoneRow> rows = new array<ref LF_PrisonPhoneRow>();
		foreach (string uid : Used())
		{
			rows.Insert(LF_PrisonPhoneRow.Create(uid));
		}

		return rows;
	}

	//------------------------------------------------------------------------------------------------
	//! Replaces the store (idempotent). Rows with no account are skipped.
	//! \return Rows applied.
	static int ApplyAll(array<ref LF_PrisonPhoneRow> rows)
	{
		s_aUsed = new array<string>();
		if (!rows)
			return 0;

		foreach (LF_PrisonPhoneRow row : rows)
		{
			if (!row || row.m_sPlayerUid.IsEmpty())
			{
				LF_Debug.Warn(FEATURE, "load skipped a prison phone row with no account");
				continue;
			}

			if (s_aUsed.Find(row.m_sPlayerUid) < 0)
				s_aUsed.Insert(row.m_sPlayerUid);
		}

		return s_aUsed.Count();
	}

	//------------------------------------------------------------------------------------------------
	//! The players listed on the phone's rows, in player id order: every connected player but the caller.
	//! Built from the replicated player list alone, so the client's row names and the server's pick agree
	//! (sentences exist only on the server; a prisoner or an absent friend is refused by Call, which spends
	//! nothing). Fills `outPlayerIds` and `outNames` (same order).
	static void Candidates(int callerPlayerId, notnull array<int> outPlayerIds, notnull array<string> outNames)
	{
		outPlayerIds.Clear();
		outNames.Clear();
		if (!GetGame() || !GetGame().GetPlayerManager())
			return;

		array<int> playerIds = {};
		GetGame().GetPlayerManager().GetPlayers(playerIds);
		playerIds.Sort();
		foreach (int playerId : playerIds)
		{
			if (playerId == callerPlayerId)
				continue;

			outPlayerIds.Insert(playerId);
			outNames.Insert(GetGame().GetPlayerManager().GetPlayerName(playerId));
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Server: one page. A toast to the friend and, when they carry a pager, an entry on it.
	protected static void Page(string uid, int playerId, string callerName)
	{
		if (s_aPaged)
			s_aPaged.Insert(uid);

		if (playerId <= 0)
			return;

		LF_NotificationManagerComponent.NotifyPlayer(playerId, "#LF-PrisonPhone_Title", "#LF-PrisonPhone_Page", 10.0, LF_ENotificationType.INFO, callerName);

		array<LF_PagerComponent> pagers = {};
		array<int> ids = {playerId};
		LF_Pager.FindForPlayers(ids, pagers);
		string entry = LF_Pager.Entry(LF_Dispatch.ClockText(), "#LF-PrisonPhone_PagerLine", callerName);
		foreach (LF_PagerComponent pager : pagers)
		{
			pager.Receive(entry, LF_ServiceCallsConfig.PagerMessages());
		}
	}
}

//------------------------------------------------------------------------------------------------
//! One row at the visitor phone per candidate friend: "Call <name>". The row's slot is config on the
//! placed action; it shows only while a free player stands in that slot. The server re-reads the
//! candidates when the row is used and decides; the client sends nothing.
class LF_PrisonPhoneAction : ScriptedUserAction
{
	[Attribute("0", UIWidgets.EditBox, desc: "Which candidate friend (0 to 7, in player id order) this row calls.")]
	protected int m_iSlot;

	//------------------------------------------------------------------------------------------------
	//! The player behind this row. Client and server both build the list from the player manager, so
	//! the name on the row is the player the server calls.
	protected bool SlotFriend(int callerPlayerId, out int playerId, out string name)
	{
		array<int> playerIds = {};
		array<string> names = {};
		LF_PrisonPhone.Candidates(callerPlayerId, playerIds, names);
		if (m_iSlot < 0 || m_iSlot >= playerIds.Count())
			return false;

		playerId = playerIds[m_iSlot];
		name = names[m_iSlot];
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBeShownScript(IEntity user)
	{
		if (!LF_Systems.IsEnabled("Police"))
			return false;

		string name;
		int playerId;
		return SlotFriend(SCR_PlayerController.GetLocalPlayerId(), playerId, name);
	}

	//------------------------------------------------------------------------------------------------
	override bool GetActionNameScript(out string outName)
	{
		outName = WidgetManager.Translate("#LF-PrisonPhone_Call", "...");
		string name;
		int playerId;
		if (SlotFriend(SCR_PlayerController.GetLocalPlayerId(), playerId, name))
			outName = WidgetManager.Translate("#LF-PrisonPhone_Call", name);

		return true;
	}

	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (LF_Systems.Refuses("Police", "LF_PrisonPhoneAction"))
			return;

		if (!Replication.IsServer() || !pUserEntity)
			return;

		string callerUid = LF_Utils.GetPlayerUid(pUserEntity);
		if (callerUid.IsEmpty())
			return;

		string friendName;
		int friendPlayerId;
		if (!SlotFriend(GetGame().GetPlayerManager().GetPlayerIdFromControlledEntity(pUserEntity), friendPlayerId, friendName))
		{
			LF_Utils.NotifyEntity(pUserEntity, LF_PrisonPhoneRules.RefusalKey(LF_EPrisonPhoneCall.NO_FRIEND), "#LF-PrisonPhone_Title", 5.0);
			return;
		}

		LF_EPrisonPhoneCall result = LF_PrisonPhone.Call(callerUid, LF_Utils.GetPlayerName(pUserEntity), LF_Utils.GetPlayerUID(friendPlayerId), friendPlayerId);
		if (result == LF_EPrisonPhoneCall.OK)
			LF_Utils.NotifyEntity(pUserEntity, "#LF-PrisonPhone_Sent", "#LF-PrisonPhone_Title", 6.0, friendName);
		else
			LF_Utils.NotifyEntity(pUserEntity, LF_PrisonPhoneRules.RefusalKey(result), "#LF-PrisonPhone_Title", 5.0);
	}
}

//------------------------------------------------------------------------------------------------
//! World-end reset of LF_PrisonPhone's statics (LF_StaticReset finds it by reflection).
class LF_PrisonPhone_StaticResetHook : LF_StaticResetHook
{
	override string Owner()
	{
		return "LF_PrisonPhone";
	}

	override void Apply()
	{
		LF_PrisonPhone.ResetStatics();
	}
}

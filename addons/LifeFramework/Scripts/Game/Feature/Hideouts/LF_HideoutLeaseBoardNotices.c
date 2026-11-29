// LF_HideoutLeaseBoardNotices.c - what the gang hears about its rent (#5408, follow-up of #5293).
// Every rent sweep that charges, falls short or ends a lease toasts each online member and repaints
// their gang ledger, so the fund they see is the fund that is left and an eviction never comes unseen.
// Server only; nothing here persists.
//------------------------------------------------------------------------------------------------

//------------------------------------------------------------------------------------------------
class LF_HideoutRentNotices
{
	static const string FEATURE = "HideoutRent";
	static const string TITLE = "#LF-HideoutLease_Title";
	static const string KEY_PAID = "#LF-HideoutRent_Paid";
	static const string KEY_UNPAID = "#LF-HideoutRent_Unpaid";
	static const string KEY_UNPAID_PART = "#LF-HideoutRent_UnpaidPart";
	static const string KEY_EVICTED = "#LF-HideoutRent_Evicted";
	static const float MEMBER_SECONDS = 10.0;	// lf-fixed: a rent notice stays long enough to read once

	//! The last notice and how many were raised since the reset (tests read them; no players needed).
	protected static string s_sLastKey;
	protected static string s_sLastArg;
	protected static int s_iRaised;

	//------------------------------------------------------------------------------------------------
	static void ResetStatics()
	{
		s_sLastKey = "";
		s_sLastArg = "";
		s_iRaised = 0;
	}

	//------------------------------------------------------------------------------------------------
	static string LastKey()
	{
		return s_sLastKey;
	}

	//------------------------------------------------------------------------------------------------
	static string LastArg()
	{
		return s_sLastArg;
	}

	//------------------------------------------------------------------------------------------------
	static int Raised()
	{
		return s_iRaised;
	}

	//------------------------------------------------------------------------------------------------
	//! A day's rent (and any owed days) was taken from the fund.
	static void Paid(LF_Organization org, int taken)
	{
		if (!org)
			return;

		Raise(org, KEY_PAID, Pack(LF_MoneyFormat.FormatMoney(taken), LF_MoneyFormat.FormatMoney(org.GetFund()), "", ""), LF_ENotificationType.INFO);
	}

	//------------------------------------------------------------------------------------------------
	//! The fund fell short: `owedAmount` (`owedDays` days) is carried to the next sweep.
	static void Unpaid(LF_Organization org, int taken, int owedAmount, int owedDays, int limit)
	{
		if (!org)
			return;

		// %4 is what this sweep did take: a fund that paid the oldest owed day but not today's.
		string key = KEY_UNPAID;
		if (taken > 0)
			key = KEY_UNPAID_PART;

		Raise(org, key, Pack(LF_MoneyFormat.FormatMoney(owedAmount), owedDays.ToString(), limit.ToString(), LF_MoneyFormat.FormatMoney(taken)), LF_ENotificationType.WARNING);
	}

	//------------------------------------------------------------------------------------------------
	//! The owed days reached the limit and the hideout was released.
	static void Evicted(LF_Organization org)
	{
		if (!org)
			return;

		Raise(org, KEY_EVICTED, "", LF_ENotificationType.WARNING);
	}

	//------------------------------------------------------------------------------------------------
	//! Server: repaints the gang ledger of every online member (a board lease took the first day).
	//! \return Members whose ledger was sent.
	static int RefreshLedgers(LF_Organization org)
	{
		if (!org || !Replication.IsServer() || !GetGame() || !GetGame().GetPlayerManager())
			return 0;

		PlayerManager players = GetGame().GetPlayerManager();
		array<int> playerIds = {};
		players.GetPlayers(playerIds);
		int sent;
		foreach (int playerId : playerIds)
		{
			SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(players.GetPlayerControlledEntity(playerId));
			if (!character || !org.IsMember(LF_Hideout.CharacterIdOf(character)))
				continue;

			character.LF_RefreshOrganizationLedger();
			sent++;
		}

		return sent;
	}

	//------------------------------------------------------------------------------------------------
	//! A packed toast argument ("~a|b|c|d") that fills %1 to %4 (LF_NotificationManagerComponent).
	protected static string Pack(string a, string b, string c, string d)
	{
		string sep = LF_JobPayParts.PACKED_SEP;
		return LF_JobPayParts.PACKED_MARK + a + sep + b + sep + c + sep + d;
	}

	//------------------------------------------------------------------------------------------------
	protected static void Raise(notnull LF_Organization org, string key, string arg, LF_ENotificationType type)
	{
		s_iRaised++;
		s_sLastKey = key;
		s_sLastArg = arg;
		if (!Replication.IsServer() || !GetGame() || !GetGame().GetPlayerManager())
			return;

		PlayerManager players = GetGame().GetPlayerManager();
		array<int> playerIds = {};
		players.GetPlayers(playerIds);
		int told;
		foreach (int playerId : playerIds)
		{
			SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(players.GetPlayerControlledEntity(playerId));
			if (!character || !org.IsMember(LF_Hideout.CharacterIdOf(character)))
				continue;

			LF_NotificationManagerComponent.NotifyPlayer(playerId, TITLE, key, MEMBER_SECONDS, type, arg);
			character.LF_RefreshOrganizationLedger();
			told++;
		}

		LF_Debug.Info(FEATURE, string.Format("rent notice %1 to %2 member(s) of %3", key, told, org.GetId()));
	}
}

//------------------------------------------------------------------------------------------------
//! World-end reset of LF_HideoutRentNotices's statics (LF_StaticReset finds it by reflection).
class LF_HideoutRentNotices_StaticResetHook : LF_StaticResetHook
{
	override string Owner()
	{
		return "LF_HideoutRentNotices";
	}

	override void Apply()
	{
		LF_HideoutRentNotices.ResetStatics();
	}
}

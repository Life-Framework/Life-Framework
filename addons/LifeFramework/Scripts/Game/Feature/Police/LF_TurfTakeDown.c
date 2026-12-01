//------------------------------------------------------------------------------------------------
//! Why a take-down did or did not happen (#5682).
enum LF_ETurfTakeDown
{
	TAKEN,		//!< The flag came down; the pole is neutral
	NOT_OFFICER,	//!< The player is not an officer on duty
	NOT_HELD,	//!< Nobody holds the pole: no flag to take down
	OWN_GANG,	//!< The officer's own organisation holds the pole
	OUT_OF_RANGE	//!< The officer is not inside the pole's radius (LF_TurfTakeDownAction)
}

//------------------------------------------------------------------------------------------------
//! LF_TurfTakeDown.c: an officer on duty takes a gang's flag down from a held turf pole (#5682, turf
//! chapter #5645, D17). The pole goes neutral (no holder, no raise progress) and the officer earns the
//! $100 take-down bonus through LF_DutyBonus, so it is paid at clock-out and never past the rank's
//! hourly cap. A neutral pole has no flag, so one raise pays one take-down; the next payout needs a
//! new raise. An officer cannot take down the flag of their own organisation for pay. The turf save
//! section reads the holders at save time, so the neutral pole stays neutral after a restart.
class LF_TurfTakeDown
{
	static const string FEATURE = "TurfTakeDown";

	protected static int s_iTakeDowns;

	//------------------------------------------------------------------------------------------------
	static void ResetStatics()
	{
		s_iTakeDowns = 0;
	}

	//------------------------------------------------------------------------------------------------
	//! Flags taken down since the last reset.
	static int TakeDowns()
	{
		return s_iTakeDowns;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: the officer with this account uid takes the pole's flag down now.
	static LF_ETurfTakeDown TakeDownUid(string uid, string poleId, out int paid)
	{
		paid = 0;
		LF_PlayerAccount account;
		LF_PlayerAccountManager accounts = LF_PlayerAccountManager.GetInstance();
		if (accounts && !uid.IsEmpty())
			account = accounts.GetAccount(uid);

		return TakeDownAt(account, poleId, System.GetUnixTime(), paid);
	}

	//------------------------------------------------------------------------------------------------
	//! Takes the pole's flag down for this account at unix second `now` (server).
	//! \param[out] paid The bonus added to the officer's pending duty pay (0 when refused or capped).
	static LF_ETurfTakeDown TakeDownAt(LF_PlayerAccount account, string poleId, int now, out int paid)
	{
		paid = 0;
		if (!Replication.IsServer())
			return LF_ETurfTakeDown.NOT_OFFICER;

		if (!account || !account.IsOnDuty() || account.GetFaction() != LF_Faction.POLICE)
		{
			string who = "nobody";
			if (account)
				who = account.GetPersistentId();

			LF_Debug.Info(FEATURE, string.Format("take-down refused at %1: %2 is not an officer on duty", poleId, who));
			return LF_ETurfTakeDown.NOT_OFFICER;
		}

		LF_SiteHoldState state = LF_TurfPoles.StateOf(poleId);
		if (!state || state.m_sHolderOrgId.IsEmpty())
		{
			LF_Debug.Info(FEATURE, string.Format("take-down refused at %1 for %2: nobody holds the pole", poleId, account.GetPersistentId()));
			return LF_ETurfTakeDown.NOT_HELD;
		}

		string holder = state.m_sHolderOrgId;
		if (holder == OrgIdOf(account))
		{
			LF_Debug.Warn(FEATURE, string.Format("take-down refused at %1 for %2: the officer's own organisation %3 holds it", poleId, account.GetPersistentId(), holder));
			return LF_ETurfTakeDown.OWN_GANG;
		}

		state.m_sHolderOrgId = "";
		state.m_fHoldSeconds = 0;
		state.m_fHoldPoints = 0;
		state.m_sCapturerOrgId = "";
		state.m_fCaptureProgress = 0;
		s_iTakeDowns++;
		paid = LF_DutyBonus.AwardAt(account, LF_DutyBonusKind.TURF_TAKEDOWN, now);
		LF_Debug.Info(FEATURE, string.Format("flag taken down pole=%1 holder=%2 officer=%3 paid=$%4", poleId, holder, account.GetPersistentId(), paid));
		return LF_ETurfTakeDown.TAKEN;
	}

	//------------------------------------------------------------------------------------------------
	//! The organisation of the account's active character (character-id keyspace), "" for none.
	protected static string OrgIdOf(LF_PlayerAccount account)
	{
		LF_PlayerCharacter character = account.GetActiveCharacter();
		if (!character)
			return "";

		LF_Organization org = LF_OrganizationManager.GetByCharacter(character.GetId());
		if (!org)
			return "";

		return org.GetId();
	}
}

//------------------------------------------------------------------------------------------------
//! World-end reset of LF_TurfTakeDown's statics (LF_StaticReset finds it by reflection).
class LF_TurfTakeDown_StaticResetHook : LF_StaticResetHook
{
	override string Owner()
	{
		return "LF_TurfTakeDown";
	}

	override void Apply()
	{
		LF_TurfTakeDown.ResetStatics();
	}
}

// LF_HideoutLeaseBoard.c - the lease board inside a hideout (#5293, HO-2). A physical board answers
// with three action rows: lease for the daily rent, give up the lease (asked twice, #5408), read the
// lease (the full-screen lease paper, LF_HideoutLeaseBoardPaper.c). The server does every check
// (LF_OrgHideoutLease, LF_HideoutRent) and answers with a toast or the paper; nothing is replicated.
//------------------------------------------------------------------------------------------------

//------------------------------------------------------------------------------------------------
class LF_HideoutLeaseBoardComponentClass : ScriptComponentClass
{
}

//------------------------------------------------------------------------------------------------
//! Marks the board and names the hideout it leases. The id is world data (the board's layer entry),
//! never core script.
class LF_HideoutLeaseBoardComponent : ScriptComponent
{
	[Attribute("", UIWidgets.EditBox, "Hideout id this board leases (the id of the hideout's LF_HideoutDoorComponent)")]
	protected string m_sHideoutId;

	//------------------------------------------------------------------------------------------------
	string GetHideoutId()
	{
		return m_sHideoutId;
	}

	//------------------------------------------------------------------------------------------------
	//! The hideout id of the board `owner`, or "" (logged) when it has no board component or no id.
	static string HideoutIdOf(IEntity owner)
	{
		if (!owner)
			return "";

		LF_HideoutLeaseBoardComponent board = LF_HideoutLeaseBoardComponent.Cast(owner.FindComponent(LF_HideoutLeaseBoardComponent));
		if (!board || board.GetHideoutId().IsEmpty())
		{
			LF_Debug.Error(LF_HideoutLeaseBoard.FEATURE, string.Format("lease board %1 names no hideout", owner));
			return "";
		}

		return board.GetHideoutId();
	}
}

//------------------------------------------------------------------------------------------------
//! Server answers of the board's three rows.
class LF_HideoutLeaseBoard
{
	static const string FEATURE = "HideoutLeaseBoard";
	static const string TITLE = "#LF-HideoutLease_Title";
	static const string KEY_AT_CAP = "#LF-HideoutLease_AtCap";
	static const float TOAST_SECONDS = 6.0;	// lf-fixed: toast display time, not a balance knob
	static const int CONFIRM_SECONDS = 10;	// lf-fixed: how long a "Give up the lease" ask waits for the second press

	//! "characterId|hideoutId" -> unix second of the first "Give up the lease" press.
	protected static ref map<string, int> s_mGiveUpAsks;

	//------------------------------------------------------------------------------------------------
	//! Server: `user` leases the board's hideout for their gang.
	static bool LeaseAt(IEntity board, IEntity user)
	{
		string hideoutId = LF_HideoutLeaseBoardComponent.HideoutIdOf(board);
		string characterId = LF_Hideout.CharacterIdOf(user);
		if (hideoutId.IsEmpty() || characterId.IsEmpty())
			return false;

		// A mistyped id would bill a site with no door: lease only a registered base door.
		if (!LF_Places.Find(LF_Hideout.PLACE_KIND_BASE_DOOR, hideoutId))
		{
			LF_Debug.Error(FEATURE, string.Format("lease board %1 names hideout %2, which has no base door; lease refused", board, hideoutId));
			return false;
		}

		if (!LF_OrgHideoutLease.Lease(characterId, hideoutId))
		{
			LF_Debug.Info(FEATURE, string.Format("board lease refused hideout=%1 character=%2", hideoutId, characterId));
			// The amount the fund must hold: the first day plus any days an earlier lease left owed.
			int cost = LF_OrgConfig.HideoutRentPerDay();
			LF_Organization org = LF_OrganizationManager.GetByCharacter(characterId);
			if (org)
				cost = LF_HideoutRent.LeaseCost(org.GetId());

			if (org && LF_Hideout.AtBaseLeaseCap(org.GetId(), hideoutId))
				LF_Utils.NotifyEntity(user, KEY_AT_CAP, TITLE, TOAST_SECONDS, LF_Hideout.MAX_BASE_LEASES.ToString());
			else
				LF_Utils.NotifyEntity(user, "#LF-HideoutLease_LeaseRefused", TITLE, TOAST_SECONDS, cost.ToString());

			return false;
		}

		LF_Utils.NotifyEntity(user, "#LF-HideoutLease_Leased", TITLE, TOAST_SECONDS, LF_OrgConfig.HideoutRentPerDay().ToString());
		// The first day came out of the fund: every member's open ledger shows what is left.
		LF_HideoutRentNotices.RefreshLedgers(LF_OrganizationManager.GetByCharacter(characterId));
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: `user` gives the board's hideout back. The first press only asks; a second press of the
	//! same row within CONFIRM_SECONDS ends the lease (#5408). A refusal clears the pending ask.
	static bool GiveUpAt(IEntity board, IEntity user, int nowUnix = 0)
	{
		string hideoutId = LF_HideoutLeaseBoardComponent.HideoutIdOf(board);
		string characterId = LF_Hideout.CharacterIdOf(user);
		if (hideoutId.IsEmpty() || characterId.IsEmpty())
			return false;

		int now = nowUnix;
		if (now <= 0)
			now = System.GetUnixTime();

		// Only a holder who may give it up is asked; anyone else is refused at once and leaves no ask behind.
		if (!MayGiveUp(characterId, hideoutId))
		{
			LF_Utils.NotifyEntity(user, "#LF-HideoutLease_GiveUpRefused", TITLE, TOAST_SECONDS);
			return false;
		}

		if (!ConfirmGiveUp(characterId, hideoutId, now))
		{
			LF_Debug.Info(FEATURE, string.Format("give up asked hideout=%1 character=%2; waiting for the second press", hideoutId, characterId));
			LF_Utils.NotifyEntity(user, "#LF-HideoutLease_GiveUpConfirm", TITLE, TOAST_SECONDS, CONFIRM_SECONDS.ToString());
			return false;
		}

		if (!LF_OrgHideoutLease.Release(characterId, hideoutId))
		{
			LF_Utils.NotifyEntity(user, "#LF-HideoutLease_GiveUpRefused", TITLE, TOAST_SECONDS);
			return false;
		}

		LF_Utils.NotifyEntity(user, "#LF-HideoutLease_GivenUp", TITLE, TOAST_SECONDS);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! The checks LF_OrgHideoutLease.Release makes, without releasing: the character's organization
	//! holds this lease and their rank may buy.
	static bool MayGiveUp(string characterId, string hideoutId)
	{
		LF_Organization org = LF_OrganizationManager.GetByCharacter(characterId);
		if (!org || !org.Allows(characterId, LF_EOrganizationPermission.BUY_UPGRADE))
			return false;

		return LF_OrgHideoutLease.StateFor(org.GetId(), hideoutId) == LF_EOrgLease.OURS;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: true when this press confirms an ask the same character made for the same hideout less
	//! than CONFIRM_SECONDS ago (the ask is used up); otherwise records this press as the ask.
	static bool ConfirmGiveUp(string characterId, string hideoutId, int now)
	{
		if (!s_mGiveUpAsks)
			s_mGiveUpAsks = new map<string, int>();

		string key = characterId + "|" + hideoutId;
		int askedAt;
		if (s_mGiveUpAsks.Find(key, askedAt) && now >= askedAt && now - askedAt <= CONFIRM_SECONDS)
		{
			s_mGiveUpAsks.Remove(key);
			return true;
		}

		s_mGiveUpAsks.Set(key, now);
		return false;
	}

	//------------------------------------------------------------------------------------------------
	static void ResetStatics()
	{
		s_mGiveUpAsks = null;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: what the lease paper of the board's hideout says right now. Null when the board names
	//! no hideout (logged).
	static LF_HideoutLeaseTerms TermsAt(IEntity board, int nowUnix = 0)
	{
		string hideoutId = LF_HideoutLeaseBoardComponent.HideoutIdOf(board);
		if (hideoutId.IsEmpty())
			return null;

		int now = nowUnix;
		if (now <= 0)
			now = System.GetUnixTime();

		LF_HideoutLeaseTerms terms = new LF_HideoutLeaseTerms();
		terms.m_sHideoutId = hideoutId;
		terms.m_iRentPerDay = LF_OrgConfig.HideoutRentPerDay();
		terms.m_iOwedLimit = LF_OrgConfig.HideoutRentUnpaidDays();
		LF_Organization holder = LF_OrganizationManager.Get(LF_Hideout.GetOwner(hideoutId));
		if (!holder)
			return terms;

		terms.m_sHolderName = holder.GetName();
		LF_HideoutRentState rent = LF_HideoutRent.Find(hideoutId);
		if (rent)
		{
			terms.m_iHoursPaid = LF_Utils.MaxInt(0, rent.m_iPaidUntil - now) / 3600;
			terms.m_iOwedDays = rent.m_iUnpaidDays;
		}

		return terms;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: `user` reads the lease: the paper opens full screen on their machine.
	static bool ReadAt(IEntity board, IEntity user, int nowUnix = 0)
	{
		LF_HideoutLeaseTerms terms = TermsAt(board, nowUnix);
		if (!terms || !user || !GetGame() || !GetGame().GetPlayerManager())
			return false;

		int playerId = GetGame().GetPlayerManager().GetPlayerIdFromControlledEntity(user);
		SCR_PlayerController controller = SCR_PlayerController.Cast(GetGame().GetPlayerManager().GetPlayerController(playerId));
		if (!controller)
		{
			LF_Debug.Warn(FEATURE, string.Format("lease paper of %1 not sent: %2 has no player controller", terms.m_sHideoutId, user));
			return false;
		}

		RplComponent rpl = LF_Component<RplComponent>.Find(board);
		RplId boardId = RplId.Invalid();
		if (rpl)
			boardId = rpl.Id();

		controller.LF_SendLeasePaper(boardId, terms);
		LF_Debug.Info(FEATURE, string.Format("lease paper of %1 read by player %2", terms.m_sHideoutId, playerId));
		return true;
	}
}

//------------------------------------------------------------------------------------------------
//! What a lease paper prints. Built on the server, sent as plain values, printed on the client.
class LF_HideoutLeaseTerms : Managed
{
	string m_sHideoutId;
	//! The holding gang's name; empty while the hideout is free to lease.
	string m_sHolderName;
	int m_iRentPerDay;
	int m_iHoursPaid;
	int m_iOwedDays;
	int m_iOwedLimit;

	//------------------------------------------------------------------------------------------------
	bool IsHeld()
	{
		return !m_sHolderName.IsEmpty();
	}
}

//------------------------------------------------------------------------------------------------
//! World-end reset of LF_HideoutLeaseBoard's statics (LF_StaticReset finds it by reflection).
class LF_HideoutLeaseBoard_StaticResetHook : LF_StaticResetHook
{
	override string Owner()
	{
		return "LF_HideoutLeaseBoard";
	}

	override void Apply()
	{
		LF_HideoutLeaseBoard.ResetStatics();
	}
}

//------------------------------------------------------------------------------------------------
//! Shared shape of the three rows: shown within reach while hideouts are on; the server copy acts.
class LF_HideoutLeaseBoardAction : ScriptedUserAction
{
	static const float REACH_M = 3.0;	// lf-fixed: arm's reach of a board

	//------------------------------------------------------------------------------------------------
	override bool CanBeShownScript(IEntity user)
	{
		return user && GetOwner() && LF_Systems.IsEnabled(LF_Hideout.SYSTEM) && vector.Distance(user.GetOrigin(), GetOwner().GetOrigin()) <= REACH_M;
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBePerformedScript(IEntity user)
	{
		return user && GetOwner();
	}

	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (!Replication.IsServer() || !pOwnerEntity || !pUserEntity)
			return;

		// The desk's gates: organizations switched off, and a rate limit (Admit).
		if (LF_Systems.Refuses(LF_OrgRules.SYSTEM, "organization lease board"))
			return;

		if (!Admit(pUserEntity))
			return;

		Act(pOwnerEntity, pUserEntity);
	}

	//------------------------------------------------------------------------------------------------
	//! Rows that change the lease spend from the PURCHASE rate bucket, as the desk does.
	protected bool Admit(IEntity user)
	{
		return LF_OrgLedgerGate.AdmitCharacter(user, "lease board");
	}

	//------------------------------------------------------------------------------------------------
	protected void Act(IEntity board, IEntity user);
}

//------------------------------------------------------------------------------------------------
class LF_HideoutLeaseBoardLeaseAction : LF_HideoutLeaseBoardAction
{
	//------------------------------------------------------------------------------------------------
	override protected void Act(IEntity board, IEntity user)
	{
		LF_HideoutLeaseBoard.LeaseAt(board, user);
	}

	//------------------------------------------------------------------------------------------------
	override bool GetActionNameScript(out string outName)
	{
		outName = LF_Terms.Text("#LF-HideoutLease_Lease", LF_OrgConfig.HideoutRentPerDay().ToString());
		return true;
	}
}

//------------------------------------------------------------------------------------------------
class LF_HideoutLeaseBoardGiveUpAction : LF_HideoutLeaseBoardAction
{
	//------------------------------------------------------------------------------------------------
	override protected void Act(IEntity board, IEntity user)
	{
		LF_HideoutLeaseBoard.GiveUpAt(board, user);
	}

	//------------------------------------------------------------------------------------------------
	override bool GetActionNameScript(out string outName)
	{
		outName = "#LF-HideoutLease_GiveUp";
		return true;
	}
}

//------------------------------------------------------------------------------------------------
class LF_HideoutLeaseBoardReadAction : LF_HideoutLeaseBoardAction
{
	//------------------------------------------------------------------------------------------------
	override protected void Act(IEntity board, IEntity user)
	{
		LF_HideoutLeaseBoard.ReadAt(board, user);
	}

	//------------------------------------------------------------------------------------------------
	//! Reading spends from the shared board-read limit, not the purchase bucket.
	override protected bool Admit(IEntity user)
	{
		int playerId = GetGame().GetPlayerManager().GetPlayerIdFromControlledEntity(user);
		return LF_BoardProviders.AllowReadAt(playerId, System.GetTickCount());
	}

	//------------------------------------------------------------------------------------------------
	override bool GetActionNameScript(out string outName)
	{
		outName = "#LF-HideoutLease_Read";
		return true;
	}
}

// LF_HideoutLeaseBoard.c - the lease board inside a hideout (#5293, HO-2). A physical board answers
// with three action rows: lease for the daily rent, give up the lease, read the lease. The server does
// every check (LF_OrgHideoutLease, LF_HideoutRent) and answers with a toast; nothing is replicated.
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
	static const float TOAST_SECONDS = 6.0;	// lf-fixed: toast display time, not a balance knob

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
			LF_Utils.NotifyEntity(user, "#LF-HideoutLease_LeaseRefused", TITLE, TOAST_SECONDS, LF_OrgConfig.HideoutRentPerDay().ToString());
			return false;
		}

		LF_Utils.NotifyEntity(user, "#LF-HideoutLease_Leased", TITLE, TOAST_SECONDS, LF_OrgConfig.HideoutRentPerDay().ToString());
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: `user` gives the board's hideout back.
	static bool GiveUpAt(IEntity board, IEntity user)
	{
		string hideoutId = LF_HideoutLeaseBoardComponent.HideoutIdOf(board);
		string characterId = LF_Hideout.CharacterIdOf(user);
		if (hideoutId.IsEmpty() || characterId.IsEmpty())
			return false;

		if (!LF_OrgHideoutLease.Release(characterId, hideoutId))
		{
			LF_Utils.NotifyEntity(user, "#LF-HideoutLease_GiveUpRefused", TITLE, TOAST_SECONDS);
			return false;
		}

		LF_Utils.NotifyEntity(user, "#LF-HideoutLease_GivenUp", TITLE, TOAST_SECONDS);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: `user` reads the lease: who holds it, how long the rent is paid for, unpaid days.
	static void ReadAt(IEntity board, IEntity user, int nowUnix = 0)
	{
		string hideoutId = LF_HideoutLeaseBoardComponent.HideoutIdOf(board);
		if (hideoutId.IsEmpty())
			return;

		int now = nowUnix;
		if (now <= 0)
			now = System.GetUnixTime();

		string holderId = LF_Hideout.GetOwner(hideoutId);
		LF_Organization holder = LF_OrganizationManager.Get(holderId);
		if (!holder)
		{
			LF_Utils.NotifyEntity(user, "#LF-HideoutLease_Free", TITLE, TOAST_SECONDS, LF_OrgConfig.HideoutRentPerDay().ToString());
			return;
		}

		LF_Utils.NotifyEntity(user, "#LF-HideoutLease_Holder", TITLE, TOAST_SECONDS, holder.GetName());
		LF_HideoutRentState rent = LF_HideoutRent.Find(hideoutId);
		if (!rent)
			return;

		int hoursLeft = LF_Utils.MaxInt(0, rent.m_iPaidUntil - now) / 3600;
		LF_Utils.NotifyEntity(user, "#LF-HideoutLease_PaidFor", TITLE, TOAST_SECONDS, hoursLeft.ToString());
		LF_Utils.NotifyEntity(user, "#LF-HideoutLease_Unpaid", TITLE, TOAST_SECONDS, rent.m_iUnpaidDays.ToString());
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

		// The desk's gates: organizations switched off, and the PURCHASE rate bucket.
		if (LF_Systems.Refuses(LF_OrgRules.SYSTEM, "organization lease board"))
			return;

		if (!LF_OrgLedgerGate.AdmitCharacter(pUserEntity, "lease board"))
			return;

		Act(pOwnerEntity, pUserEntity);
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
	override bool GetActionNameScript(out string outName)
	{
		outName = "#LF-HideoutLease_Read";
		return true;
	}
}

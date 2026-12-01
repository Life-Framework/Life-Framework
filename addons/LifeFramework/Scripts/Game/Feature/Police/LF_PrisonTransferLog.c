// LF_PrisonTransferLog.c - the transfer log at the station duty desk (#5657).
// The one paperwork screen of the van run: the server sends the prisoners awaiting a transfer, the
// officer signs for one, and the server re-checks everything (LF_PrisonTransfer.Sign). Built from
// UI kit parts on LF_UIScreen; client only.

class LF_PrisonTransferLog
{
	static const string PART_SIGN = "TransferSign";
	static const string PART_STATUS = "TransferStatus";

	protected static ref LF_PrisonTransferLog s_Log;

	protected ref LF_UIScreen m_Screen;
	protected SCR_PlayerController m_Controller;
	protected ref array<string> m_aUids = {};

	//------------------------------------------------------------------------------------------------
	//! The parts: a title, the instruction, one Sign button per prisoner (named TransferSign<i>), Close.
	static array<ref LF_UIPart> BuildParts(notnull array<string> names)
	{
		array<ref LF_UIPart> parts = {};
		parts.Insert(LF_UIPart.Create(LF_EUIPartKind.TITLE, "TransferTitle", "#LF-TransferLog_Title"));
		if (names.IsEmpty())
			parts.Insert(LF_UIPart.Create(LF_EUIPartKind.LINE, PART_STATUS, "#LF-TransferLog_None"));
		else
			parts.Insert(LF_UIPart.Create(LF_EUIPartKind.LINE, PART_STATUS, "#LF-TransferLog_Intro"));

		for (int i = 0; i < names.Count(); i++)
		{
			parts.Insert(LF_UIPart.Create(LF_EUIPartKind.BUTTON, PART_SIGN + i.ToString(), names[i]));
		}

		parts.Insert(LF_UIPart.Create(LF_EUIPartKind.CLOSE, "TransferClose", "#LF-TransferLog_Close"));
		return parts;
	}

	//------------------------------------------------------------------------------------------------
	static LF_UIScreen Open(SCR_PlayerController controller, notnull array<string> uids, notnull array<string> names)
	{
		Hide();
		if (!controller || uids.Count() != names.Count())
		{
			LF_Debug.Error(LF_PrisonTransfer.FEATURE, "transfer log refused: no player controller or a broken prisoner list");
			return null;
		}

		LF_PrisonTransferLog log = new LF_PrisonTransferLog();
		log.m_Controller = controller;
		log.m_aUids.Copy(uids);
		log.m_Screen = LF_UIScreen.Open(BuildParts(names));
		if (!log.m_Screen)
		{
			LF_Debug.Error(LF_PrisonTransfer.FEATURE, "transfer log failed to open");
			return null;
		}

		log.m_Screen.CloseOnDeath();
		log.m_Screen.GetOnButton().Insert(log.OnButton);
		s_Log = log;
		LF_Debug.Info(LF_PrisonTransfer.FEATURE, string.Format("transfer log open with %1 prisoner(s)", uids.Count()));
		return log.m_Screen;
	}

	//------------------------------------------------------------------------------------------------
	static void Hide()
	{
		if (!s_Log)
			return;

		LF_PrisonTransferLog log = s_Log;
		s_Log = null;
		if (log.m_Screen)
			log.m_Screen.Close();
	}

	//------------------------------------------------------------------------------------------------
	static void ResetStatics()
	{
		Hide();
		s_Log = null;
	}

	//------------------------------------------------------------------------------------------------
	protected void OnButton(string name)
	{
		if (!name.StartsWith(PART_SIGN) || !m_Controller)
			return;

		int index = name.Substring(PART_SIGN.Length(), name.Length() - PART_SIGN.Length()).ToInt(); // lf-bounded: a short part name
		if (index < 0 || index >= m_aUids.Count())
			return;

		SCR_PlayerController controller = m_Controller;
		string prisonerUid = m_aUids[index];
		Hide();
		controller.LF_AskTransferSign(prisonerUid);
	}
}

//------------------------------------------------------------------------------------------------
//! "Transfer log" at the station duty desk, for on-duty officers. Asks the server for the list.
class LF_PrisonTransferLogAction : ScriptedUserAction
{
	//------------------------------------------------------------------------------------------------
	override bool CanBeShownScript(IEntity user)
	{
		if (!LF_Systems.IsEnabled("Police"))
			return false;

		if (!LF_Workplace.IsPoliceOrUnbound(GetOwner()))
			return false;

		return LF_AccountStateBits.IsOnDutyPolice(LF_AccountReplication.GetState(user));
	}

	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (LF_Systems.Refuses("Police", "LF_PrisonTransferLogAction"))
			return;

		if (!pUserEntity || pUserEntity != LF_Utils.GetLocalCharacter())
			return;

		SCR_PlayerController controller = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (!controller)
		{
			LF_Debug.Error(LF_PrisonTransfer.FEATURE, "transfer log not asked: no player controller");
			return;
		}

		controller.LF_AskTransferLog();
	}

	//------------------------------------------------------------------------------------------------
	override bool HasLocalEffectOnlyScript()
	{
		return true;
	}
}

//------------------------------------------------------------------------------------------------
//! Client <-> server bridge for the transfer log, on the PlayerController (owned by the client).
//!   owner -> server : LF_AskTransferLog, LF_AskTransferSign (RpcAsk_*)
//!   server -> owner : the prisoner list (RpcDo_LF_TransferLogShow)
modded class SCR_PlayerController
{
	//------------------------------------------------------------------------------------------------
	void LF_AskTransferLog()
	{
		if (Replication.IsServer())
			RpcAsk_LF_TransferLog();
		else
			Rpc(RpcAsk_LF_TransferLog);
	}

	//------------------------------------------------------------------------------------------------
	void LF_AskTransferSign(string prisonerUid)
	{
		if (Replication.IsServer())
			RpcAsk_LF_TransferSign(prisonerUid);
		else
			Rpc(RpcAsk_LF_TransferSign, prisonerUid);
	}

	//------------------------------------------------------------------------------------------------
	//! Server: the asker is an on-duty officer standing at a desk with the log.
	protected bool LF_AtTransferLog(IEntity user, out string officerUid)
	{
		officerUid = "";
		if (!user)
			return false;

		if (!LF_ActionSite.FindNear(user.GetOrigin(), LF_PoliceConfig.ApplyDeskRange(), "LF_PrisonTransferLogAction"))
		{
			LF_Debug.Warn(LF_PrisonTransfer.FEATURE, string.Format("transfer log request from player %1 dropped: not at the desk", GetPlayerId()));
			return false;
		}

		LF_PlayerAccount account;
		officerUid = LF_Utils.GetPlayerUid(user);
		LF_PoliceUtils.FindPlayerEntityByUid(officerUid, account);
		if (!LF_PoliceUtils.IsOnDutyOfficer(account))
		{
			LF_Debug.Warn(LF_PrisonTransfer.FEATURE, string.Format("transfer log request from %1 refused: not an on-duty officer", officerUid));
			LF_Utils.NotifyEntity(user, "#LF-TransferLog_NotOnDuty", "#LF-TransferLog_Title", 4.0);
			return false;
		}

		return true;
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_LF_TransferLog()
	{
		IEntity user = GetControlledEntity();
		string officerUid;
		if (!LF_AtTransferLog(user, officerUid))
			return;

		array<string> uids = {};
		array<string> names = {};
		LF_PrisonTransfer.CollectAwaiting(uids, names);
		if (GetGame().GetPlayerController() == this)
			RpcDo_LF_TransferLogShow(uids, names);
		else
			Rpc(RpcDo_LF_TransferLogShow, uids, names);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_LF_TransferLogShow(array<string> uids, array<string> names)
	{
		if (!GetGame().GetWorkspace() || !uids || !names)
		{
			LF_Debug.Error(LF_PrisonTransfer.FEATURE, "transfer log not opened: no workspace or no list");
			return;
		}

		LF_PrisonTransferLog.Open(this, uids, names);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_LF_TransferSign(string prisonerUid)
	{
		IEntity user = GetControlledEntity();
		string officerUid;
		if (!LF_AtTransferLog(user, officerUid))
			return;

		string refusal = LF_PrisonTransfer.SignRefusal(officerUid, true, prisonerUid);
		if (!refusal.IsEmpty() || !LF_PrisonTransfer.Sign(officerUid, true, prisonerUid))
		{
			if (refusal.IsEmpty())
				refusal = "#LF-TransferLog_NotAwaiting";

			LF_Utils.NotifyEntity(user, refusal, "#LF-TransferLog_Title", 4.0);
			return;
		}

		LF_Utils.NotifyEntity(user, "#LF-TransferLog_Signed", "#LF-TransferLog_Title", 5.0);
	}
}

//------------------------------------------------------------------------------------------------
//! World-end reset of LF_PrisonTransferLog's statics (LF_StaticReset finds it by reflection).
class LF_PrisonTransferLog_StaticResetHook : LF_StaticResetHook
{
	override string Owner()
	{
		return "LF_PrisonTransferLog";
	}

	override void Apply()
	{
		LF_PrisonTransferLog.ResetStatics();
	}
}

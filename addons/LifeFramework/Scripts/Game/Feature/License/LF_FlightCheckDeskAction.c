//------------------------------------------------------------------------------------------------
//! The flight school desk's one scroll action (#5341): "Book pilot check ($750)". The server books
//! (LF_FlightCheckDesk.Book -> LF_FlightCheck.BookFor), answers in words and puts the written sheet on
//! the player's screen. The pack places the desk (prefab with this action and an RplComponent); the
//! core holds no coordinate. Shown to everyone while the License system is on: a holder, a seized or a
//! wanted player is refused in words rather than a missing row.
class LF_FlightCheckDeskAction : ScriptedUserAction
{
	//------------------------------------------------------------------------------------------------
	override bool CanBeShownScript(IEntity user)
	{
		return LF_Systems.IsEnabled(LF_LicenseGate.SYSTEM);
	}

	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (!Replication.IsServer())
			return;

		if (LF_Systems.Refuses(LF_LicenseGate.SYSTEM, "LF_FlightCheckDeskAction"))
			return;

		LF_FlightCheckDesk.Book(pUserEntity);
	}

	//------------------------------------------------------------------------------------------------
	override bool GetActionNameScript(out string outName)
	{
		outName = LF_Terms.Text("#LF-FlightDesk_Action");
		return true;
	}
}

//------------------------------------------------------------------------------------------------
//! The sheet travels to the player's own machine (owner RPC) and the answers back (server RPC).
modded class SCR_PlayerController
{
	//------------------------------------------------------------------------------------------------
	//! Server only: put the written sheet on this player's screen.
	void LF_SendFlightSheet()
	{
		if (!Replication.IsServer())
			return;

		Rpc(RpcDo_LF_FlightSheet);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_LF_FlightSheet()
	{
		LF_FlightWrittenSheet.Open();
	}

	//------------------------------------------------------------------------------------------------
	//! Client -> server: the answers, a comma list of choices. The server reads nothing else.
	void LF_AskSubmitFlightSheet(string answers)
	{
		Rpc(RpcAsk_LF_SubmitFlightSheet, answers);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_LF_SubmitFlightSheet(string answers)
	{
		// The sender's own body only: the account marked is the one this controller plays.
		if (GetControlledEntity() == null)
		{
			LF_Debug.Warn(LF_FlightCheckDesk.FEATURE, "flight sheet dropped: the controller has no body");
			return;
		}

		LF_FlightCheckDesk.SubmitFromPlayer(GetControlledEntity(), answers);
	}
}

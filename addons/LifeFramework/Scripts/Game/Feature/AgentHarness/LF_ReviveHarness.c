//------------------------------------------------------------------------------------------------
//! Harness verb `revive <playerId>` (#5211, replay round A): brings a downed player back up the way a
//! medic's revive does, with no medic. The server calls LF_Downed.Clear, the path LF_Revive.Apply ends in:
//! the downed flag, the bleed-out clock and the unconsciousness go, the sliver of health stays. No treatment
//! bill, no medic pay and no first-aid item are involved. A player who is not downed, or a missing one, logs
//! and changes nothing. `resetplayer` leaves the downed state alone, which is why this verb exists.
//! The verb runs on the server behind the dev gate, like `hurt`.
//------------------------------------------------------------------------------------------------
class LF_ReviveHarness
{
	static const string FEATURE = "AgentHarness";
	static const string VERB = "revive";

	//------------------------------------------------------------------------------------------------
	//! Server: stand a downed body back up.
	//! \return "ok revive" or "error <reason>"; the failures change nothing.
	static string Apply(IEntity target)
	{
		SCR_ChimeraCharacter body = SCR_ChimeraCharacter.Cast(target);
		if (!body)
		{
			LF_Debug.Error(FEATURE, "revive refused: no such player");
			return "error no_such_player";
		}

		if (!body.LF_IsDowned())
		{
			LF_Debug.Warn(FEATURE, string.Format("revive refused: %1 is not downed", LF_Utils.GetPlayerUid(body)));
			return "error not_downed";
		}

		if (!LF_Downed.Clear(body))
			return "error clear_failed";

		LF_Debug.Info(FEATURE, string.Format("revive %1: downed=%2", LF_Utils.GetPlayerUid(body), body.LF_IsDowned()));
		return "ok revive";
	}
}

//------------------------------------------------------------------------------------------------
modded class LF_AgentHarnessVerbs
{
	override bool Handle(LF_AgentCommand cmd)
	{
		if (cmd.Verb != LF_ReviveHarness.VERB)
			return super.Handle(cmd);

		SCR_ChimeraCharacter local = LF_Utils.GetLocalCharacter();
		if (!local)
		{
			LF_AgentHarness.Answer(cmd.Id, "error", "no_character");
			return true;
		}

		local.LF_AskHarnessRevive(cmd.Id, cmd.Arg1.ToInt());
		return true;
	}
}

//------------------------------------------------------------------------------------------------
modded class SCR_ChimeraCharacter
{
	//------------------------------------------------------------------------------------------------
	//! Harness `revive`: this character asks the server to stand a downed player up, behind the dev gate.
	void LF_AskHarnessRevive(int commandId, int targetPlayerId)
	{
		if (Replication.IsServer())
		{
			LF_ApplyHarnessRevive(commandId, targetPlayerId, true);
			return;
		}

		Rpc(RpcAsk_LF_HarnessRevive, commandId, targetPlayerId);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_LF_HarnessRevive(int commandId, int targetPlayerId)
	{
		bool gateOpen = LF_DevGate.CheckHarnessRequest(this, "revive");
		LF_ApplyHarnessRevive(commandId, targetPlayerId, gateOpen);
	}

	//------------------------------------------------------------------------------------------------
	protected void LF_ApplyHarnessRevive(int commandId, int targetPlayerId, bool gateOpen)
	{
		if (!gateOpen)
		{
			LF_HarnessReply(commandId, "error", LF_AgentHarness.REFUSED_DEV_GATE);
			return;
		}

		IEntity target = GetGame().GetPlayerManager().GetPlayerControlledEntity(targetPlayerId);
		string result = LF_ReviveHarness.Apply(target);
		if (result.StartsWith("ok "))
			LF_HarnessReply(commandId, "ok", result.Substring(3, result.Length() - 3));
		else
			LF_HarnessReply(commandId, "error", result.Substring(6, result.Length() - 6));
	}
}

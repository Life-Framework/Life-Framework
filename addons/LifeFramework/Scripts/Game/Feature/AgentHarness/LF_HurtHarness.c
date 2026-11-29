//------------------------------------------------------------------------------------------------
//! Harness verb `hurt <playerId> fall` (#5232): downs a player the way a fall does, with no
//! instigator, so the medic who treats the patient is never the one who downed them. The server
//! kills the body through the damage manager with a null instigator; the downed state (LF_Downed)
//! turns that lethal hit into the downed player. `fall` is the only kind. A missing player logs an
//! error and changes nothing. The verb runs on the server behind the dev gate, like `shoot`.
//------------------------------------------------------------------------------------------------
class LF_HurtHarness
{
	static const string FEATURE = "AgentHarness";
	static const string VERB = "hurt";
	static const string KIND_FALL = "fall";

	//------------------------------------------------------------------------------------------------
	//! Server: apply one hurt of the given kind to a body.
	//! \return "ok hurt fall" or "error <reason>"; the failures change nothing.
	static string Apply(IEntity target, string kind)
	{
		if (kind != KIND_FALL)
		{
			LF_Debug.Error(FEATURE, string.Format("hurt refused: unknown kind '%1' (only 'fall')", kind));
			return "error usage_hurt_playerId_fall";
		}

		SCR_ChimeraCharacter body = SCR_ChimeraCharacter.Cast(target);
		if (!body)
		{
			LF_Debug.Error(FEATURE, "hurt refused: no such player");
			return "error no_such_player";
		}

		SCR_CharacterDamageManagerComponent damage = SCR_CharacterDamageManagerComponent.Cast(body.FindComponent(SCR_CharacterDamageManagerComponent));
		if (!damage)
		{
			LF_Debug.Error(FEATURE, "hurt refused: no damage manager");
			return "error no_damage_manager";
		}

		// A lethal hit with no instigator: LF_Downed.Down records no downer.
		damage.Kill(Instigator.CreateInstigator(null));
		LF_Debug.Info(FEATURE, string.Format("hurt %1 %2: downed=%3, no instigator", LF_Utils.GetPlayerUid(body), kind, body.LF_IsDowned()));
		return "ok hurt " + kind;
	}
}

//------------------------------------------------------------------------------------------------
modded class LF_AgentHarnessVerbs
{
	override bool Handle(LF_AgentCommand cmd)
	{
		if (cmd.Verb != LF_HurtHarness.VERB)
			return super.Handle(cmd);

		SCR_ChimeraCharacter local = LF_Utils.GetLocalCharacter();
		if (!local)
		{
			LF_AgentHarness.Answer(cmd.Id, "error", "no_character");
			return true;
		}

		local.LF_AskHarnessHurt(cmd.Id, cmd.Arg1.ToInt(), cmd.Arg2);
		return true;
	}
}

//------------------------------------------------------------------------------------------------
modded class SCR_ChimeraCharacter
{
	//------------------------------------------------------------------------------------------------
	//! Harness `hurt`: this character asks the server to hurt a player, behind the dev gate.
	void LF_AskHarnessHurt(int commandId, int targetPlayerId, string kind)
	{
		if (Replication.IsServer())
		{
			LF_ApplyHarnessHurt(commandId, targetPlayerId, kind, true);
			return;
		}

		Rpc(RpcAsk_LF_HarnessHurt, commandId, targetPlayerId, kind);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_LF_HarnessHurt(int commandId, int targetPlayerId, string kind)
	{
		bool gateOpen = LF_DevGate.CheckHarnessRequest(this, "hurt");
		LF_ApplyHarnessHurt(commandId, targetPlayerId, kind, gateOpen);
	}

	//------------------------------------------------------------------------------------------------
	protected void LF_ApplyHarnessHurt(int commandId, int targetPlayerId, string kind, bool gateOpen)
	{
		if (!gateOpen)
		{
			LF_HarnessReply(commandId, "error", LF_AgentHarness.REFUSED_DEV_GATE);
			return;
		}

		IEntity target = GetGame().GetPlayerManager().GetPlayerControlledEntity(targetPlayerId);
		string result = LF_HurtHarness.Apply(target, kind);
		if (result.StartsWith("ok "))
			LF_HarnessReply(commandId, "ok", result.Substring(3, result.Length() - 3));
		else
			LF_HarnessReply(commandId, "error", result.Substring(6, result.Length() - 6));
	}
}

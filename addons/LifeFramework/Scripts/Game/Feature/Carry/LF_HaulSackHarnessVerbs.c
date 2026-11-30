//------------------------------------------------------------------------------------------------
//! Session proof verb for the haul ladder (#5274, #5397): `shouldergive <ore|coal>` puts a full chain sack on the
//! caller's shoulder, the way `coalgive` hands out lumps, so `haul-ladder` can fill a truck without mining 160 pieces.
//! A shoulder that already carries a load is refused (logged). Same gate as `coalgive`: harness builds or an
//! administrator. The server logs `[LFDebug:HaulSack] harness shouldergive <uid> <kind> ok|refused`.
//------------------------------------------------------------------------------------------------
class LF_HaulSackHarness
{
	static const ResourceName ORE_SACK = "{AA9DB70C88287B30}Prefabs/Items/Haul/LF_OreSack.et";
	static const ResourceName COAL_SACK = "{19A40E357E849E1E}Prefabs/Items/Haul/LF_CoalSack.et";

	//------------------------------------------------------------------------------------------------
	//! The sack prefab of \p kind ("ore", "coal"), empty for any other.
	static ResourceName SackOf(string kind)
	{
		if (kind == "ore")
			return ORE_SACK;
		if (kind == "coal")
			return COAL_SACK;

		return ResourceName.Empty;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: spawns a \p kind sack and hoists it onto \p character. \return True when it is on the shoulder.
	static bool Give(IEntity character, string kind)
	{
		ResourceName prefab = SackOf(kind);
		if (!character || prefab.IsEmpty() || LF_ShoulderCarry.Carried(character))
			return false;

		IEntity sack = LF_Utils.SpawnEntityPrefab(prefab, character.GetOrigin() + "0 0.4 0");
		if (!sack)
			return false;

		if (LF_ShoulderCarry.Hoist(character, sack))
			return true;

		SCR_EntityHelper.DeleteEntityAndChildren(sack);
		return false;
	}
}

//------------------------------------------------------------------------------------------------
modded class SCR_PlayerController
{
	//------------------------------------------------------------------------------------------------
	void LF_AskShoulderGive(string kind)
	{
		if (Replication.IsServer())
			RpcAsk_LF_ShoulderGive(kind);
		else
			Rpc(RpcAsk_LF_ShoulderGive, kind);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_LF_ShoulderGive(string kind)
	{
		int playerId = GetPlayerId();
		bool allowed = LF_DevGate.HarnessBuild() || LF_DevGate.CheckPlayerRequest(playerId, LF_HaulSack.FEATURE, "harness shouldergive");
		if (!allowed)
			return;

		IEntity body = GetGame().GetPlayerManager().GetPlayerControlledEntity(playerId);
		if (!body)
		{
			LF_Debug.Error(LF_HaulSack.FEATURE, string.Format("harness shouldergive refused: player %1 has no body", playerId));
			return;
		}

		string outcome = "refused";
		if (LF_HaulSackHarness.Give(body, kind))
			outcome = "ok";

		LF_Debug.Info(LF_HaulSack.FEATURE, string.Format("harness shouldergive %1 %2 %3", LF_Utils.GetPlayerUID(playerId), kind, outcome));
	}
}

//------------------------------------------------------------------------------------------------
//! Harness `shouldergive <ore|coal>`.
modded class LF_AgentHarnessVerbs
{
	override bool Handle(LF_AgentCommand cmd)
	{
		if (cmd.Verb != "shouldergive")
			return super.Handle(cmd);

		if (LF_HaulSackHarness.SackOf(cmd.Arg1).IsEmpty())
		{
			LF_AgentHarness.Answer(cmd.Id, "error", "kind must be ore or coal");
			return true;
		}

		SCR_PlayerController controller = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (!controller)
		{
			LF_AgentHarness.Answer(cmd.Id, "error", "no_controller");
			return true;
		}

		controller.LF_AskShoulderGive(cmd.Arg1);
		LF_AgentHarness.Answer(cmd.Id, "ok", "asked shouldergive " + cmd.Arg1);
		return true;
	}
}

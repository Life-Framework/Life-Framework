//------------------------------------------------------------------------------------------------
//! Harness verb `shouldergive <ore|coal|crate|planks>` (#5274 WW-8): puts one chain good on the sender's shoulder
//! the way a player ends up with one, so the `haul-ladder` proof can fill a trunk. The server spawns the
//! good's prefab beside the carrier and hoists it through `LF_ShoulderCarry.Hoist`, the same rule the F-key
//! hoist runs (the hand-carry storage, the speed cap, the refusals). It bypasses only the walk to a sack:
//! `itemgive` cannot do this (LF_CargoHaulingGate refuses chain goods in an inventory) and no mine hands a
//! sack out yet. A kind that is not a chain good, a carrier who already carries a load and a hoist the rule
//! refuses all change nothing (a spawned good that does not make it onto the shoulder is deleted again).
//! Runs on the server behind the dev gate, like `hurt`.
//------------------------------------------------------------------------------------------------
class LF_ShoulderGiveHarness
{
	static const string FEATURE = "AgentHarness";
	static const string VERB = "shouldergive";
	static const ResourceName ORE_PREFAB = "{AA9DB70C88287B30}Prefabs/Items/Haul/LF_OreSack.et";
	static const ResourceName COAL_PREFAB = "{19A40E357E849E1E}Prefabs/Items/Haul/LF_CoalSack.et";
	static const ResourceName CRATE_PREFAB = "{70C382293F129701}Prefabs/Items/Haul/LF_GoodsCrate.et";
	//! A loaded crate of 8 planks (the part-sale rows, #5728).
	static const ResourceName PLANKS_PREFAB = "{FD97763E5E2FA8D9}Prefabs/Items/Haul/LF_PlankCrate.et";

	//! Where the good appears, in front of the carrier (metres; well inside LF_ShoulderCarry.REACH).
	static const float SPAWN_AHEAD = 0.6; // lf-fixed: a harness stand-in; the hoist only needs it inside the reach

	//------------------------------------------------------------------------------------------------
	//! Pure: the prefab of a chain good kind, or empty for anything else.
	static ResourceName PrefabFor(string kind)
	{
		if (kind == "ore")
			return ORE_PREFAB;

		if (kind == "coal")
			return COAL_PREFAB;

		if (kind == "crate")
			return CRATE_PREFAB;

		if (kind == "planks")
			return PLANKS_PREFAB;

		return ResourceName.Empty;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: hoist one good of `kind` onto the character's shoulder.
	//! \return "ok shouldergive <kind>" or "error <reason>"; the failures leave the carrier as it was.
	static string Apply(IEntity character, string kind)
	{
		ResourceName prefab = PrefabFor(kind);
		if (prefab.IsEmpty())
		{
			LF_Debug.Error(FEATURE, string.Format("shouldergive refused: '%1' is not ore, coal or crate", kind));
			return "error usage_shouldergive_ore_coal_crate";
		}

		if (!character)
		{
			LF_Debug.Error(FEATURE, "shouldergive refused: no character");
			return "error no_character";
		}

		if (LF_ShoulderCarry.Carried(character))
		{
			LF_Debug.Warn(FEATURE, "shouldergive refused: a load is already on the shoulder");
			return "error already_carrying";
		}

		vector transform[4];
		character.GetWorldTransform(transform);
		vector at = transform[3] + transform[2] * SPAWN_AHEAD + "0 0.3 0";
		IEntity good = LF_Utils.SpawnEntityPrefab(prefab, at);
		if (!good)
		{
			LF_Debug.Error(FEATURE, "shouldergive refused: the " + kind + " prefab did not spawn");
			return "error no_prefab";
		}

		if (!LF_ShoulderCarry.Hoist(character, good))
		{
			LF_Debug.Warn(FEATURE, "shouldergive refused: the hoist was refused (see [LFDebug:Carry])");
			SCR_EntityHelper.DeleteEntityAndChildren(good);
			return "error hoist_refused";
		}

		LF_Debug.Info(FEATURE, string.Format("shouldergive %1: on the shoulder of %2", kind, LF_Utils.GetPlayerUid(character)));
		return "ok shouldergive " + kind;
	}
}

//------------------------------------------------------------------------------------------------
modded class LF_AgentHarnessVerbs
{
	override bool Handle(LF_AgentCommand cmd)
	{
		if (cmd.Verb != LF_ShoulderGiveHarness.VERB)
			return super.Handle(cmd);

		SCR_ChimeraCharacter local = LF_Utils.GetLocalCharacter();
		if (!local)
		{
			LF_AgentHarness.Answer(cmd.Id, "error", "no_character");
			return true;
		}

		local.LF_AskHarnessShoulderGive(cmd.Id, cmd.Arg1);
		return true;
	}
}

//------------------------------------------------------------------------------------------------
modded class SCR_ChimeraCharacter
{
	//------------------------------------------------------------------------------------------------
	//! Harness `shouldergive`: this character asks the server for a chain good on its own shoulder, behind the dev gate.
	void LF_AskHarnessShoulderGive(int commandId, string kind)
	{
		if (Replication.IsServer())
		{
			LF_ApplyHarnessShoulderGive(commandId, kind, true);
			return;
		}

		Rpc(RpcAsk_LF_HarnessShoulderGive, commandId, kind);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_LF_HarnessShoulderGive(int commandId, string kind)
	{
		bool gateOpen = LF_DevGate.CheckHarnessRequest(this, "shouldergive");
		LF_ApplyHarnessShoulderGive(commandId, kind, gateOpen);
	}

	//------------------------------------------------------------------------------------------------
	protected void LF_ApplyHarnessShoulderGive(int commandId, string kind, bool gateOpen)
	{
		if (!gateOpen)
		{
			LF_HarnessReply(commandId, "error", LF_AgentHarness.REFUSED_DEV_GATE);
			return;
		}

		string result = LF_ShoulderGiveHarness.Apply(this, kind);
		if (result.StartsWith("ok "))
			LF_HarnessReply(commandId, "ok", result.Substring(3, result.Length() - 3));
		else
			LF_HarnessReply(commandId, "error", result.Substring(6, result.Length() - 6));
	}
}

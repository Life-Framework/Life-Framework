//------------------------------------------------------------------------------------------------
//! Harness verb `trunkgive <{GUID}prefab> <count>` (#5923): puts `count` of a prefab in the trunk of the vehicle
//! backed up to the sender, the way a player ends up with a batch in the boot. A batch of 64 bottles is more than a
//! character carries (`itemgive` answers `no_room` near 54), and an aging barrel now loads the rest from the trunk
//! (LF_ChainLoad), so the supply-week proof has to fill a trunk. "Backed up" is the barrel's own rule
//! (LF_FeedFromVehicle.REACH: the vehicle's box within 3 m of the sender). Runs on the server behind the dev gate.
//! Replies `ok trunkgive <prefab> x<added> of <count> in <vehicle>` or `error <reason>`; a short trunk is an error
//! that names how many went in (they stay).
//------------------------------------------------------------------------------------------------
class LF_TrunkGiveHarness
{
	static const string FEATURE = "AgentHarness";
	static const string VERB = "trunkgive";
	static const int MAX_COUNT = 400; // lf-fixed: a harness sanity bound, larger than any batch

	//------------------------------------------------------------------------------------------------
	//! Pure: the count a command asks for, or 0 when it is not a whole number from 1 to MAX_COUNT.
	static int CountOf(string text)
	{
		if (text.IsEmpty() || !text.ToInt())
			return 0;

		int count = text.ToInt();
		if (count < 1 || count > MAX_COUNT)
			return 0;

		return count;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: adds \p count of \p prefab to the trunk of the vehicle backed up to \p character.
	//! \return "ok ..." or "error <reason>".
	static string Apply(IEntity character, string prefabName, string countText)
	{
		int count = CountOf(countText);
		if (count < 1)
		{
			LF_Debug.Warn(FEATURE, string.Format("trunkgive refused: '%1' is not a count from 1 to %2", countText, MAX_COUNT));
			return "error usage_trunkgive_prefab_count";
		}

		if (!character)
		{
			LF_Debug.Error(FEATURE, "trunkgive refused: no character");
			return "error no_character";
		}

		ResourceName prefab = prefabName;
		if (prefab.IsEmpty() || !Resource.Load(prefab).IsValid())
		{
			LF_Debug.Error(FEATURE, "trunkgive refused: no prefab " + prefabName);
			return "error no_prefab";
		}

		IEntity vehicle = LF_FeedFromVehicle.FindVehicle(character);
		InventoryStorageManagerComponent trunk = LF_FeedFromVehicle.StorageOf(vehicle);
		if (!trunk)
		{
			LF_Debug.Warn(FEATURE, "trunkgive refused: no vehicle is backed up within 3 m");
			return "error no_vehicle_in_reach";
		}

		// A locked vehicle's storage takes nothing (and the barrel would not load from it): say so, so the proof unlocks it and asks again.
		if (LF_FeedFromVehicle.IsLocked(vehicle))
		{
			LF_Debug.Warn(FEATURE, "trunkgive refused: the vehicle is locked");
			return "error vehicle_locked";
		}

		int added = LF_InventoryUtils.AddAmount(trunk, prefab, count);
		LF_Debug.Info(FEATURE, string.Format("trunkgive %1 x%2 of %3 into %4", prefabName, added, count, LF_Utils.GetPrefabName(vehicle)));
		if (added < count)
			return string.Format("error trunk_short added=%1 of %2", added, count);

		return string.Format("ok trunkgive x%1 in %2", added, LF_Utils.GetPrefabName(vehicle));
	}
}

//------------------------------------------------------------------------------------------------
modded class LF_AgentHarnessVerbs
{
	override bool Handle(LF_AgentCommand cmd)
	{
		if (cmd.Verb != LF_TrunkGiveHarness.VERB)
			return super.Handle(cmd);

		SCR_ChimeraCharacter local = LF_Utils.GetLocalCharacter();
		if (!local)
		{
			LF_AgentHarness.Answer(cmd.Id, "error", "no_character");
			return true;
		}

		local.LF_AskHarnessTrunkGive(cmd.Id, cmd.Arg1, cmd.Arg2);
		return true;
	}
}

//------------------------------------------------------------------------------------------------
modded class SCR_ChimeraCharacter
{
	//------------------------------------------------------------------------------------------------
	//! Harness `trunkgive`: this character asks the server to fill the trunk of the vehicle backed up to it, behind the dev gate.
	void LF_AskHarnessTrunkGive(int commandId, string prefab, string count)
	{
		if (Replication.IsServer())
		{
			LF_ApplyHarnessTrunkGive(commandId, prefab, count, true);
			return;
		}

		Rpc(RpcAsk_LF_HarnessTrunkGive, commandId, prefab, count);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_LF_HarnessTrunkGive(int commandId, string prefab, string count)
	{
		bool gateOpen = LF_DevGate.CheckHarnessRequest(this, "trunkgive");
		LF_ApplyHarnessTrunkGive(commandId, prefab, count, gateOpen);
	}

	//------------------------------------------------------------------------------------------------
	protected void LF_ApplyHarnessTrunkGive(int commandId, string prefab, string count, bool gateOpen)
	{
		if (!gateOpen)
		{
			LF_HarnessReply(commandId, "error", LF_AgentHarness.REFUSED_DEV_GATE);
			return;
		}

		string result = LF_TrunkGiveHarness.Apply(this, prefab, count);
		if (result.StartsWith("ok "))
			LF_HarnessReply(commandId, "ok", result.Substring(3, result.Length() - 3));
		else
			LF_HarnessReply(commandId, "error", result.Substring(6, result.Length() - 6));
	}
}

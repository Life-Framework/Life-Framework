//------------------------------------------------------------------------------------------------
//! Harness verb `turfdemo <poleId> <gangName>` (#5682 follow-up): poses a turf pole the way the take-down
//! row needs it for a picture, without a 30-minute raise. The caller becomes a police officer on duty
//! (the debug menu's faction fixture), a stand-in gang of that name (a harness founder, not the caller)
//! holds the pole, and the pole publishes its status. The row itself and the take-down go through the
//! real action. Server side, behind the harness gate.
class LF_TurfPoleHarness
{
	static const string VERB = "turfdemo";
	static const string FOUNDER = "harness-turf-founder";

	//------------------------------------------------------------------------------------------------
	//! Server: "ok <detail>" or "error <reason>".
	static string Run(IEntity character, string poleId, string gangName)
	{
		IEntity pole = LF_Places.Find(LF_TurfPoles.PLACE_KIND, poleId);
		if (!pole)
			return "error no_pole";

		LF_TurfPoleComponent component = LF_TurfPoleComponent.Cast(pole.FindComponent(LF_TurfPoleComponent));
		if (!component)
			return "error no_pole_component";

		LF_Organization org = LF_OrganizationManager.FindByName(gangName);
		if (!org)
			org = LF_OrganizationManager.Create(FOUNDER + "-" + gangName, gangName);	// one founder per stand-in gang, so a second gang can be posed

		if (!org)
			return "error no_gang";

		LF_DebugActionUtils.SetFaction(LF_PoliceUtils.GetAccountForEntity(character), LF_Faction.POLICE);
		array<string> poles = {poleId};
		array<string> holders = {org.GetId()};
		array<int> seconds = {60};
		LF_TurfPoles.RestoreHolders(poles, holders, seconds);
		component.PublishState(LF_TurfPoles.StateOf(poleId));
		return string.Format("ok pole=%1 holder=%2 name=%3", poleId, org.GetId(), component.GetHolderName());
	}
}

//------------------------------------------------------------------------------------------------
modded class LF_AgentHarnessVerbs
{
	override bool Handle(LF_AgentCommand cmd)
	{
		if (cmd.Verb != LF_TurfPoleHarness.VERB)
			return super.Handle(cmd);

		SCR_ChimeraCharacter local = LF_Utils.GetLocalCharacter();
		if (!local)
		{
			LF_AgentHarness.Answer(cmd.Id, "error", "no_character");
			return true;
		}

		local.LF_AskHarnessTurfDemo(cmd.Id, cmd.Arg1, cmd.Arg2);
		return true;
	}
}

//------------------------------------------------------------------------------------------------
modded class SCR_ChimeraCharacter
{
	//------------------------------------------------------------------------------------------------
	void LF_AskHarnessTurfDemo(int commandId, string poleId, string gangName)
	{
		if (Replication.IsServer())
		{
			LF_ApplyHarnessTurfDemo(commandId, poleId, gangName, true);
			return;
		}

		Rpc(RpcAsk_LF_HarnessTurfDemo, commandId, poleId, gangName);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_LF_HarnessTurfDemo(int commandId, string poleId, string gangName)
	{
		bool gateOpen = LF_DevGate.CheckHarnessRequest(this, LF_TurfPoleHarness.VERB);
		LF_ApplyHarnessTurfDemo(commandId, poleId, gangName, gateOpen);
	}

	//------------------------------------------------------------------------------------------------
	protected void LF_ApplyHarnessTurfDemo(int commandId, string poleId, string gangName, bool gateOpen)
	{
		if (!gateOpen)
		{
			LF_HarnessReply(commandId, "error", LF_AgentHarness.REFUSED_DEV_GATE);
			return;
		}

		string result = LF_TurfPoleHarness.Run(this, poleId, gangName);
		if (result.StartsWith("ok "))
			LF_HarnessReply(commandId, "ok", result.Substring(3, result.Length() - 3));
		else
			LF_HarnessReply(commandId, "error", result.Substring(6, result.Length() - 6));
	}
}

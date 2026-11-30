//------------------------------------------------------------------------------------------------
//! Harness verb `chainclock skip <seconds>` (#5519): moves the clock of every timed chain station on,
//! so a proof (smoke-run's rack) need not wait out a 30 minute cure. Dev-gated on the server; the
//! skip lives in LF_ChainStationComponent and is cleared at world end.
modded class LF_AgentHarnessVerbs
{
	override bool Handle(LF_AgentCommand cmd)
	{
		if (cmd.Verb != "chainclock")
			return super.Handle(cmd);

		SCR_ChimeraCharacter character = LF_Utils.GetLocalCharacter();
		if (cmd.Arg1 != "skip" || cmd.Arg2.ToInt() < 1 || !character)
		{
			LF_AgentHarness.Answer(cmd.Id, "error", "usage: chainclock skip <seconds> (needs a character)");
			return true;
		}

		character.LF_AskHarnessChainClock(cmd.Id, cmd.Arg2.ToInt());
		return true;
	}
}

//------------------------------------------------------------------------------------------------
modded class SCR_ChimeraCharacter
{
	//------------------------------------------------------------------------------------------------
	void LF_AskHarnessChainClock(int commandId, int seconds)
	{
		if (Replication.IsServer())
		{
			LF_HarnessChainClockDo(commandId, seconds);
			return;
		}

		Rpc(RpcAsk_LF_HarnessChainClock, commandId, seconds);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_LF_HarnessChainClock(int commandId, int seconds)
	{
		if (!LF_DevGate.CheckHarnessRequest(this, "chainclock"))
		{
			LF_HarnessReply(commandId, "error", LF_AgentHarness.REFUSED_DEV_GATE);
			return;
		}

		LF_HarnessChainClockDo(commandId, seconds);
	}

	//------------------------------------------------------------------------------------------------
	protected void LF_HarnessChainClockDo(int commandId, int seconds)
	{
		int finished = LF_ChainStationComponent.SkipClock(seconds);
		LF_Debug.Info(LF_ChainSites.FEATURE, string.Format("harness chainclock: skipped %1 s, %2 timed batch(es) ready", seconds, finished));
		LF_HarnessReply(commandId, "ok", string.Format("skipped=%1 ready=%2", seconds, finished));
	}
}

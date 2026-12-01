//------------------------------------------------------------------------------------------------
//! Harness verb `supplyday <n>|off` for the supply-week proof (agent-box/proofs/supply-week.mjs, #5727).
//! Dev-gated on the server like `chainclock` and `boat`.
//!   <n>    pins the real day the supply board and the day book read (LF_SupplyRun.Today) to day number n
//!          (days since 1970) and answers the runs that day posts: `day=<n> posted=<site>,<site>,<site>`.
//!   off    goes back to the real day (answers the day it reads now and its runs); the day book stays.
//! The pin lives in LF_SupplyRun and is cleared at world end.
//------------------------------------------------------------------------------------------------
modded class LF_AgentHarnessVerbs
{
	override bool Handle(LF_AgentCommand cmd)
	{
		if (cmd.Verb != "supplyday")
			return super.Handle(cmd);

		SCR_ChimeraCharacter character = LF_Utils.GetLocalCharacter();
		if (cmd.Arg1.IsEmpty() || !character)
		{
			LF_AgentHarness.Answer(cmd.Id, "error", "usage: supplyday <n>|off (needs a character)");
			return true;
		}

		character.LF_AskHarnessSupplyDay(cmd.Id, cmd.Arg1);
		return true;
	}
}

//------------------------------------------------------------------------------------------------
modded class SCR_ChimeraCharacter
{
	//------------------------------------------------------------------------------------------------
	void LF_AskHarnessSupplyDay(int commandId, string word)
	{
		if (Replication.IsServer())
		{
			LF_HarnessSupplyDayDo(commandId, word);
			return;
		}

		Rpc(RpcAsk_LF_HarnessSupplyDay, commandId, word);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_LF_HarnessSupplyDay(int commandId, string word)
	{
		if (!LF_DevGate.CheckHarnessRequest(this, "supplyday"))
		{
			LF_HarnessReply(commandId, "error", LF_AgentHarness.REFUSED_DEV_GATE);
			return;
		}

		LF_HarnessSupplyDayDo(commandId, word);
	}

	//------------------------------------------------------------------------------------------------
	protected void LF_HarnessSupplyDayDo(int commandId, string word)
	{
		if (word == "off")
			LF_SupplyRun.SetDayForTest(-1);	// the day book stays; only the pin goes
		else
			LF_SupplyRun.SetDayForTest(word.ToInt());

		string posted;
		LF_SupplyRunConfig config = LF_SupplyRunConfig.Get();
		if (config)
		{
			array<string> ids = LF_SupplyBoard.PickIds(LF_SupplyBoard.PoolIds(config), LF_SupplyRun.Today());
			foreach (string id : ids)
			{
				if (!posted.IsEmpty())
					posted = posted + ",";

				posted = posted + id;
			}
		}

		LF_Debug.Info(LF_SupplyBoard.FEATURE, string.Format("harness supplyday: day=%1 posted=%2", LF_SupplyRun.Today(), posted));
		LF_HarnessReply(commandId, "ok", string.Format("day=%1 posted=%2", LF_SupplyRun.Today(), posted));
	}
}

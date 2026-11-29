//------------------------------------------------------------------------------------------------
//! Harness verb `cash <playerId> <amount>` (#5232): gives a player cash without a shop trip. The
//! server pays through the wallet's public mutator (LF_EntityCashWallet.Put), so the ledger sees it
//! like any other change. A missing player or an amount that is not a positive whole number logs an
//! error and changes nothing. Runs on the server behind the dev gate, like `shoot`.
//------------------------------------------------------------------------------------------------
class LF_CashGrantHarness
{
	static const string FEATURE = "AgentHarness";
	static const string VERB = "cash";
	static const string REASON = "harness";

	//------------------------------------------------------------------------------------------------
	//! Server: add amount to the body's wallet.
	//! \return "ok cash <added>" or "error <reason>"; the failures change nothing.
	static string Apply(IEntity target, int amount)
	{
		if (!target)
		{
			LF_Debug.Error(FEATURE, "cash refused: no such player");
			return "error no_such_player";
		}

		if (amount <= 0)
		{
			LF_Debug.Error(FEATURE, string.Format("cash refused: amount %1 is not positive", amount));
			return "error bad_amount";
		}

		LF_EntityCashWallet wallet = new LF_EntityCashWallet(target, REASON, string.Empty);
		int added = wallet.Put(amount);
		if (added <= 0)
		{
			LF_Debug.Error(FEATURE, string.Format("cash refused: the wallet took nothing of %1", amount));
			return "error wallet_full";
		}

		LF_Debug.Info(FEATURE, string.Format("cash %1 given to %2 (wallet now %3)", added, LF_Utils.GetPlayerUid(target), wallet.Carried()));
		return "ok cash " + added;
	}
}

//------------------------------------------------------------------------------------------------
modded class LF_AgentHarnessVerbs
{
	override bool Handle(LF_AgentCommand cmd)
	{
		if (cmd.Verb != LF_CashGrantHarness.VERB)
			return super.Handle(cmd);

		SCR_ChimeraCharacter local = LF_Utils.GetLocalCharacter();
		if (!local)
		{
			LF_AgentHarness.Answer(cmd.Id, "error", "no_character");
			return true;
		}

		local.LF_AskHarnessCash(cmd.Id, cmd.Arg1.ToInt(), cmd.Arg2.ToInt());
		return true;
	}
}

//------------------------------------------------------------------------------------------------
modded class SCR_ChimeraCharacter
{
	//------------------------------------------------------------------------------------------------
	//! Harness `cash`: this character asks the server to give a player cash, behind the dev gate.
	void LF_AskHarnessCash(int commandId, int targetPlayerId, int amount)
	{
		if (Replication.IsServer())
		{
			LF_ApplyHarnessCash(commandId, targetPlayerId, amount, true);
			return;
		}

		Rpc(RpcAsk_LF_HarnessCash, commandId, targetPlayerId, amount);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_LF_HarnessCash(int commandId, int targetPlayerId, int amount)
	{
		bool gateOpen = LF_DevGate.CheckHarnessRequest(this, "cash");
		LF_ApplyHarnessCash(commandId, targetPlayerId, amount, gateOpen);
	}

	//------------------------------------------------------------------------------------------------
	protected void LF_ApplyHarnessCash(int commandId, int targetPlayerId, int amount, bool gateOpen)
	{
		if (!gateOpen)
		{
			LF_HarnessReply(commandId, "error", LF_AgentHarness.REFUSED_DEV_GATE);
			return;
		}

		IEntity target = GetGame().GetPlayerManager().GetPlayerControlledEntity(targetPlayerId);
		string result = LF_CashGrantHarness.Apply(target, amount);
		if (result.StartsWith("ok "))
			LF_HarnessReply(commandId, "ok", result.Substring(3, result.Length() - 3));
		else
			LF_HarnessReply(commandId, "error", result.Substring(6, result.Length() - 6));
	}
}

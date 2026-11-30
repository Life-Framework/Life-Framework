//------------------------------------------------------------------------------------------------
//! Harness verb `boat <clock|tick|state|run> [arg]` (replay round 2026-11-30, #5211): the dev stand-ins a
//! playtest needs to open the weekly boat contact window without waiting for Saturday evening.
//!   clock <unix>|off  the clock the cove spots read (a unix second inside the window opens it); `off` goes
//!                     back to the real clock
//!   tick [placeId]    one look at the clock for the spot (default `south_cove`); `landed=1` when a crate landed
//!   state [placeId]   one line: drop (a crate lies there), the clock the spots read
//!   run               starts a convoy run for the caller and marks it driven (the stand-in for the hideout
//!                     start and the vehicle haul that a crate needs before the south buyer takes it)
//! Dev-gated on the server. The clock override lives in LF_BoatContact and is cleared at world end.
//------------------------------------------------------------------------------------------------
modded class LF_AgentHarnessVerbs
{
	override bool Handle(LF_AgentCommand cmd)
	{
		if (cmd.Verb != "boat")
			return super.Handle(cmd);

		SCR_ChimeraCharacter character = LF_Utils.GetLocalCharacter();
		if (!character || cmd.Arg1.IsEmpty())
		{
			LF_AgentHarness.Answer(cmd.Id, "error", "usage: boat clock <unix>|off | tick [placeId] | state [placeId] | run (needs a character)");
			return true;
		}

		character.LF_AskHarnessBoat(cmd.Id, cmd.Arg1, cmd.Arg2);
		return true;
	}
}

//------------------------------------------------------------------------------------------------
modded class SCR_ChimeraCharacter
{
	//------------------------------------------------------------------------------------------------
	void LF_AskHarnessBoat(int commandId, string action, string word)
	{
		if (Replication.IsServer())
		{
			LF_HarnessBoatDo(commandId, action, word);
			return;
		}

		Rpc(RpcAsk_LF_HarnessBoat, commandId, action, word);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_LF_HarnessBoat(int commandId, string action, string word)
	{
		if (!LF_DevGate.CheckHarnessRequest(this, "boat"))
		{
			LF_HarnessReply(commandId, "error", LF_AgentHarness.REFUSED_DEV_GATE);
			return;
		}

		LF_HarnessBoatDo(commandId, action, word);
	}

	//------------------------------------------------------------------------------------------------
	protected void LF_HarnessBoatDo(int commandId, string action, string word)
	{
		string placeId = word;
		if (placeId.IsEmpty())
			placeId = "south_cove";

		if (action == "clock")
		{
			if (word == "off")
				LF_BoatContact.SetClockOverride(0);
			else
				LF_BoatContact.SetClockOverride(word.ToInt());

			LF_Debug.Info(LF_BoatContact.FEATURE, string.Format("harness boat clock: spots now read %1", LF_BoatContact.Now()));
			LF_HarnessReply(commandId, "ok", string.Format("now=%1", LF_BoatContact.Now()));
			return;
		}

		if (action == "tick")
		{
			bool landed = LF_BoatContact.TickPlace(placeId, LF_BoatContact.Now());
			int landedFlag = 0;
			if (landed)
				landedFlag = 1;

			LF_HarnessReply(commandId, "ok", string.Format("place=%1 landed=%2 drop=%3", placeId, landedFlag, LF_BoatContact.HasDrop(placeId)));
			return;
		}

		if (action == "state")
		{
			LF_HarnessReply(commandId, "ok", string.Format("place=%1 drop=%2 now=%3", placeId, LF_BoatContact.HasDrop(placeId), LF_BoatContact.Now()));
			return;
		}

		if (action == "run")
		{
			string characterId = LF_Hideout.CharacterIdOf(this);
			if (!LF_Contraband.Start(characterId, this))
			{
				LF_HarnessReply(commandId, "error", "convoy_refused " + LF_Contraband.GetLastRefusal());
				return;
			}

			LF_Contraband.MarkDriven(characterId);
			LF_HarnessReply(commandId, "ok", "run started and driven");
			return;
		}

		LF_HarnessReply(commandId, "error", "unknown_action");
	}
}

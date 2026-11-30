//------------------------------------------------------------------------------------------------
//! Harness verb `pirate <tune|away|off>` (replay round 2026-11-30, #5211): puts the caller's carried radios on
//! the pirate station without a gang channel in the way.
//!   tune   every carried radio is powered and tuned to the station frequency (`LF_PirateRadio.Frequency()`)
//!   away   every carried radio goes back to its lowest channel
//!   off    every carried radio is powered down
//! Dev-gated on the server; the client's own `LF_PirateRadioListener` then plays or stops the line.
//------------------------------------------------------------------------------------------------
modded class LF_AgentHarnessVerbs
{
	override bool Handle(LF_AgentCommand cmd)
	{
		if (cmd.Verb != "pirate")
			return super.Handle(cmd);

		SCR_ChimeraCharacter character = LF_Utils.GetLocalCharacter();
		if (!character || cmd.Arg1.IsEmpty())
		{
			LF_AgentHarness.Answer(cmd.Id, "error", "usage: pirate tune|away|off (needs a character)");
			return true;
		}

		character.LF_AskHarnessPirate(cmd.Id, cmd.Arg1);
		return true;
	}
}

//------------------------------------------------------------------------------------------------
modded class SCR_ChimeraCharacter
{
	//------------------------------------------------------------------------------------------------
	void LF_AskHarnessPirate(int commandId, string action)
	{
		if (Replication.IsServer())
		{
			LF_HarnessPirateDo(commandId, action);
			return;
		}

		Rpc(RpcAsk_LF_HarnessPirate, commandId, action);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_LF_HarnessPirate(int commandId, string action)
	{
		if (!LF_DevGate.CheckHarnessRequest(this, "pirate"))
		{
			LF_HarnessReply(commandId, "error", LF_AgentHarness.REFUSED_DEV_GATE);
			return;
		}

		LF_HarnessPirateDo(commandId, action);
	}

	//------------------------------------------------------------------------------------------------
	protected void LF_HarnessPirateDo(int commandId, string action)
	{
		array<BaseRadioComponent> radios = {};
		LF_ServiceRadio.FindCarried(this, radios);
		if (radios.IsEmpty())
		{
			LF_HarnessReply(commandId, "error", "no_radio_carried");
			return;
		}

		int done = 0;
		foreach (BaseRadioComponent radio : radios)
		{
			BaseTransceiver transceiver = radio.GetTransceiver(0);
			if (action == "tune")
			{
				if (!radio.IsPowered())
					radio.SetPower(true);

				if (LF_ServiceRadio.Tune(radio, LF_PirateRadio.Frequency()))
					done++;
			}
			else if (action == "away")
			{
				if (transceiver)
				{
					transceiver.SetFrequency(transceiver.GetMinFrequency());
					done++;
				}
			}
			else if (action == "off")
			{
				radio.SetPower(false);
				done++;
			}
		}

		LF_Debug.Info(LF_PirateRadio.FEATURE, string.Format("harness pirate %1: %2 radio(s)", action, done));
		LF_HarnessReply(commandId, "ok", string.Format("%1 radios=%2 station=%3", action, done, LF_PirateRadio.Frequency()));
	}
}

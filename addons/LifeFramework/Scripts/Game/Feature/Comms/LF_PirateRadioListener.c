//------------------------------------------------------------------------------------------------
//! The client tick of the pirate station (#5288, IN-14): twice a second it reads which frequency
//! the local player's radios are on (the vanilla voice controller's radio entries, the same list
//! the radio HUD shows) and hands that, the player's position and the clock to
//! `LF_PirateRadioPlayer.Update`. Nothing here is replicated: the player's own radio already knows
//! its frequency and power on every machine, and the line is picked from the clock.
class LF_PirateRadioListener
{
	//! Often enough that a tune-in answers at once and a looped line restarts without a long gap.
	static const int TICK_MS = 500; // lf-fixed: client poll step, not a gameplay knob

	protected static bool s_bTicking;

	//------------------------------------------------------------------------------------------------
	static void ResetStatics()
	{
		if (s_bTicking && GetGame() && GetGame().GetCallqueue())
			GetGame().GetCallqueue().Remove(Tick);

		s_bTicking = false;
	}

	//------------------------------------------------------------------------------------------------
	//! Start ticking on this machine. Safe to call again: it ticks once.
	static void Start()
	{
		if (s_bTicking || !GetGame() || !GetGame().GetCallqueue())
			return;

		s_bTicking = true;
		GetGame().GetCallqueue().CallLater(Tick, TICK_MS, true);
		LF_Debug.Info(LF_PirateRadio.FEATURE, "pirate radio: listening for the station on this machine");
	}

	//------------------------------------------------------------------------------------------------
	//! \return The station's frequency when a powered radio the local player carries is tuned to it, else 0.
	static int TunedKHz()
	{
		int station = LF_PirateRadio.Frequency();
		if (station <= 0 || !GetGame() || !GetGame().GetPlayerController())
			return 0;

		SCR_VONController von = SCR_VONController.Cast(GetGame().GetPlayerController().FindComponent(SCR_VONController));
		if (!von)
			return 0;

		array<ref SCR_VONEntry> entries = {};
		von.GetVONEntries(entries);
		foreach (SCR_VONEntry entry : entries)
		{
			SCR_VONEntryRadio radioEntry = SCR_VONEntryRadio.Cast(entry);
			if (!radioEntry)
				continue;

			BaseTransceiver transceiver = radioEntry.GetTransceiver();
			if (!transceiver)
				continue;

			BaseRadioComponent radio = transceiver.GetRadio();
			if (!radio || !radio.IsPowered())
				continue;

			if (transceiver.GetFrequency() == station)
				return station;
		}

		return 0;
	}

	//------------------------------------------------------------------------------------------------
	protected static void Tick()
	{
		SCR_ChimeraCharacter me = LF_Utils.GetLocalCharacter();
		if (!me)
		{
			LF_PirateRadioPlayer.Update(0, vector.Zero, System.GetUnixTime());
			return;
		}

		LF_PirateRadioPlayer.Update(TunedKHz(), me.GetOrigin(), System.GetUnixTime());
	}
}

//------------------------------------------------------------------------------------------------
//! World-end reset of LF_PirateRadioListener's statics (LF_StaticReset finds it by reflection).
class LF_PirateRadioListener_StaticResetHook : LF_StaticResetHook
{
	override string Owner()
	{
		return "LF_PirateRadioListener";
	}

	override void Apply()
	{
		LF_PirateRadioListener.ResetStatics();
	}
}

//------------------------------------------------------------------------------------------------
//! A player's machine starts listening once it controls a body; a dedicated server never does.
modded class SCR_PlayerController
{
	//------------------------------------------------------------------------------------------------
	override void OnControlledEntityChanged(IEntity from, IEntity to)
	{
		super.OnControlledEntityChanged(from, to);
		if (System.IsConsoleApp() || RplSession.Mode() == RplMode.Dedicated)
			return;

		if (GetGame().GetPlayerController() == this)
			LF_PirateRadioListener.Start();
	}
}

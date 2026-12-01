//------------------------------------------------------------------------------------------------
//! The substation cut (RV-8, #5704, D14). Server only.
//!
//! A crew that pulls the breakers at the substation during prep (LF_EReservePhase.PREP) darkens the
//! depot (the replicated flag on the game mode, read by the floodlights) and delays the depot alarm
//! by DELAY_SECONDS: the alarm still counts as raised the moment the door goes or a guard lies
//! stunned, but the officers' call and the HUD timer start a minute later (LF_ReserveAlarm).
//!
//! The cut works only in prep: before a run there is nothing to cut for, and once the crew is at
//! the door the line is already watched. It works once per run and ends with the run
//! (LF_ReserveJob.Clear -> OnRunEnded). The world switch that calls Cut is the kit RV-15.
class LF_ReserveSubstation
{
	static const string FEATURE = "Reserve";
	//! How long the cut holds the alarm back; RV-11 moves the number into the pack config.
	static const int DELAY_SECONDS = 60; // lf-fixed: D14 default until RV-11's pack config

	// Refusal codes: machine-readable, not player text.
	static const string REFUSE_NOT_SERVER = "not_server";
	static const string REFUSE_NOT_PREP = "not_prep";
	static const string REFUSE_CUT = "cut";

	protected static bool s_bCut;

	//------------------------------------------------------------------------------------------------
	static void ResetStatics()
	{
		s_bCut = false;
	}

	//------------------------------------------------------------------------------------------------
	//! Why the substation may not be cut now, as a REFUSE_* code; "" when it may.
	static string Refuse(int now)
	{
		if (!LF_ReserveJob.IsAuthority())
			return REFUSE_NOT_SERVER;

		if (LF_ReserveJob.Phase(now) != LF_EReservePhase.PREP)
			return REFUSE_NOT_PREP;

		if (s_bCut)
			return REFUSE_CUT;

		return string.Empty;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: the crew pulls the breakers. The depot goes dark and the alarm is delayed. A cut out
	//! of prep, off the server or a second time in the run changes nothing and logs why.
	//! \return True when the substation was cut now.
	static bool Cut(int now)
	{
		string refusal = Refuse(now);
		if (!refusal.IsEmpty())
		{
			LF_Debug.Info(FEATURE, string.Format("substation cut refused: %1", refusal));
			return false;
		}

		s_bCut = true;
		PublishDark();
		LF_Debug.Info(FEATURE, string.Format("substation cut in prep: the depot is dark, the alarm waits %1 s", DELAY_SECONDS));
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Server, from LF_ReserveJob when the run ends: the power comes back.
	static void OnRunEnded()
	{
		if (!s_bCut)
			return;

		s_bCut = false;
		PublishDark();
		LF_Debug.Info(FEATURE, "substation cut ended with the run");
	}

	//------------------------------------------------------------------------------------------------
	static bool IsCut()
	{
		return s_bCut;
	}

	//------------------------------------------------------------------------------------------------
	//! Seconds the depot alarm waits before it reaches the officers: DELAY_SECONDS after a cut, else 0.
	static int AlarmDelay()
	{
		if (s_bCut)
			return DELAY_SECONDS;

		return 0;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: bump the replicated flag on the game mode (on a change only).
	protected static void PublishDark()
	{
		if (!GetGame())
			return;

		LF_GameModeRoleplay gameMode = LF_GameModeRoleplay.Cast(GetGame().GetGameMode());
		if (gameMode)
			gameMode.LF_SetReserveDark(s_bCut);
	}
}

//------------------------------------------------------------------------------------------------
//! World-end reset of LF_ReserveSubstation's statics (LF_StaticReset finds it by reflection).
class LF_ReserveSubstation_StaticResetHook : LF_StaticResetHook
{
	override string Owner()
	{
		return "LF_ReserveSubstation";
	}

	override void Apply()
	{
		LF_ReserveSubstation.ResetStatics();
	}
}

//------------------------------------------------------------------------------------------------
//! Whether the depot is dark, for every client (the floodlights), on the always replicated game
//! mode: JIP gets it in the snapshot. Bumped on a change only.
modded class LF_GameModeRoleplay
{
	[RplProp()]
	protected bool m_bLF_ReserveDark;

	//------------------------------------------------------------------------------------------------
	//! Server: bumps only when the flag changes.
	void LF_SetReserveDark(bool dark)
	{
		if (!Replication.IsServer())
			return;

		if (dark == m_bLF_ReserveDark)
			return;

		m_bLF_ReserveDark = dark;
		Replication.BumpMe();
	}

	//------------------------------------------------------------------------------------------------
	//! True while the substation is cut, on any machine.
	bool LF_IsReserveDark()
	{
		return m_bLF_ReserveDark;
	}
}

// LF_ReserveRotaSheet.c - the rota papers on screen (RV-4, #5700). Paperwork is the one allowed kind
// of full screen: a paper sheet of UI kit parts listing the depot's guard shifts and the days the
// papers have left. The server sends the shifts (LF_ReserveRota.SheetData); the client never reads
// its own config for them.
//------------------------------------------------------------------------------------------------

//------------------------------------------------------------------------------------------------
//! What the server sends: the shifts on the wire ("start-end-guards;...") and the days left.
class LF_ReserveRotaSheetData
{
	string m_sShifts;
	int m_iDaysLeft;
}

//------------------------------------------------------------------------------------------------
//! The papers on the reader's screen. Client only, LF_UIScreen with the paper skin.
class LF_ReserveRotaSheet
{
	static const float CLOSE_DISTANCE = 4.0; // lf-fixed: walk this far from the quartermaster and the papers close

	static const float SHEET_HEIGHT = 440; // lf-fixed: resting card height in reference pixels; it grows to fit the shifts

	protected static ref LF_UIScreen s_Screen;

	//------------------------------------------------------------------------------------------------
	static void ResetStatics()
	{
		s_Screen = null;
	}

	//------------------------------------------------------------------------------------------------
	//! "06:00".
	static string Hour(int hour)
	{
		if (hour < 10)
			return string.Format("0%1:00", hour);

		return string.Format("%1:00", hour);
	}

	//------------------------------------------------------------------------------------------------
	//! One shift line: "06:00 to 14:00, 2 guards".
	static string ShiftLine(notnull LF_ReserveRotaShift shift)
	{
		if (shift.m_iGuards == 1)
			return WidgetManager.Translate("#LF-ReserveRota_ShiftOne", Hour(shift.m_iStartHour), Hour(shift.m_iEndHour));

		return WidgetManager.Translate("#LF-ReserveRota_Shift", Hour(shift.m_iStartHour), Hour(shift.m_iEndHour), shift.m_iGuards);
	}

	//------------------------------------------------------------------------------------------------
	//! "Good for 5 more days." / "Good for 1 more day.".
	static string ValidLine(int daysLeft)
	{
		if (daysLeft == 1)
			return WidgetManager.Translate("#LF-ReserveRota_PaperValidOne");

		return WidgetManager.Translate("#LF-ReserveRota_PaperValid", daysLeft);
	}

	//------------------------------------------------------------------------------------------------
	//! The sheet's parts, top to bottom.
	static array<ref LF_UIPart> BuildParts(notnull LF_ReserveRotaSheetData data)
	{
		array<ref LF_ReserveRotaShift> shifts = {};
		LF_ReserveRota.DecodeShifts(data.m_sShifts, shifts);

		array<ref LF_UIPart> parts = {};
		parts.Insert(LF_UIPart.Create(LF_EUIPartKind.TITLE, "RotaTitle", "#LF-ReserveRota_PaperTitle"));
		parts.Insert(LF_UIPart.Create(LF_EUIPartKind.LINE, "RotaIntro", "#LF-ReserveRota_PaperIntro"));
		parts.Insert(LF_UIPart.Create(LF_EUIPartKind.RULE, "RotaRule", ""));
		parts.Insert(LF_UIPart.Create(LF_EUIPartKind.HEADING, "RotaShiftsHeading", "#LF-ReserveRota_PaperShifts"));
		if (shifts.IsEmpty())
			parts.Insert(LF_UIPart.Create(LF_EUIPartKind.LINE, "RotaShiftNone", "#LF-ReserveRota_PaperNoShifts"));

		foreach (int i, LF_ReserveRotaShift shift : shifts)
		{
			parts.Insert(LF_UIPart.Create(LF_EUIPartKind.LINE, "RotaShift" + i, ShiftLine(shift)));
		}

		parts.Insert(LF_UIPart.Create(LF_EUIPartKind.RULE, "RotaRule2", ""));
		parts.Insert(LF_UIPart.Create(LF_EUIPartKind.LINE, "RotaValid", ValidLine(data.m_iDaysLeft)));
		parts.Insert(LF_UIPart.Create(LF_EUIPartKind.CLOSE, "RotaClose", "#LF-ReserveRota_PaperClose"));
		return parts;
	}

	//------------------------------------------------------------------------------------------------
	//! Opens the papers. \param trader The quartermaster; null opens with no distance close.
	static LF_UIScreen Open(notnull LF_ReserveRotaSheetData data, IEntity trader)
	{
		Hide();
		s_Screen = LF_UIScreen.Open(BuildParts(data), LF_UISkin.Arrival(SHEET_HEIGHT));
		if (!s_Screen)
		{
			LF_Debug.Error(LF_ReserveRota.FEATURE, "rota papers failed to open");
			return null;
		}

		s_Screen.CloseOnDeath();
		s_Screen.CloseWhenUncontrolled();
		if (trader)
			s_Screen.CloseBeyond(CLOSE_DISTANCE, trader.GetID());

		SCR_UISoundEntity.SoundEvent(SCR_SoundEvent.TURN_PAGE);
		return s_Screen;
	}

	//------------------------------------------------------------------------------------------------
	static void Hide()
	{
		if (!s_Screen)
			return;

		s_Screen.Close();
		s_Screen = null;
	}
}

//------------------------------------------------------------------------------------------------
//! World-end reset of LF_ReserveRotaSheet's statics (LF_StaticReset finds it by reflection).
class LF_ReserveRotaSheet_StaticResetHook : LF_StaticResetHook
{
	override string Owner()
	{
		return "LF_ReserveRotaSheet";
	}

	override void Apply()
	{
		LF_ReserveRotaSheet.ResetStatics();
	}
}

//------------------------------------------------------------------------------------------------
//! Harness `rotasheet open [days]|close` (#6304): the rota papers on this client's screen for the session
//! picture (three stand-in shifts, no quartermaster, nothing sent).
modded class LF_AgentHarnessVerbs
{
	override bool Handle(LF_AgentCommand cmd)
	{
		if (cmd.Verb != "rotasheet")
			return super.Handle(cmd);

		if (cmd.Arg1 == "close")
		{
			LF_ReserveRotaSheet.Hide();
			LF_AgentHarness.Answer(cmd.Id, "ok", "closed");
			return true;
		}

		LF_ReserveRotaSheetData data = new LF_ReserveRotaSheetData();
		data.m_sShifts = "6-14-2;14-22-2;22-6-1";
		data.m_iDaysLeft = 5;
		if (cmd.Arg1 == "open" && cmd.Arg2 != "")
			data.m_iDaysLeft = cmd.Arg2.ToInt();

		if (!LF_ReserveRotaSheet.Open(data, null))
		{
			LF_AgentHarness.Answer(cmd.Id, "error", "not_opened");
			return true;
		}

		LF_AgentHarness.Answer(cmd.Id, "ok", "opened");
		return true;
	}
}

//------------------------------------------------------------------------------------------------
//! Server -> reader: the rota papers ride the player controller the reader owns.
modded class SCR_PlayerController
{
	//------------------------------------------------------------------------------------------------
	//! Server: opens the rota papers on this player's machine. On a listen host the Owner Rpc to its
	//! own controller runs at once inside the call (AGENTS.md "RPC direction"), so no host branch.
	void LF_SendReserveRota(RplId trader, notnull LF_ReserveRotaSheetData data)
	{
		if (!Replication.IsServer())
			return;

		Rpc(RpcDo_LF_ReserveRota, trader, data.m_sShifts, data.m_iDaysLeft);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_LF_ReserveRota(RplId trader, string shifts, int daysLeft)
	{
		LF_ReserveRotaSheetData data = new LF_ReserveRotaSheetData();
		data.m_sShifts = shifts;
		data.m_iDaysLeft = daysLeft;

		IEntity traderEntity;
		RplComponent rpl = RplComponent.Cast(Replication.FindItem(trader));
		if (rpl)
			traderEntity = rpl.GetEntity();

		LF_ReserveRotaSheet.Open(data, traderEntity);
	}
}

//------------------------------------------------------------------------------------------------
//! The HUD event timer line (#5325, BB-10 of #5215): one text line under the jail clock with a running
//! event's phase and the time left, "Escape: 12:40". It shows to the people in the event (the
//! prisoners, the crew and the police on duty) and is gone when the event ends or the player is a
//! bystander.
//!
//! Client only. It counts down from the replicated phase end (the game mode's RplProp pair, JIP
//! included), once a second on the local call queue: nothing goes over the network per second. The end
//! is replicated in seconds of the server clock (ChimeraWorld.GetServerTimestamp, the same on every
//! peer; the way the process machines count) and read against that clock here, never against the
//! client's own wall clock: a PC whose clock is minutes off reads the true time left.
//!
//! Generic seam: Compose, LabelKey-style keys and ShouldShow take a label key and an end time (server
//! clock seconds), so another event adds a source in Read and reuses the line, the layout and the format.
class LF_EventTimerLine
{
	static const string FEATURE = "EventTimer";	// lf-fixed: the [LFDebug:EventTimer] log tag
	static const ResourceName LAYOUT = "{4E9A2C7D5B1F8063}UI/Layouts/HUD/LF_EventTimerLine.layout";
	static const string LINE_KEY = "#LF-EventTimer_Line";
	static const string KEY_PREP = "#LF-EventTimer_BreakPrep";
	static const string KEY_ESCAPE = "#LF-EventTimer_BreakEscape";
	static const string KEY_EXTRACTION = "#LF-EventTimer_BreakExtraction";
	static const string KEY_OUTCOME = "#LF-EventTimer_BreakOutcome";
	static const string KEY_RESERVE = "#LF-EventTimer_ReserveAlarm";

	protected static Widget s_wRoot;
	protected static TextWidget s_wLine;
	protected static bool s_bTicking;
	protected static string s_sShown;

	//------------------------------------------------------------------------------------------------
	//! Pure: the line text for a label key and an end time (server-clock seconds, \p now on the same
	//! clock), "" when there is no event (empty key, no end time) or the time is up.
	static string Compose(string labelKey, int endsAt, int now)
	{
		if (labelKey.IsEmpty() || endsAt <= 0 || endsAt <= now)
			return "";

		string clock = LF_JailBooking.Clock(endsAt - now);
		return WidgetManager.Translate(LINE_KEY, WidgetManager.Translate(labelKey), clock);
	}

	//------------------------------------------------------------------------------------------------
	//! Pure, server: a phase end given in unix seconds, as server-clock seconds. \p unixNow and
	//! \p serverNow are the same instant on the two clocks; the difference (the time left) is all that
	//! carries over. 0 when no end is set or it is spent; at least 1 otherwise (0 is "no event").
	static int ServerClockEnd(int endsAtUnix, int unixNow, int serverNow)
	{
		if (endsAtUnix <= 0 || endsAtUnix <= unixNow)
			return 0;

		return LF_Utils.MaxInt(serverNow + (endsAtUnix - unixNow), 1);
	}

	//------------------------------------------------------------------------------------------------
	//! Pure: the label key of a prison break phase, "" when no break runs.
	static string BreakLabelKey(int phase)
	{
		if (phase == LF_EPrisonBreakPhase.PREP)
			return KEY_PREP;

		if (phase == LF_EPrisonBreakPhase.ESCAPE)
			return KEY_ESCAPE;

		if (phase == LF_EPrisonBreakPhase.EXTRACTION)
			return KEY_EXTRACTION;

		if (phase == LF_EPrisonBreakPhase.OUTCOME)
			return KEY_OUTCOME;

		return "";
	}

	//------------------------------------------------------------------------------------------------
	//! Pure: who sees the line. A bystander (a civilian in none of the three roles) does not.
	static bool ShouldShow(bool prisoner, bool crew, bool officerOnDuty)
	{
		return prisoner || crew || officerOnDuty;
	}

	//------------------------------------------------------------------------------------------------
	//! Client: the break's phase pair from the game mode, "" key when none runs.
	static void ReadBreak(out string labelKey, out int endsAt)
	{
		labelKey = "";
		endsAt = 0;
		if (!GetGame())
			return;

		LF_GameModeRoleplay gameMode = LF_GameModeRoleplay.Cast(GetGame().GetGameMode());
		if (!gameMode)
			return;

		labelKey = BreakLabelKey(gameMode.LF_GetPrisonBreakPhase());
		endsAt = gameMode.LF_GetPrisonBreakEndsAtServerClock();
	}

	//------------------------------------------------------------------------------------------------
	//! Client: the reserve depot alarm's end from the game mode, "" key when none runs (RV-10).
	static void ReadReserve(out string labelKey, out int endsAt)
	{
		labelKey = "";
		endsAt = 0;
		if (!GetGame())
			return;

		LF_GameModeRoleplay gameMode = LF_GameModeRoleplay.Cast(GetGame().GetGameMode());
		if (!gameMode)
			return;

		endsAt = gameMode.LF_GetReserveAlarmEndsAtServerClock();
		if (endsAt > 0)
			labelKey = KEY_RESERVE;
	}

	//------------------------------------------------------------------------------------------------
	//! Client: is the local character a prisoner, a crew member (in an organisation) or an officer on duty?
	static bool LocalInvolved(IEntity me)
	{
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(me);
		if (!character)
			return false;

		bool prisoner = character.LF_GetJailSecondsLeft() > 0;
		bool crew = !LF_OrgReplication.ViewOf(character).m_sOrgId.IsEmpty();
		bool officer = LF_PlayerInteraction.IsOnDutyPolice(character);
		return ShouldShow(prisoner, crew, officer);
	}

	//------------------------------------------------------------------------------------------------
	//! Client: starts the once-a-second refresh (idempotent). Called when the local player takes a body.
	static void Start()
	{
		if (s_bTicking || !GetGame() || RplSession.Mode() == RplMode.Dedicated || !GetGame().GetCallqueue())
			return;

		GetGame().GetCallqueue().CallLater(Tick, 1000, true);
		s_bTicking = true;
		Tick();
	}

	//------------------------------------------------------------------------------------------------
	protected static void Tick()
	{
		string labelKey;
		int endsAt;
		ReadBreak(labelKey, endsAt);
		if (labelKey.IsEmpty())
			ReadReserve(labelKey, endsAt);

		string text = "";
		if (LocalInvolved(LF_Utils.GetLocalCharacter()))
			text = Compose(labelKey, endsAt, LF_ProcessRunFxComponent.ServerNow());

		if (text.IsEmpty())
		{
			Remove();
			return;
		}

		Show(text);
	}

	//------------------------------------------------------------------------------------------------
	protected static void Show(string text)
	{
		if (!s_wRoot)
		{
			WorkspaceWidget workspace = GetGame().GetWorkspace();
			if (!workspace)
				return;

			s_wRoot = workspace.CreateWidgets(LAYOUT);
			if (!s_wRoot)
			{
				LF_Debug.Error(FEATURE, "event timer layout did not load: " + LAYOUT);
				return;
			}

			s_wLine = TextWidget.Cast(s_wRoot.FindAnyWidget("Line"));
			LF_Debug.Info(FEATURE, "event timer shown: " + text);
		}

		s_sShown = text;
		if (s_wLine)
			s_wLine.SetText(text);
	}

	//------------------------------------------------------------------------------------------------
	protected static void Remove()
	{
		s_sShown = "";
		if (!s_wRoot)
			return;

		s_wRoot.RemoveFromHierarchy();
		s_wRoot = null;
		s_wLine = null;
		LF_Debug.Info(FEATURE, "event timer removed");
	}

	//------------------------------------------------------------------------------------------------
	//! The line as shown now, "none" when hidden (the harness reads it).
	static string Describe()
	{
		if (!s_wRoot || s_sShown.IsEmpty())
			return "none";

		return "shown@" + s_sShown;
	}

	//------------------------------------------------------------------------------------------------
	static void ResetStatics()
	{
		if (s_bTicking && GetGame() && GetGame().GetCallqueue())
			GetGame().GetCallqueue().Remove(Tick);

		s_bTicking = false;
		Remove();
	}
}

//------------------------------------------------------------------------------------------------
//! The local player taking a body starts the line's refresh; it then follows the replicated pair.
modded class SCR_PlayerController
{
	//------------------------------------------------------------------------------------------------
	override void OnControlledEntityChanged(IEntity from, IEntity to)
	{
		super.OnControlledEntityChanged(from, to);

		if (!to || RplSession.Mode() == RplMode.Dedicated || GetGame().GetPlayerController() != this)
			return;

		LF_EventTimerLine.Start();
	}
}

//------------------------------------------------------------------------------------------------
class LF_EventTimerLine_StaticResetHook : LF_StaticResetHook
{
	override string Owner()
	{
		return "LF_EventTimerLine";
	}

	override void Apply()
	{
		LF_EventTimerLine.ResetStatics();
	}
}

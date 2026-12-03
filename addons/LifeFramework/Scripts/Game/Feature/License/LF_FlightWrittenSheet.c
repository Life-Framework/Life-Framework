// LF_FlightWrittenSheet.c: the pilot check's written sheet (#5341, D7). Client only; the server's half is
// LF_FlightCheckDesk. The one paperwork screen of the check: built from UI kit parts on the paper skin
// (docs/style-guide.md "Screens"), no new .layout, no colours or fonts here. One question at a time,
// three printed choices; the last choice sends the five answers to the server, which marks them
// (LF_FlightCheck.SubmitSheet) and answers in words. Every text is a localization key.

//------------------------------------------------------------------------------------------------
class LF_FlightWrittenSheet
{
	static const string FEATURE = "License";
	static const string PART_TITLE = "FlightSheetTitle";
	static const string PART_PROGRESS = "FlightSheetProgress";
	static const string PART_QUESTION = "FlightSheetQuestion";
	static const string PART_CHOICE = "FlightSheetChoice";
	static const string PART_CLOSE = "FlightSheetClose";
	static const int QUESTIONS = 5;	// lf-fixed: mirrors LF_FlightCheck.CorrectAnswers, the answer key is five long
	static const int CHOICES = 3;	// lf-fixed: three printed choices per question
	// lf-fixed: wide enough that the longest printed choice (question 5) fits one button line
	static const float SHEET_WIDTH = 840;
	static const float SHEET_HEIGHT = 440;	// lf-fixed: resting card height in reference pixels; the card grows to fit

	protected static ref LF_FlightWrittenSheet s_Sheet;

	protected ref LF_UIScreen m_Screen;
	protected ref array<int> m_aAnswers = {};
	protected bool m_bDone;

	//------------------------------------------------------------------------------------------------
	static bool IsOpen()
	{
		return s_Sheet && s_Sheet.m_Screen && s_Sheet.m_Screen.IsOpen();
	}

	//------------------------------------------------------------------------------------------------
	//! The question being asked now (0 based), or -1 when no sheet is open.
	static int CurrentQuestion()
	{
		if (!s_Sheet)
			return -1;

		return s_Sheet.m_aAnswers.Count();
	}

	//------------------------------------------------------------------------------------------------
	static string QuestionKey(int question)
	{
		array<string> keys = {"#LF-FlightSheet_Q1", "#LF-FlightSheet_Q2", "#LF-FlightSheet_Q3", "#LF-FlightSheet_Q4", "#LF-FlightSheet_Q5"};
		if (question < 0 || question >= keys.Count())
			return keys[0];

		return keys[question];
	}

	//------------------------------------------------------------------------------------------------
	//! The printed choice (0 based) of a question (0 based).
	static string ChoiceKey(int question, int choice)
	{
		array<string> keys = {
			"#LF-FlightSheet_Q1_1", "#LF-FlightSheet_Q1_2", "#LF-FlightSheet_Q1_3",
			"#LF-FlightSheet_Q2_1", "#LF-FlightSheet_Q2_2", "#LF-FlightSheet_Q2_3",
			"#LF-FlightSheet_Q3_1", "#LF-FlightSheet_Q3_2", "#LF-FlightSheet_Q3_3",
			"#LF-FlightSheet_Q4_1", "#LF-FlightSheet_Q4_2", "#LF-FlightSheet_Q4_3",
			"#LF-FlightSheet_Q5_1", "#LF-FlightSheet_Q5_2", "#LF-FlightSheet_Q5_3"
		};
		int at = question * CHOICES + choice;
		if (question < 0 || question >= QUESTIONS || choice < 0 || choice >= CHOICES || at >= keys.Count())
			return keys[0];

		return keys[at];
	}

	//------------------------------------------------------------------------------------------------
	static string ChoiceName(int choice)
	{
		return PART_CHOICE + choice.ToString();
	}

	//------------------------------------------------------------------------------------------------
	//! \return The choice a part name stands for, or -1 for any other part.
	static int ChoiceIndex(string name)
	{
		if (!name.StartsWith(PART_CHOICE))
			return -1;

		string number = name.Substring(PART_CHOICE.Length(), name.Length() - PART_CHOICE.Length());
		if (number.IsEmpty())
			return -1;

		int choice = number.ToInt();
		if (choice < 0 || choice >= CHOICES)
			return -1;

		return choice;
	}

	//------------------------------------------------------------------------------------------------
	static LF_UISkin Skin()
	{
		LF_UISkin skin = LF_UISkin.Arrival(SHEET_HEIGHT);
		skin.m_fWidth = SHEET_WIDTH;
		return skin;
	}

	//------------------------------------------------------------------------------------------------
	//! The parts of the sheet: heading, progress, the question, the choices and Close.
	static array<ref LF_UIPart> BuildParts()
	{
		ref array<ref LF_UIPart> parts = {};
		parts.Insert(LF_UIPart.Create(LF_EUIPartKind.TITLE, PART_TITLE, "#LF-FlightSheet_Title"));
		parts.Insert(LF_UIPart.Create(LF_EUIPartKind.LINE, PART_PROGRESS, "#LF-FlightSheet_Intro"));
		parts.Insert(LF_UIPart.Create(LF_EUIPartKind.LINE, PART_QUESTION, QuestionKey(0)));
		for (int c = 0; c < CHOICES; c++)
			parts.Insert(LF_UIPart.Create(LF_EUIPartKind.BUTTON, ChoiceName(c), ChoiceKey(0, c)));

		parts.Insert(LF_UIPart.Create(LF_EUIPartKind.CLOSE, PART_CLOSE, "#LF-FlightSheet_Close"));
		return parts;
	}

	//------------------------------------------------------------------------------------------------
	//! Opens the sheet at question 1. A sheet already on screen is replaced.
	//! \return The screen, or null when it failed to open (logged).
	static LF_UIScreen Open()
	{
		Hide();
		LF_FlightWrittenSheet sheet = new LF_FlightWrittenSheet();
		sheet.m_Screen = LF_UIScreen.Open(BuildParts(), Skin());
		if (!sheet.m_Screen)
		{
			LF_Debug.Error(FEATURE, "flight sheet failed to open");
			return null;
		}

		s_Sheet = sheet;
		sheet.m_Screen.GetOnButton().Insert(sheet.OnButton);
		sheet.m_Screen.GetOnClosed().Insert(sheet.OnClosed);
		sheet.m_Screen.CloseOnDeath();
		sheet.Paint();
		LF_Debug.Info(FEATURE, "flight sheet open");
		return sheet.m_Screen;
	}

	//------------------------------------------------------------------------------------------------
	//! Opens the sheet and turns it to a later question (1 based; the earlier ones count as the first
	//! choice). A session picture of a mid-sheet question; nothing is sent to the server from here.
	//! \return The screen, or null when it failed to open.
	static LF_UIScreen OpenAt(int question)
	{
		LF_UIScreen screen = Open();
		if (!screen || !s_Sheet)
			return screen;

		int target = LF_Utils.ClampInt(question - 1, 0, QUESTIONS - 1);
		while (s_Sheet.m_aAnswers.Count() < target)
			s_Sheet.m_aAnswers.Insert(0);

		s_Sheet.Paint();
		return screen;
	}

	//------------------------------------------------------------------------------------------------
	//! Takes the sheet down.
	static void Hide()
	{
		if (!s_Sheet)
			return;

		LF_FlightWrittenSheet sheet = s_Sheet;
		s_Sheet = null;
		sheet.m_bDone = true;
		sheet.Release();
	}

	//------------------------------------------------------------------------------------------------
	protected void Release()
	{
		if (!m_Screen)
			return;

		m_Screen.GetOnButton().Remove(OnButton);
		m_Screen.GetOnClosed().Remove(OnClosed);
		m_Screen.Close();
		m_Screen = null;
	}

	//------------------------------------------------------------------------------------------------
	//! Puts the current question and its choices on the paper.
	protected void Paint()
	{
		if (!m_Screen)
			return;

		int question = m_aAnswers.Count();
		m_Screen.SetLine(PART_PROGRESS, LF_Terms.Text("#LF-FlightSheet_Progress", (question + 1).ToString(), QUESTIONS.ToString()));
		m_Screen.SetLine(PART_QUESTION, LF_Terms.Text(QuestionKey(question)));
		for (int c = 0; c < CHOICES; c++)
			m_Screen.SetButtonText(ChoiceName(c), LF_Terms.Text(ChoiceKey(question, c)));
	}

	//------------------------------------------------------------------------------------------------
	protected void OnButton(string name)
	{
		if (m_bDone || !m_Screen)
			return;

		int choice = ChoiceIndex(name);
		if (choice < 0)
			return;

		m_aAnswers.Insert(choice);
		if (m_aAnswers.Count() < QUESTIONS)
		{
			Paint();
			return;
		}

		Send();
	}

	//------------------------------------------------------------------------------------------------
	//! Sends the five answers and takes the sheet down; the server answers in words.
	protected void Send()
	{
		string csv = LF_FlightCheckDesk.AnswersCsv(m_aAnswers);
		LF_Debug.Info(FEATURE, string.Format("flight sheet handed in: %1", csv));
		SCR_PlayerController controller = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (controller)
			controller.LF_AskSubmitFlightSheet(csv);
		else
			LF_Debug.Error(FEATURE, "flight sheet: no local player controller to hand it in");

		Hide();
	}

	//------------------------------------------------------------------------------------------------
	protected void OnClosed()
	{
		if (m_bDone || s_Sheet != this)
			return;

		m_bDone = true;
		s_Sheet = null;
		m_Screen = null;
		LF_Debug.Info(FEATURE, "flight sheet closed unfinished; the booking stays, visit the desk again");
	}

	//------------------------------------------------------------------------------------------------
	static void ResetStatics()
	{
		s_Sheet = null;
	}
}

//------------------------------------------------------------------------------------------------
//! Harness `flightsheet open [question]|close|state` (#5373): the pilot check's written sheet on this client's
//! screen, for the session picture. `open 4` turns it to question 4 of 5. Nothing is sent to the server and
//! no fee moves; the real path is the desk's Book row. `state` answers `open:<question>` or `closed`.
modded class LF_AgentHarnessVerbs
{
	override bool Handle(LF_AgentCommand cmd)
	{
		if (cmd.Verb != "flightsheet")
			return super.Handle(cmd);

		if (cmd.Arg1 == "close")
		{
			LF_FlightWrittenSheet.Hide();
			LF_AgentHarness.Answer(cmd.Id, "ok", "closed");
			return true;
		}

		if (cmd.Arg1 == "state")
		{
			if (!LF_FlightWrittenSheet.IsOpen())
			{
				LF_AgentHarness.Answer(cmd.Id, "ok", "closed");
				return true;
			}

			LF_AgentHarness.Answer(cmd.Id, "ok", "open:" + (LF_FlightWrittenSheet.CurrentQuestion() + 1).ToString());
			return true;
		}

		int question = 1;
		if (cmd.Arg1 == "open" && cmd.Arg2 != "")
			question = cmd.Arg2.ToInt();

		if (!LF_FlightWrittenSheet.OpenAt(question))
		{
			LF_AgentHarness.Answer(cmd.Id, "error", "not_opened");
			return true;
		}

		LF_AgentHarness.Answer(cmd.Id, "ok", "opened:" + (LF_FlightWrittenSheet.CurrentQuestion() + 1).ToString());
		return true;
	}
}

//------------------------------------------------------------------------------------------------
class LF_FlightWrittenSheet_StaticResetHook : LF_StaticResetHook
{
	override string Owner()
	{
		return "LF_FlightWrittenSheet";
	}

	override void Apply()
	{
		LF_FlightWrittenSheet.ResetStatics();
	}
}

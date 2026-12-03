// LF_QuizSheet.c — the orientation sheet of the rules quiz (#915). Client only.
// Built from UI kit parts (LF_UIScreen), so it takes the 1989 theme from LF_UITheme: no new
// .layout, no colours or fonts here (docs/style-guide.md "Screens").
// One question per page: the question, one button per option. After the last answer the choices go
// to the server, which scores them and sends back the result page: the rules the player got wrong
// and a Try again button, or a Continue button once they passed. Nothing here decides anything.
// Like the registration form, an unfinished sheet cannot be put away: it comes back.

class LF_QuizSheet
{
	static const string PART_TITLE = "QuizTitle";
	static const string PART_PROGRESS = "QuizProgress";
	static const string PART_BODY = "QuizBody";
	static const string PART_STATUS = "QuizStatus";
	static const string PART_RETRY = "QuizRetryButton";
	static const string PART_CONTINUE = "QuizContinueButton";
	static const string PART_NEXT = "QuizNextButton";
	static const int FEEDBACK_TIMEOUT_MS = 4000;	// lf-fixed: a silent server must not stall the quiz
	static const float QUIZ_HEIGHT = 480;	// lf-fixed: resting card height; it grows to fit the page
	static const string OPTION_PREFIX = "QuizOption";
	static const string OPTION_SUFFIX = "Button";

	protected static ref LF_QuizSheet s_Sheet;

	protected ref LF_UIScreen m_Screen;
	protected SCR_PlayerController m_Controller;
	protected ref array<ref array<string>> m_aRows = {};
	protected ref array<int> m_aAnswers = {};
	protected int m_iAttemptsLeft = -1;
	protected bool m_bDone;
	protected bool m_bSwitching;
	//! An answer was sent for judging and its verdict has not come back yet.
	protected bool m_bAwaiting;
	//! Parts of the page on screen, so MenuBack puts the same page back.
	protected ref array<ref LF_UIPart> m_aPage;

	//------------------------------------------------------------------------------------------------
	static LF_UIScreen Current()
	{
		if (!s_Sheet)
			return null;

		return s_Sheet.m_Screen;
	}

	//------------------------------------------------------------------------------------------------
	//! Opens the quiz on its first question. A sheet already on screen is replaced (a retry).
	//! \param payload The questions as LF_Quiz.BuildPayload wrote them.
	//! \param attemptsLeft Failed attempts left before the kick, -1 unlimited.
	static LF_UIScreen Open(SCR_PlayerController controller, string payload, int attemptsLeft)
	{
		Hide();
		if (!controller)
		{
			LF_Debug.Error(LF_Quiz.FEATURE, "quiz sheet refused: no player controller");
			return null;
		}

		LF_QuizSheet sheet = new LF_QuizSheet();
		sheet.m_Controller = controller;
		sheet.m_iAttemptsLeft = attemptsLeft;
		if (LF_Quiz.ParsePayload(payload, sheet.m_aRows) == 0)
		{
			LF_Debug.Error(LF_Quiz.FEATURE, "quiz sheet refused: the server sent no questions");
			return null;
		}

		s_Sheet = sheet;
		sheet.ShowQuestion();
		if (!sheet.m_Screen)
		{
			s_Sheet = null;
			return null;
		}

		LF_Debug.Info(LF_Quiz.FEATURE, string.Format("quiz sheet open, %1 question(s)", sheet.m_aRows.Count()));
		return sheet.m_Screen;
	}

	//------------------------------------------------------------------------------------------------
	//! Replaces the sheet with the result page.
	//! \param notes The explanation of each wrong answer, one per line.
	static LF_UIScreen ShowResult(SCR_PlayerController controller, bool passed, int correct, int total, int needed, int attemptsLeft, string notes)
	{
		LF_QuizSheet sheet = s_Sheet;
		if (!sheet)
		{
			sheet = new LF_QuizSheet();
			sheet.m_Controller = controller;
			s_Sheet = sheet;
		}

		sheet.m_iAttemptsLeft = attemptsLeft;
		sheet.Swap(BuildResultParts(passed, correct, total, needed, attemptsLeft, notes));
		if (!sheet.m_Screen)
		{
			s_Sheet = null;
			return null;
		}

		LF_Debug.Info(LF_Quiz.FEATURE, string.Format("quiz result shown: passed %1, %2 of %3", passed, correct, total));
		return sheet.m_Screen;
	}

	//------------------------------------------------------------------------------------------------
	//! Takes the sheet down without bringing it back.
	static void Hide()
	{
		if (!s_Sheet)
			return;

		LF_QuizSheet sheet = s_Sheet;
		s_Sheet = null;
		sheet.m_bDone = true;
		sheet.Release();
	}

	//------------------------------------------------------------------------------------------------
	//! One question page: its number, the question, one button per option.
	static array<ref LF_UIPart> BuildQuestionParts(array<string> row, int index, int total, int attemptsLeft)
	{
		ref array<ref LF_UIPart> parts = {};
		parts.Insert(LF_UIPart.Create(LF_EUIPartKind.TITLE, PART_TITLE, "#LF-Quiz_Title"));
		parts.Insert(LF_UIPart.Create(LF_EUIPartKind.HEADING, PART_PROGRESS, LF_Terms.Text("#LF-Quiz_Progress", (index + 1).ToString(), total.ToString())));
		parts.Insert(LF_UIPart.Create(LF_EUIPartKind.RICH, PART_BODY, row[0]));
		for (int i = 1; i < row.Count(); i++)
		{
			parts.Insert(LF_UIPart.Create(LF_EUIPartKind.BUTTON, OPTION_PREFIX + (i - 1).ToString() + OPTION_SUFFIX, row[i]));
		}

		if (attemptsLeft >= 0)
			parts.Insert(LF_UIPart.Create(LF_EUIPartKind.LINE, PART_STATUS, LF_Terms.Text("#LF-Quiz_Attempts", attemptsLeft.ToString())));

		return parts;
	}

	//------------------------------------------------------------------------------------------------
	//! The result page: the score, the rules to read again and the button that moves on.
	static array<ref LF_UIPart> BuildResultParts(bool passed, int correct, int total, int needed, int attemptsLeft, string notes)
	{
		ref array<ref LF_UIPart> parts = {};
		parts.Insert(LF_UIPart.Create(LF_EUIPartKind.TITLE, PART_TITLE, "#LF-Quiz_Title"));
		if (passed)
		{
			parts.Insert(LF_UIPart.Create(LF_EUIPartKind.LINE, PART_STATUS, LF_Terms.Text("#LF-Quiz_Passed", correct.ToString(), total.ToString())));
			parts.Insert(LF_UIPart.Create(LF_EUIPartKind.BUTTON, PART_CONTINUE, "#LF-Quiz_Continue"));
			return parts;
		}

		parts.Insert(LF_UIPart.Create(LF_EUIPartKind.LINE, PART_STATUS, LF_Terms.Text("#LF-Quiz_Failed", correct.ToString(), total.ToString(), needed.ToString())));
		parts.Insert(LF_UIPart.Create(LF_EUIPartKind.HEADING, PART_PROGRESS, "#LF-Quiz_Rules"));
		array<string> lines = {};
		notes.Split(LF_Quiz.ROW_SEP, lines, true);
		foreach (int i, string line : lines)
		{
			parts.Insert(LF_UIPart.Create(LF_EUIPartKind.RICH, PART_BODY + i.ToString(), line));
		}

		if (attemptsLeft == 0)
			parts.Insert(LF_UIPart.Create(LF_EUIPartKind.LINE, PART_STATUS + "Kick", "#LF-Quiz_NoAttempts"));
		else
			parts.Insert(LF_UIPart.Create(LF_EUIPartKind.BUTTON, PART_RETRY, "#LF-Quiz_Retry"));

		return parts;
	}

	//------------------------------------------------------------------------------------------------
	//! The pack's questions for a harness picture; one stand-in question when this client has none.
	static string PreviewPayload()
	{
		string payload = LF_Quiz.BuildPayload();
		if (!payload.IsEmpty())
			return payload;

		return "Who has the right of way at an unmarked crossroads?" + LF_Quiz.FIELD_SEP + "The vehicle on the right" + LF_Quiz.FIELD_SEP + "The bigger vehicle" + LF_Quiz.FIELD_SEP + "The one that got there first";
	}

	//------------------------------------------------------------------------------------------------
	//! Two rule lines for the harness's failed-result picture.
	static string PreviewNotes()
	{
		return "Vehicles on the right have the right of way at an unmarked crossroads." + LF_Quiz.ROW_SEP + "A police officer's order to stop overrides every road rule, and you stop at once.";
	}

	//------------------------------------------------------------------------------------------------
	//! The feedback page for a harness picture: no server verdict is awaited.
	static LF_UIScreen PreviewFeedback(SCR_PlayerController controller, bool correct)
	{
		LF_QuizSheet sheet = s_Sheet;
		if (!sheet)
		{
			sheet = new LF_QuizSheet();
			sheet.m_Controller = controller;
			s_Sheet = sheet;
		}

		sheet.Swap(BuildFeedbackParts(0, 10, correct, "Vehicles on the right have the right of way at an unmarked crossroads.", false));
		if (!sheet.m_Screen)
		{
			s_Sheet = null;
			return null;
		}

		return sheet.m_Screen;
	}

	//------------------------------------------------------------------------------------------------
	//! Lets go of the screen on show: stops listening to it, then closes it.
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
	protected void ShowQuestion()
	{
		int index = m_aAnswers.Count();
		if (index >= m_aRows.Count())
			return;

		Swap(BuildQuestionParts(m_aRows[index], index, m_aRows.Count(), m_iAttemptsLeft));
	}

	//------------------------------------------------------------------------------------------------
	//! Puts a page on screen in place of the one showing.
	protected void Swap(array<ref LF_UIPart> parts)
	{
		m_bSwitching = true;
		Release();

		m_bSwitching = false;
		m_aPage = parts;
		m_Screen = LF_UIScreen.Open(parts, LF_UISkin.Arrival(QUIZ_HEIGHT));
		if (!m_Screen)
		{
			LF_Debug.Error(LF_Quiz.FEATURE, "quiz sheet failed to open");
			return;
		}

		m_Screen.GetOnButton().Insert(OnButton);
		m_Screen.GetOnClosed().Insert(OnClosed);
	}

	//------------------------------------------------------------------------------------------------
	protected void OnButton(string name)
	{
		if (m_bDone || !m_Screen)
			return;

		if (name == PART_CONTINUE)
		{
			SCR_PlayerController controller = m_Controller;
			Hide();
			if (controller)
				controller.LF_AskQuizContinue();

			return;
		}

		if (name == PART_NEXT)
		{
			Advance();
			return;
		}

		if (name == PART_RETRY)
		{
			if (m_Controller)
				m_Controller.LF_AskQuizRetry();

			return;
		}

		if (!name.StartsWith(OPTION_PREFIX) || !name.EndsWith(OPTION_SUFFIX))
			return;

		if (m_bAwaiting)
			return;

		int prefixLength = OPTION_PREFIX.Length();
		string number = name.Substring(prefixLength, name.Length() - prefixLength - OPTION_SUFFIX.Length());
		m_aAnswers.Insert(number.ToInt());
		// The server says right or wrong and why before the next question; a silent server must not
		// stall the quiz, so the next page comes anyway after a moment.
		m_bAwaiting = true;
		if (m_Controller)
			m_Controller.LF_AskQuizCheck(m_aAnswers.Count() - 1, number.ToInt());

		GetGame().GetCallqueue().CallLater(FeedbackTimeout, FEEDBACK_TIMEOUT_MS, false, m_aAnswers.Count());
	}

	//------------------------------------------------------------------------------------------------
	//! The pick for question `index` was judged: show the verdict and the rule, then Next.
	static void ShowFeedback(int index, bool correct, string note)
	{
		LF_QuizSheet sheet = s_Sheet;
		if (!sheet || sheet.m_bDone || !sheet.m_bAwaiting || index != sheet.m_aAnswers.Count() - 1)
			return;

		sheet.m_bAwaiting = false;
		bool last = sheet.m_aAnswers.Count() >= sheet.m_aRows.Count();
		sheet.Swap(BuildFeedbackParts(index, sheet.m_aRows.Count(), correct, note, last));
	}

	//------------------------------------------------------------------------------------------------
	//! One feedback page: right or wrong, the rule underneath and the button that moves on.
	static array<ref LF_UIPart> BuildFeedbackParts(int index, int total, bool correct, string note, bool last)
	{
		ref array<ref LF_UIPart> parts = {};
		parts.Insert(LF_UIPart.Create(LF_EUIPartKind.TITLE, PART_TITLE, "#LF-Quiz_Title"));
		parts.Insert(LF_UIPart.Create(LF_EUIPartKind.HEADING, PART_PROGRESS, LF_Terms.Text("#LF-Quiz_Progress", (index + 1).ToString(), total.ToString())));
		if (correct)
			parts.Insert(LF_UIPart.Create(LF_EUIPartKind.LINE, PART_STATUS, "#LF-Quiz_Right"));
		else
			parts.Insert(LF_UIPart.Create(LF_EUIPartKind.LINE, PART_STATUS, "#LF-Quiz_Wrong"));

		if (!note.IsEmpty())
			parts.Insert(LF_UIPart.Create(LF_EUIPartKind.RICH, PART_BODY, note));

		if (last)
			parts.Insert(LF_UIPart.Create(LF_EUIPartKind.BUTTON, PART_NEXT, "#LF-Quiz_SeeResult"));
		else
			parts.Insert(LF_UIPart.Create(LF_EUIPartKind.BUTTON, PART_NEXT, "#LF-Quiz_Next"));

		return parts;
	}

	//------------------------------------------------------------------------------------------------
	//! No verdict came for the pick `count` answers deep: go on without one.
	protected void FeedbackTimeout(int count)
	{
		if (s_Sheet != this || m_bDone || !m_bAwaiting || count != m_aAnswers.Count())
			return;

		LF_Debug.Warn(LF_Quiz.FEATURE, "quiz feedback never came, going on to the next page");
		m_bAwaiting = false;
		Advance();
	}

	//------------------------------------------------------------------------------------------------
	//! The next question, or the whole list to the server after the last one.
	protected void Advance()
	{
		if (m_aAnswers.Count() < m_aRows.Count())
		{
			ShowQuestion();
			return;
		}

		string answers;
		foreach (int i, int answer : m_aAnswers)
		{
			if (i > 0)
				answers += ",";

			answers += answer.ToString();
		}

		LF_Debug.Info(LF_Quiz.FEATURE, string.Format("quiz answers sent (%1)", answers));
		ref array<ref LF_UIPart> waiting = {};
		waiting.Insert(LF_UIPart.Create(LF_EUIPartKind.TITLE, PART_TITLE, "#LF-Quiz_Title"));
		waiting.Insert(LF_UIPart.Create(LF_EUIPartKind.LINE, PART_STATUS, "#LF-Quiz_Checking"));
		Swap(waiting);
		if (m_Controller)
			m_Controller.LF_AskQuizAnswers(answers);
	}

	//------------------------------------------------------------------------------------------------
	//! MenuBack closed the sheet before the player was through: the same page comes back next tick.
	protected void OnClosed()
	{
		if (m_bSwitching || m_bDone || s_Sheet != this)
			return;

		LF_Debug.Info(LF_Quiz.FEATURE, "quiz sheet put away unfinished, opening it again");
		GetGame().GetCallqueue().CallLater(Reopen, 0, false);
	}

	//------------------------------------------------------------------------------------------------
	protected void Reopen()
	{
		if (m_bDone || s_Sheet != this || !m_aPage)
			return;

		Swap(m_aPage);
	}
}

//------------------------------------------------------------------------------------------------
//! Harness `quizsheet open|right|wrong|pass|fail|close` (#6304): the quiz pages on this client's screen for the
//! session picture, with no server round trip. `open` is the first question (the pack's real questions, one
//! stand-in question when the client has none), `right`/`wrong` the feedback page, `pass`/`fail` the result page.
modded class LF_AgentHarnessVerbs
{
	override bool Handle(LF_AgentCommand cmd)
	{
		if (cmd.Verb != "quizsheet")
			return super.Handle(cmd);

		SCR_PlayerController controller = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		string which = cmd.Arg1;
		LF_UIScreen screen;
		if (which == "close")
		{
			LF_QuizSheet.Hide();
			LF_AgentHarness.Answer(cmd.Id, "ok", "closed");
			return true;
		}

		if (which == "right" || which == "wrong")
			screen = LF_QuizSheet.PreviewFeedback(controller, which == "right");
		else if (which == "pass")
			screen = LF_QuizSheet.ShowResult(controller, true, 9, 10, 8, 2, "");
		else if (which == "fail")
			screen = LF_QuizSheet.ShowResult(controller, false, 6, 10, 8, 2, LF_QuizSheet.PreviewNotes());
		else
			screen = LF_QuizSheet.Open(controller, LF_QuizSheet.PreviewPayload(), 3);

		if (!screen)
		{
			LF_AgentHarness.Answer(cmd.Id, "error", "not_opened");
			return true;
		}

		LF_AgentHarness.Answer(cmd.Id, "ok", "opened:" + which);
		return true;
	}
}

//------------------------------------------------------------------------------------------------
//! World-end reset of LF_QuizSheet's statics (LF_StaticReset finds it by reflection).
//! A failed quiz kicks the player with the result page open; Hide takes it down and releases its
//! prompt hold instead of leaving the page over the next session.
class LF_QuizSheet_StaticResetHook : LF_StaticResetHook
{
	override string Owner()
	{
		return "LF_QuizSheet";
	}

	override void Apply()
	{
		LF_QuizSheet.Hide();
	}
}

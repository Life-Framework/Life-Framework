//------------------------------------------------------------------------------------------------
//! The flight school desk's server half (#5341, decision D7). The desk action books the pilot check
//! ($750, LF_FlightCheck.BookFor) and, on a booking, sends the written sheet to the player's own screen;
//! the sheet comes back as a comma list of choices and LF_FlightCheck.SubmitSheet marks it. A wrong
//! answer names its question, a pass opens the check flight. Every answer to the player is a
//! localization key in words (never blank). The rules live in LF_FlightCheck; this is the wiring.
//!
//! Server only. A sheet answer the client sends is only ever a list of small numbers: it is parsed,
//! bounded and compared with the server's answer key, nothing else is read.
//------------------------------------------------------------------------------------------------
class LF_FlightCheckDesk
{
	static const string FEATURE = "License";
	static const string TITLE_KEY = "#LF-FlightDesk_Title";
	//! The sheet's question count: the answer key in LF_FlightCheck.CorrectAnswers is fixed at five.
	static const int QUESTIONS = 5;	// lf-fixed: mirrors LF_FlightCheck.CorrectAnswers
	//! Choices per question on the sheet.
	static const int CHOICES = 3;	// lf-fixed: three printed choices per question
	//! A sheet payload is "n,n,n,n,n"; anything longer is junk and fails the sheet.
	static const int MAX_CSV = 24;	// lf-fixed: five one-digit answers and commas, with slack

	//------------------------------------------------------------------------------------------------
	//! True while the player is booked and owes the written sheet (booked, not yet marked).
	static bool SheetDue(string uid)
	{
		return LF_FlightCheck.IsRunning(uid) && LF_FlightCheck.NextGate(uid) < 0;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: book by this account and wallet. user may be null (tests).
	static LF_EFlightCheck Visit(IEntity user, string uid, notnull LF_CashWallet wallet, int wantedLevel)
	{
		return LF_FlightCheck.BookFor(user, uid, wallet, wantedLevel);
	}

	//------------------------------------------------------------------------------------------------
	//! Whether this visit puts the written sheet on the player's screen: a fresh booking, or a visit
	//! while the booked sheet is still unmarked (the player closed it).
	static bool ShowsSheet(LF_EFlightCheck outcome, string uid)
	{
		if (outcome == LF_EFlightCheck.BOOKED)
			return true;

		return outcome == LF_EFlightCheck.ALREADY_RUNNING && SheetDue(uid);
	}

	//------------------------------------------------------------------------------------------------
	//! The words the player reads for an outcome.
	static string ResultKey(LF_EFlightCheck outcome)
	{
		switch (outcome)
		{
			case LF_EFlightCheck.BOOKED: return "#LF-FlightDesk_Booked";
			case LF_EFlightCheck.SHEET_PASSED: return "#LF-FlightDesk_SheetPassed";
			case LF_EFlightCheck.FAILED_SHEET: return "#LF-FlightDesk_SheetWrong";
			case LF_EFlightCheck.NO_RUN: return "#LF-FlightDesk_NoRun";
			case LF_EFlightCheck.NOT_ENOUGH_CASH: return "#LF-FlightDesk_NoCash";
			case LF_EFlightCheck.ALREADY_HELD: return "#LF-FlightDesk_AlreadyHeld";
			case LF_EFlightCheck.ALREADY_RUNNING: return "#LF-FlightDesk_AlreadyBooked";
			case LF_EFlightCheck.SEIZED: return "#LF-FlightDesk_Seized";
			case LF_EFlightCheck.WANTED: return "#LF-FlightDesk_Wanted";
		}

		return "#LF-FlightDesk_Failed";
	}

	//------------------------------------------------------------------------------------------------
	//! The one argument of the answer's text: the failed question's number (1 based), else "".
	static string ResultArg(LF_EFlightCheck outcome, string uid)
	{
		if (outcome != LF_EFlightCheck.FAILED_SHEET)
			return string.Empty;

		return (LF_FlightCheck.LastFailedQuestion(uid) + 1).ToString();
	}

	//------------------------------------------------------------------------------------------------
	//! A comma list of choices, "1,0,2".
	static string AnswersCsv(notnull array<int> answers)
	{
		string csv;
		foreach (int choice : answers)
		{
			if (!csv.IsEmpty())
				csv += ",";

			csv += choice.ToString();
		}

		return csv;
	}

	//------------------------------------------------------------------------------------------------
	//! The client's payload as choices; at most QUESTIONS of them. A junk payload gives an empty or short
	//! list, which SubmitSheet fails at the first missing question.
	static void ParseAnswers(string csv, notnull array<int> outAnswers)
	{
		outAnswers.Clear();
		if (csv.Length() > MAX_CSV)
		{
			LF_Debug.Warn(FEATURE, string.Format("flight sheet payload of %1 characters dropped", csv.Length()));
			return;
		}

		array<string> parts = {};
		csv.Split(",", parts, false);
		foreach (string part : parts)
		{
			if (outAnswers.Count() >= QUESTIONS)
				break;

			outAnswers.Insert(part.ToInt());
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Server: mark the sheet this account sent.
	static LF_EFlightCheck Submit(string uid, string csv)
	{
		array<int> answers = {};
		ParseAnswers(csv, answers);
		return LF_FlightCheck.SubmitSheet(uid, answers);
	}

	//------------------------------------------------------------------------------------------------
	protected static int WantedLevelOf(string uid)
	{
		LF_PlayerAccountManager accounts = LF_PlayerAccountManager.GetInstance();
		if (!accounts)
			return 0;

		LF_PlayerAccount account = accounts.GetAccount(uid);
		if (!account)
			return 0;

		return account.GetWantedLevel();
	}

	//------------------------------------------------------------------------------------------------
	protected static void Tell(IEntity user, LF_EFlightCheck outcome, string uid)
	{
		LF_ENotificationType type = LF_ENotificationType.WARNING;
		if (outcome == LF_EFlightCheck.BOOKED || outcome == LF_EFlightCheck.SHEET_PASSED)
			type = LF_ENotificationType.INFO;

		LF_NotificationManagerComponent.NotifyPlayer(LF_PlayerInteraction.PlayerIdOf(user), TITLE_KEY, ResultKey(outcome), 6.0, type, ResultArg(outcome, uid));
	}

	//------------------------------------------------------------------------------------------------
	//! Server, from the desk action: book, tell the player in words, and put the sheet on their screen.
	static LF_EFlightCheck Book(IEntity user)
	{
		if (!Replication.IsServer() || !user)
			return LF_EFlightCheck.FAILED;

		string uid = LF_Utils.GetPlayerUID(user);
		LF_EFlightCheck outcome = Visit(user, uid, new LF_LicenceFeeWallet(user, uid, LF_FlightCheck.LEDGER_REASON), WantedLevelOf(uid));
		Tell(user, outcome, uid);
		if (ShowsSheet(outcome, uid))
			SendSheet(user);

		return outcome;
	}

	//------------------------------------------------------------------------------------------------
	//! Server, from the sheet's RPC: mark the player's own sheet and answer in words.
	static LF_EFlightCheck SubmitFromPlayer(IEntity user, string csv)
	{
		if (!Replication.IsServer() || !user)
			return LF_EFlightCheck.FAILED;

		string uid = LF_Utils.GetPlayerUID(user);
		LF_EFlightCheck outcome = Submit(uid, csv);
		Tell(user, outcome, uid);
		return outcome;
	}

	//------------------------------------------------------------------------------------------------
	protected static void SendSheet(IEntity user)
	{
		SCR_PlayerController controller = SCR_PlayerController.Cast(GetGame().GetPlayerManager().GetPlayerController(LF_PlayerInteraction.PlayerIdOf(user)));
		if (!controller)
		{
			LF_Debug.Warn(FEATURE, "flight sheet: the player has no controller to show the paper");
			return;
		}

		controller.LF_SendFlightSheet();
	}
}

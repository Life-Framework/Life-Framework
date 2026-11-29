//------------------------------------------------------------------------------------------------
//! The pilot licence check (#5277, decision D7): at the flight school desk a player pays $750 and
//! fills the written sheet; a pass opens the check flight, four gates flown in order (lift off, hover
//! at the first marker, cross the second, land on the pad). All four earn the PILOT licence; a wrong
//! sheet answer or a gate out of order ends the run and names the question or the gate. The fee is
//! not refunded.
//!
//! This is the rules only, like LF_DrivingCheck. The desk action, the sheet screen and the gate
//! markers (found through LF_Places, never by coordinates) call these on the server.
//!
//! An open run is server memory only; a restart abandons it and the fee is lost like any failed
//! attempt. The licence itself is saved with the character's licence list.
//------------------------------------------------------------------------------------------------
enum LF_EFlightCheck
{
	//! Book: the fee is taken and the written sheet is due.
	BOOKED,
	//! SubmitSheet: every answer was right; the check flight is open at gate 0.
	SHEET_PASSED,
	//! SubmitSheet: an answer was wrong; the run is over (LastFailedQuestion names it).
	FAILED_SHEET,
	//! ReachGate: the gate was the next one; more remain.
	GATE_OK,
	//! ReachGate: the last gate; the pilot licence is granted.
	PASSED,
	//! ReachGate out of order, or FailGate: the run is over (LastFailedGate names the gate expected).
	FAILED_GATE,
	//! SubmitSheet or ReachGate with no run, or the wrong phase.
	NO_RUN,
	NOT_ENOUGH_CASH,
	ALREADY_HELD,
	ALREADY_RUNNING,
	//! Book: the pilot licence is seized (banned).
	SEIZED,
	//! Book: the player has a wanted level.
	WANTED,
	FAILED
}

//------------------------------------------------------------------------------------------------
//! One open run: whether the sheet is done and the next gate expected.
class LF_FlightCheckRun : Managed
{
	bool m_bSheetDone;
	int m_iNextGate;
}

//------------------------------------------------------------------------------------------------
class LF_FlightCheck
{
	static const string FEATURE = "License";
	static const string LEDGER_REASON = "licence-fee";
	static const LF_ELicenseType LICENCE = LF_ELicenseType.PILOT;
	static const int FEE = 750;			// lf-fixed: decision D7, the pilot check fee in dollars
	static const int GATE_COUNT = 4;		// lf-fixed: lift off, hover at marker 1, cross marker 2, land on the pad

	protected static ref map<string, ref LF_FlightCheckRun> s_mRuns;
	protected static ref map<string, int> s_mFailedQuestion;
	protected static ref map<string, int> s_mFailedGate;

	//------------------------------------------------------------------------------------------------
	static void ResetStatics()
	{
		s_mRuns = null;
		s_mFailedQuestion = null;
		s_mFailedGate = null;
	}

	//------------------------------------------------------------------------------------------------
	protected static map<string, ref LF_FlightCheckRun> Runs()
	{
		if (!s_mRuns)
			s_mRuns = new map<string, ref LF_FlightCheckRun>();

		return s_mRuns;
	}

	//------------------------------------------------------------------------------------------------
	protected static map<string, int> FailedQuestions()
	{
		if (!s_mFailedQuestion)
			s_mFailedQuestion = new map<string, int>();

		return s_mFailedQuestion;
	}

	//------------------------------------------------------------------------------------------------
	protected static map<string, int> FailedGates()
	{
		if (!s_mFailedGate)
			s_mFailedGate = new map<string, int>();

		return s_mFailedGate;
	}

	//------------------------------------------------------------------------------------------------
	//! The right answer (0 based choice) of each sheet question, in order.
	static void CorrectAnswers(notnull array<int> answers)
	{
		answers.Clear();
		answers.Insert(1);
		answers.Insert(0);
		answers.Insert(2);
		answers.Insert(1);
		answers.Insert(0);
	}

	//------------------------------------------------------------------------------------------------
	static bool IsRunning(string uid)
	{
		return Runs().Contains(uid);
	}

	//------------------------------------------------------------------------------------------------
	//! \return The next gate the open flight expects (0 based), or -1 when no flight is open.
	static int NextGate(string uid)
	{
		LF_FlightCheckRun run = Runs().Get(uid);
		if (!run || !run.m_bSheetDone)
			return -1;

		return run.m_iNextGate;
	}

	//------------------------------------------------------------------------------------------------
	//! \return The 0 based question the last failed sheet got wrong, or -1.
	static int LastFailedQuestion(string uid)
	{
		int question;
		if (!FailedQuestions().Find(uid, question))
			return -1;

		return question;
	}

	//------------------------------------------------------------------------------------------------
	//! \return The 0 based gate the last failed flight should have flown next, or -1.
	static int LastFailedGate(string uid)
	{
		int gate;
		if (!FailedGates().Find(uid, gate))
			return -1;

		return gate;
	}

	//------------------------------------------------------------------------------------------------
	static bool HoldsPilotLicence(IEntity player, string uid)
	{
		return LF_LicenceDesk.HoldsLicence(player, uid, LICENCE);
	}

	//------------------------------------------------------------------------------------------------
	//! Server: book by the player's own account and wallet. See BookFor.
	static LF_EFlightCheck Book(IEntity player, int wantedLevel)
	{
		string uid = LF_Utils.GetPlayerUID(player);
		return BookFor(player, uid, new LF_LicenceFeeWallet(player, uid, LEDGER_REASON), wantedLevel);
	}

	//------------------------------------------------------------------------------------------------
	//! Server: take the fee and open the run at the written sheet. Refused when the licence is held,
	//! seized, a run is open, the player is wanted, or the wallet is short (nothing taken).
	//! player may be null (tests, an account with no body): the store is used then.
	static LF_EFlightCheck BookFor(IEntity player, string uid, notnull LF_CashWallet wallet, int wantedLevel)
	{
		if (!Replication.IsServer() || uid.IsEmpty())
		{
			LF_Debug.Warn(FEATURE, string.Format("flight check refused: server %1, account '%2'", Replication.IsServer(), uid));
			return LF_EFlightCheck.FAILED;
		}

		if (HoldsPilotLicence(player, uid))
		{
			LF_Debug.Info(FEATURE, string.Format("flight check refused: %1 already holds the pilot licence", uid));
			return LF_EFlightCheck.ALREADY_HELD;
		}

		if (IsRunning(uid))
		{
			LF_Debug.Info(FEATURE, string.Format("flight check refused: %1 already has a run open", uid));
			return LF_EFlightCheck.ALREADY_RUNNING;
		}

		if (LF_LicenceSeizure.MinutesLeft(uid, LICENCE) > 0)
		{
			LF_Debug.Info(FEATURE, string.Format("flight check refused for %1: the pilot licence is seized", uid));
			return LF_EFlightCheck.SEIZED;
		}

		if (wantedLevel > 0)
		{
			LF_Debug.Info(FEATURE, string.Format("flight check refused for %1: wanted level %2", uid, wantedLevel));
			return LF_EFlightCheck.WANTED;
		}

		if (wallet.Carried() < FEE)
		{
			LF_Debug.Info(FEATURE, string.Format("flight check refused for %1: carries %2, the fee is %3", uid, wallet.Carried(), FEE));
			return LF_EFlightCheck.NOT_ENOUGH_CASH;
		}

		int taken = wallet.Take(FEE);
		if (taken != FEE)
		{
			if (taken > 0)
				wallet.Put(taken);

			LF_Debug.Error(FEATURE, string.Format("flight check: the fee of %1 could not be taken from %2 (took %3, given back)", FEE, uid, taken));
			return LF_EFlightCheck.NOT_ENOUGH_CASH;
		}

		FailedQuestions().Remove(uid);
		FailedGates().Remove(uid);
		Runs().Set(uid, new LF_FlightCheckRun());
		LF_Debug.Info(FEATURE, string.Format("flight check: %1 paid %2 and sits the written sheet", uid, FEE));
		return LF_EFlightCheck.BOOKED;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: the written sheet's answers (0 based choice per question). All right opens the flight;
	//! the first wrong one ends the run and is named by LastFailedQuestion.
	static LF_EFlightCheck SubmitSheet(string uid, notnull array<int> answers)
	{
		LF_FlightCheckRun run = Runs().Get(uid);
		if (!run || run.m_bSheetDone)
		{
			LF_Debug.Info(FEATURE, string.Format("flight check: %1 sent a sheet with no booking", uid));
			return LF_EFlightCheck.NO_RUN;
		}

		array<int> correct = {};
		CorrectAnswers(correct);
		for (int i = 0; i < correct.Count(); i++)
		{
			if (i < answers.Count() && answers[i] == correct[i])
				continue;

			Runs().Remove(uid);
			FailedQuestions().Set(uid, i);
			LF_Debug.Info(FEATURE, string.Format("flight check: %1 failed the written sheet at question %2", uid, i + 1));
			return LF_EFlightCheck.FAILED_SHEET;
		}

		run.m_bSheetDone = true;
		LF_Debug.Info(FEATURE, string.Format("flight check: %1 passed the written sheet and starts the flight", uid));
		return LF_EFlightCheck.SHEET_PASSED;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: the helicopter met gate (0 based). The next gate in order moves the flight on; the
	//! last grants the pilot licence; any other gate ends the run, naming the gate it should have been.
	static LF_EFlightCheck ReachGate(IEntity player, string uid, int gate)
	{
		LF_FlightCheckRun run = Runs().Get(uid);
		if (!run || !run.m_bSheetDone)
		{
			LF_Debug.Info(FEATURE, string.Format("flight check: %1 met gate %2 with no flight open", uid, gate));
			return LF_EFlightCheck.NO_RUN;
		}

		if (gate != run.m_iNextGate)
		{
			LF_Debug.Info(FEATURE, string.Format("flight check: %1 met gate %2, expected %3", uid, gate, run.m_iNextGate));
			return FailGate(uid);
		}

		run.m_iNextGate = run.m_iNextGate + 1;
		if (run.m_iNextGate < GATE_COUNT)
			return LF_EFlightCheck.GATE_OK;

		Runs().Remove(uid);
		if (!GrantPilot(player, uid))
			return LF_EFlightCheck.FAILED;

		LF_Debug.Info(FEATURE, "pilot license granted");
		return LF_EFlightCheck.PASSED;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: end the flight as failed (crashed, left the course, abandoned); names the gate it was on.
	static LF_EFlightCheck FailGate(string uid)
	{
		LF_FlightCheckRun run = Runs().Get(uid);
		if (!run)
			return LF_EFlightCheck.NO_RUN;

		FailedGates().Set(uid, run.m_iNextGate);
		Runs().Remove(uid);
		LF_Debug.Info(FEATURE, string.Format("flight check: %1 failed the flight at gate %2", uid, run.m_iNextGate + 1));
		return LF_EFlightCheck.FAILED_GATE;
	}

	//------------------------------------------------------------------------------------------------
	//! Put the pilot licence on the body and in the saved list (the body may be absent).
	protected static bool GrantPilot(IEntity player, string uid)
	{
		array<LF_ELicenseType> list = {};
		LF_LicenseManagerComponent licences = LF_Component<LF_LicenseManagerComponent>.Find(player);
		if (licences)
		{
			if (!licences.HasLicense(LICENCE) && !licences.UnlockLicense(LICENCE, true))
			{
				LF_Debug.Error(FEATURE, string.Format("flight check: the licence manager refused PILOT for %1", uid));
				return false;
			}

			list.Copy(licences.GetUnlockedLicenses());
		}
		else
		{
			LF_Progression.GetLicenses(uid, list);
			if (!list.Contains(LICENCE))
				list.Insert(LICENCE);
		}

		LF_Progression.NoteLicenses(uid, list);
		return true;
	}
}

//------------------------------------------------------------------------------------------------
//! World-end reset of LF_FlightCheck's statics (LF_StaticReset finds it by reflection).
class LF_FlightCheck_StaticResetHook : LF_StaticResetHook
{
	override string Owner()
	{
		return "LF_FlightCheck";
	}

	override void Apply()
	{
		LF_FlightCheck.ResetStatics();
	}
}

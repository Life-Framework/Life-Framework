// red-proof: RED-OK licence/flight-check-desk, observed 2026-11-29 with `tools\cli test --no-build --red LF_Test_FlightCheckDesk` (with the booking skipped every booking assertion fails); first --only run before the code failed to compile (the desk and sheet did not exist). Hook off: green (--only).
//! licence/flight-check-desk (#5341, D7): the flight school desk and the written sheet. A player with $750
//! books once through the server path and the sheet is due; a sheet with one wrong answer reports that
//! question; a passing sheet opens the flight run. A held, seized or wanted player, or one short of the fee,
//! is refused in words (a localization key, never blank). The sheet is a UI kit screen: five questions, three
//! choices each, every text a key.
[LF_TestInfo(LF_TestTier.WORLD)]
class LF_Test_FlightCheckDesk : LF_Test
{
	protected static const string UID = "lf-test-flight-desk";

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "licence/flight-check-desk";
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		LF_Progression.Forget(UID);
		LF_FlightCheck.ResetStatics();
		LF_LicenceBans.ResetStatics();

		array<int> right = {};
		LF_FlightCheck.CorrectAnswers(right);
		ctx.Equal(LF_FlightCheckDesk.QUESTIONS, right.Count(), "the desk's sheet has as many questions as the answer key");

		// Refusals are worded: short of the fee, wanted, seized.
		LF_TestCashWallet wallet = LF_TestCashWallet.Create(LF_FlightCheck.FEE - 1, 100000);
		ctx.Equal(LF_EFlightCheck.NOT_ENOUGH_CASH, LF_FlightCheckDesk.Visit(null, UID, wallet, 0), "short of the fee, the desk refuses");
		ctx.EqualStr("#LF-FlightDesk_NoCash", LF_FlightCheckDesk.ResultKey(LF_EFlightCheck.NOT_ENOUGH_CASH), "the cash refusal is in words");
		ctx.False(LF_FlightCheckDesk.SheetDue(UID), "a refused booking opens no sheet");
		wallet.Put(1);
		ctx.Equal(LF_EFlightCheck.WANTED, LF_FlightCheckDesk.Visit(null, UID, wallet, 3), "a wanted player is refused");
		ctx.EqualStr("#LF-FlightDesk_Wanted", LF_FlightCheckDesk.ResultKey(LF_EFlightCheck.WANTED), "the wanted refusal is in words");
		LF_LicenceBans.Ban(UID, LF_ELicenseType.PILOT, 3);
		ctx.Equal(LF_EFlightCheck.SEIZED, LF_FlightCheckDesk.Visit(null, UID, wallet, 0), "a seized pilot licence is refused");
		ctx.EqualStr("#LF-FlightDesk_Seized", LF_FlightCheckDesk.ResultKey(LF_EFlightCheck.SEIZED), "the seized refusal is in words");
		ctx.Equal(LF_FlightCheck.FEE, wallet.Carried(), "every refusal took nothing");
		LF_LicenceBans.ResetStatics();

		// $750 books once and the sheet is due.
		LF_EFlightCheck booked = LF_EFlightCheck.FAILED;
		if (!RedProof())
			booked = LF_FlightCheckDesk.Visit(null, UID, wallet, 0);

		ctx.Equal(LF_EFlightCheck.BOOKED, booked, "with $750 the desk books the check");
		ctx.Equal(0, wallet.Carried(), "the fee is taken");
		ctx.True(LF_FlightCheckDesk.SheetDue(UID), "the written sheet is due");
		ctx.True(LF_FlightCheckDesk.ShowsSheet(booked, UID), "a booking sends the sheet");
		ctx.Equal(LF_EFlightCheck.ALREADY_RUNNING, LF_FlightCheckDesk.Visit(null, UID, wallet, 0), "a second visit does not book twice");
		ctx.True(LF_FlightCheckDesk.ShowsSheet(LF_EFlightCheck.ALREADY_RUNNING, UID), "a second visit sends the sheet again");
		ctx.Equal(0, wallet.Carried(), "a second visit takes nothing");

		// One wrong answer names that question.
		array<int> wrong = {};
		wrong.Copy(right);
		wrong[3] = 2;
		ctx.Equal(LF_EFlightCheck.FAILED_SHEET, LF_FlightCheckDesk.Submit(UID, LF_FlightCheckDesk.AnswersCsv(wrong)), "a sheet with one wrong answer fails");
		ctx.EqualStr("4", LF_FlightCheckDesk.ResultArg(LF_EFlightCheck.FAILED_SHEET, UID), "the failed question is named, one based");
		ctx.EqualStr("#LF-FlightDesk_SheetWrong", LF_FlightCheckDesk.ResultKey(LF_EFlightCheck.FAILED_SHEET), "the wrong answer is worded");
		ctx.False(LF_FlightCheckDesk.SheetDue(UID), "a failed sheet closes the run");

		// A garbled payload fails the sheet instead of passing it.
		wallet.Put(LF_FlightCheck.FEE);
		LF_FlightCheckDesk.Visit(null, UID, wallet, 0);
		ctx.Equal(LF_EFlightCheck.FAILED_SHEET, LF_FlightCheckDesk.Submit(UID, "1,0"), "a short sheet fails");
		ctx.Equal(LF_EFlightCheck.NO_RUN, LF_FlightCheckDesk.Submit(UID, LF_FlightCheckDesk.AnswersCsv(right)), "a sheet with no booking is ignored");

		// A pass starts the run.
		wallet.Put(LF_FlightCheck.FEE);
		LF_FlightCheckDesk.Visit(null, UID, wallet, 0);
		ctx.Equal(LF_EFlightCheck.SHEET_PASSED, LF_FlightCheckDesk.Submit(UID, LF_FlightCheckDesk.AnswersCsv(right)), "the right sheet passes");
		ctx.Equal(0, LF_FlightCheck.NextGate(UID), "the flight is open at gate 1");
		ctx.False(LF_FlightCheckDesk.SheetDue(UID), "a passed sheet is no longer due");
		ctx.EqualStr("#LF-FlightDesk_SheetPassed", LF_FlightCheckDesk.ResultKey(LF_EFlightCheck.SHEET_PASSED), "the pass is worded");

		// A holder is refused in words.
		LF_Progression.Forget(UID);
		LF_FlightCheck.ResetStatics();
		ctx.EqualStr("#LF-FlightDesk_AlreadyHeld", LF_FlightCheckDesk.ResultKey(LF_EFlightCheck.ALREADY_HELD), "a holder is told so");

		// The sheet screen: five questions of three choices, every text a key, on kit parts only.
		ctx.Equal(5, LF_FlightWrittenSheet.QUESTIONS, "the sheet asks five questions");
		for (int q = 0; q < LF_FlightWrittenSheet.QUESTIONS; q++)
		{
			ctx.True(LF_FlightWrittenSheet.QuestionKey(q).StartsWith("#LF-"), "question key " + q.ToString());
			for (int c = 0; c < LF_FlightWrittenSheet.CHOICES; c++)
			{
				ctx.True(LF_FlightWrittenSheet.ChoiceKey(q, c) != LF_FlightWrittenSheet.ChoiceKey(q, (c + 1) % LF_FlightWrittenSheet.CHOICES), "choice key " + q.ToString() + "/" + c.ToString() + " is its own");
			}
		}

		array<ref LF_UIPart> parts = LF_FlightWrittenSheet.BuildParts();
		ctx.True(parts.Count() >= 1 + LF_FlightWrittenSheet.CHOICES, "the sheet has a title, the question and the choices");
		array<int> three = {1, 0, 2};
		ctx.EqualStr("1,0,2", LF_FlightCheckDesk.AnswersCsv(three), "the answers travel as a comma list");
		ctx.Equal(1, LF_FlightWrittenSheet.ChoiceIndex(LF_FlightWrittenSheet.ChoiceName(1)), "a choice button maps back to its choice");
		ctx.Equal(-1, LF_FlightWrittenSheet.ChoiceIndex(LF_FlightWrittenSheet.PART_CLOSE), "the close button is no choice");
	}
}

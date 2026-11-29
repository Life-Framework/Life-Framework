// red-proof: RED-OK licence/flight-check, observed 2026-11-29 with `tools\cli test --no-build --red LF_Test_FlightCheck`: with the booking skipped, `a run is open`, `a wrong answer fails the sheet (expected 2, got 6)` and `the failed question is named (expected 2, got -1)` fail. Hook off: green (--only).
//! licence/flight-check (#5277, D7): the pilot licence check. A player with $750 books and is charged once;
//! a wrong sheet answer fails naming the question; a pass opens the flight; the four gates in order grant
//! PILOT; a skipped gate fails naming it with no licence; a seized licence or a wanted level is refused at the desk.
[LF_TestInfo(LF_TestTier.WORLD)]
class LF_Test_FlightCheck : LF_Test
{
	protected static const string UID = "lf-test-flight-check";

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "licence/flight-check";
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		LF_Progression.Forget(UID);
		LF_FlightCheck.ResetStatics();
		ctx.Equal(750, LF_FlightCheck.FEE, "the pilot check fee is $750");
		ctx.Equal(4, LF_FlightCheck.GATE_COUNT, "the check flight has four gates");

		LF_TestCashWallet wallet = LF_TestCashWallet.Create(LF_FlightCheck.FEE - 1, 100000);
		array<int> right = {};
		LF_FlightCheck.CorrectAnswers(right);

		// Short of the fee, wanted: refused, nothing taken.
		ctx.Equal(LF_EFlightCheck.NOT_ENOUGH_CASH, LF_FlightCheck.BookFor(null, UID, wallet, 0), "short of the fee, the booking is refused");
		ctx.Equal(LF_FlightCheck.FEE - 1, wallet.Carried(), "a short fee takes nothing");
		wallet.Put(1);
		ctx.Equal(LF_EFlightCheck.WANTED, LF_FlightCheck.BookFor(null, UID, wallet, 2), "a wanted player is refused");
		ctx.Equal(LF_FlightCheck.FEE, wallet.Carried(), "a wanted refusal takes nothing");

		// A seized licence is refused.
		LF_LicenceBans.Ban(UID, LF_ELicenseType.PILOT, 3);
		ctx.Equal(LF_EFlightCheck.SEIZED, LF_FlightCheck.BookFor(null, UID, wallet, 0), "a seized pilot licence is refused");
		ctx.Equal(LF_FlightCheck.FEE, wallet.Carried(), "a seized refusal takes nothing");
		LF_LicenceBans.ResetStatics();

		// Booking charges once.
		LF_EFlightCheck outcome = LF_EFlightCheck.FAILED;
		if (!RedProof())
			outcome = LF_FlightCheck.BookFor(null, UID, wallet, 0);

		ctx.Equal(LF_EFlightCheck.BOOKED, outcome, "with $750 the check is booked");
		ctx.Equal(0, wallet.Carried(), "the fee is taken once");
		ctx.True(LF_FlightCheck.IsRunning(UID), "a run is open");
		ctx.Equal(LF_EFlightCheck.NO_RUN, LF_FlightCheck.ReachGate(null, UID, 0), "a gate before the sheet is ignored");

		// A wrong answer fails and names the question.
		array<int> wrong = {};
		wrong.Copy(right);
		wrong[2] = 9;
		ctx.Equal(LF_EFlightCheck.FAILED_SHEET, LF_FlightCheck.SubmitSheet(UID, wrong), "a wrong answer fails the sheet");
		ctx.Equal(2, LF_FlightCheck.LastFailedQuestion(UID), "the failed question is named");
		ctx.False(LF_FlightCheck.IsRunning(UID), "the failed run is closed");

		// A second booking, a pass and a skipped gate.
		wallet.Put(LF_FlightCheck.FEE);
		LF_FlightCheck.BookFor(null, UID, wallet, 0);
		ctx.Equal(LF_EFlightCheck.SHEET_PASSED, LF_FlightCheck.SubmitSheet(UID, right), "the right answers pass the sheet");
		ctx.Equal(0, LF_FlightCheck.NextGate(UID), "the flight expects gate 0");
		ctx.Equal(LF_EFlightCheck.GATE_OK, LF_FlightCheck.ReachGate(null, UID, 0), "gate 1 in order");
		ctx.Equal(LF_EFlightCheck.GATE_OK, LF_FlightCheck.ReachGate(null, UID, 1), "gate 2 in order");
		ctx.Equal(LF_EFlightCheck.FAILED_GATE, LF_FlightCheck.ReachGate(null, UID, 3), "skipping gate 3 fails");
		ctx.Equal(2, LF_FlightCheck.LastFailedGate(UID), "gate 3 is named");
		ctx.False(LF_FlightCheck.HoldsPilotLicence(null, UID), "a failed flight grants nothing");

		// A clean run grants PILOT.
		wallet.Put(LF_FlightCheck.FEE);
		LF_FlightCheck.BookFor(null, UID, wallet, 0);
		LF_FlightCheck.SubmitSheet(UID, right);
		int gate;
		for (gate = 0; gate < LF_FlightCheck.GATE_COUNT - 1; gate++)
			ctx.Equal(LF_EFlightCheck.GATE_OK, LF_FlightCheck.ReachGate(null, UID, gate), "gate in order moves on");

		outcome = LF_FlightCheck.ReachGate(null, UID, LF_FlightCheck.GATE_COUNT - 1);
		ctx.Equal(LF_EFlightCheck.PASSED, outcome, "the fourth gate passes the check");
		ctx.True(LF_FlightCheck.HoldsPilotLicence(null, UID), "passing grants the pilot licence");
		ctx.Equal(LF_EFlightCheck.ALREADY_HELD, LF_FlightCheck.BookFor(null, UID, wallet, 0), "a holder is refused");

		LF_Progression.Forget(UID);
		LF_FlightCheck.ResetStatics();
	}
}

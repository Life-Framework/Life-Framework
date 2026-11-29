// red-proof: observed 2026-11-29 with `tools\cli test --no-build --only LF_Test_JailClockRejoin` on the unfixed rule (`forced` ignored): FAIL `a join writes the fresh seconds inside the step`, `a join writes even one second of drift`, `a join writes even an unchanged value`. Green after the fix: `--only LF_Test_JailClockRejoin,LF_Test_JailBooking` passed.
//! jail/clock-rejoin (#5235): a prisoner who takes his body back (a rejoin into the logout body) gets a
//! fresh write of the seconds left at once, whatever the 15 s step says; the plain countdown still
//! writes only on the step.
[LF_TestInfo(LF_TestTier.LOGIC)]
class LF_Test_JailClockRejoin : LF_Test
{
	override string GetName()
	{
		return "jail/clock-rejoin";
	}

	override void Run(LF_TestContext ctx)
	{
		// The normal tick: a countdown second inside the step is not written, a whole step is.
		ctx.False(LF_JailClock.ShouldSync(60, 55), "a plain countdown second is not written");
		ctx.False(LF_JailClock.ShouldSync(60, 55, false), "an unforced tick waits for the step");
		ctx.True(LF_JailClock.ShouldSync(60, 45), "a whole step is written");

		// A new controller of the body (the prisoner joins again): the true time goes out at once.
		ctx.True(LF_JailClock.ShouldSync(60, 55, true), "a join writes the fresh seconds inside the step");
		ctx.True(LF_JailClock.ShouldSync(60, 59, true), "a join writes even one second of drift");
		ctx.True(LF_JailClock.ShouldSync(60, 60, true), "a join writes even an unchanged value");
		ctx.False(LF_JailClock.ShouldSync(0, 0, true), "a join with no sentence writes nothing");
	}
}

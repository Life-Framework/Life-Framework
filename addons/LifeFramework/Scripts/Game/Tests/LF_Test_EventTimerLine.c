// red-proof: observed 2026-11-30 with `tools\cli test --no-build --red LF_Test_EventTimerLine`: RED-OK hud/event-timer-line, the RedProof() hook skips the no-label hide act and the server-clock end act; `no label key hides the line` and the skewed-client / late-joiner reads (12:40, 12:30, 7:40) fail (got ''); `--only` is green.
//! hud/event-timer-line (#5325, BB-10): the HUD line "Escape: 12:40" is composed from a label key and
//! the phase end time; no event or a spent time hides it; a phase change swaps the label; the
//! prisoners, the crew and the officers on duty see it and a civilian does not.
[LF_TestInfo(LF_TestTier.LOGIC)]
class LF_Test_EventTimerLine : LF_Test
{
	override string GetName()
	{
		return "hud/event-timer-line";
	}

	override void Run(LF_TestContext ctx)
	{
		int now = 1800000000;

		// The format: 760 s left under the escape label.
		ctx.EqualStr("Escape: 12:40", LF_EventTimerLine.Compose(LF_EventTimerLine.KEY_ESCAPE, now + 760, now), "760 s left reads Escape: 12:40");
		ctx.EqualStr("Escape: 1:05", LF_EventTimerLine.Compose(LF_EventTimerLine.KEY_ESCAPE, now + 65, now), "65 s left pads the seconds");

		// No event, or no time left: nothing to show.
		string noLabel = "unset";
		if (!RedProof())
			noLabel = LF_EventTimerLine.Compose("", now + 760, now);
		ctx.EqualStr("", noLabel, "no label key hides the line");
		ctx.EqualStr("", LF_EventTimerLine.Compose(LF_EventTimerLine.KEY_ESCAPE, 0, now), "no end time hides the line");
		ctx.EqualStr("", LF_EventTimerLine.Compose(LF_EventTimerLine.KEY_ESCAPE, now, now), "zero seconds left hides the line");
		ctx.EqualStr("", LF_EventTimerLine.Compose(LF_EventTimerLine.KEY_ESCAPE, now - 5, now), "a spent end time hides the line");
		ctx.EqualStr("", LF_EventTimerLine.BreakLabelKey(LF_EPrisonBreakPhase.NONE), "no break running has no label");

		// A phase change swaps the label.
		string prep = LF_EventTimerLine.Compose(LF_EventTimerLine.BreakLabelKey(LF_EPrisonBreakPhase.PREP), now + 300, now);
		string escape = LF_EventTimerLine.Compose(LF_EventTimerLine.BreakLabelKey(LF_EPrisonBreakPhase.ESCAPE), now + 300, now);
		string extraction = LF_EventTimerLine.Compose(LF_EventTimerLine.BreakLabelKey(LF_EPrisonBreakPhase.EXTRACTION), now + 300, now);
		ctx.EqualStr("Escape: 5:00", escape, "the escape phase labels the line Escape");
		ctx.True(prep != escape, "the prep phase has its own label");
		ctx.True(escape != extraction, "the extraction phase has its own label");
		ctx.False(prep.IsEmpty() || extraction.IsEmpty(), "every running phase shows a line");

		// A client whose own wall clock is 180 s off reads the same time as one that is right: the end is
		// replicated on the server clock and the client counts against that clock, never its own.
		int unixNow = 1800000000;
		int serverNow = 5000;
		int serverEnd = -1;
		if (!RedProof())
			serverEnd = LF_EventTimerLine.ServerClockEnd(unixNow + 760, unixNow, serverNow);
		ctx.Equal(serverNow + 760, serverEnd, "the end is the time left on the server clock");
		int clientWallClockOff = 180;
		int wallNowSkewed = unixNow + clientWallClockOff;
		string skewedClient = LF_EventTimerLine.Compose(LF_EventTimerLine.KEY_ESCAPE, serverEnd, serverNow);
		ctx.EqualStr("Escape: 12:40", skewedClient, "a client 180 s off its wall clock still reads 12:40 (wall " + wallNowSkewed + ")");
		ctx.EqualStr("Escape: 12:30", LF_EventTimerLine.Compose(LF_EventTimerLine.KEY_ESCAPE, serverEnd, serverNow + 10), "ten server seconds later it reads 12:30");
		// A late joiner takes the same end from the snapshot and reads the time left at once.
		ctx.EqualStr("Escape: 7:40", LF_EventTimerLine.Compose(LF_EventTimerLine.KEY_ESCAPE, serverEnd, serverNow + 300), "a joiner 300 s into the phase reads 7:40");
		ctx.Equal(0, LF_EventTimerLine.ServerClockEnd(0, unixNow, serverNow), "no end is 0 on the server clock");
		ctx.Equal(0, LF_EventTimerLine.ServerClockEnd(unixNow - 5, unixNow, serverNow), "a spent end is 0 on the server clock");
		ctx.True(LF_EventTimerLine.ServerClockEnd(unixNow + 3, unixNow, 0) >= 1, "a running end is never 0, even at server second 0");

		// Who sees it: prisoner, crew member, officer on duty. A civilian does not.
		ctx.True(LF_EventTimerLine.ShouldShow(true, false, false), "a prisoner sees the line");
		ctx.True(LF_EventTimerLine.ShouldShow(false, true, false), "a crew member sees the line");
		ctx.True(LF_EventTimerLine.ShouldShow(false, false, true), "an officer on duty sees the line");
		ctx.False(LF_EventTimerLine.ShouldShow(false, false, false), "a civilian does not see the line");
	}
}

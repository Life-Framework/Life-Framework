// red-proof: observed 2026-11-29 `tools/cli test --no-build --red LF_Test_PrisonBreakEndings`: RED PROOF OK; with the stale finish skipped it fails `lost timer: the retaken prisoner is barred for a day`, `lost timer: one summary notice (expected 1, got 0)`, `a second settle is refused (expected -1, got 1)`. Green with `--only`.
//! The prison break's loose ends (#5407): every ending settles the outcomes once. A break whose timer
//! was lost still bars its retaken prisoner and sends one summary notice; a break resumed in its outcome
//! phase never settles (or pays) twice. A break resumed in its escape phase opens the window and the
//! jail door again for the rest of the phase and keeps its saved getaway point (no new random pick). A
//! break saved too long ago settles everyone who walked out, crew or not, back in the cell, and bars a
//! saved retake. A resume saved with the door shut keeps it shut.

//------------------------------------------------------------------------------------------------
//! Counts the getaway points announced on the bus.
class LF_PrisonBreakPickListener : LF_EventSubscriber
{
	int m_iCount;
	string m_sLast;

	override bool Handle(notnull LF_Event busEvent)
	{
		LF_OnPrisonBreakExtractPicked picked = LF_OnPrisonBreakExtractPicked.Cast(busEvent);
		if (!picked)
			return false;

		m_iCount++;
		m_sLast = picked.m_sPointId;
		return true;
	}
}

[LF_TestInfo(LF_TestTier.WORLD)]
class LF_Test_PrisonBreakEndings : LF_Test
{
	static const int T0 = 1800000000;
	static const string STARTER = "test-pbe-starter";
	static const string RETAKEN = "test-pbe-retaken";
	static const string RETAKEN_LATE = "test-pbe-retaken-late";
	static const string CELLMATE = "test-pbe-cellmate";
	static const string DOOR = "test-pbe-door";
	static const string POINT_B = "test-pbe-point-b";

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "prisonbreak/endings";
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		Clean();
		LF_PrisonBreakConfig.UseForTest(LF_PrisonBreakConfig.CreateDefault());
		LF_PrisonBreakEvent.SetClockForTests(T0);
		LF_TestPrisonBreakFixture.Cell();
		IEntity pointA = LF_TestPrisonBreakFixture.Point(ctx);
		IEntity pointB = LF_Utils.SpawnEntityPrefab(LF_Bank.DOOR_PREFAB, "20 0 10", "0 0 0", false);
		ctx.True(pointB && LF_Places.Register(LF_PrisonBreakExtract.PLACE_KIND, POINT_B, pointB), "a second extraction point is placed");
		string keptDoor = LF_Jail.DoorTargetId();
		LF_Jail.SetDoorTarget(DOOR);
		LF_Breach.Configure(DOOR, 0, "");

		// The live lists go back as they were after (other tests' e2e seeds live there).
		array<ref LF_JailRecord> keptJail = LF_Jail.ExportAll();
		array<ref LF_PrisonBreakRow> keptEscaped = LF_PrisonBreak.ExportAll();
		array<ref LF_JailRecord> sentences = LF_Jail.ExportAll();
		sentences.Insert(LF_JailRecord.Create(RETAKEN, 900, true));
		sentences.Insert(LF_JailRecord.Create(CELLMATE, 900, true));
		LF_Jail.ApplyAll(sentences);

		LostTimer(ctx);
		ResumedEscape(ctx);
		StaleSettle(ctx);
		ResumedOutcome(ctx);

		LF_Jail.ApplyAll(keptJail);
		LF_PrisonBreak.ApplyAll(keptEscaped);
		LF_Breach.Reset(DOOR);
		if (!keptDoor.IsEmpty())
			LF_Jail.SetDoorTarget(keptDoor);

		LF_Places.Unregister(LF_PrisonBreakExtract.PLACE_KIND, POINT_B);
		if (pointB)
			SCR_EntityHelper.DeleteEntityAndChildren(pointB);

		LF_TestPrisonBreakFixture.Release(pointA);
		Clean();
	}

	//------------------------------------------------------------------------------------------------
	//! A resumed extraction with a saved retake loses its timer: the next break request finishes it
	//! as stale, and that ending settles: the retaken prisoner is barred, one notice, never twice.
	protected void LostTimer(LF_TestContext ctx)
	{
		ResetBreak();
		array<ref LF_PrisonBreakPrisonerRow> prisoners = {};
		prisoners.Insert(LF_PrisonBreakPrisonerRow.Create(RETAKEN, LF_PrisonBreakTrack.OUTCOME_RETAKEN));
		LF_PrisonBreakEvent.ResumeSaved(Row(LF_EPrisonBreakPhase.EXTRACTION, 100, T0, "", 0), prisoners, T0);
		ctx.Equal(LF_EPrisonBreakPhase.EXTRACTION, LF_PrisonBreakEvent.Phase(), "lost timer: the extraction resumes");
		ctx.EqualStr(LF_PrisonBreakTrack.OUTCOME_RETAKEN, LF_PrisonBreakOutcome.OutcomeOf(RETAKEN), "lost timer: the saved retake is back");

		int late = T0 + 100 + LF_PrisonBreakEvent.STALE_GRACE_SECONDS;
		LF_PrisonBreakEvent.SetClockForTests(late);
		// RedProof(): the stale finish is never asked for, so the break never ends and nothing settles.
		if (!RedProof())
			LF_PrisonBreakEvent.BeginPrep("test-pbe-someone");

		ctx.Equal(LF_EPrisonBreakPhase.NONE, LF_PrisonBreakEvent.Phase(), "lost timer: the stale break is finished");
		ctx.True(LF_PrisonBreakOutcome.IsSettled(), "lost timer: the ending settled the outcome");
		ctx.True(LF_PrisonBreakEvent.IsBarred(RETAKEN, late + 86399), "lost timer: the retaken prisoner is barred for a day");
		ctx.Equal(1, LF_PrisonBreakOutcome.NoticeCount(), "lost timer: one summary notice");
		array<string> again = {RETAKEN};
		ctx.Equal(-1, LF_PrisonBreakOutcome.Settle(late, again), "lost timer: a second settle is refused");
		ctx.Equal(1, LF_PrisonBreakOutcome.NoticeCount(), "lost timer: no second notice");
		LF_PrisonBreakEvent.SetClockForTests(T0);
	}

	//------------------------------------------------------------------------------------------------
	//! A break saved in its escape phase: the window and the door open again until the phase's end,
	//! the saved point and driver clock come back (the seeded pick would choose the other point), and
	//! a cellmate outside the crew who walks out now is noted. The end of the phase locks the door.
	protected void ResumedEscape(LF_TestContext ctx)
	{
		ResetBreak();
		LF_PrisonBreakRules.ResetStatics();
		LF_PrisonBreakConfig.UseForTest(LF_PrisonBreakConfig.CreateDefault());
		LF_Breach.Reset(DOOR);
		// The labels of the two points as a pick names them; the save holds the second.
		array<string> none = {};
		LF_PrisonBreakExtract.SetSeedForTests(1);
		string saved = LF_PrisonBreakExtract.PickPoint(T0, none);
		LF_PrisonBreakExtract.SetSeedForTests(0);
		string other = LF_PrisonBreakExtract.PickPoint(T0, none);
		ctx.True(!saved.IsEmpty() && saved != other, "escape resume: the two points have their own labels");
		LF_PrisonBreakExtract.ResetStatics();

		// Saved with the door shut (the prep timer ran out, nobody breached): the window, no free door.
		LF_PrisonBreakEvent.ResumeSaved(Row(LF_EPrisonBreakPhase.ESCAPE, 200, T0, saved, 120), new array<ref LF_PrisonBreakPrisonerRow>(), T0, null, false);
		ctx.True(LF_PrisonBreakRules.IsWindowOpen(T0), "escape resume, door shut: the window runs as in the live phase");
		ctx.True(LF_Breach.IsLocked(DOOR), "escape resume, door shut: an unbreached door stays locked");
		ResetBreak();
		LF_PrisonBreakRules.ResetStatics();
		LF_PrisonBreakConfig.UseForTest(LF_PrisonBreakConfig.CreateDefault());

		// Saved with the door breached open. A new pick would take the other point (seed 0).
		LF_PrisonBreakExtract.SetSeedForTests(0);
		LF_PrisonBreakPickListener picks = new LF_PrisonBreakPickListener();
		LF_EventBus.Subscribe(LF_OnPrisonBreakExtractPicked, picks);
		LF_PrisonBreakEvent.ResumeSaved(Row(LF_EPrisonBreakPhase.ESCAPE, 200, T0, saved, 120), new array<ref LF_PrisonBreakPrisonerRow>(), T0, null, true);
		LF_EventBus.Unsubscribe(LF_OnPrisonBreakExtractPicked, picks);
		ctx.Equal(LF_EPrisonBreakPhase.ESCAPE, LF_PrisonBreakEvent.Phase(), "escape resume: the escape phase resumes");
		ctx.Equal(1, picks.m_iCount, "escape resume: one getaway point is announced");
		ctx.EqualStr(saved, picks.m_sLast, "escape resume: the announced point is the saved one");
		ctx.EqualStr(saved, LF_PrisonBreakExtract.PickedLabel(), "escape resume: the saved point is kept, no new pick");
		ctx.Equal(T0 + 120, LF_PrisonBreakExtract.DriverDueAt(), "escape resume: the driver clock keeps its 120 s");
		ctx.True(LF_PrisonBreakRules.IsWindowOpen(T0 + 199), "escape resume: the window is open for the rest of the phase");
		ctx.False(LF_PrisonBreakRules.IsWindowOpen(T0 + 200), "escape resume: the window ends with the phase");
		ctx.True(LF_PrisonBreak.IsWindowOpen(T0), "escape resume: the break window holds the door");
		ctx.True(LF_Breach.IsOpen(DOOR), "escape resume: the jail door is open again");
		ctx.True(LF_PrisonBreak.OnWalkedOut(CELLMATE, 900, T0 + 10), "escape resume: a cellmate who walks out is an escapee");
		ctx.True(LF_PrisonBreakEvent.WalkedOut().Contains(CELLMATE), "escape resume: the break notes the cellmate outside the crew");

		ctx.True(LF_PrisonBreakEvent.Advance(LF_EPrisonBreakPhase.EXTRACTION), "escape resume: the break moves on to its extraction");
		ctx.True(LF_Breach.IsLocked(DOOR), "escape resume: leaving the escape phase locks the door");
		LF_PrisonBreakExtract.SetSeedForTests(-1);
		LF_PrisonBreakEvent.Finish("test");
	}

	//------------------------------------------------------------------------------------------------
	//! A break saved 45 min ago or more does not resume: the cellmate outside the crew who walked out
	//! goes back in the cell with the crew, and a saved retake is barred.
	protected void StaleSettle(LF_TestContext ctx)
	{
		ResetBreak();
		LF_PrisonBreakRules.ResetStatics();
		LF_PrisonBreakConfig.UseForTest(LF_PrisonBreakConfig.CreateDefault());
		array<ref LF_PrisonBreakRow> escaped = LF_PrisonBreak.ExportAll();
		escaped.Insert(LF_PrisonBreakRow.Create(CELLMATE, 900));
		LF_PrisonBreak.ApplyAll(escaped);
		ctx.True(LF_PrisonBreak.IsEscaped(CELLMATE), "stale: the cellmate is an escapee");

		array<ref LF_PrisonBreakPrisonerRow> prisoners = {};
		prisoners.Insert(LF_PrisonBreakPrisonerRow.Create(RETAKEN, LF_PrisonBreakTrack.OUTCOME_RETAKEN));
		array<string> walkedOut = {CELLMATE};
		int later = T0 + LF_PrisonBreakEvent.MAX_RUN_SECONDS + 1;
		LF_PrisonBreakEvent.SetClockForTests(later);
		LF_PrisonBreakEvent.ResumeSaved(Row(LF_EPrisonBreakPhase.EXTRACTION, 300, T0, "", 0), prisoners, later, walkedOut);
		ctx.Equal(LF_EPrisonBreakPhase.NONE, LF_PrisonBreakEvent.Phase(), "stale: the break does not resume");
		ctx.False(LF_PrisonBreak.IsEscaped(CELLMATE), "stale: the cellmate outside the crew is back in the cell");
		ctx.True(LF_Jail.IsServing(CELLMATE), "stale: the cellmate serves on");
		ctx.True(LF_PrisonBreakEvent.IsBarred(RETAKEN, later + 86399), "stale: the saved retake is barred for a day");
		LF_PrisonBreakEvent.SetClockForTests(T0);
	}

	//------------------------------------------------------------------------------------------------
	//! A break saved in its outcome phase was settled before the save: the resume finishes it and the
	//! finish settles nothing (no second pay, no second notice).
	protected void ResumedOutcome(LF_TestContext ctx)
	{
		ResetBreak();
		LF_PrisonBreakRules.ResetStatics();
		LF_PrisonBreakConfig.UseForTest(LF_PrisonBreakConfig.CreateDefault());
		array<ref LF_PrisonBreakPrisonerRow> prisoners = {};
		prisoners.Insert(LF_PrisonBreakPrisonerRow.Create(RETAKEN_LATE, LF_PrisonBreakTrack.OUTCOME_RETAKEN));
		LF_PrisonBreakEvent.ResumeSaved(Row(LF_EPrisonBreakPhase.OUTCOME, 30, T0, "", 0), prisoners, T0);
		ctx.Equal(LF_EPrisonBreakPhase.NONE, LF_PrisonBreakEvent.Phase(), "outcome resume: the break finishes");
		ctx.Equal(0, LF_PrisonBreakOutcome.NoticeCount(), "outcome resume: no second summary notice");
		ctx.False(LF_PrisonBreakEvent.IsBarred(RETAKEN_LATE, T0), "outcome resume: the finish does not settle again (the save holds the bars)");
	}

	//------------------------------------------------------------------------------------------------
	protected static LF_PrisonBreakEventRow Row(int phase, int secondsLeft, int savedAt, string label, int driverLeft)
	{
		LF_PrisonBreakEventRow row = new LF_PrisonBreakEventRow();
		row.m_iVersion = LF_PrisonBreakEventRow.ROW_VERSION;
		row.m_iPhase = phase;
		row.m_iSecondsLeft = secondsLeft;
		row.m_iSavedAt = savedAt;
		row.m_sStarter = STARTER;
		row.m_sPointLabel = label;
		row.m_iDriverSecondsLeft = driverLeft;
		return row;
	}

	//------------------------------------------------------------------------------------------------
	//! A fresh session: the break, its pick, the tracker and the settle go; the clock and bars stay.
	protected static void ResetBreak()
	{
		int clock = LF_PrisonBreakEvent.Now();
		LF_PrisonBreakEvent.Finish("test");
		LF_PrisonBreakExtract.ResetStatics();
		LF_PrisonBreakOutcome.ResetStatics();
		LF_PrisonBreakTrack.ResetStatics();
		LF_PrisonBreakEvent.SetClockForTests(clock);
	}

	//------------------------------------------------------------------------------------------------
	protected static void Clean()
	{
		LF_PrisonBreakEvent.ResetStatics();
		LF_PrisonBreakExtract.ResetStatics();
		LF_PrisonBreakRules.ResetStatics();
		LF_PrisonBreakOutcome.ResetStatics();
		LF_PrisonBreakOutcome.Install();
		LF_PrisonBreakTrack.ResetStatics();
		LF_PrisonBreakTrack.Install();
		LF_PrisonBreakConfig.Reload();
	}
}

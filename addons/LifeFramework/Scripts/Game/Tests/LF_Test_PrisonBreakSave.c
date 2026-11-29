// red-proof: observed 2026-11-29 `tools/cli test --no-build --red LF_Test_PrisonBreakSave`: RED PROOF OK; with the load skipped prisonbreak/save fails `the extraction resumes after the load`, `the 24 h bar is back after the load`, `the break holds the big-job lock after the load`. Green with `--only`.
//! The prison break event section (#5323, BB-9 of #5215): a mid-extraction break round trips with its
//! phase, seconds left, prisoners, outcomes and 24 h bars; applying the save twice changes nothing; a
//! save without the section leaves no break; a break saved past MAX_RUN_SECONDS settles everyone back
//! in the cell. LF_RestartClose holds a scheduled restart while the break runs, closes once it ends,
//! and never holds past 30 min. Restart: `wt e2e` resumes a break and a bar seeded in pass 1.
[LF_TestInfo(LF_TestTier.PERSISTENCE)]
class LF_Test_PrisonBreakSave : LF_Test
{
	static const int T0 = 1800000000;
	static const string STARTER = "test-pbs-starter";
	static const string P1 = "test-pbs-p1";
	static const string P2 = "test-pbs-p2";
	static const string BARRED = "test-pbs-barred";
	static const string E2E_BARRED = "e2e-pbs-barred";
	static const string MARKER = "$profile:lf-test-restarthold";

	override string GetName()
	{
		return "prisonbreak/save";
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		SCR_BaseGameMode gameMode = SCR_BaseGameMode.Cast(GetGame().GetGameMode());
		LF_PersistenceComponent persistence;
		if (gameMode)
			persistence = LF_PersistenceComponent.Cast(gameMode.FindComponent(LF_PersistenceComponent));

		ctx.NotNull(persistence, "the game mode carries LF_PersistenceComponent");
		if (!persistence)
			return;

#ifdef LF_E2E_LOAD_BOOT
		if (LF_E2E.RequiresSection(LF_PrisonBreakEventSavePayload.NAME))
		{
			ctx.True(LF_PrisonBreakEvent.IsBarred(E2E_BARRED, LF_PrisonBreakEvent.Now()), "the bar seeded in pass 1 survives the restart");
		}

		Clean();
		return;
#endif

		ctx.NotNull(LF_SaveSections.Get(LF_PrisonBreakEventSavePayload.NAME), "prisonbreak_event is a registered save section");
		Clean();
		LF_PrisonBreakConfig.UseForTest(LF_PrisonBreakConfig.CreateDefault());

		// A mid-extraction break, 600 s left, one escapee already away.
		LF_PrisonBreakEvent.SetClockForTests(T0);
		Seed(T0, 600);
		LF_PrisonBreakEvent.Bar(BARRED, T0 + 86400);
		ctx.Equal(LF_EPrisonBreakPhase.EXTRACTION, LF_PrisonBreakEvent.Phase(), "the seeded break runs");

		// Saved 100 s later (500 s left), loaded after 300 s of downtime.
		LF_PrisonBreakEvent.SetClockForTests(T0 + 100);
		string saved = Save(persistence, ctx);
		ResetBreak();
		ctx.Equal(LF_EPrisonBreakPhase.NONE, LF_PrisonBreakEvent.Phase(), "the restart drops the session's break");
		LF_PrisonBreakEvent.SetClockForTests(T0 + 400);
		// RedProof(): the load is skipped, so every read-back assertion fails (`--red`).
		if (!RedProof())
			Load(saved, ctx);

		CheckResumed(ctx, "after the load");
		Load(saved, ctx);
		CheckResumed(ctx, "after a second load");

		// The scheduled restart waits for the break and goes ahead once it ends.
		ctx.True(LF_PrisonBreakEvent.SecondsToEnd(T0 + 400) >= 500, "the break still needs its extraction and outcome");
		LF_RestartClose.ResetStatics();
		LF_RestartClose.SetTestSeam(MARKER);
		LF_RestartClose.SetTestClock(T0 + 400);
		LF_RestartClose.OnRestartDue();
		ctx.Equal(0, LF_RestartClose.GetCloseRequests(), "the restart is held while the break runs");
		ctx.True(LF_RestartClose.IsHolding(), "the restart close reports the hold");
		ctx.False(LF_RestartClose.CheckHold(T0 + 410), "the hold stays while the break runs");
		LF_PrisonBreakEvent.Finish("test");
		ctx.True(LF_RestartClose.CheckHold(T0 + 420), "the hold clears when the break ends");
		ctx.Equal(1, LF_RestartClose.GetCloseRequests(), "the held restart closes once the hold clears");

		// The hold never passes 30 min.
		LF_RestartClose.ResetStatics();
		LF_RestartClose.SetTestSeam(MARKER);
		LF_RestartHolds.SetTestSeconds(5000);
		LF_RestartClose.SetTestClock(T0);
		LF_RestartClose.OnRestartDue();
		ctx.False(LF_RestartClose.CheckHold(T0 + LF_RestartClose.MAX_HOLD_SECONDS - 1), "a long hold still holds just before 30 min");
		ctx.True(LF_RestartClose.CheckHold(T0 + LF_RestartClose.MAX_HOLD_SECONDS), "a long hold ends at 30 min");
		ctx.Equal(1, LF_RestartClose.GetCloseRequests(), "the capped restart closes");
		LF_RestartHolds.SetTestSeconds(0);
		LF_RestartClose.ResetStatics();
		if (FileIO.FileExists(MARKER))
			FileIO.DeleteFile(MARKER);

		// A save from before the section: no break.
		ResetBreak();
		LF_SavePayload section = LF_SaveSections.Get(LF_PrisonBreakEventSavePayload.NAME);
		if (section)
			section.OnAbsent();

		ctx.Equal(LF_EPrisonBreakPhase.NONE, LF_PrisonBreakEvent.Phase(), "an absent section leaves no break");

		// A stale break: saved, then the server stays down past MAX_RUN_SECONDS. (The finish above
		// would mark that save as older than the last break, which a live re-apply skips.)
		LF_PrisonBreakRules.ResetStatics();
		LF_PrisonBreakEvent.SetClockForTests(T0);
		Seed(T0, 600);
		LF_PrisonBreakEvent.Bar(BARRED, T0 + 86400);
		// Added to the live lists, which go back as they were after (other tests' e2e seeds live there).
		array<ref LF_JailRecord> keptJail = LF_Jail.ExportAll();
		array<ref LF_PrisonBreakRow> keptEscaped = LF_PrisonBreak.ExportAll();
		array<ref LF_JailRecord> sentences = LF_Jail.ExportAll();
		sentences.Insert(LF_JailRecord.Create(P2, 300, true));
		LF_Jail.ApplyAll(sentences);
		array<ref LF_PrisonBreakRow> escaped = LF_PrisonBreak.ExportAll();
		escaped.Insert(LF_PrisonBreakRow.Create(P2, 300));
		LF_PrisonBreak.ApplyAll(escaped);
		ctx.True(LF_PrisonBreak.IsEscaped(P2), "the stale case seeds an escapee");
		string stale = Save(persistence, ctx);
		ResetBreak();
		LF_PrisonBreakEvent.SetClockForTests(T0 + LF_PrisonBreakEvent.MAX_RUN_SECONDS + 1);
		Load(stale, ctx);
		ctx.Equal(LF_EPrisonBreakPhase.NONE, LF_PrisonBreakEvent.Phase(), "a stale break does not resume");
		ctx.False(LF_PrisonBreak.IsEscaped(P2), "a stale break puts its escapee back in the cell");
		ctx.True(LF_BigJobLock.RunningJob(LF_BigJobLock.Now()) != LF_PrisonBreakEvent.JOB_KEY, "a stale break holds no big-job lock");
		ctx.True(LF_PrisonBreakEvent.IsBarred(BARRED, T0 + LF_PrisonBreakEvent.MAX_RUN_SECONDS + 1), "a stale break keeps the bars");
		LF_Jail.ApplyAll(keptJail);
		LF_PrisonBreak.ApplyAll(keptEscaped);

		Clean();

#ifdef LF_E2E_HOST_STOP
		// Pass 1 of `wt e2e`: a bar on the real clock for pass 2 to find. No running break: pass 2 would
		// resume it under the big-job lock before crime/big-job-lock checks its own e2e cooldown.
		LF_PrisonBreakEvent.Bar(E2E_BARRED, LF_PrisonBreakEvent.Now() + 86400);
#endif
	}

	//------------------------------------------------------------------------------------------------
	protected static void CheckResumed(LF_TestContext ctx, string when)
	{
		ctx.Equal(LF_EPrisonBreakPhase.EXTRACTION, LF_PrisonBreakEvent.Phase(), "the extraction resumes " + when);
		ctx.Equal(T0 + 900, LF_PrisonBreakEvent.PhaseEndsAt(), "the phase keeps its 500 s left " + when);
		ctx.True(LF_PrisonBreakEvent.StarterUid() == STARTER, "the starter is back " + when);
		ctx.Equal(2, LF_PrisonBreakEvent.Prisoners().Count(), "both prisoners are back " + when);
		ctx.True(LF_PrisonBreakExtract.OutcomeOf(P1) == LF_PrisonBreakExtract.OUTCOME_ESCAPED, "the recorded outcome is back " + when);
		ctx.True(LF_PrisonBreakEvent.IsBarred(BARRED, T0 + 400), "the 24 h bar is back " + when);
		ctx.True(LF_BigJobLock.RunningJob(LF_BigJobLock.Now()) == LF_PrisonBreakEvent.JOB_KEY, "the break holds the big-job lock " + when);
	}

	//------------------------------------------------------------------------------------------------
	//! A running extraction through the resume path, as a save written at `now` would hold it.
	protected static void Seed(int now, int secondsLeft)
	{
		LF_PrisonBreakEventRow row = new LF_PrisonBreakEventRow();
		row.m_iVersion = LF_PrisonBreakEventRow.ROW_VERSION;
		row.m_iPhase = LF_EPrisonBreakPhase.EXTRACTION;
		row.m_iSecondsLeft = secondsLeft;
		row.m_iSavedAt = now;
		row.m_sStarter = STARTER;
		array<ref LF_PrisonBreakPrisonerRow> prisoners = {};
		prisoners.Insert(LF_PrisonBreakPrisonerRow.Create(P1, LF_PrisonBreakExtract.OUTCOME_ESCAPED));
		prisoners.Insert(LF_PrisonBreakPrisonerRow.Create(P2, ""));
		LF_PrisonBreakEvent.ResumeSaved(row, prisoners, now);
	}

	//------------------------------------------------------------------------------------------------
	protected static string Save(LF_PersistenceComponent persistence, LF_TestContext ctx)
	{
		JsonSaveContext saveContext = new JsonSaveContext(false);
		ctx.True(LF_PersistenceComponentSerializer.SerializeStore(persistence, saveContext) == ESerializeResult.OK, "the store serializes");
		string saved = saveContext.SaveToString();
		ctx.True(saved.Contains(LF_SaveSections.OBJECT_PREFIX + LF_PrisonBreakEventSavePayload.NAME), "the save carries the prisonbreak_event section");
		return saved;
	}

	//------------------------------------------------------------------------------------------------
	protected static void Load(string saved, LF_TestContext ctx)
	{
		LF_SavePayload section = LF_SaveSections.Get(LF_PrisonBreakEventSavePayload.NAME);
		JsonLoadContext context = new JsonLoadContext(false);
		if (!section || !context.LoadFromString(saved))
			return;

		ctx.True(context.StartObject(LF_SaveSections.OBJECT_PREFIX + LF_PrisonBreakEventSavePayload.NAME), "the prisonbreak_event section opens");
		int savedVersion;
		context.ReadValue(LF_SaveSections.VERSION_KEY, savedVersion);
		ctx.Equal(section.Version(), savedVersion, "the section carries its own version");
		ctx.True(section.ReadSection(context, savedVersion), "the prisonbreak_event section reads");
		context.EndObject();
	}

	//------------------------------------------------------------------------------------------------
	//! The restart: the session's break, pick and bars go (the lock is given back), the clock stays.
	protected static void ResetBreak()
	{
		int clock = LF_PrisonBreakEvent.Now();
		LF_PrisonBreakEvent.ResetStatics();
		LF_PrisonBreakExtract.ResetStatics();
		LF_PrisonBreakEvent.SetClockForTests(clock);
	}

	//------------------------------------------------------------------------------------------------
	protected static void Clean()
	{
		LF_PrisonBreakEvent.ResetStatics();
		LF_PrisonBreakExtract.ResetStatics();
		LF_PrisonBreakRules.ResetStatics();
		LF_RestartHolds.ResetStatics();
		LF_PrisonBreakConfig.Reload();
	}
}

// red-proof: observed 2026-12-01 `tools/cli test --no-build --red LF_Test_PrisonBreakBarRestart`: RED PROOF OK; with the load skipped prisonbreak/bar-restart fails `the bar is back after the restart, one second before its end`, `the restored bar keeps its expiry (expected 1800086400, got 0)`. Green with `--only`; `wt e2e` green (pass 2: the bar is back, 86384 s left).
//! The 24 h bar a recaptured escapee earns at the break's settle survives a save round trip with its
//! exact expiry (#5651, FX-2 of #5643): barred one second before the end, free at the end, a second
//! load adds nothing, and a bar that ran out while the server was down is not restored.
//! Restart: `wt e2e` pass 1 settles a retake on the real clock and writes its bar into the shutdown
//! save; pass 2 finds the bar with the expiry it had.
[LF_TestInfo(LF_TestTier.PERSISTENCE)]
class LF_Test_PrisonBreakBarRestart : LF_Test
{
	static const int T0 = 1800000000;
	static const string RETAKEN = "test-pbbr-retaken";
	static const string E2E_RETAKEN = "e2e-pbbr-retaken";

	override string GetName()
	{
		return "prisonbreak/bar-restart";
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
			VerifyE2E(ctx);

		// Only this test's bar goes: the resumed break of LF_Test_PrisonBreakSave's e2e is still checked.
		LF_PrisonBreakEvent.Bar(E2E_RETAKEN, 0);
		return;
#endif

		Clean();
		LF_PrisonBreakEvent.SetClockForTests(T0);
		LF_PrisonBreakOutcome.SetOfficersForTests(new array<string>());

		// The real recapture path: the tracker holds the retake, the settle bars it for 24 h.
		SettleRetake(RETAKEN);
		int until = T0 + LF_PrisonBreakOutcome.BAR_SECONDS;
		ctx.True(LF_PrisonBreakEvent.IsBarred(RETAKEN, T0), "the settle bars the retaken escapee");
		ctx.Equal(until, BarUntil(RETAKEN, T0), "the bar ends 24 h after the settle");

		string saved = Save(persistence, ctx);
		ResetSession();
		ctx.False(LF_PrisonBreakEvent.IsBarred(RETAKEN, T0), "the restart drops the session's bar");

		if (!RedProof())
			Load(saved, ctx);

		ctx.True(LF_PrisonBreakEvent.IsBarred(RETAKEN, until - 1), "the bar is back after the restart, one second before its end");
		ctx.False(LF_PrisonBreakEvent.IsBarred(RETAKEN, until), "the bar still ends at its saved expiry");
		ctx.Equal(until, BarUntil(RETAKEN, T0), "the restored bar keeps its expiry");

		// Loading the same save again (a live re-apply) changes nothing.
		Load(saved, ctx);
		ctx.Equal(1, LF_PrisonBreakEvent.ExportBars(T0).Count(), "a second load adds no bar");
		ctx.Equal(until, BarUntil(RETAKEN, T0), "a second load keeps the expiry");

		// A server down past the bar's end: the run-out bar is not restored.
		ResetSession();
		LF_PrisonBreakEvent.SetClockForTests(until + 1);
		Load(saved, ctx);
		ctx.False(LF_PrisonBreakEvent.IsBarred(RETAKEN, until + 1), "a bar that ran out while the server was down is not restored");
		ctx.Equal(0, LF_PrisonBreakEvent.ExportBars(until + 1).Count(), "no run-out bar is held");

		Clean();

#ifdef LF_E2E_HOST_STOP
		// Pass 1 of `wt e2e`: a retake settled on the real clock; its bar goes into the shutdown save.
		SettleRetake(E2E_RETAKEN);
		LF_PrisonBreakEventSavePayload.SeedBarsForE2E(LF_PrisonBreakEvent.ExportBars(LF_PrisonBreakEvent.Now()));
		Clean();
#endif
	}

	//------------------------------------------------------------------------------------------------
	//! wt e2e pass 2: the bar from pass 1's settle is back with an expiry inside the 24 h.
	protected static void VerifyE2E(LF_TestContext ctx)
	{
		int now = LF_PrisonBreakEvent.Now();
		int until = BarUntil(E2E_RETAKEN, now);
		ctx.True(LF_PrisonBreakEvent.IsBarred(E2E_RETAKEN, now), "the recapture bar from pass 1 survives the restart");
		ctx.True(until > now && until <= now + LF_PrisonBreakOutcome.BAR_SECONDS, "the restored recapture bar keeps its 24 h expiry");
		LF_Debug.Info(LF_PrisonBreakEvent.FEATURE, string.Format("e2e restart: %1's recapture bar is back, %2 s left", E2E_RETAKEN, until - now));
	}

	//------------------------------------------------------------------------------------------------
	protected static void SettleRetake(string uid)
	{
		array<ref LF_PrisonBreakPrisonerRow> rows = new array<ref LF_PrisonBreakPrisonerRow>();
		rows.Insert(LF_PrisonBreakPrisonerRow.Create(uid, LF_PrisonBreakTrack.OUTCOME_RETAKEN));
		LF_PrisonBreakTrack.RestoreSaved(rows);
		array<string> prisoners = {uid};
		LF_PrisonBreakOutcome.Settle(LF_PrisonBreakEvent.Now(), prisoners);
	}

	//------------------------------------------------------------------------------------------------
	//! The saved expiry of `uid`'s bar at `now`, 0 when none runs.
	protected static int BarUntil(string uid, int now)
	{
		array<ref LF_PrisonBreakBarRow> bars = LF_PrisonBreakEvent.ExportBars(now);
		foreach (LF_PrisonBreakBarRow bar : bars)
		{
			if (bar && bar.m_sKey == uid)
				return bar.m_iUntil;
		}

		return 0;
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
		ctx.True(section.ReadSection(context, savedVersion), "the prisonbreak_event section reads");
		context.EndObject();
	}

	//------------------------------------------------------------------------------------------------
	//! The restart: the session's bars, outcomes and settle go; the test clock stays.
	protected static void ResetSession()
	{
		int clock = LF_PrisonBreakEvent.Now();
		LF_PrisonBreakEvent.ResetStatics();
		LF_PrisonBreakOutcome.ResetStatics();
		LF_PrisonBreakTrack.ResetStatics();
		LF_PrisonBreakExtract.ResetStatics();
		LF_PrisonBreakEvent.SetClockForTests(clock);
	}

	//------------------------------------------------------------------------------------------------
	protected static void Clean()
	{
		LF_PrisonBreakEvent.ResetStatics();
		LF_PrisonBreakOutcome.ResetStatics();
		LF_PrisonBreakTrack.ResetStatics();
		LF_PrisonBreakExtract.ResetStatics();
		LF_PrisonBreakRules.ResetStatics();
	}
}

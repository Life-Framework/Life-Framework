// red-proof: observed 2026-12-01 `tools/cli test --no-build --red LF_Test_PrisonBreakCompoundSave`: RED PROOF OK; with the site dropped from the save the break resumes at the cell: `the break runs at the compound after a second load` (got 'cell'), `the compound gate is open again`, `the break window is open again` fail. Green with `--only`.
//! The compound break's site is saved (#5677 split, section "prisonbreak_event" v2): a compound break
//! saved in its escape phase resumes at the compound after a restart, with the compound gate open and the
//! break window held on it, and the station cell door left shut; a second load changes nothing. A v1 save
//! (no site) resumes the same break as a cell break with the gate shut. The two-boot proof is
//! `prisonbreak/save`'s e2e seed, a compound break.
[LF_TestInfo(LF_TestTier.PERSISTENCE)]
class LF_Test_PrisonBreakCompoundSave : LF_Test
{
	static const int T0 = 1800000000;
	protected static const string STARTER = "test-pbcs-starter";
	protected static const string P1 = "test-pbcs-p1";
	protected static const string GATE = "test-pbcs-gate";
	protected static const int SECONDS_LEFT = 600;

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "prisonbreak/compound-save";
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
#ifdef LF_E2E_LOAD_BOOT
		// The reload boot's resumed break is prisonbreak/save's restart proof: leave it running.
		ctx.NotNull(LF_SaveSections.Get(LF_PrisonBreakEventSavePayload.NAME), "prisonbreak_event is a registered save section");
		return;
#endif
		SCR_BaseGameMode gameMode = SCR_BaseGameMode.Cast(GetGame().GetGameMode());
		LF_PersistenceComponent persistence;
		if (gameMode)
			persistence = LF_PersistenceComponent.Cast(gameMode.FindComponent(LF_PersistenceComponent));

		ctx.NotNull(persistence, "the game mode carries LF_PersistenceComponent");
		LF_SavePayload section = LF_SaveSections.Get(LF_PrisonBreakEventSavePayload.NAME);
		ctx.NotNull(section, "prisonbreak_event is a registered save section");
		if (!persistence || !section)
			return;

		ctx.True(section.Version() >= 2, "prisonbreak_event is at least version 2 (the site)");
		Clean();
		LF_Breach.Configure(GATE, 0, "");
		LF_Breach.Reset(GATE);
		LF_PrisonBreakConfig config = LF_PrisonBreakConfig.CreateDefault();
		config.m_bEnabled = true;
		config.m_sCompoundGateTargetId = GATE;
		LF_PrisonBreakConfig.UseForTest(config);

		// A compound break in its escape phase: the gate open, the window held on it.
		LF_PrisonBreakEvent.SetClockForTests(T0);
		Seed(T0);
		ctx.EqualStr(LF_PrisonBreakCompound.SITE_COMPOUND, LF_PrisonBreakCompound.Site(), "the seeded break runs at the compound");
		ctx.True(LF_Breach.IsOpen(GATE), "the seeded escape phase opened the compound gate");

		// Saved 100 s later, loaded after 200 s of downtime (the restart shut the gate).
		LF_PrisonBreakEvent.SetClockForTests(T0 + 100);
		string saved = Save(persistence, ctx);
		ctx.True(saved.Contains("\"site\""), "the save writes the break's site");
		Restart(config);
		ctx.True(LF_Breach.IsLocked(GATE), "the restart leaves the compound gate locked");
		int now = T0 + 300;
		LF_PrisonBreakEvent.SetClockForTests(now);
		// RedProof(): the site is dropped from the save, so the break resumes at the cell (`--red`).
		string loaded = saved;
		if (RedProof())
			loaded.Replace("\"site\"", "\"siteGone\"");

		Load(loaded, section, section.Version(), ctx);
		CheckCompound(ctx, now, "after the load");
		Load(loaded, section, section.Version(), ctx);
		CheckCompound(ctx, now, "after a second load");

		// A v1 save holds no site: the same break resumes at the cell, the gate stays shut.
		Restart(config);
		Load(saved, section, 1, ctx);
		ctx.Equal(LF_EPrisonBreakPhase.ESCAPE, LF_PrisonBreakEvent.Phase(), "a v1 save resumes the escape phase");
		ctx.EqualStr(LF_PrisonBreakCompound.SITE_CELL, LF_PrisonBreakCompound.Site(), "a v1 save resumes the break at the cell");
		ctx.True(LF_Breach.IsLocked(GATE), "a v1 save leaves the compound gate locked");

		Restart(config);
		Clean();
	}

	//------------------------------------------------------------------------------------------------
	protected static void CheckCompound(LF_TestContext ctx, int now, string when)
	{
		ctx.Equal(LF_EPrisonBreakPhase.ESCAPE, LF_PrisonBreakEvent.Phase(), "the escape phase resumes " + when);
		// Saved at T0 + 100 with 500 s left, loaded at T0 + 300.
		ctx.Equal(T0 + 800, LF_PrisonBreakEvent.PhaseEndsAt(), "the phase keeps its 500 s left " + when);
		ctx.EqualStr(LF_PrisonBreakCompound.SITE_COMPOUND, LF_PrisonBreakCompound.Site(), "the break runs at the compound " + when);
		ctx.True(LF_Breach.IsOpen(GATE), "the compound gate is open again " + when);
		ctx.True(LF_PrisonBreak.IsWindowOpen(now), "the break window is open again " + when);
		ctx.False(LF_PrisonBreak.HoldsDoor(), "the station cell door is not the window " + when);
	}

	//------------------------------------------------------------------------------------------------
	//! A compound break in its escape phase, as a v2 save written at `now` would hold it.
	protected static void Seed(int now)
	{
		LF_PrisonBreakEventRow row = new LF_PrisonBreakEventRow();
		row.m_iVersion = LF_PrisonBreakEventRow.ROW_VERSION;
		row.m_iPhase = LF_EPrisonBreakPhase.ESCAPE;
		row.m_iSecondsLeft = SECONDS_LEFT;
		row.m_iSavedAt = now;
		row.m_sStarter = STARTER;
		array<ref LF_PrisonBreakPrisonerRow> prisoners = {};
		prisoners.Insert(LF_PrisonBreakPrisonerRow.Create(P1, ""));
		LF_PrisonBreakEvent.ResumeSaved(row, prisoners, now, null, false, LF_PrisonBreakCompound.SITE_COMPOUND);
	}

	//------------------------------------------------------------------------------------------------
	protected static string Save(LF_PersistenceComponent persistence, LF_TestContext ctx)
	{
		JsonSaveContext saveContext = new JsonSaveContext(false);
		ctx.True(LF_PersistenceComponentSerializer.SerializeStore(persistence, saveContext) == ESerializeResult.OK, "the store serializes");
		return saveContext.SaveToString();
	}

	//------------------------------------------------------------------------------------------------
	//! Reads only the prisonbreak_event section of `saved`, as a save of `version` would be read.
	protected static void Load(string saved, notnull LF_SavePayload section, int version, LF_TestContext ctx)
	{
		JsonLoadContext context = new JsonLoadContext(false);
		if (!context.LoadFromString(saved))
		{
			ctx.True(false, "the save parses");
			return;
		}

		ctx.True(context.StartObject(LF_SaveSections.OBJECT_PREFIX + LF_PrisonBreakEventSavePayload.NAME), "the prisonbreak_event section opens");
		ctx.True(section.ReadSection(context, version), "the prisonbreak_event section reads");
		context.EndObject();
	}

	//------------------------------------------------------------------------------------------------
	//! The restart: the session's break, site, window and gate go (the lock is given back); the clock and
	//! the server's config (which the rules reset drops) stay.
	protected static void Restart(LF_PrisonBreakConfig config)
	{
		int clock = LF_PrisonBreakEvent.Now();
		// Never LF_PrisonBreak.ResetStatics: it drops the escaped prisoners other tests seed for the restart.
		LF_PrisonBreak.Close();
		LF_PrisonBreakEvent.ResetStatics();
		LF_PrisonBreakExtract.ResetStatics();
		LF_PrisonBreakCompound.ResetStatics();
		LF_PrisonBreakRules.ResetStatics();
		LF_PrisonBreakConfig.UseForTest(config);
		LF_Breach.Reset(GATE);
		LF_PrisonBreakEvent.SetClockForTests(clock);
	}

	//------------------------------------------------------------------------------------------------
	protected static void Clean()
	{
		// Never LF_PrisonBreak.ResetStatics: it drops the escaped prisoners other tests seed for the restart.
		LF_PrisonBreak.Close();
		LF_PrisonBreakEvent.ResetStatics();
		LF_PrisonBreakExtract.ResetStatics();
		LF_PrisonBreakCompound.ResetStatics();
		LF_PrisonBreakRules.ResetStatics();
		LF_RestartHolds.ResetStatics();
		LF_Breach.Reset(GATE);
		LF_PrisonBreakConfig.Reload();
	}
}

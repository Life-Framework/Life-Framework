// red-proof: 2026-12-01 `tools/cli test --no-build --red LF_Test_NewspaperWeekLogsPersist` printed `RED PROOF OK (all 1 listed test(s) fail with the hook on)`; RedProof() skips the section read, so the logs stay empty ("the three raises are back (expected 3, got 0)", "the three transfers are back (expected 3, got 0)").
//! The Courier's 0.5 week logs survive a restart (#5741 follow-up): the reserve story's runs, the turf
//! column's pole raises and the prison column's transfers are saved in the "courier_columns" section,
//! read back into the same logs (twice ends in the same logs), and print the same reserve story and
//! columns. The save holds public facts only: a run that is not news and a raise with no holder never come
//! back. A week with only a reserve run, a pole raise or a transfer is the edition's week, so its page is filed. A save from before the
//! section takes OnAbsent() and the columns start empty. Restart: `wt e2e` brings the e2e logs back.
[LF_TestInfo(LF_TestTier.PERSISTENCE)]
class LF_Test_NewspaperWeekLogsPersist : LF_Test
{
	static const int NOW = 1800000000; // lf-fixed: a frozen time mid-week, above 2^24 so float rounding would show
	static const string POLE = "entre-deux";
	static const string GANG = "The Column Test Boys";
	static const string E2E_POLE = "e2e-courier-pole";
	static const string E2E_GANG = "The Restart Crew";
	static const int E2E_CREW = 7; // lf-fixed: a crew size no live run in the e2e boot has

	override string GetName()
	{
		return "newspaper/week-logs-persist";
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
		if (LF_E2E.RequiresSection(LF_NewspaperColumnsSavePayload.NAME))
			ExpectRestarted(ctx);

		return;
#endif

		LF_SavePayload section = LF_SaveSections.Get(LF_NewspaperColumnsSavePayload.NAME);
		ctx.NotNull(section, "courier_columns is a registered save section");
		ctx.Equal(0, LF_PersistenceComponentSerializer.PayloadSinceVersion(LF_NewspaperColumnsSavePayload.NAME), "courier_columns is not a legacy positional payload");
		if (!section)
			return;

		// A week's logs: one escaped run, one called-off run slipped in by hand (Capture never logs it), two
		// raises of one village and one of another, three transfers.
		int week = LF_NewspaperEdition.WeekOf(NOW);
		ForgetColumns();
		LF_NewspaperEditionReserve.Note(LF_EReserveOutcome.ESCAPED, 4, NOW);
		LF_NewspaperEditionReserve.Note(LF_EReserveOutcome.ABANDONED, 2, NOW + 60);
		LF_NewspaperEditionTurf.Note(POLE, "Entre-Deux", "Old Holders", NOW);
		LF_NewspaperEditionTurf.Note(POLE, "Entre-Deux", GANG, NOW + 120);
		LF_NewspaperEditionTurf.Note("meaux", "Meaux", "Harbor Rivals", NOW + 180);
		LF_NewspaperEditionPrison.Note(NOW);
		LF_NewspaperEditionPrison.Note(NOW + 10);
		LF_NewspaperEditionPrison.Note(NOW + 20);
		string printed = ColumnsPage(week);
		ctx.True(printed.Contains(GANG), "the columns print before the save");

		string saved = WriteOnly(section);
		ctx.True(saved.Contains(GANG), "the turf holder is in the save");

		// Restart: the logs are gone.
		ForgetColumns();
		ctx.True(ColumnsPage(week).IsEmpty(), "the cleared session prints no column");

		// RedProof(): the load is skipped, so every read-back assertion fails (`--red`).
		if (!RedProof())
			ReadOnly(section, saved, ctx);

		ctx.Equal(1, LF_NewspaperEditionReserve.Facts().Count(), "the news run is back, the called-off one is not");
		ctx.Equal(3, LF_NewspaperEditionTurf.Facts().Count(), "the three raises are back");
		ctx.Equal(3, LF_NewspaperEditionPrison.CountIn(LF_NewspaperEditionPrison.Facts(), week), "the three transfers are back");
		ctx.EqualStr(printed, ColumnsPage(week), "the reserve story and both columns print the same after the load");

		ReadOnly(section, saved, ctx);
		ctx.Equal(1, LF_NewspaperEditionReserve.Facts().Count(), "loading twice keeps one run, not two");
		ctx.Equal(3, LF_NewspaperEditionTurf.Facts().Count(), "loading twice keeps three raises, not six");
		ctx.Equal(3, LF_NewspaperEditionPrison.Facts().Count(), "loading twice keeps three transfers, not six");

		// An edited save cannot put a run that is not news or a raise with no holder on the page.
		LF_NewspaperReserveRow quiet = new LF_NewspaperReserveRow();
		quiet.m_iOutcome = LF_EReserveOutcome.EXPIRED;
		quiet.m_iUnixTime = NOW;
		ctx.True(!LF_NewspaperColumnsSavePayload.ReserveFromRow(quiet), "an expired run never loads");
		LF_NewspaperTurfRow empty = new LF_NewspaperTurfRow();
		empty.m_sPoleId = POLE;
		empty.m_iUnixTime = NOW;
		ctx.True(!LF_NewspaperColumnsSavePayload.TurfFromRow(empty), "a raise with no holder never loads");

		// A week with only a reserve run, a pole raise or a transfer prints an edition, so it is the week the
		// save files.
		array<ref LF_NewspaperFact> noFacts = {};
		array<ref LF_NewspaperReserveFact> noRuns = {};
		array<ref LF_NewspaperTurfFact> noRaises = {};
		array<ref LF_NewspaperPrisonFact> noTransfers = {};
		ctx.Equal(week, LF_NewspaperSavePayload.EditionWeekOf(noFacts, LF_NewspaperEditionReserve.Facts(), noRaises, noTransfers), "a reserve run alone sets the edition's week");
		ctx.Equal(week, LF_NewspaperSavePayload.EditionWeekOf(noFacts, noRuns, LF_NewspaperEditionTurf.Facts(), noTransfers), "a pole raise alone sets the edition's week");
		ctx.Equal(week, LF_NewspaperSavePayload.EditionWeekOf(noFacts, noRuns, noRaises, LF_NewspaperEditionPrison.Facts()), "a transfer alone sets the edition's week");
		array<ref LF_NewspaperReserveFact> quietRuns = {};
		LF_NewspaperReserveFact abandoned = new LF_NewspaperReserveFact();
		abandoned.m_eOutcome = LF_EReserveOutcome.ABANDONED;
		abandoned.m_iUnixTime = NOW;
		quietRuns.Insert(abandoned);
		ctx.Equal(0, LF_NewspaperSavePayload.EditionWeekOf(noFacts, quietRuns, noRaises, noTransfers), "a called-off run alone sets no week");

		// A save from before the section: none in the store, OnAbsent(), the columns start empty.
		ForgetColumns();
		JsonSaveContext withContext = new JsonSaveContext(false);
		LF_PersistenceComponentSerializer.SerializeStore(persistence, withContext);
		ctx.True(withContext.SaveToString().Contains(LF_SaveSections.OBJECT_PREFIX + LF_NewspaperColumnsSavePayload.NAME), "the save carries the courier_columns section");
		JsonSaveContext oldContext = new JsonSaveContext(false);
		array<string> omit = {LF_NewspaperColumnsSavePayload.NAME};
		LF_PersistenceComponentSerializer.SerializeStoreOmitting(persistence, oldContext, omit);
		ctx.False(oldContext.SaveToString().Contains(LF_SaveSections.OBJECT_PREFIX + LF_NewspaperColumnsSavePayload.NAME), "the older save has no courier_columns section");
		section.OnAbsent();
		ctx.True(ColumnsPage(week).IsEmpty(), "after an older save no column prints until a fact comes in");

		// Every non-reload run (the e2e save boot among them) leaves the e2e logs at the real clock.
		int seededAt = LF_NewspaperEdition.Now();
		LF_NewspaperEditionReserve.Note(LF_EReserveOutcome.FAILED, E2E_CREW, seededAt);
		LF_NewspaperEditionTurf.Note(E2E_POLE, LF_NewspaperEditionTurf.VillageName(E2E_POLE), E2E_GANG, seededAt);
		LF_NewspaperEditionPrison.Note(seededAt);
	}

	//------------------------------------------------------------------------------------------------
	//! Pass 2 of `wt e2e`: the logs pass 1 left are back after a real restart.
	protected void ExpectRestarted(LF_TestContext ctx)
	{
		// The three e2e facts share one time (the seed's), so a transfer the restart itself logs never matches.
		int seededAt;
		foreach (LF_NewspaperReserveFact run : LF_NewspaperEditionReserve.Facts())
		{
			if (run && run.m_eOutcome == LF_EReserveOutcome.FAILED && run.m_iCrewSize == E2E_CREW)
				seededAt = run.m_iUnixTime;
		}

		ctx.True(seededAt > 0, "the e2e reserve run survives the restart");
		bool raiseBack;
		foreach (LF_NewspaperTurfFact raise : LF_NewspaperEditionTurf.Facts())
		{
			if (raise && raise.m_sPoleId == E2E_POLE && raise.m_sGang == E2E_GANG && raise.m_iUnixTime == seededAt)
				raiseBack = true;
		}

		ctx.True(raiseBack, "the e2e pole raise survives the restart");
		bool transferBack;
		foreach (LF_NewspaperPrisonFact transfer : LF_NewspaperEditionPrison.Facts())
		{
			if (transfer && transfer.m_iUnixTime == seededAt)
				transferBack = true;
		}

		ctx.True(transferBack, "the e2e transfer survives the restart");
	}

	//------------------------------------------------------------------------------------------------
	protected static void ForgetColumns()
	{
		LF_NewspaperEditionReserve.ForgetFacts();
		LF_NewspaperEditionTurf.ForgetFacts();
		LF_NewspaperEditionPrison.ForgetFacts();
	}

	//------------------------------------------------------------------------------------------------
	//! The reserve story and both columns for \p week, as Encode writes them; empty when none prints.
	protected static string ColumnsPage(int week)
	{
		LF_NewspaperIssue issue = new LF_NewspaperIssue();
		LF_NewspaperEditionReserve.AddStory(issue, week);
		LF_NewspaperEditionTurf.AddStory(issue, week);
		LF_NewspaperEditionPrison.AddStory(issue, week);
		if (issue.m_aStories.IsEmpty())
			return string.Empty;

		return LF_NewspaperEdition.Encode(issue);
	}

	//------------------------------------------------------------------------------------------------
	//! The section alone, written as LF_SaveSections writes it, so the round trip touches no other section.
	protected static string WriteOnly(notnull LF_SavePayload section)
	{
		JsonSaveContext context = new JsonSaveContext(false);
		context.StartObject(LF_SaveSections.OBJECT_PREFIX + section.Name());
		context.WriteValue(LF_SaveSections.VERSION_KEY, section.Version());
		section.WriteSection(context);
		context.EndObject();
		return context.SaveToString();
	}

	//------------------------------------------------------------------------------------------------
	protected static void ReadOnly(notnull LF_SavePayload section, string saved, LF_TestContext ctx)
	{
		JsonLoadContext context = new JsonLoadContext(false);
		ctx.True(context.LoadFromString(saved), "the save parses");
		ctx.True(context.StartObject(LF_SaveSections.OBJECT_PREFIX + section.Name()), "the courier_columns section opens");
		int savedVersion;
		context.ReadValue(LF_SaveSections.VERSION_KEY, savedVersion);
		ctx.Equal(section.Version(), savedVersion, "the section carries its own version");
		ctx.True(section.ReadSection(context, savedVersion), "the courier_columns section reads");
		context.EndObject();
	}
}

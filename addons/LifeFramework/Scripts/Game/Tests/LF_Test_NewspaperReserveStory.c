// red-proof: 2026-12-01 `tools/cli test --no-build --red LF_Test_NewspaperReserveStory` printed `RED-OK newspaper/reserve-story (fails with the hook on, 22 assertions)`; RedProof() skips the escaped run's End, so no fact is logged and the page has no reserve headline.
//! #5709 (RV-13): the Courier prints the reserve story from public facts only. A reserve run that escapes
//! reads "Reserve depot hit; police seek four"; one that fails reads "Robbers taken at the reserve depot";
//! a run called off prints nothing. The story leads the page, even a full one, and names nobody: the run's
//! event holds an outcome and a crew count, never the gang or a player.
[LF_TestInfo(LF_TestTier.WORLD)]
class LF_Test_NewspaperReserveStory : LF_Test
{
	protected static const int NOW = 1800000000; // lf-fixed: a frozen clock mid-week
	protected static const string GANG = "reserve-story-gang-uid";
	protected static const string HOLDER = "reserve-story-holder-uid";

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "newspaper/reserve-story";
	}

	//------------------------------------------------------------------------------------------------
	protected void Fresh()
	{
		LF_ReserveJob.ResetStatics();
		LF_BigJobLock.ResetStatics();
		LF_BigJobLock.SetClockForTests(1000);
		LF_ReserveJob.SetDayForTests(20261201);
		LF_ReserveJob.SetAuthorityForTests(1);
		LF_ReserveJob.SetRotaCheck(new LF_ReserveJobRotaFixed(true));
		LF_NewspaperEdition.ForgetFacts();
		LF_NewspaperEditionReserve.ForgetFacts();
		LF_Newspaper.ResetStatics();
		LF_NewspaperEdition.SetClock(NOW);
		LF_NewspaperEdition.EnsureSubscribed();
		LF_NewspaperEditionReserve.EnsureSubscribed();
	}

	//------------------------------------------------------------------------------------------------
	protected void Cleanup()
	{
		LF_ReserveJob.ResetStatics();
		LF_BigJobLock.ResetStatics();
		LF_NewspaperEdition.ForgetFacts();
		LF_NewspaperEditionReserve.ForgetFacts();
		LF_Newspaper.ResetStatics();
	}

	//------------------------------------------------------------------------------------------------
	//! One real run: the job starts with \p crew and ends with \p outcome, the way the shell does.
	protected void RunJob(LF_TestContext ctx, int crew, LF_EReserveOutcome outcome)
	{
		string code;
		ctx.True(LF_ReserveJob.TryStart(HOLDER, GANG, crew, 3, 1000, code), "the reserve run starts: " + code);
		ctx.True(LF_ReserveJob.End(outcome, 1100), "the reserve run ends");
	}

	//------------------------------------------------------------------------------------------------
	protected LF_NewspaperIssue Page()
	{
		return LF_NewspaperEdition.BuildPage(LF_NewspaperEdition.Facts(), LF_NewspaperEdition.WeekOf(NOW), LF_NewspaperSectionsConfig.Get());
	}

	//------------------------------------------------------------------------------------------------
	protected string Print(LF_NewspaperIssue issue)
	{
		string text;
		foreach (LF_NewspaperStory story : issue.m_aStories)
			text += story.m_sHeadline + "\n" + story.m_sBody + "\n";

		return text;
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		Fresh();

		// A run that escapes: the hit story, the crew count as a word, first on the page.
		if (!RedProof())
			RunJob(ctx, 4, LF_EReserveOutcome.ESCAPED);
		else
			LF_ReserveJob.End(LF_EReserveOutcome.ESCAPED, 1100); // no run was started: nothing is logged

		LF_NewspaperIssue hit = Page();
		ctx.True(hit.m_aStories.Count() > 0, "an escaped run prints a page");
		if (hit.m_aStories.Count() > 0)
		{
			ctx.EqualStr("Reserve depot hit; police seek four", hit.m_aStories[0].m_sHeadline, "the escaped headline leads");
			ctx.True(hit.m_aStories[0].m_sBody.Contains("crew of four"), "the line counts the crew");
		}

		string hitText = Print(hit);
		ctx.False(hitText.Contains(HOLDER), "the story never prints the holder");
		ctx.False(hitText.Contains(GANG), "the story never prints the gang");
		ctx.Equal(1, LF_NewspaperEditionReserve.Facts().Count(), "one run, one fact");

		// A run that fails: the taken headline replaces the hit one as the week's newest.
		LF_ReserveJob.ResetStatics();
		LF_BigJobLock.ResetStatics();
		LF_BigJobLock.SetClockForTests(1000);
		LF_ReserveJob.SetDayForTests(20261202);
		LF_ReserveJob.SetAuthorityForTests(1);
		LF_ReserveJob.SetRotaCheck(new LF_ReserveJobRotaFixed(true));
		RunJob(ctx, 5, LF_EReserveOutcome.FAILED);
		LF_NewspaperIssue taken = Page();
		ctx.EqualStr("Robbers taken at the reserve depot", taken.m_aStories[0].m_sHeadline, "the failed headline leads");
		ctx.False(Print(taken).Contains(HOLDER), "the taken story never prints the holder");
		ctx.False(Print(taken).Contains(GANG), "the taken story never prints the gang");

		// A run called off or expired is not news.
		LF_NewspaperEditionReserve.ForgetFacts();
		LF_ReserveJob.ResetStatics();
		LF_BigJobLock.ResetStatics();
		LF_BigJobLock.SetClockForTests(1000);
		LF_ReserveJob.SetDayForTests(20261203);
		LF_ReserveJob.SetAuthorityForTests(1);
		LF_ReserveJob.SetRotaCheck(new LF_ReserveJobRotaFixed(true));
		RunJob(ctx, 4, LF_EReserveOutcome.ABANDONED);
		ctx.Equal(0, LF_NewspaperEditionReserve.Facts().Count(), "an abandoned run logs nothing");
		ctx.Equal(0, Page().m_aStories.Count(), "an abandoned run prints no page");

		// A full page keeps the reserve story first and stays within the sheet.
		LF_NewspaperEditionReserve.Note(LF_EReserveOutcome.ESCAPED, 6, NOW);
		LF_NewspaperEdition.Capture(LF_OnPrisonBreakSettled.Create(2, 1));
		LF_NewspaperEdition.Capture(LF_OnCrewRobStarted.Create("fuel", 3));
		LF_NewspaperEdition.Capture(LF_OnHideoutLeased.Create("test-reserve-story-barn", "test-reserve-story-org"));
		LF_NewspaperEdition.Capture(LF_OnContrabandFound.Create(3, "2 tobacco, 1 alcohol"));
		LF_NewspaperEdition.Capture(LF_OnCrimeCommitted.Create("test-reserve-story-uid", "OFFENCE_THEFT"));
		LF_NewspaperIssue full = Page();
		ctx.Equal(LF_Newspaper.MAX_STORIES, full.m_aStories.Count(), "five events and the reserve story fill the page, no more");
		ctx.EqualStr("Reserve depot hit; police seek six", full.m_aStories[0].m_sHeadline, "the reserve story keeps the lead on a full page");

		// A week with no reserve run prints no reserve story.
		LF_NewspaperEditionReserve.ForgetFacts();
		LF_NewspaperIssue none = Page();
		foreach (LF_NewspaperStory story : none.m_aStories)
			ctx.False(story.m_sHeadline.Contains("depot"), "no reserve story without a run: " + story.m_sHeadline);

		Cleanup();
	}
}

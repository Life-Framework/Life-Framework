// red-proof: `tools\cli test --no-build --red LF_Test_NewspaperStanding` (RedProof() prints the events-only page, the way
// Publish did before #5368's standing columns stayed on every edition: one arrest rebuilt the page into just the arrest
// story, so a live server's newcomers never saw the prices, hiring or shops stories).

[LF_TestInfo(LF_TestTier.WORLD)]
class LF_Test_NewspaperStanding : LF_Test
{
	static const int NOW = 1800000000; // lf-fixed: a frozen clock mid-week

	override string GetName()
	{
		return "newspaper/standing-columns";
	}

	override void Run(LF_TestContext ctx)
	{
		LF_NewspaperEdition.ForgetFacts();
		LF_Newspaper.ResetStatics();
		// The week logs too: a reserve story or column left by an earlier test changes the story count.
		LF_NewspaperEditionReserve.ForgetFacts();
		LF_NewspaperEditionTurf.ForgetFacts();
		LF_NewspaperEditionPrison.ForgetFacts();
		LF_NewspaperEdition.SetClock(NOW);
		LF_NewspaperEdition.EnsureSubscribed();

		ExpectOneEvent(ctx);
		ExpectFiveEvents(ctx);

		LF_NewspaperEdition.ForgetFacts();
		LF_Newspaper.ResetStatics();
	}

	//------------------------------------------------------------------------------------------------
	//! One arrest: the arrest story first, then the standing columns, five at most.
	protected void ExpectOneEvent(LF_TestContext ctx)
	{
		LF_NewspaperSectionsConfig config = LF_NewspaperSectionsConfig.Get();
		Capture(LF_OnArrested.Create("test-courier-standing", 720, 2), config);

		LF_NewspaperIssue issue = Page(config);
		ctx.NotNull(issue, "one arrest prints a page");
		if (!issue)
			return;

		int standing = 0;
		if (!LF_NewspaperEdition.PricesBody().IsEmpty())
			standing++;
		if (!LF_NewspaperEdition.HiringBody().IsEmpty())
			standing++;
		if (!LF_NewspaperEdition.ShopsBody().IsEmpty())
			standing++;

		ctx.True(standing >= 2, "the test world has standing columns to print (prices and hiring at least)");
		ctx.Equal(1 + standing, issue.m_aStories.Count(), "one event story plus every standing column");
		ctx.True(issue.m_aStories.Count() <= LF_Newspaper.MAX_STORIES, "the page stays within the sheet");
		ctx.False(IsStanding(issue.m_aStories[0].m_sHeadline), "the event story comes first");
		ctx.True(HasHeadline(issue, LF_NewspaperEdition.KEY_MARKET_HEADLINE), "the market prices stay on the page");
		ctx.True(HasHeadline(issue, LF_NewspaperEdition.KEY_HIRING_HEADLINE), "the hiring story stays on the page");
		if (!LF_NewspaperEdition.ShopsBody().IsEmpty())
			ctx.True(HasHeadline(issue, LF_NewspaperEditionShops.KEY_HEADLINE), "the shops story stays on the page");

		// Prices come before hiring, hiring before shops, after the event.
		if (issue.m_aStories.Count() >= 3)
		{
			ctx.EqualStr(LF_NewspaperEdition.KEY_MARKET_HEADLINE, issue.m_aStories[1].m_sHeadline, "prices follow the event story");
			ctx.EqualStr(LF_NewspaperEdition.KEY_HIRING_HEADLINE, issue.m_aStories[2].m_sHeadline, "hiring follows the prices");
		}
		else
		{
			ctx.Fail("the page has the event story and the standing columns, not just the event");
		}

		// The page on sale is the same page, and what the clients are sent.
		LF_NewspaperEdition.Publish();
		ctx.Equal(issue.m_aStories.Count(), LF_Newspaper.Current().m_aStories.Count(), "the page on sale prints the standing columns");
	}

	//------------------------------------------------------------------------------------------------
	//! Five event kinds fill the page: no standing column is printed.
	protected void ExpectFiveEvents(LF_TestContext ctx)
	{
		LF_NewspaperSectionsConfig config = LF_NewspaperSectionsConfig.Get();
		Capture(LF_OnPrisonBreakSettled.Create(2, 1), config);
		Capture(LF_OnCrewRobStarted.Create("fuel", 3), config);
		Capture(LF_OnHideoutLeased.Create("test-standing-barn", "test-standing-org"), config);
		Capture(LF_OnContrabandFound.Create(3, "2 tobacco, 1 alcohol"), config);

		LF_NewspaperIssue issue = Page(config);
		ctx.NotNull(issue, "five events print a page");
		if (!issue)
			return;

		ctx.Equal(LF_Newspaper.MAX_STORIES, issue.m_aStories.Count(), "five events fill the page");
		foreach (LF_NewspaperStory story : issue.m_aStories)
			ctx.False(IsStanding(story.m_sHeadline), "an event story is never pushed off for a standing column: " + story.m_sHeadline);
	}

	//------------------------------------------------------------------------------------------------
	//! The page as the edition prints it; RedProof() builds it the old way, events only.
	protected LF_NewspaperIssue Page(LF_NewspaperSectionsConfig config)
	{
		int week = LF_NewspaperEdition.WeekOf(NOW);
		if (RedProof())
			return LF_NewspaperEdition.Build(LF_NewspaperEdition.Facts(), week, config);

		return LF_NewspaperEdition.BuildPage(LF_NewspaperEdition.Facts(), week, config);
	}

	//------------------------------------------------------------------------------------------------
	protected bool IsStanding(string headline)
	{
		return headline == LF_NewspaperEdition.KEY_MARKET_HEADLINE || headline == LF_NewspaperEdition.KEY_HIRING_HEADLINE
			|| headline == LF_NewspaperEditionShops.KEY_HEADLINE;
	}

	//------------------------------------------------------------------------------------------------
	protected bool HasHeadline(LF_NewspaperIssue issue, string headline)
	{
		foreach (LF_NewspaperStory story : issue.m_aStories)
		{
			if (story.m_sHeadline == headline)
				return true;
		}

		return false;
	}

	//------------------------------------------------------------------------------------------------
	protected void Capture(LF_Event busEvent, LF_NewspaperSectionsConfig config)
	{
		LF_NewspaperFact fact = LF_NewspaperEdition.FactFor(busEvent, config);
		if (fact)
			LF_NewspaperEdition.Note(fact);
	}
}

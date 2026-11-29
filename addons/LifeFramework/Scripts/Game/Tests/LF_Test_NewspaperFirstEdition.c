// red-proof: `tools\cli test --no-build --only LF_Test_NewspaperFirstEdition` failed on main, where PublishFirstEdition
// did not exist (the world start never published: Publish ran only from Capture, so a fresh world read the placeholder).

[LF_TestInfo(LF_TestTier.WORLD)]
class LF_Test_NewspaperFirstEdition : LF_Test
{
	static const int NOW = 1800000000; // lf-fixed: a frozen clock mid-week

	override string GetName()
	{
		return "newspaper/first-edition";
	}

	override void Run(LF_TestContext ctx)
	{
		LF_NewspaperEdition.ForgetFacts();
		LF_NewspaperBackIssues.ResetStatics();
		LF_Newspaper.ResetStatics();
		LF_NewspaperEdition.SetClock(NOW);

		// A fresh world: no fact captured, the world start prints.
		LF_NewspaperIssue issue;
		if (!RedProof())
			issue = LF_NewspaperEdition.PublishFirstEdition();

		ctx.NotNull(issue, "a world with no fact prints a first edition");
		if (!issue)
		{
			Cleanup();
			return;
		}

		ctx.True(LF_NewspaperEdition.Facts().IsEmpty(), "the first edition keeps no fact in the log");
		ctx.True(LF_NewspaperEdition.IsSeeded(), "the world knows it is on its first edition");

		bool openings;
		bool prices;
		foreach (LF_NewspaperStory story : issue.m_aStories)
		{
			if (story.m_sHeadline == LF_NewspaperEdition.KEY_HIRING_HEADLINE && !story.m_sBody.IsEmpty())
				openings = true;
			if (story.m_sHeadline == LF_NewspaperEdition.KEY_MARKET_HEADLINE && !story.m_sBody.IsEmpty())
				prices = true;
		}

		ctx.True(openings, "the first edition lists at least one opening");
		ctx.True(prices, "the first edition lists at least one market price row");
		ctx.True(LF_Newspaper.Current().m_aStories.Count() == issue.m_aStories.Count(), "the first edition is the page on sale");

		// A saved edition is never overwritten.
		LF_NewspaperBackIssues.Keep(LF_NewspaperEdition.WeekOf(NOW), "m\nd\nh\nb");
		ctx.True(!LF_NewspaperEdition.PublishFirstEdition(), "a world with a saved edition keeps it");
		LF_NewspaperBackIssues.ResetStatics();

		// A fact captured later still rebuilds the page the normal way.
		LF_OnArrested arrest = LF_OnArrested.Create("test-courier-first", 720, 2);
		ctx.True(LF_NewspaperEdition.Capture(arrest), "a later fact is captured");
		ctx.True(LF_NewspaperEdition.Facts().Count() == 1, "the later fact is in the log");
		LF_NewspaperEdition.Publish();
		ctx.True(!LF_NewspaperEdition.IsSeeded(), "a published fact page replaces the first edition");

		Cleanup();
	}

	//------------------------------------------------------------------------------------------------
	protected void Cleanup()
	{
		LF_NewspaperEdition.ForgetFacts();
		LF_NewspaperBackIssues.ResetStatics();
		LF_Newspaper.ResetStatics();
	}
}

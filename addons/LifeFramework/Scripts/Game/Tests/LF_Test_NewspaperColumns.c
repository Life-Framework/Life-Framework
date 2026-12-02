// red-proof: #5639 2026-12-01 same run, unfixed: FAIL "the default till kind reads as a shop (expected #LF-NewspaperEdition_RobPlace_Shop, got ..._Till)"; green once RobPlaceKey maps store to shop.
// red-proof: `tools\cli test --no-build --red LF_Test_NewspaperColumns` (RedProof() skips the act: the four events are
// never turned into facts, so every column assertion fails). Before the edition listened (#5245) FactFor returned null
// for all four events.

[LF_TestInfo(LF_TestTier.LOGIC)]
class LF_Test_NewspaperColumns : LF_Test
{
	static const int NOW = 1800000000; // lf-fixed: a frozen clock mid-week
	static const string SECRET_HIDEOUT = "test-secret-barn";
	static const string SECRET_ORG = "test-secret-org";
	static const string SECRET_PRISONER = "test-secret-prisoner";

	override string GetName()
	{
		return "newspaper/columns";
	}

	override void Run(LF_TestContext ctx)
	{
		LF_NewspaperEdition.ForgetFacts();
		LF_NewspaperEdition.SetClock(NOW);

		LF_NewspaperEdition.EnsureSubscribed();
		ctx.True(LF_EventBus.SubscriberCount(LF_OnPrisonBreakSettled) > 0, "the edition listens for a prison break");
		ctx.True(LF_EventBus.SubscriberCount(LF_OnCrewRobStarted) > 0, "the edition listens for a crew robbery");
		ctx.True(LF_EventBus.SubscriberCount(LF_OnHideoutLeased) > 0, "the edition listens for a hideout lease");
		ctx.True(LF_EventBus.SubscriberCount(LF_OnContrabandFound) > 0, "the edition listens for contraband found");

		ExpectColumns(ctx);
		ExpectNothingPrivate(ctx);
		ExpectSaveKeepsThem(ctx);

		LF_NewspaperEdition.ForgetFacts();
		LF_Newspaper.ResetStatics();
	}

	//------------------------------------------------------------------------------------------------
	//! Each of the four events becomes one line in its own column.
	protected void ExpectColumns(LF_TestContext ctx)
	{
		LF_NewspaperSectionsConfig config = LF_NewspaperSectionsConfig.Get();
		if (!RedProof())
		{
			Note(LF_OnPrisonBreakSettled.Create(2, 1), config);
			Note(LF_OnCrewRobStarted.Create("fuel", 3), config);
			Note(LF_OnHideoutLeased.Create(SECRET_HIDEOUT, SECRET_ORG), config);
			Note(LF_OnContrabandFound.Create(3, "2 tobacco, 1 alcohol"), config);
		}

		LF_NewspaperIssue issue = LF_NewspaperEdition.Build(LF_NewspaperEdition.Facts(), LF_NewspaperEdition.WeekOf(NOW), config);
		ctx.Equal(4, issue.m_aStories.Count(), "one column per event kind");
		if (issue.m_aStories.Count() != 4)
			return;

		// Print order in LF_NewspaperSections.conf: break, robbery, contraband, lease.
		string breakBody = issue.m_aStories[0].m_sBody;
		string robBody = issue.m_aStories[1].m_sBody;
		string contrabandBody = issue.m_aStories[2].m_sBody;
		string leaseBody = issue.m_aStories[3].m_sBody;
		ctx.True(breakBody.Contains("2 walked out of the") && breakBody.Contains("1 taken back inside"), "the break column counts who got away and who came back: " + breakBody);
		ctx.True(robBody.Contains("A crew of 3 held up a fuel station"), "the robbery column names the crew size and the kind of place: " + robBody);
		ctx.True(contrabandBody.Contains("2 tobacco, 1 alcohol"), "the contraband column names the goods by class: " + contrabandBody);
		ctx.True(leaseBody.Contains("1"), "the lease column counts the new tenancy: " + leaseBody);

		foreach (LF_NewspaperStory story : issue.m_aStories)
			ctx.False(story.m_sBody.Contains("|"), "each column holds one line for one event: " + story.m_sBody);

		// #5639: a till that never set its kind carries the default `store`; that reads "shop", never the "till" fallback.
		ctx.EqualStr(LF_NewspaperEdition.KEY_ROB_PLACE_SHOP, LF_NewspaperEdition.RobPlaceKey("store"), "the default till kind reads as a shop");
		ctx.EqualStr(LF_NewspaperEdition.KEY_ROB_PLACE_TILL, LF_NewspaperEdition.RobPlaceKey("some_pack_kind"), "an unknown kind still reads as a till");
	}

	//------------------------------------------------------------------------------------------------
	//! A lease line names no hideout and no holder; a break names no prisoner.
	protected void ExpectNothingPrivate(LF_TestContext ctx)
	{
		LF_NewspaperIssue issue = LF_NewspaperEdition.Build(LF_NewspaperEdition.Facts(), LF_NewspaperEdition.WeekOf(NOW), LF_NewspaperSectionsConfig.Get());
		string page = LF_Newspaper.PageText(LF_Newspaper.BuildParts(issue, LF_NewspaperEditionStyle.Newsprint()));
		ctx.False(page.Contains(SECRET_HIDEOUT), "a hideout's id never prints");
		ctx.False(page.Contains(SECRET_ORG), "who holds a hideout never prints");
		ctx.False(page.Contains(SECRET_PRISONER), "a prisoner never prints");

		// No fact keeps what it must not: the key and the detail of every column are free of the secrets.
		foreach (LF_NewspaperFact fact : LF_NewspaperEdition.Facts())
		{
			ctx.True(fact.m_sName.IsEmpty(), "a count-only column keeps no name");
			ctx.False(fact.m_sKey.Contains(SECRET_HIDEOUT) || fact.m_sKey.Contains(SECRET_ORG), "a fact key holds no hideout or organization");
			ctx.False(fact.m_sDetail.Contains(SECRET_HIDEOUT) || fact.m_sDetail.Contains(SECRET_ORG), "a fact detail holds no hideout or organization");
		}

		// The lease events that are not a new lease stay out: a release or a ledger refresh is a hidden record.
		ctx.True(!LF_NewspaperEdition.FactFor(LF_OnHideoutReleased.Create(SECRET_HIDEOUT, SECRET_ORG, "lapsed"), LF_NewspaperSectionsConfig.Get()), "a released hideout is no fact");
		ctx.True(!LF_NewspaperEdition.FactFor(LF_OnHideoutLeaseChanged.Create(SECRET_HIDEOUT, SECRET_ORG, true), LF_NewspaperSectionsConfig.Get()), "a lease change (the ledger's refresh) is no fact");
		ctx.True(!LF_NewspaperEdition.FactFor(LF_OnPrisonBreakSettled.Create(0, 0), LF_NewspaperSectionsConfig.Get()), "a break with nobody out is no fact");
	}

	//------------------------------------------------------------------------------------------------
	//! The save section keeps the four kinds through a row round trip, with the same words.
	protected void ExpectSaveKeepsThem(LF_TestContext ctx)
	{
		LF_NewspaperSectionsConfig config = LF_NewspaperSectionsConfig.Get();
		array<ref LF_NewspaperFact> back = {};
		foreach (LF_NewspaperFact fact : LF_NewspaperEdition.Facts())
		{
			LF_NewspaperFactRow row = LF_NewspaperSavePayload.ToRow(fact);
			ctx.NotNull(row, "a column's fact is saved");
			LF_NewspaperFact loaded = LF_NewspaperSavePayload.FromRow(row);
			ctx.NotNull(loaded, "a column's fact loads");
			if (loaded)
				back.Insert(loaded);
		}

		LF_NewspaperIssue before = LF_NewspaperEdition.Build(LF_NewspaperEdition.Facts(), LF_NewspaperEdition.WeekOf(NOW), config);
		LF_NewspaperIssue after = LF_NewspaperEdition.Build(back, LF_NewspaperEdition.WeekOf(NOW), config);
		ctx.Equal(before.m_aStories.Count(), after.m_aStories.Count(), "a saved edition keeps its columns");
		if (before.m_aStories.Count() == after.m_aStories.Count())
		{
			for (int i = 0; i < before.m_aStories.Count(); i++)
				ctx.EqualStr(before.m_aStories[i].m_sBody, after.m_aStories[i].m_sBody, "a saved column reads the same after a load");
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void Note(LF_Event busEvent, LF_NewspaperSectionsConfig config)
	{
		LF_NewspaperFact fact = LF_NewspaperEdition.FactFor(busEvent, config);
		if (fact)
			LF_NewspaperEdition.Note(fact);
	}
}

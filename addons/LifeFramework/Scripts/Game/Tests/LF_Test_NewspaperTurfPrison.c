// red-proof: 2026-12-01 `tools/cli test --no-build --red LF_Test_NewspaperTurfPrison` printed `RED PROOF OK (all 1 listed test(s) fail with the hook on)`; RedProof() skips the pole raises and both transfers, so no fact is logged and the page has neither column (e.g. "a refused transfer logs nothing (expected 2, got 0)").
//! #5741 (IS-5): the Courier prints who holds which village and how many prisoners went to the Correctional
//! Center this week, from public facts only. Each column comes from its own event: LF_OnTurfPoleRaised for
//! the turf column (the gang named, the newest raise of a village wins, never a member) and
//! LF_OnPrisonTransferred, published by LF_Custody.StartTransfer, for the prison column (a head count, never a
//! prisoner). A week with neither prints neither, and a full sheet keeps its five stories.
[LF_TestInfo(LF_TestTier.WORLD)]
class LF_Test_NewspaperTurfPrison : LF_Test
{
	protected static const int NOW = 1800000000; // lf-fixed: a frozen clock mid-week
	protected static const string ORG_A = "newspaper-turf-test-a";
	protected static const string ORG_B = "newspaper-turf-test-b";
	protected static const string FOUNDER_A = "newspaper-turf-founder-a";
	protected static const string FOUNDER_B = "newspaper-turf-founder-b";
	protected static const string OFFICER = "newspaper-prison-officer";
	protected static const string PRISONER_A = "newspaper-prison-prisoner-a";
	protected static const string PRISONER_B = "newspaper-prison-prisoner-b";

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "newspaper/turf-prison";
	}

	//------------------------------------------------------------------------------------------------
	protected static LF_OrganizationRecord Record(string id, string name, string founder)
	{
		LF_OrganizationRecord record = LF_OrganizationRecord.Create(id, name, 0, false, false, false);
		record.m_aRanks.Insert(LF_OrganizationRankRecord.Create(LF_OrganizationConfig.RANK_FOUNDER, "Founder", true, true, true, true));
		record.m_aRanks.Insert(LF_OrganizationRankRecord.Create(LF_OrganizationConfig.RANK_MEMBER, "Member", false, false, false, false));
		record.m_aMembers.Insert(LF_OrganizationMemberRecord.Create(founder, LF_OrganizationConfig.RANK_FOUNDER));
		return record;
	}

	//------------------------------------------------------------------------------------------------
	protected void Fresh()
	{
		array<ref LF_OrganizationRecord> records = {};
		records.Insert(Record(ORG_A, "Turf Test Gang", FOUNDER_A));
		records.Insert(Record(ORG_B, "Turf Test Rivals", FOUNDER_B));
		LF_OrganizationManager.Reset();
		LF_OrganizationManager.ApplyAll(records);

		LF_NewspaperEdition.ForgetFacts();
		LF_NewspaperEditionTurf.ForgetFacts();
		LF_NewspaperEditionPrison.ForgetFacts();
		LF_Newspaper.ResetStatics();
		LF_NewspaperEdition.SetClock(NOW);
		LF_NewspaperEditionTurf.EnsureSubscribed();
		LF_NewspaperEditionPrison.EnsureSubscribed();

		LF_Jail.Configure(600, 1800, 1, 5);
		LF_Jail.SetCellOrigin("48 0 64");
		LF_Custody.ResetStatics();
		LF_Custody.EnsureSubscribed();
	}

	//------------------------------------------------------------------------------------------------
	protected void Cleanup()
	{
		LF_OrganizationManager.Reset();
		LF_NewspaperEdition.ForgetFacts();
		LF_NewspaperEditionTurf.ForgetFacts();
		LF_NewspaperEditionPrison.ForgetFacts();
		LF_Newspaper.ResetStatics();
		LF_Custody.ResetStatics();
		LF_Jail.SyncPlacedCell();
	}

	//------------------------------------------------------------------------------------------------
	protected LF_NewspaperIssue Page()
	{
		return LF_NewspaperEdition.BuildPage(LF_NewspaperEdition.Facts(), LF_NewspaperEdition.WeekOf(NOW), LF_NewspaperSectionsConfig.Get());
	}

	//------------------------------------------------------------------------------------------------
	protected LF_NewspaperStory Find(LF_NewspaperIssue issue, string headline)
	{
		foreach (LF_NewspaperStory story : issue.m_aStories)
		{
			if (story.m_sHeadline == headline)
				return story;
		}

		return null;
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
	//! Books one prisoner for a long sentence and starts the transfer, the way an officer's signature does.
	protected bool Transfer(string prisonerUid)
	{
		LF_PlayerAccount prisoner = LF_PlayerAccountManager.GetOrCreate(prisonerUid);
		prisoner.SetWantedLevel(3);
		if (!LF_Jail.Arrest(OFFICER, prisonerUid, null))
			return false;

		return LF_Custody.StartTransfer(prisonerUid);
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		Fresh();

		LF_PlayerAccount officer = LF_PlayerAccountManager.GetOrCreate(OFFICER);
		officer.SetFaction(LF_Faction.POLICE);
		officer.SetOnDuty(true);

		// A quiet week prints neither column.
		LF_NewspaperIssue quiet = Page();
		ctx.Equal(0, quiet.m_aStories.Count(), "a week with no turf raise and no transfer prints no page");

		// Turf: gang A raises Meaux, gang B raises Entre-Deux, then B takes Meaux from A.
		if (!RedProof())
		{
			LF_EventBus.Publish(LF_OnTurfPoleRaised.Create("meaux", "", ORG_A));
			LF_EventBus.Publish(LF_OnTurfPoleRaised.Create("entre-deux", "", ORG_B));
		}

		LF_NewspaperIssue turf = Page();
		LF_NewspaperStory column = Find(turf, "Who holds the villages");
		ctx.True(column != null, "a raised pole prints the turf column");
		if (column)
		{
			ctx.True(column.m_sBody.Contains("Turf Test Gang holds Meaux."), "the line names the gang and the village");
			ctx.True(column.m_sBody.Contains("Turf Test Rivals holds Entre-Deux."), "a slug with a hyphen reads as a name");
		}

		if (!RedProof())
			LF_EventBus.Publish(LF_OnTurfPoleRaised.Create("meaux", ORG_A, ORG_B));

		LF_NewspaperStory taken = Find(Page(), "Who holds the villages");
		ctx.True(taken != null, "the turf column is still printed");
		if (taken)
		{
			ctx.True(taken.m_sBody.Contains("Turf Test Rivals holds Meaux."), "the newest raise of a village wins");
			ctx.False(taken.m_sBody.Contains("Turf Test Gang holds Meaux."), "the old holder is no longer printed for that village");
		}

		// No raise with no holder: a pole dropped to nobody is not a holder.
		int logged = LF_NewspaperEditionTurf.Facts().Count();
		LF_EventBus.Publish(LF_OnTurfPoleRaised.Create("levie", ORG_A, ""));
		ctx.Equal(logged, LF_NewspaperEditionTurf.Facts().Count(), "a pole with no new holder logs nothing");

		// Prison: one transfer reads singular, a second plural; both come from LF_Custody.StartTransfer.
		ctx.Equal(0, LF_NewspaperEditionPrison.Facts().Count(), "no transfer yet");
		if (!RedProof())
			ctx.True(Transfer(PRISONER_A), "the first prisoner is transferred");

		LF_NewspaperStory one = Find(Page(), "Sent to the Correctional Center");
		ctx.True(one != null, "a transfer prints the prison column");
		if (one)
			ctx.EqualStr("One prisoner was moved to the Correctional Center this week.", one.m_sBody, "one transfer reads in the singular");

		if (!RedProof())
			ctx.True(Transfer(PRISONER_B), "the second prisoner is transferred");

		LF_NewspaperStory two = Find(Page(), "Sent to the Correctional Center");
		ctx.True(two != null, "the prison column is still printed");
		if (two)
			ctx.EqualStr("2 prisoners were moved to the Correctional Center this week.", two.m_sBody, "two transfers read as a count");

		// A refused transfer is not news: a prisoner already at the Correctional Center cannot be sent again.
		ctx.False(LF_Custody.StartTransfer(PRISONER_A), "a second transfer of the same prisoner is refused");
		ctx.Equal(2, LF_NewspaperEditionPrison.Facts().Count(), "a refused transfer logs nothing");

		// Public facts only: no uid, officer or member id reaches the page.
		string text = Print(Page());
		ctx.False(text.Contains(PRISONER_A), "the page never prints a prisoner");
		ctx.False(text.Contains(PRISONER_B), "the page never prints the other prisoner");
		ctx.False(text.Contains(OFFICER), "the page never prints the officer");
		ctx.False(text.Contains(FOUNDER_A), "the page never prints a gang member");
		ctx.False(text.Contains(FOUNDER_B), "the page never prints the other gang's member");
		ctx.False(text.Contains(ORG_A), "the page never prints a gang id");

		// A gang that no longer exists reads as a neutral word, not an id.
		LF_NewspaperEditionTurf.ForgetFacts();
		LF_OrganizationManager.Reset();
		LF_EventBus.Publish(LF_OnTurfPoleRaised.Create("chotain", "", ORG_A));
		LF_NewspaperStory gone = Find(Page(), "Who holds the villages");
		ctx.True(gone != null, "a raise by a vanished gang still prints");
		if (gone)
			ctx.EqualStr("A gang holds Chotain.", gone.m_sBody, "an unknown gang reads as A gang");

		// A full sheet stays at five stories: the columns take only the slots left.
		LF_NewspaperEditionTurf.ForgetFacts();
		LF_NewspaperEdition.ForgetFacts();
		LF_NewspaperEdition.SetClock(NOW);
		LF_NewspaperEdition.Capture(LF_OnPrisonBreakSettled.Create(2, 1));
		LF_NewspaperEdition.Capture(LF_OnCrewRobStarted.Create("fuel", 3));
		LF_NewspaperEdition.Capture(LF_OnHideoutLeased.Create("test-turf-prison-barn", "test-turf-prison-org"));
		LF_NewspaperEdition.Capture(LF_OnContrabandFound.Create(3, "2 tobacco, 1 alcohol"));
		LF_NewspaperEdition.Capture(LF_OnCrimeCommitted.Create("test-turf-prison-uid", "OFFENCE_THEFT"));
		LF_NewspaperEditionTurf.Note("meaux", "Meaux", "Turf Test Gang", NOW);
		ctx.True(Page().m_aStories.Count() <= LF_Newspaper.MAX_STORIES, "a crowded week never overfills the sheet");

		Cleanup();
	}
}

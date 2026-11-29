// red-proof: first run (2026-11-29) before LF_PrisonBreakContact.c existed: the test did not compile.
// `tools\cli test --no-build --red LF_Test_PrisonBreakContact`: the RedProof() hook skips the good
// Start, so "every rule met: Start the job begins the prep" fails.

//------------------------------------------------------------------------------------------------
//! The prison break contact (#5311, BB-3): each BB-1 refusal code maps to its own line key, a short
//! sentence has its own line, Ask reads the same facts as BeginPrep without taking the lock, a
//! non-member is turned away and no prep starts, and with every D3 rule met "Start the job" begins the
//! prep and holds the big-job lock.
[LF_TestInfo(LF_TestTier.LOGIC)]
class LF_Test_PrisonBreakContact : LF_Test
{
	protected static const int T0 = 1800000000;

	override string GetName()
	{
		return "police/prison-break-contact";
	}

	override void Run(LF_TestContext ctx)
	{
		LF_PrisonBreak.ResetStatics();
		LF_PrisonBreakRules.ResetStatics();
		LF_Jail.SetCellOrigin("48 0 64");

		// One line per refusal code.
		ctx.EqualStr("#LF-PrisonBreak_NoneInside", LF_PrisonBreakContact.LineKey(LF_PrisonBreakRules.REFUSE_NO_MEMBER_INSIDE), "no-member-inside -> none inside");
		ctx.EqualStr("#LF-PrisonBreak_SentenceShort", LF_PrisonBreakContact.LineKey(LF_PrisonBreakRules.REFUSE_NO_MEMBER_INSIDE, true), "a short sentence has its own line");
		ctx.EqualStr("#LF-PrisonBreak_NeedOfficers", LF_PrisonBreakContact.LineKey(LF_PrisonBreakRules.REFUSE_TOO_FEW_OFFICERS), "too-few-officers -> badges");
		ctx.EqualStr("#LF-PrisonBreak_Cooldown", LF_PrisonBreakContact.LineKey(LF_PrisonBreakRules.REFUSE_COOLDOWN), "cooldown -> too hot");
		ctx.EqualStr("#LF-PrisonBreak_BigJob", LF_PrisonBreakContact.LineKey(LF_PrisonBreakEvent.REFUSE_BIG_JOB_BUSY), "big-job-busy -> somebody else");
		ctx.EqualStr("#LF-PrisonBreak_NotMember", LF_PrisonBreakContact.LineKey(LF_PrisonBreakRules.REFUSE_NOT_MEMBER), "starter-not-member -> turned away");
		ctx.EqualStr("#LF-PrisonBreak_NotFree", LF_PrisonBreakContact.LineKey(LF_PrisonBreakRules.REFUSE_NOT_FREE), "starter-not-free -> get free first");
		ctx.EqualStr("#LF-PrisonBreak_Off", LF_PrisonBreakContact.LineKey(LF_PrisonBreakRules.REFUSE_OFF), "off -> not tonight");
		ctx.EqualStr("#LF-PrisonBreak_Running", LF_PrisonBreakContact.LineKey(LF_PrisonBreakEvent.REFUSE_RUNNING), "running -> already under way");
		ctx.EqualStr("#LF-PrisonBreak_Unavailable", LF_PrisonBreakContact.LineKey(LF_PrisonBreakEvent.REFUSE_BAD_INPUT), "bad-input -> unavailable");
		ctx.EqualStr("#LF-PrisonBreak_Unavailable", LF_PrisonBreakContact.LineKey(LF_PrisonBreakEvent.REFUSE_NOT_SERVER), "not-server -> unavailable");
		ctx.EqualStr("#LF-PrisonBreak_Plan", LF_PrisonBreakContact.LineKey(""), "no refusal -> the plan");

		// Who sees "Start the job".
		ctx.True(LF_PrisonBreakContact.OffersStart(true, true, 1), "a free member with a member inside sees it");
		ctx.False(LF_PrisonBreakContact.OffersStart(false, true, 1), "a non-member does not");
		ctx.False(LF_PrisonBreakContact.OffersStart(true, false, 1), "a member who is not free does not");
		ctx.False(LF_PrisonBreakContact.OffersStart(true, true, 0), "a member with nobody inside does not");

		string starterUid = "pb-contact-starter";
		string inmateUid = "pb-contact-inmate";
		string strangerUid = "pb-contact-stranger";
		string shortUid = "pb-contact-short";

		LF_PrisonBreakConfig config = LF_PrisonBreakConfig.CreateDefault();
		config.m_bEnabled = true;
		LF_PrisonBreakConfig.UseForTest(config);
		LF_PlayerAccountManager.GetOrCreate(starterUid);
		LF_PlayerAccountManager.GetOrCreate(inmateUid);
		LF_PlayerAccountManager.GetOrCreate(strangerUid);
		LF_PlayerAccountManager.GetOrCreate(shortUid);

		LF_Organization org = LF_OrganizationManager.Create(starterUid, "Contact Test Crew");
		ctx.NotNull(org, "the starter founds an organisation");
		if (!org)
			return;

		LF_OrganizationManager.JoinDirect(org.GetId(), inmateUid, LF_OrganizationConfig.RANK_MEMBER);
		LF_OrganizationManager.JoinDirect(org.GetId(), shortUid, LF_OrganizationConfig.RANK_MEMBER);

		LF_PrisonBreakEvent.SetClockForTests(T0);
		array<int> twoConstables = {LF_PoliceRanks.PATROL, LF_PoliceRanks.PATROL};
		array<int> oneConstable = {LF_PoliceRanks.PATROL};
		LF_PrisonBreakEvent.SetOfficersForTests(twoConstables);

		string arg;
		bool started;

		// A non-member is turned away and nothing starts.
		string line = LF_PrisonBreakContact.Start(strangerUid, started, arg);
		ctx.EqualStr("#LF-PrisonBreak_NotMember", line, "a non-member is turned away");
		ctx.False(started, "no prep for a non-member");
		ctx.Equal(LF_EPrisonBreakPhase.NONE, LF_PrisonBreakEvent.Phase(), "a non-member starts no phase");
		ctx.True(LF_BigJobLock.RunningJob(LF_BigJobLock.Now()).IsEmpty(), "a non-member takes no lock");

		// Nobody of the crew is inside.
		ctx.EqualStr("#LF-PrisonBreak_NoneInside", LF_PrisonBreakContact.Ask(starterUid, arg), "Ask: none of yours is inside");

		// A member who gets out in under five minutes anyway.
		ctx.True(LF_Jail.Imprison(shortUid, 299, 1, null), "a member serves 299 s");
		ctx.EqualStr("#LF-PrisonBreak_SentenceShort", LF_PrisonBreakContact.Ask(starterUid, arg), "Ask: your man gets out anyway");
		LF_Jail.Advance(shortUid, 100000);
		ctx.True(LF_Jail.Imprison(inmateUid, 3600, 1, null), "another member serves an hour");

		// Too few badges.
		LF_PrisonBreakEvent.SetOfficersForTests(oneConstable);
		ctx.EqualStr("#LF-PrisonBreak_NeedOfficers", LF_PrisonBreakContact.Ask(starterUid, arg), "Ask: too few officers");
		ctx.Equal(LF_EPrisonBreakPhase.NONE, LF_PrisonBreakEvent.Phase(), "Ask starts nothing");
		LF_PrisonBreakEvent.SetOfficersForTests(twoConstables);

		// Another big job holds the lock.
		LF_BigJobLock.SetClockForTests(1000);
		ctx.True(LF_BigJobLock.TryBegin("bank", "pb-contact-robber", 0, 1000) == LF_EBigJobLock.OK, "a bank job takes the lock");
		ctx.EqualStr("#LF-PrisonBreak_BigJob", LF_PrisonBreakContact.Ask(starterUid, arg), "Ask: somebody else is on a big job");
		ctx.EqualStr("#LF-PrisonBreak_BigJob", LF_PrisonBreakContact.Start(starterUid, started, arg), "Start: refused behind the bank job");
		ctx.False(started, "no prep behind a bank job");
		LF_BigJobLock.Finish("bank", 1000);
		LF_BigJobLock.SetClockForTests(-1);

		// The cooldown: 47 minutes left of 90.
		LF_PrisonBreakRules.NoteFinished(T0 - config.CooldownSeconds() + 47 * 60);
		ctx.EqualStr("#LF-PrisonBreak_Cooldown", LF_PrisonBreakContact.Ask(starterUid, arg), "Ask: too hot");
		ctx.EqualStr("47", arg, "the line carries the minutes left");
		ctx.False(LF_PrisonBreakContact.Start(starterUid, started, arg) == "#LF-PrisonBreak_Plan", "Start does not give the plan on a cooldown");
		LF_PrisonBreakRules.ResetStatics();
		LF_PrisonBreakConfig.UseForTest(config);

		// Every rule met: Ask says it is on, Start begins the prep and holds the lock.
		ctx.EqualStr("#LF-PrisonBreak_Ready", LF_PrisonBreakContact.Ask(starterUid, arg), "Ask: nothing is missing");
		ctx.Equal(LF_EPrisonBreakPhase.NONE, LF_PrisonBreakEvent.Phase(), "Ask took no lock and started no phase");
		string plan = "red";
		if (!RedProof())
			plan = LF_PrisonBreakContact.Start(starterUid, started, arg);
		ctx.EqualStr("#LF-PrisonBreak_Plan", plan, "every rule met: Start the job gives the plan");
		ctx.True(started, "Start the job began the prep");
		ctx.Equal(LF_EPrisonBreakPhase.PREP, LF_PrisonBreakEvent.Phase(), "the break is in prep");
		ctx.EqualStr(LF_PrisonBreakEvent.JOB_KEY, LF_BigJobLock.RunningJob(LF_BigJobLock.Now()), "the prep holds the big-job lock");
		ctx.EqualStr(LF_PrisonBreakContact.PrepMinutesText(), arg, "the plan carries the prep minutes");
		ctx.EqualStr("#LF-PrisonBreak_Running", LF_PrisonBreakContact.Start(starterUid, started, arg), "a second Start is told it is under way");
		ctx.False(started, "a second Start begins nothing");

		// Clean up what this test made.
		LF_PrisonBreakEvent.Finish("test");
		LF_Jail.Advance(inmateUid, 100000);
		LF_OrganizationManager.LeaveDirect(inmateUid);
		LF_OrganizationManager.LeaveDirect(shortUid);
		LF_OrganizationManager.LeaveDirect(starterUid);
		LF_PrisonBreak.ResetStatics();
		LF_PrisonBreakRules.ResetStatics();
	}
}

// red-proof: `tools\cli test --no-build --red LF_Test_PrisonBreakNotice` (see the RED-OK line in the PR): the hook skips
// LF_PrisonBreakNotice.EnsureSubscribed, so prep tells nobody ("officer one gets one tip-off (expected 1, got 0)") and
// escape reports no jailbreak. Before LF_PrisonBreakNotice.c the test does not compile.

//------------------------------------------------------------------------------------------------
//! The prison break's notices (#5313, BB-4): on prep two on-duty officers each get one tip-off naming both
//! prisoners, an off-duty officer and a civilian get none, each named prisoner is told help is coming and
//! the crew's starter is told nothing; the same phase event again tells nobody twice; on escape dispatch
//! takes one jailbreak call.
[LF_TestInfo(LF_TestTier.WORLD)]
class LF_Test_PrisonBreakNotice : LF_Test
{
	protected static const int T0 = 1800000000;

	override string GetName()
	{
		return "police/prison-break-notice";
	}

	//------------------------------------------------------------------------------------------------
	protected void MakeAccount(string uid, string first, string last, bool police, bool onDuty)
	{
		LF_PlayerAccount account = LF_PlayerAccountManager.GetOrCreate(uid);
		account.AddCharacter(LF_PlayerCharacter.Create("Prefabs/Characters/Core/Character_Roleplay.et", first, last, 30), true);
		if (police)
			account.SetFaction(LF_Faction.POLICE);

		account.SetOnDuty(onDuty);
	}

	//------------------------------------------------------------------------------------------------
	override void Run(LF_TestContext ctx)
	{
		LF_PrisonBreak.ResetStatics();
		LF_PrisonBreakRules.ResetStatics();
		LF_PrisonBreakEvent.ResetStatics();
		LF_PrisonBreakNotice.ResetStatics();

		IEntity extractPoint = LF_TestPrisonBreakFixture.Point(ctx);
		if (!extractPoint)
			return;

		LF_TestPrisonBreakFixture.Cell();

		string starterUid = "pb-notice-starter";
		string prisonerA = "pb-notice-marc";
		string prisonerB = "pb-notice-luc";
		string officerOne = "pb-notice-officer-1";
		string officerTwo = "pb-notice-officer-2";
		string offDuty = "pb-notice-off-duty";
		string civilian = "pb-notice-civilian";

		LF_PrisonBreakConfig config = LF_PrisonBreakConfig.CreateDefault();
		config.m_bEnabled = true;
		LF_PrisonBreakConfig.UseForTest(config);

		MakeAccount(starterUid, "Sam", "Starter", false, false);
		MakeAccount(prisonerA, "Marc", "Duval", false, false);
		MakeAccount(prisonerB, "Luc", "Bernard", false, false);
		MakeAccount(officerOne, "Olive", "One", true, true);
		MakeAccount(officerTwo, "Otto", "Two", true, true);
		MakeAccount(offDuty, "Dora", "Off", true, false);
		MakeAccount(civilian, "Cal", "Civilian", false, false);

		LF_Organization org = LF_OrganizationManager.Create(starterUid, "Break Notice Crew");
		ctx.NotNull(org, "the starter founds an organisation");
		if (!org)
		{
			LF_TestPrisonBreakFixture.Release(extractPoint);
			return;
		}

		LF_OrganizationManager.JoinDirect(org.GetId(), prisonerA, LF_OrganizationConfig.RANK_MEMBER);
		LF_OrganizationManager.JoinDirect(org.GetId(), prisonerB, LF_OrganizationConfig.RANK_MEMBER);
		ctx.True(LF_Jail.Imprison(prisonerA, 3600, 1, null), "Marc serves an hour");
		ctx.True(LF_Jail.Imprison(prisonerB, 3600, 1, null), "Luc serves an hour");

		array<string> connected = {starterUid, prisonerA, prisonerB, officerOne, officerTwo, offDuty, civilian};
		LF_PrisonBreakNotice.SetConnectedForTests(connected);
		LF_PrisonBreakNotice.SetQuiet(true);
		LF_PrisonBreakEvent.SetClockForTests(T0);
		array<int> twoConstables = {LF_PoliceRanks.PATROL, LF_PoliceRanks.PATROL};
		LF_PrisonBreakEvent.SetOfficersForTests(twoConstables);

		if (!RedProof())
			LF_PrisonBreakNotice.EnsureSubscribed();

		// Prep.
		ctx.EqualStr("", LF_PrisonBreakEvent.BeginPrep(starterUid), "the break starts");
		ctx.Equal(LF_EPrisonBreakPhase.PREP, LF_PrisonBreakEvent.Phase(), "the break is in prep");
		string tip = LF_PrisonBreakNotice.TIP_KEY;
		string help = LF_PrisonBreakNotice.HELP_KEY;
		ctx.Equal(1, LF_PrisonBreakNotice.SentTo(officerOne, tip), "officer one gets one tip-off");
		ctx.Equal(1, LF_PrisonBreakNotice.SentTo(officerTwo, tip), "officer two gets one tip-off");
		string arg = LF_PrisonBreakNotice.ArgumentTo(officerOne, tip);
		ctx.True(arg.Contains("Marc Duval") && arg.Contains("Luc Bernard"), string.Format("the tip-off names both prisoners ('%1')", arg));
		ctx.EqualStr(arg, LF_PrisonBreakNotice.ArgumentTo(officerTwo, tip), "both officers get the same names");
		ctx.Equal(0, LF_PrisonBreakNotice.SentTo(offDuty, tip), "an off-duty officer is not told");
		ctx.Equal(0, LF_PrisonBreakNotice.SentTo(civilian, tip), "a civilian is not told");
		ctx.Equal(0, LF_PrisonBreakNotice.SentTo(starterUid, tip), "the crew's starter gets no tip-off");
		ctx.Equal(1, LF_PrisonBreakNotice.SentTo(prisonerA, help), "Marc hears help is coming");
		ctx.Equal(1, LF_PrisonBreakNotice.SentTo(prisonerB, help), "Luc hears help is coming");
		ctx.Equal(0, LF_PrisonBreakNotice.SentTo(prisonerA, tip), "a prisoner gets no tip-off");
		ctx.Equal(0, LF_PrisonBreakNotice.SentTo(officerOne, help), "an officer does not hear help is coming");
		ctx.Equal(0, LF_PrisonBreakNotice.SentTo(civilian, help), "a civilian does not hear help is coming");
		ctx.Equal(0, LF_PrisonBreakNotice.SentTo(starterUid, help), "the crew's starter does not hear help is coming");
		int afterPrep = LF_PrisonBreakNotice.SentCount();
		ctx.Equal(4, afterPrep, "prep sent two tip-offs and two help notices, nothing else");

		// The same phase event again tells nobody twice.
		LF_EventBus.Publish(LF_OnPrisonBreakPhase.Create(LF_EPrisonBreakPhase.NONE, LF_EPrisonBreakPhase.PREP, LF_PrisonBreakEvent.PhaseEndsAt(), starterUid, ""));
		ctx.Equal(afterPrep, LF_PrisonBreakNotice.SentCount(), "a repeated prep event tells nobody twice");

		// Escape: one dispatch call for the jailbreak, no player notice.
		int callsBefore = LF_Dispatch.CallCount();
		int prepEnds = LF_PrisonBreakEvent.PhaseEndsAt();
		LF_PrisonBreakEvent.SetClockForTests(prepEnds);
		ctx.Equal(LF_EPrisonBreakPhase.ESCAPE, LF_PrisonBreakEvent.Tick(prepEnds), "prep -> escape");
		ctx.Equal(callsBefore + 1, LF_Dispatch.CallCount(), "escape takes one dispatch call");
		LF_DispatchRecord last = LF_Dispatch.Last();
		ctx.NotNull(last, "the dispatch call is logged");
		if (last)
			ctx.EqualStr(LF_WantedReports.OFFENCE_JAILBREAK, last.m_sOffence, "the call is the jailbreak offence");

		ctx.Equal(afterPrep, LF_PrisonBreakNotice.SentCount(), "escape sends no player notice");
		LF_EventBus.Publish(LF_OnPrisonBreakPhase.Create(LF_EPrisonBreakPhase.PREP, LF_EPrisonBreakPhase.ESCAPE, LF_PrisonBreakEvent.PhaseEndsAt(), starterUid, ""));
		ctx.Equal(callsBefore + 1, LF_Dispatch.CallCount(), "a repeated escape event calls dispatch once");

		// Clean up what this test made.
		LF_PrisonBreakEvent.Finish("test");
		LF_Dispatch.StopAllAlarms();
		LF_Jail.Advance(prisonerA, 100000);
		LF_Jail.Advance(prisonerB, 100000);
		LF_OrganizationManager.LeaveDirect(prisonerA);
		LF_OrganizationManager.LeaveDirect(prisonerB);
		LF_OrganizationManager.LeaveDirect(starterUid);
		LF_PrisonBreakNotice.ResetStatics();
		LF_PrisonBreak.ResetStatics();
		LF_PrisonBreakRules.ResetStatics();
		LF_TestPrisonBreakFixture.Release(extractPoint);
	}
}
